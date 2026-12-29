"""Compile the actual creature move selection, progression and impact limiter outside Unreal.
python Tools/pack_lab.py
The same checks live in Gatekeepers.SeaPacks, Endgame and ImpactBudget in the editor.
The actor tour covers collision and character rendering. All outputs go under Saved/PackLab.
"""
from pathlib import Path
import re
import subprocess
import sys

from gate_lab import block
from sound_lab import read, compile_all, enum_of

ROOT = Path(__file__).resolve().parent.parent
WORK = ROOT / "Saved" / "PackLab"
SHIM = r"""
#include "shim.h"
struct PackMath : FMath
{
    static double Fmod(double A, double B) { return std::fmod(A,B); }
    static double Pow(double A, double B) { return std::pow(A,B); }
    static bool IsFinite(float A) { return std::isfinite(A); }
};
#define FMath PackMath
"""
MAIN = r"""
struct FTestSpecies
{
    const char* Name;
    float Health, Damage, Xp;
    bool Boss;
};
int main()
{
    const FTestSpecies Species[] = {
        // <rows>
    };
    static_assert(UE_ARRAY_COUNT(Species)==GloamCount<EGloamFoeKind>());
    GloamSeaCombat::FCounters Totals;
    int Issues = 0, Cycles = 0, Flashes = 0, Samples = 0, Earlier = 0;
    for (int i=0; i<GloamCount<EGloamFoeKind>(); ++i)
    {
        const auto Kind = static_cast<EGloamFoeKind>(i);
        const auto& S=Species[i];
        if (const char* Why=GloamSeaCombat::Progression(S.Health,S.Damage,S.Xp,S.Boss))
        {
            std::printf("FAIL\t%s\t%s\n",S.Name,Why);
            ++Issues;
        }
        for (int Rate: {24,30,60,90,120,240})
        {
            const char* Why=GloamMotionTests::Character(Kind,Rate,Samples);
            if (!Why && GloamGatekeepers::IsKeeper(Kind)) Why=GloamMotionTests::Keeper(Kind,Rate,Samples);
            if (!Why && GloamMotionTests::HasEarlierPair(Kind)) Why=GloamMotionTests::Earlier(Kind,Rate,Earlier);
            if (Why)
            {
                std::printf("FAIL\t%s\t%d\t%s\n",S.Name,Rate,Why);
                ++Issues;
            }
        }
        if (!GloamOuterFoes::IsSeaFoe(Kind)) continue;
        for (int Rate: {24,30,60,90,120,240})
        {
            int Old=Totals.Attacks;
            if (const char* Why=GloamSeaCombat::Exercise(Kind,Rate,Totals))
            {
                std::printf("FAIL\t%s\t%d\t%s\n",S.Name,Rate,Why);
                ++Issues;
            }
            ++Cycles;
            std::printf("CYCLE\t%s\t%d\t%d\n", S.Name, Rate, Totals.Attacks-Old);
        }
    }
    for (int Rate: {24,30,60,90,120,240})
    {
        if (const char* Why=GloamSeaCombat::Flashes(Rate))
        {
            std::printf("FAIL\tBURST\t%d\t%s\n",Rate,Why);
            ++Issues;
        }
        Flashes+=Rate*16*24;
    }
    std::printf("%d local joint and signature samples, %d additional early-route attacks\n",Samples,Earlier);
    std::printf("%d cycles, %d attacks, %d planned marks, %d rallies, %d openings, %d holds\n",
        Cycles,Totals.Attacks,Totals.Marks,Totals.Rallies,Totals.Openings,Totals.Stops);
    std::printf("%zu creatures across 900 ranks, %d simultaneous and repeated impacts, %d failures\n",
        UE_ARRAY_COUNT(Species), Flashes, Issues);
    return Issues>0;
}
"""


