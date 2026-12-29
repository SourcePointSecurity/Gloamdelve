"""Portable room spacing and role check. Run python Tools/room_lab.py.
Uses production SpaceMember, IsHeavy and IsSupport. Each eight-member group
starts in a box of three, four or nine tiles. Test normal and stacked initial
positions, including elites. The Unreal Rooms test covers generated layouts.
"""
from pathlib import Path
import re
import subprocess
from gate_lab import SHIM, block
from sound_lab import compile_all, read, enum_of

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / "Saved" / "RoomLab"
PREAMBLE = r"""
namespace GloamConst { constexpr float CellSize = 400.f; }
namespace GloamRoomPlan {
    bool IsSupport(EGloamFoeKind);
    bool IsHeavy(EGloamFoeKind);
}
struct FGloamFoeSpawn {
    EGloamFoeKind Kind;
    TArray<int32> Traits;
    FVector Location;
};
struct FGloamFloorInfo {
    int32 Floor=0, Width=1, Height=1;
    FIntPoint Start{0,0}, Exit{0,0};
    TArray<FIntPoint> MoreExits;
    bool InGrid(FIntPoint C) const {return C.X>=0 && C.X<Width && C.Y>=0 && C.Y<Height;}
    FIntPoint WorldToCell(FVector P) const {
        return {int32(std::floor(P.X/400. + .5)),int32(std::floor(P.Y/400. + .5))};
    }
    FVector CellToWorld(FIntPoint C) const {return {(C.X+.5-Width*.5)*400.,(C.Y+.5-Height*.5)*400.,0.};}
};
struct TestRow {float CapsuleRadius; bool Boss;};
constexpr TestRow Table[]={/*rows*/};
namespace GloamRules {
    const TestRow& Foe(EGloamFoeKind k){return Table[GloamIndex(k)];}
}
"""
MAIN = r"""
int main()
{
    using K=EGloamFoeKind;
    GloamVisibilityTests::FCount view;
    if(const char* why=GloamVisibilityTests::Exercise(view)){std::printf("FAIL: %s\n",why);return 1;}
    std::printf("%d surface contacts, %d projected corners, %d title states, %d prompt layouts\n",
        view.Surfaces,view.Corners,view.Titles,view.Prompts);
    GloamWarningTests::FCount clocks;
    if(const char* why=GloamWarningTests::Exercise(clocks)){std::printf("FAIL: %s\n",why);return 1;}
    std::printf("%d warning clocks, %d slow, %d pushed, %d frames, %d delayed strikes, %d shell turns\n",
        clocks.Cases,clocks.Slowed,clocks.Pushed,clocks.Frames,clocks.Delays,clocks.Turns);
    GloamSupportTests::FCount calls;
    if(const char* why=GloamSupportTests::Exercise(calls)){std::printf("FAIL: %s\n",why);return 1;}
    std::printf("%d move pairs, %d Unlinking targets, %d additional support abilities, %d new ocean hymns\n",
        calls.Pairs,calls.Targets,calls.Calls,calls.Hymns);
    static_assert(UE_ARRAY_COUNT(Table)==GloamCount<K>());
    int count=0, helpers=0, heavy=0, ocean=0;
    TArray<K> candidates;
    for(int i=0; i<GloamCount<K>(); ++i)
    {
        auto k=static_cast<K>(i);
        if (Table[i].Boss) continue;
        candidates.Add(k);
        const bool helper=GloamRoomPlan::IsSupport(k);
        helpers+=helper;
        ocean+=helper && GloamOuterFoes::IsSeaFoe(k);
        heavy+=GloamRoomPlan::IsHeavy(k);
    }
    std::printf("%d ordinary, %d helpers (%d ocean), %d heavy\n",candidates.Num(),helpers,ocean,heavy);
    if(candidates.Num()!=97 || helpers!=15 || ocean!=8 || heavy<16) return 1;
    FGloamFloorInfo info;
    auto overlaps=[](const auto& waiting)
    {
        auto radius=[](const auto& spawn) {return GloamRules::Foe(spawn.Kind).CapsuleRadius * (spawn.Traits.IsEmpty()?1.f:1.2f);};
        for(int i=0; i<waiting.Num()-1; ++i)
        {
            if(FVector::DistSquared2D(waiting.Last().Location,waiting[i].Location)<FMath::Square(radius(waiting[i])+radius(waiting.Last()))) return 1;
        }
        return 0;
    };
    int failed=0;
    for(int tiles:{3,4,9}) for(bool stacked:{false,true})
    {
        int total=0,before=0,after=0,left=0;
        TArray<FIntPoint> cells;
        for(int i=0; i<tiles; ++i) cells.Add(FIntPoint(i%3,i/3));
        for(auto k:candidates) for(int seed=0; seed<120; ++seed)
        {
            FRandomStream rng(seed*179+GloamIndex(k));
            TArray<FGloamFoeSpawn> waiting;
            for(int n=0;n<8;++n)
            {
                FGloamFoeSpawn& entry=waiting.AddDefaulted_GetRef();
                entry.Kind=n==0?k:candidates[rng.RandHelper(candidates.Num())];
                if((seed+n)%4==0)entry.Traits.Add(1);
                entry.Location=stacked?FVector::ZeroVector:
                    info.CellToWorld(cells[rng.RandHelper(tiles)])+FVector(rng.FRandRange(-140.f,140.f),rng.FRandRange(-140.f,140.f));
                before+=overlaps(waiting);
                GloamGameModeLocal::SpaceMember(info,cells,waiting);
                after+=overlaps(waiting);
                left+=cells.IndexOfByKey(info.WorldToCell(entry.Location))<0;
                ++total;
            }
        }
        std::printf("%d tiles %s, %d positions, overlaps %d -> %d, outside %d\n",
            tiles,stacked?"stacked":"random",total,before,after,left);
        if(left || after*1000>total) ++failed;
        count+=total;
    }
    std::printf("%d checks, %d failures\n",count,failed);
    return failed>0;
}
"""


