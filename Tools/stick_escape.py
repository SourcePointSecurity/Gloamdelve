"""Check stick directions through the first volley aimed at a standing hero.

python Tools/stick_escape.py --seeds 16
Uses the real pad filters, rotation, authored boss moves and geometry tests.
The walking model starts at rest and accelerates to the game's minimum
normal walk speed. This isolates one sustained stick direction, without
a dodge, spells, changes of direction, boosts, summons, walls or ice. Optional early
release follows the regular braking response to neutral input.
Use gate_lab.py for whole sequences and game tours for runtime behaviour.
"""
import argparse
from pathlib import Path
import re
from types import SimpleNamespace
import subprocess
import sys

import gate_lab as gate

PAD=r"""
#define UE_KINDA_SMALL_NUMBER 1.e-4
struct FVector2D {
    double X,Y;
    static const FVector2D ZeroVector;
    double Size()const {return std::hypot(X,Y);}
    bool IsNearlyZero()const {return Size()<1.e-4;}
    double operator|(FVector2D v)const {return X*v.X+Y*v.Y;}
    FVector2D operator*(double k)const {return {X*k,Y*k};}
    FVector2D operator/(double k)const {return {X/k,Y/k};}
};
const FVector2D FVector2D::ZeroVector{0.,0.};
struct FRotator {
    double yaw;
    FRotator(float,float degrees,float):yaw(degrees*3.141592653589793/180.) {}
    FVector Vector()const {return {std::cos(yaw),std::sin(yaw),0.};}
    FVector RotateVector(FVector input)const {
        const double c=std::cos(yaw),s=std::sin(yaw);
        return {input.X*c-input.Y*s,input.X*s+input.Y*c,input.Z};
    }
};
namespace GloamStick {
    FVector2D Shape(const FVector2D&,float);
    FVector ToFloor(const FVector2D&);
}
namespace GloamFlow4Rules {FVector2D Ease(const FVector2D&);}
"""

RUN=r"""
struct FExercise {
    const char* Label;
    int32 Move;
    float Body;
    int32 Counts[3];
};

FVector Stick(int index,double magnitude=1.) {
    const double angle=index*3.141592653589793/16.;
    const FVector2D raw{std::sin(angle)*magnitude,std::cos(angle)*magnitude};
    FGloamStickCalm spring;
    return GloamStick::ToFloor(GloamFlow4Rules::Ease(GloamStick::Shape(spring.Step(raw,1.f/60),DefaultDeadZone)));
}

// From standing, a constant full-tilt input. Integrate acceleration
// continuously so a slow frame cannot give an artificial head start.
double Distance(double moving) {
    if (moving<=0.) return 0.;
    constexpr double ramp=StartSeconds;
    return GloamFair::WalkSpeed*(moving<ramp ? .5*moving*moving/ramp : moving-.5*ramp);
}

// Optional neutral input after reaching full speed. Integrate the usual
// additive braking and velocity-dependent drag up to a complete stop.
double RunAndCoast(double moving,double hold) {
    if(moving<=hold) return Distance(moving);
    constexpr double friction=StopFriction;
    constexpr double pull=StopPull;
    const double stop=std::log(1.+friction/pull)/friction;
    const double time=std::min(moving-hold,stop);
    const double coast=((1.+pull/friction)*(1.-std::exp(-friction*time))-time*pull)/friction;
    return Distance(hold)+GloamFair::WalkSpeed*coast;
}

struct FAnswer {
    int n=0, octants=0,analog=0,early=0,impossible=0,stable=0,prior=0,released=0;
    void Add(const FAnswer& other) {
        n+=other.n;
        octants+=other.octants;
        analog+=other.analog;
        early+=other.early;
        impossible+=other.impossible;
        stable+=other.stable;
        prior+=other.prior;
        released+=other.released;
    }
};

int main(){
    const FExercise Cases[] = {
        // <exercise rows>
    };
    FVector pad[32];
    for(int k=0;k<32;++k) {
        pad[k]=Stick(k);
        if(std::abs(pad[k].Size2D()-1.)>1.e-5 || std::abs(Stick(k,.92).Size2D()-1.)>1.e-5 ||
           Stick(k,.15).Size2D()>1.e-5 || FVector::Dist2D(pad[k],-Stick(k+16))>.0001) {
            std::printf("FAIL invalid stick response for direction %d\n",k);
            return 2;
        }
    }
    int tests=0,threats=0,tight=0;
    FAnswer tally;
    for(const FExercise& item:Cases){
        FAnswer answer;
        for(int stage=0;stage<3;++stage)
        for(int seed=0;seed<SeedCount;++seed)
        for(int range=0;range<4;++range) {
            const float spans[]={item.Body+40.f,350.f,600.f,900.f};
            FRandomStream dice(100*item.Move+10*stage+range+500003*seed);
            FGloamScoreIn real;
            real.Stage=stage;
            real.Body=item.Body;
            real.Hero=GloamFoeTools::Way(dice.FRandRange(0.f,360.f))*spans[range];
            TArray<FGloamFuse> marks;
            Write(item.Move,real,dice,marks);
            marks.RemoveAll([](const FGloamFuse& m){return m.Lays!=EGloamBossFloor::None;});
            ++tests;
            if(!marks.Num()) {std::printf("FAIL no harmful marks %s\n",item.Label);return 2;}
            auto targets=[&](FGloamFuse mark){
                if (mark.bAtHero) mark.At=real.Hero;
                return Touches(mark,real.Hero);
            };
            double landing=1.e6;
            for(const auto& m:marks) if(targets(m)) landing=std::min(landing,double(LandsAt(m)));
            if(landing>1.e5) continue;
            ++answer.n;
            double warning=1.e6;
            for(const auto& m:marks) if(targets(m) && LandsAt(m)<=landing+.001) warning=std::min(warning,double(m.Delay));
            // In a staggered pattern an earlier mark can be visible first
            // but land just after another mark. First test reacting to the
            // earliest impact alone, then include all cues in that volley.
            double seen=warning;
            for(const auto& m:marks) if(targets(m) && LandsAt(m)<=landing+.14) seen=std::min(seen,double(m.Delay));
            auto clears=[&](int k,double response,double hold=30.){
                auto point=[&](double when){return real.Hero+pad[k]*RunAndCoast(when-warning-response,hold);};
                const FVector finish=point(landing+.14);
                const FVector closest=FMath::ClosestPointOnSegment(real.Boss,real.Hero,finish);
                if(FVector::Dist2D(closest,real.Boss)<item.Body+GloamFair::HeroRadius) return false;
                for(auto m:marks){
                    if(LandsAt(m)>landing+.14) continue;
                    if(m.bAtHero) m.At=point(m.Delay);
                    if(Touches(m,point(LandsAt(m)))) return false;
                }
                return true;
            };
            bool cardinal=false,fine=false,fast=false,stable=false;
            for(int k=0;k<32;k+=4) {
                if(!clears(k,GloamFair::FairReaction)) continue;
                cardinal=true;
                // 11.25 degrees to either side on the same stick.
                if(clears((k+31)%32,GloamFair::FairReaction) && clears((k+1)%32,GloamFair::FairReaction)){
                    stable=true;
                    break;
                }
            }
            bool prior=false,released=false;
            const double response=GloamFair::FairReaction+seen-warning;
            if(!cardinal) for(int k=0;k<32;k+=4) if(clears(k,response)){prior=true;break;}
            if(!cardinal && !prior) for(int k=0;k<32 && !released;k+=4) {
                for(int i=5;i<=25;++i) if(clears(k,response,.05*i)){released=true;break;}
            }
            if(!cardinal && !prior && !released) for(int k=0;k<32;++k) if(clears(k,response)){fine=true;break;}
            if(!cardinal && !prior && !released && !fine) for(int k=0;k<32;++k) if(clears(k,.35+seen-warning)){fast=true;break;}
            if(cardinal) ++answer.octants;
            else if(prior) ++answer.prior;
            else if(released) ++answer.released;
            else if(fine) ++answer.analog;
            else if(fast) ++answer.early;
            else ++answer.impossible;
            if(stable) ++answer.stable;
            if(!cardinal) std::printf("CASE\t%s\t%d\t%d\t%d\t%.3f\t%s\n",item.Label,stage,seed,range,landing-warning,
                prior?"earlier-cue":released?"neutral":fine?"fine":fast?"early":"turn");
        }
        tally.Add(answer);
        threats+=answer.n>0;
        tight+=answer.n>answer.octants;
        std::printf("MOVE\t%s\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\n",item.Label,answer.n,answer.octants,answer.stable,answer.prior,answer.released,answer.analog,answer.early,answer.impossible);
    }
    std::printf("%zu moves, %d standing-danger moves, %d with a tight case; %d layouts, %d standing threats, %d held eight-way, %d stable, %d earlier cue, %d neutral release, %d analog only, %d earlier, %d need a turn or dodge\n",
        UE_ARRAY_COUNT(Cases),threats,tight,tests,tally.n,tally.octants,tally.stable,tally.prior,tally.released,tally.analog,tally.early,tally.impossible);
    return tally.n==0 || tally.impossible>0;
}
"""


