"""Compile and exercise the floor mark scripts outside Unreal.

python Tools/gate_lab.py --signatures
python Tools/gate_lab.py --all
python Tools/gate_lab.py --all --seeds 5
python Tools/gate_lab.py --all --mirrored
python Tools/gate_lab.py --only SkyBranch,FrostWake

Uses GloamGateScores, GloamBossScores, GloamBossMoods, their stage tests and the same grid and timing
functions as Gloamdelve.Foes.BossPatterns. This is a quick numerical pass
before running the game. Walls, target motion and FX need the in-game tour.
With --mirrored the boss's own NoteFuses adds echo markers before checking
routes. The stand-in supplies only a stationary target and an open room.
The project sound lab provides the C++ compiler runner and primitive arrays.
All generated source, binaries and the report go in Saved/GateLab.
"""
import argparse
from pathlib import Path
import re
import subprocess
import sys

from sound_lab import read, compile_all

TOOLS = Path(__file__).resolve().parent
WORK = TOOLS.parent / "Saved" / "GateLab"

SHIM = r"""
#include "shim.h"
#include <bit>
#include <cstdlib>
#include <limits>
#define UE_SMALL_NUMBER 1e-8
struct FIntPoint { int32 X, Y; FIntPoint(int32 x,int32 y):X(x),Y(y) {} };
struct FVector {
    double X=0., Y=0., Z=0.;
    FVector()=default;
    FVector(double x, double y, double z=0.):X(x),Y(y),Z(z) {}
    static const FVector ForwardVector,ZeroVector;
    FVector operator-() const {return {-X,-Y,-Z};}
    double operator|(FVector P) const {return X*P.X+Y*P.Y+Z*P.Z;}
    FVector operator+(FVector other) const {return {X+other.X,Y+other.Y,Z+other.Z};}
    FVector operator-(FVector other) const {return {X-other.X,Y-other.Y,Z-other.Z};}
    FVector operator*(double s) const {return {X*s,Y*s,Z*s};}
    FVector operator/(double s) const {return *this*(1./s);}
    double Size2D() const {return std::sqrt(X*X+Y*Y);}
    static double DistSquared2D(FVector a,FVector b) {auto v=a-b;return v.X*v.X+v.Y*v.Y;}
    static double Dist2D(FVector a,FVector b) {return (a-b).Size2D();}
    bool Equals(FVector v,double e=1.e-4) const {return Dist2D(*this,v)<e && std::abs(Z-v.Z)<e;}
    FVector GetSafeNormal2D(double e=UE_SMALL_NUMBER,FVector def=FVector::ZeroVector) const {return Size2D()<e ? def:*this/Size2D();}
    struct Angle {double Yaw;};
    Angle Rotation()const {return {std::atan2(Y,X)*180./3.141592653589793};}
};
const FVector FVector::ZeroVector;
const FVector FVector::ForwardVector(1.,0.,0.);
struct GateMath : FMath {
    static float RoundToFloat(float x) {return std::floor(x+.5f);}
    using FMath::Lerp;
    static FVector Lerp(FVector a,FVector b,double t) {return a+(b-a)*t;}
    static double Square(double v) {return v*v;}
    static bool IsNearlyEqual(double a,double b,double e=1.e-8) {return std::abs(a-b)<e;}
    static FVector ClosestPointOnSegment(FVector p,FVector a,FVector b) {
        FVector ab=b-a,ap=p-a;
        double l=FVector::DistSquared2D(a,b);
        return l>0.?a+ab*std::clamp((ap.X*ab.X+ap.Y*ab.Y)/l,0.,1.):a;
    }
};
#define FMath GateMath
template <typename T> struct GateArray:TArray<T> {
    void Append(const GateArray& More) {this->V.insert(this->V.end(),More.begin(),More.end());}
    T& AddDefaulted_GetRef() {return this->V.emplace_back();}
    void AddUnique(T t) {if(std::find(this->begin(),this->end(),t)==this->end())this->Add(t);}
    template<typename P> bool ContainsByPredicate(P p) const {return std::any_of(this->begin(),this->end(),p);}
    template<typename P> void RemoveAll(P p) {std::erase_if(this->V,p);}
};
#define TArray GateArray
#define Swap std::swap
struct FRandomStream {
    mutable uint32 state;
    FRandomStream(int32 seed):state(uint32(seed)) {}
    float U() const {state=state*196314165u+907633515u;return std::bit_cast<float>(0x3f800000u|(state>>9))-1.f;}
    int32 RandHelper(int32 n) const {return int32(U()*n);}
    float FRandRange(float a,float b) const {return a+(b-a)*U();}
};
namespace GloamFoeTools {
    FVector Way(float degrees) {
        const float r=degrees*(UE_PI / 180.f);
        return FVector(std::cos(r),std::sin(r),0.);
    }
}
"""