def main():
    WORK.mkdir(exist_ok=True, parents=True)
    (WORK / "shim.h").write_text((ROOT / "Tools/sound_lab/shim.h").read_text(encoding="utf-8"),encoding="utf-8")
    (WORK / "GloamSeaForms.inl").write_text(read("Foes/GloamSeaForms.inl"),encoding="utf-8")
    types=read("GloamTypes.h")
    modes=read("World/GloamGameMode.cpp")
    tables=read("Rules/GloamTables.cpp")+"\n"+read("Rules/GloamSeaBestiary.inl")
    names=enum_of(types,"EGloamFoeKind")
    rows={}
    for name,fields in re.findall(r'MakeFoe\(EGloamFoeKind::(\w+),\s*LOCTEXT\([^)]+\),\s*([^)]*)\)',tables):
        rows[name]="{%s,%s},"%(fields.split(",")[4],str("true" in fields).lower())
    assert set(rows)==set(names)
    shim=SHIM.replace("int32 X, Y;","int32 X,Y; bool operator==(const FIntPoint&)const=default;")
    shim=shim.replace("void Append(const GateArray",r"""
        bool IsEmpty() const {return this->V.empty();}
        int32 IndexOfByKey(const T& key)const{
            for(int i=0;i<this->Num();++i) if((*this)[i]==key)return i;
            return -1;
        }
        void Append(const GateArray""")
    script=[shim]
    for name in ("EGloamCue","EGloamElement","EGloamFoeKind"):
        script.append(re.search(r"enum class "+name+r"[^{]+\{[^}]+\};",types)[0])
    script.extend([
        block(types,"template <typename TEnum>\nconstexpr int32 GloamCount()", "// Ground glass"),
        read("Foes/GloamOuterFoes.h").split('#include "GloamTypes.h"')[1],
        block(read("Foes/GloamDeepFoes.cpp"),"namespace GloamOuterFoes","void AGloamOuterFoe::WarnDeep"),
        block(read("Foes/GloamBossMoods.h"),"namespace GloamBossMove","struct FGloamBossPlan"),
        "namespace GloamSupportCalls"+read("Foes/GloamSupportCalls.h").split("namespace GloamSupportCalls",1)[1],
        PREAMBLE.replace("/*rows*/","\n".join(rows[k] for k in names)),
        block(modes,"bool GloamRoomPlan::IsSupport","enum class ERoomKin")+"}",
        block(read("Foes/GloamSupportCallsTests.cpp"),"namespace GloamSupportTests","IMPLEMENT_SIMPLE_AUTOMATION_TEST"),
        block(read("Hero/GloamGuard.h"),"namespace GloamGuardRules","inline constexpr float AnswerMore")+"}",
        "namespace GloamWarningPlane"+read("Foes/GloamWarningPlane.h").split("namespace GloamWarningPlane",1)[1],
        "namespace GloamInteractionLayout"+read("Ui/GloamInteractionLayout.h").split("namespace GloamInteractionLayout",1)[1],
        "namespace GloamBossTitle"+read("Ui/GloamBossTitle.h").split("namespace GloamBossTitle",1)[1],
        block(read("Foes/GloamWarningPlaneTests.cpp"),"namespace GloamVisibilityTests","IMPLEMENT_SIMPLE_AUTOMATION_TEST"),
        """struct FRotator {
            double Yaw;
            FRotator(float,float y,float):Yaw(y*3.141592653589793/180.){}
            FVector Vector()const{return {std::cos(Yaw),std::sin(Yaw),0.};}
        };""",
        "namespace GloamStrikeTravel"+read("Foes/GloamStrikeTravel.h").split("namespace GloamStrikeTravel",1)[1],
        "namespace GloamNacreLane"+read("Foes/GloamNacreLane.h").split("namespace GloamNacreLane",1)[1],
        "namespace GloamWarningClock"+read("Foes/GloamWarningClock.h").split("namespace GloamWarningClock",1)[1],
        block(read("Foes/GloamWarningClockTests.cpp"),"namespace GloamWarningTests","IMPLEMENT_SIMPLE_AUTOMATION_TEST"),
        MAIN
    ])
    (WORK / "rooms.cpp").write_text("\n".join(script),encoding="utf8")
    compile_all(str(WORK),["rooms.cpp"])
    run=subprocess.run([str(WORK / "lab.exe")],cwd=WORK,text=True,capture_output=True)
    print(run.stdout, end="")
    print(run.stderr, end="")
    return run.returncode


if __name__=="__main__":
    raise SystemExit(main())