def pad_support():
    types=gate.read("GloamTypes.h")
    feel=gate.read("Hero/GloamFeel.h")
    rules=gate.read("Hero/GloamFlow4.cpp")
    return [
        PAD,
        "namespace GloamConst {"+re.search(r"inline constexpr float CameraYaw = [^;]+;",types)[0]+"}",
        "constexpr float DefaultDeadZone = "+re.search(r"float MoveDeadZone = ([^;]+);",types)[1]+";",
        re.search(r"inline constexpr float StartSeconds = [^;]+;",feel)[0],
        re.search(r"inline constexpr float StopFriction = [^;]+;",feel)[0],
        re.search(r"inline constexpr float StopPull = [^;]+;",feel)[0],
        gate.block(gate.read("Hero/GloamDeviceWatcher.cpp"),"FVector2D GloamStick::Shape","void FGloamDeviceWatcher::NotePad"),
        gate.block(gate.read("Hero/GloamFlow4.h"),"struct FGloamStickCalm","// Bends the stick"),
        gate.block(rules,"FVector2D GloamFlow4Rules::Ease","float GloamFlow4Rules::AimPull"),
        gate.block(rules,"FVector2D FGloamStickCalm::Step","FVector FGloamAimBend::Step"),
    ]


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seeds",type=int,default=8)
    parser.add_argument("--only",help="Optional comma-separated move IDs")
    opts=parser.parse_args()
    if not 1<=opts.seeds<=4096:
        parser.error("Choose between 1 and 4096 seeds")
    args=SimpleNamespace(seeds=opts.seeds,only=opts.only,all=True,mirrored=False,signatures=False)
    support=pad_support()
    gate.WORK=Path(__file__).resolve().parents[1]/"Saved"/"StickLab"
    gate.prepare(args,runner=RUN,support=support)
    result=subprocess.run([str(gate.WORK/"lab.exe")],cwd=gate.WORK,capture_output=True,text=True)
    (gate.WORK/"stick.tsv").write_text(result.stdout,encoding="utf8")
    if result.stderr:
        print(result.stderr)
    if result.stdout:
        print(result.stdout.splitlines()[-1])
    return result.returncode


if __name__=="__main__":
    sys.exit(main())