MIRROR = r"""
// Open floor and static target. None of the marked floor scores are the
// Orphan Engine's custom Vents blow, whose prolonged steam is world-only.
enum class EGloamFoeKind { FloorBoss, OrphanEngine };
enum class EGloamBossMood { Mirrored };
struct AGloamWizard {};
struct FOpenRoom {
    TArray<FGloamFuse>& Fuses;
    FVector HereAt, AimPoint;
    int32 LastMove;
    struct {EGloamFoeKind Kind=EGloamFoeKind::FloorBoss;} Spawn;
    struct {EGloamBossMood Mood=EGloamBossMood::Mirrored;} Fight;
    const AGloamWizard* GetHeroUp()const {return nullptr;}
    FVector Feet() const {return HereAt;}
    FVector FeetOf(const AGloamWizard*) const {return AimPoint;}
    FVector FacingTo(FVector To) const {return (To-HereAt).GetSafeNormal2D();}
    bool FitMark(FGloamFuse&, const FVector&) const {return true;}
    void NoteFuses();
};
"""

RUNNER = r"""
struct FExercise {
    const char* Label;
    int32 Move;
    float Body;
    int32 Counts[3];
};
static int32 Failures=0;
static int32 SignatureChecks=0;
static int32 Grids=0;
void Check(const FExercise& Case, int32 Stage, const char* Message, bool Pass) {
    if(!Pass) {std::printf("FAIL\t%s\t%d\t%s\n",Case.Label,Stage,Message);++Failures;}
}
bool Shape(const FExercise& Case,int32 Stage) {
    using namespace GloamBossMove;
    FGloamScoreIn In;
    In.Stage=Stage;
    In.Body=Case.Body;
    In.Boss=FVector(225.,-176.,0.);
    In.Hero=In.Boss+FVector(810.,0.,0.);
    TArray<FGloamFuse> Marks;
    Write(Case.Move,In,FRandomStream(100+Stage),Marks);
    Check(Case,Stage,"wrong number of marks",Marks.Num()==Case.Counts[Stage]);
    if (Marks.Num()!=Case.Counts[Stage]) {return false;}
    auto TestTrue=[&](const char* message,bool pass) {Check(Case,Stage,message,pass);};
    // <shape tests>
    ++SignatureChecks;
    return true;
}
int main() {
    const FExercise Cases[] = {
        // <exercise rows>
    };
    for (const FExercise& Case: Cases) {
        int32 Dead=0;
        float Spare=9.f,Longest=0.f;
        for(int32 Stage=0;Stage<3;++Stage) {
            if(Case.Counts[0]>0 && !Shape(Case,Stage))continue;
            FGloamScoreIn In;
            In.Stage=Stage;
            In.Body=Case.Body;
            const float Expected=ScoreSeconds(Case.Move,Stage);
            for(int32 Seed=0; Seed<SeedCount; ++Seed)
            for(int32 Try=0;Try<4;++Try){
                const float Far[]={Case.Body+40.f,350.f,600.f,900.f};
                const FRandomStream Dice(100*Case.Move+10*Stage+Try+Seed*500003);
                In.Hero=GloamFoeTools::Way(Dice.FRandRange(0.f,360.f))*Far[Try];
                TArray<FGloamFuse> Marks;
                Write(Case.Move,In,Dice,Marks);
                Check(Case,Stage,"variable length",Length(Marks)<=Expected+0.01f);
                if (Mirror) {
                    const int32 Start=Marks.Num();
                    const float Span=Length(Marks);
                    FOpenRoom Room{Marks, In.Boss, In.Hero, Case.Move};
                    Room.NoteFuses();
                    const int32 Full=Marks.Num();
                    int32 Homing=0;
                    for(int32 I=Start; I<Full; ++I) {
                        const FGloamFuse& Echo=Marks[I];
                        Homing+=Echo.bAtHero;
                        Check(Case,Stage,"mirror overlap",Echo.bEcho && Echo.Delay>=Span+.14f);
                    }
                    Check(Case,Stage,"mirror limits",Full-Start<=GloamBossMoodsLocal::MostEchoes && Homing<=2);
                    Room.NoteFuses();
                    Check(Case,Stage,"mirror repeated",Marks.Num()==Full);
                }
                Marks.RemoveAll([](const FGloamFuse& Mark){return Mark.Lays!=EGloamBossFloor::None;});
                Check(Case,Stage,"no attacks",Marks.Num()>0);
                for(const FGloamFuse& M:Marks) {
                    const float Way=M.bLane?GloamFair::OutOfLine(M.Radius):GloamFair::OutOfCircle(M.Radius);
                    Check(Case,Stage,"short warning",M.Fuse>=GloamFair::Needs(Way));
                    Check(Case,Stage,"invalid mark",M.Delay>=0 && M.Radius>0 && std::isfinite(M.At.X+M.At.Y+M.To.X+M.To.Y));
                    Longest=std::max(Longest,LandsAt(M));
                }
                float Left=LeastSpare(Marks,In.Body);
                int32 Blocked=DeadPlaces(Marks,In.Body);
                Spare=std::min(Spare,Left);
                Dead=std::max(Dead,Blocked);
                ++Grids;
                if(Left<0 || Blocked>0){
                    std::printf("FAIL\t%s\t%d\tseed %d\t%.0f cm\t%.4f spare\t%d blocked start cells\n",Case.Label,Stage,Seed,Far[Try],Left,Blocked);
                    ++Failures;
                }
            }
        }
        std::printf("MOVE\t%s\t%.3f\t%d\t%.2f\n",Case.Label,Spare,Dead,Longest);
    }
    std::printf("%zu moves, %d signature stage checks, %d walkability grids, %d failures\n",
        UE_ARRAY_COUNT(Cases),SignatureChecks,Grids,Failures);
    return Failures>0;
}
"""