def prepare():
    WORK.mkdir(exist_ok=True,parents=True)
    (WORK/"shim.h").write_text((ROOT/"Tools/sound_lab/shim.h").read_text(encoding="utf8"), encoding="utf8")
    types = read("GloamTypes.h")
    rows = read("Rules/GloamTables.cpp")
    for name in re.findall(r'#include "(Gloam\w+\.inl)"', rows):
        if (ROOT/"Source"/"Gloamdelve"/"Rules"/name).exists():
            rows+="\n"+read("Rules/"+name)
    data = re.findall(r'MakeFoe\(EGloamFoeKind::(\w+),\s*LOCTEXT\([^)]+\),\s*([\d.]+f),\s*([\d.]+f),\s*([\d.]+f),([^)]*)\)',rows)
    species = {n:'{"%s",%s,%s,%s,%s},'%(n,h,d,x,str("true" in more).lower()) for n,h,d,x,more in data}
    names = enum_of(types,"EGloamFoeKind")
    assert len(names)==len(data) and set(names)==species.keys(), set(names)^species.keys()
    rules = read("Rules/GloamRules.cpp")
    outer = read("Foes/GloamOuterFoes.cpp")
    deep = read("Foes/GloamDeepFoes.cpp")
    timers = read("Foes/GloamImpactBudget.h")
    headers = read("Foes/GloamOuterFoes.h")
    tests = read("Foes/GloamSeaCombatTests.cpp")
    keepers = read("Foes/GloamGatekeepers.h")
    motion = read("Foes/GloamFoeMotion.h")
    action = read("Foes/GloamAttackMotion.h")
    stride = read("Foes/GloamKeeperMotion.h")
    tests_motion = read("Foes/GloamMotionTests.cpp")
    (WORK/"GloamSeaForms.inl").write_text(read("Foes/GloamSeaForms.inl"),encoding="utf8")
    script = [SHIM]
    for name in ("EGloamCue","EGloamElement","EGloamFoeKind"):
        script.append(re.search(r"enum class "+name+r"[^{]+\{[^}]+\};",types)[0])
    script += [
        block(types,"template <typename TEnum>\nconstexpr int32 GloamCount()", "// Ground glass"),
        block(read("Foes/GloamFoeTools.h"),"namespace GloamFair","namespace GloamFoeTools"),
        timers[timers.index("struct FGloamImpactCadence"):],
        headers[headers.index("namespace GloamOuterFoes"):],
        block(outer,"namespace GloamOuterFoes","bool AGloamOuterFoe::PickMove"),
        block(deep,"namespace GloamOuterFoes","void AGloamOuterFoe::WarnDeep"),
        block(rules,"namespace GloamRulesLocal","float LevelFactor(")+"\n}",
        "namespace GloamRules {\n"+block(rules,"static double MiddleFloors","float GloamRules::XpToNext").replace("GloamRules::","")+"\n}",
        block(keepers,"namespace GloamGatekeepers","struct FEntry") + block(keepers,"constexpr bool IsKeeper","constexpr bool IsRival") + "\n}",
        motion[motion.index("namespace GloamFoeMotion"):],
        action[action.index("namespace GloamAttackMotion"):],
        stride[stride.index("namespace GloamKeeperMotion"):],
        block(tests_motion,"namespace GloamMotionTests","IMPLEMENT_SIMPLE_AUTOMATION_TEST"),
        block(tests,"namespace GloamSeaCombat","namespace GloamSeaTestFlags"),
        MAIN.replace("// <rows>","\n".join(species[n] for n in names))
    ]
    (WORK/"combat.cpp").write_text("\n".join(script),encoding="utf8")
    compile_all(str(WORK),["combat.cpp"])


def main():
    prepare()
    proc = subprocess.run([str(WORK/"lab.exe")],cwd=WORK,capture_output=True,text=True)
    (WORK/"measurements.tsv").write_text(proc.stdout,encoding="utf8")
    for line in proc.stdout.splitlines():
        if not line.startswith("CYCLE"):
            print(line)
    if proc.stderr:
        print(proc.stderr)
    return proc.returncode


if __name__=="__main__":
    sys.exit(main())