def block(text, begin, end):
    return text[text.index(begin):text.index(end, text.index(begin))]


def prepare(args, runner=RUNNER, support=()):
    WORK.mkdir(parents=True, exist_ok=True)
    (WORK / "shim.h").write_text((TOOLS / "sound_lab" / "shim.h").read_text(encoding="utf8"), encoding="utf8")
    types = read("GloamTypes.h")
    source = read("Foes/GloamGateScores.cpp")
    early = read("Foes/GloamBossMoods.cpp")
    second = read("Foes/GloamBossScores.cpp")
    rules = read("Foes/GloamFoeTools.h")
    headers = read("Foes/GloamBossMoods.h")
    tests = read("Foes/GloamBossMoodsTests.cpp")
    checks = read("Foes/GloamGatekeepersTests.cpp")
    for file in re.findall(r'#include "(Gloam\w+Scores\.inl)"', source):
        (WORK / file).write_text(read("Foes/" + file), encoding="utf8")
    module = [SHIM, re.search(r"enum class EGloamElement[^{]+\{[^}]+\};", types)[0],
              block(rules, "namespace GloamFair", "namespace GloamFoeTools"),
              re.search(r"enum class EGloamBossFloor[^;]+;", headers)[0],
              re.search(r"struct FGloamFuse\n\{.*?\n\};", headers, re.S)[0],
              re.search(r"namespace GloamBossMove\n\{.*?\n\}", headers, re.S)[0],
              re.search(r"struct FGloamScoreIn\n\{.*?\n\};", headers, re.S)[0],
              source[source.index("namespace GloamGateScoreLocal"):].replace("void GloamGatekeepers::Write", "void KeeperWrite"),
              block(second, "namespace GloamBossScoresLocal", "const FLinearColor OilDark") + "\n}",
              block(second,"bool GloamBossMoods::WriteLater","// ---------------------------------------------------------------- What lies on the floor").replace("GloamBossMoods::",""),
              block(early,"namespace GloamBossMoodsLocal","// ---- What each boss can draw from."),
              block(early,"void AddMark(","template <typename T>") + "\n}",
              "void Write(int32, const FGloamScoreIn&, const FRandomStream&, TArray<FGloamFuse>&);",
              block(early,"float GloamBossMoods::Length(","// ---------------------------------------------------------------- The fight")
                  .replace("GloamBossMoods::","").replace("GloamGatekeepers::Write","KeeperWrite"),
              "constexpr int32 SeedCount = %d;" % args.seeds,
              "constexpr bool Mirror = " + ("true" if args.mirrored else "false") + ";",
              MIRROR,
              "namespace GloamBossMoods {\n" + block(early,"FVector GloamBossMoods::MirrorAt(","float GloamBossMoods::Length(").replace("GloamBossMoods::","") + "\n}",
              block(early,"void AGloamBoss::NoteFuses()","void AGloamBoss::AfterLanding").replace("AGloamBoss::","FOpenRoom::"),
              block(tests, "bool Touches(", "\n}\n\nIMPLEMENT_SIMPLE_AUTOMATION_TEST")]
    shape = block(checks, "int32 Lines = 0,", "\n\t}\n\treturn true;").replace("AddError(", "TestTrue(")
    shape = shape.replace('TestTrue(TEXT("Missing signature exercise"))', 'TestTrue(TEXT("Missing signature exercise"),false)')
    counts = dict(re.findall(r"GloamBossMove::(\w+), \{ ([\d, ]+) \}", checks))
    rows = []
    selected = set(args.only.split(",")) if args.only else None
    for name, radius, move in re.findall(r"EGloamFoeKind::(\w+), ([\d.]+f), GloamBossMove::(\w+)", tests):
        if not args.all and not selected and not rows and move != "SpoutRun":
            continue
        if selected and move not in selected:
            continue
        if args.signatures and move not in counts:
            continue
        rows.append('{"%s",GloamBossMove::%s,%s,{%s}},' % (move, move, radius, counts.get(move, "0,0,0")))
    if not rows or selected and len(rows) != len(selected):
        sys.exit("Unknown moves or no selected attacks")
    module.extend(support)
    module.append(runner.replace("// <shape tests>", shape).replace("// <exercise rows>", "\n".join(rows)))
    (WORK / "audit.cpp").write_text("\n".join(module), encoding="utf8")
    compile_all(str(WORK), ["audit.cpp"])


def main():
    global WORK
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--all", action="store_true", help="Check all floor patterns across 96 bosses")
    parser.add_argument("--mirrored", action="store_true", help="Include the Mirrored mood’s echo sequence")
    parser.add_argument("--seeds", type=int, default=1, help="Number of deterministic layouts at each range")
    parser.add_argument("--signatures", action="store_true", help="Only check bosses' signature attacks")
    parser.add_argument("--only", help="Comma-separated move IDs")
    args = parser.parse_args()
    if args.mirrored:
        WORK = TOOLS.parent / 'Saved' / 'GateMirrorLab'
    if not 1 <= args.seeds <= 4096:
        parser.error("--seeds must lie between 1 and 4096")
    prepare(args)
    process = subprocess.run([str(WORK / "lab.exe")], cwd=WORK, capture_output=True, text=True)
    (WORK / "measurements.tsv").write_text(process.stdout, encoding="utf8")
    lines = process.stdout.splitlines()
    for line in lines:
        if line.startswith("FAIL"):
            print(line)
    if lines:
        print(lines[-1])
    if process.stderr:
        print(process.stderr)
    return process.returncode


if __name__ == "__main__":
    sys.exit(main())
