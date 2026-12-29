"""Replay every generated floor attack through the live boss countdown code.

python Tools/score_clock_lab.py
python Tools/score_clock_lab.py --seeds 2 --only Thorns,SpoutRun

The stationary actor and ground are stand-ins. Fuses come from the game's
actual score builders and the Mirrored mood. Check each announcement,
warning and landing, with and without the effects subsystem. Outputs stay
under Saved/ScoreClockLab. Use the Unreal tours to check rendered markers.
"""
from pathlib import Path
import argparse
import re
import subprocess
import sys

import gate_lab
from gate_lab import block
from phase_lab import SHELL
from sound_lab import read

WORK=Path(__file__).resolve().parents[1]/"Saved"/"ScoreClockLab"

RUNNER=r"""
struct FCase {const char* Name;int32 Move;float Body;int32 Counts[3];};
struct FTrial:UObject {
    TArray<FGloamFuse> Fuses;
    std::vector<int> Frames;
    std::vector<float> Called;
    float Clock=0.f;
    bool IsUp()const{return true;}
    bool LandNew(const FGloamFuse&){return false;}
    void FuseLanded(const FGloamFuse& Fuse){Frames[Fuse.Tag]=int(GFrameCounter);}
    void AfterLanding(const FGloamFuse&){}
    void PourBegins(const FGloamFuse&){}
    const AGloamWizard* GetHeroUp(){return nullptr;}
    FVector FeetOf(const AGloamWizard*)const{return {};}
    void Tick(float DeltaTime){
        /*countdown*/
    }
};
const char* Label="";
int Phase=0,Rate=0,Fault=0,Seed=0;
bool Echo=false;
long long Scenarios=0,Ticks=0,Marks=0,Hits=0;
void Require(bool okay,const char* text){
    if(okay)return;
    std::printf("FAIL: %s, %s phase %d seed %d, %d Hz stress %d mirrored %d tick %llu\n",
         text,Label,Phase,Seed,Rate,Fault,int(Echo),(unsigned long long)GFrameCounter);
    std::exit(1);
}
std::vector<int> Run(const TArray<FGloamFuse>& Pattern,bool Enabled) {
    ++Scenarios;
    UGloamFx Fx;
    UGloamFx::Instance=Enabled?&Fx:nullptr;
    FTrial Actor;
    Actor.Fuses=Pattern;
    Actor.Frames.assign(Pattern.Num(),-1);
    Actor.Called.assign(Pattern.Num(),-1);
    std::vector<float> Due(Pattern.Num());
    for(int i=0;i<Pattern.Num();++i){
        Actor.Fuses[i].Tag=i;
        Due[i]=Pattern[i].Delay+Pattern[i].Fuse;
    }
    for(GFrameCounter=1;Actor.Fuses.Num()>0 && GFrameCounter<Rate*90;++GFrameCounter){
        ++Ticks;
        // Hitch near launch, during the second wave, then at a later
        // echo. FX and actor deliberately disagree on the guard edges.
        float world=1.f/Rate;
        if(Fault && (GFrameCounter==4 || GFrameCounter==Rate+3 || GFrameCounter==3*Rate+8))
            world=Fault==2?.46f:.19f;
        bool slow=Fault && (GFrameCounter%(Rate+7)<.70f*Rate);
        float Delta=world*(slow?.4f:1.f);
        Actor.Clock+=Delta;
        Actor.Tick(Delta);
        Fx.Tick(slow?world:world*.4f);
        int Active=0;
        for(const auto& Fuse:Actor.Fuses){
            if(!Fuse.bAnnounced)continue;
            if(Actor.Called[Fuse.Tag]<0.f)Actor.Called[Fuse.Tag]=Actor.Clock;
            if(!Enabled || Fuse.Lays!=EGloamBossFloor::None)continue;
            ++Active;
            ++Marks;
            int index=Fx.FindEffect(Fuse.Warning);
            Require(Fuse.bWarned && index!=INDEX_NONE,"missing warning");
            auto& Mark=Fx.Effects[index];
            Require(std::abs(Mark.Life-Mark.Age-Fuse.Fuse)<.00002f,"countdown drift");
            Require((Mark.Kind==EKind::WarnLine)==Fuse.bLane,"changed warning shape");
        }
        Require(Active==Fx.Effects.Num(),"unowned mark after impact");
        for(int i=0;i<Pattern.Num();++i)if(Actor.Frames[i]==int(GFrameCounter)){
            Require(Actor.Called[i]>=0.f,"landed without an announcement");
            Require(Actor.Clock+.001f>=Due[i],"landed before scheduled time");
            Require(Actor.Clock-Actor.Called[i]+.001f>=Pattern[i].Fuse,"shortened warning");
            if(Enabled)++Hits;
        }
    }
    Require(!Actor.Fuses.Num() && !Fx.Effects.Num(),"stalled phase");
    for(int f:Actor.Frames)Require(f>0,"missing landing");
    return Actor.Frames;
}
int main(){
    const FCase Cases[]={
        // <exercise rows>
    };
    for(const auto& C:Cases){
        Label=C.Name;
        for(Phase=0;Phase<3;++Phase)
        for(Seed=0;Seed<SeedCount;++Seed)
        for(bool mirror:{false,true}){
            Echo=mirror;
            FGloamScoreIn In;
            In.Stage=Phase;
            In.Body=C.Body;
            FRandomStream Dice(Phase*13+C.Move*509+Seed*90001);
            In.Hero=GloamFoeTools::Way(Dice.FRandRange(0.f,360.f))*Dice.FRandRange(C.Body+45.f,930.f);
            TArray<FGloamFuse> Pattern;
            Write(C.Move,In,Dice,Pattern);
            if(Echo){
                FOpenRoom Stage{Pattern,In.Boss,In.Hero,C.Move};
                Stage.NoteFuses();
            }
            Require(Pattern.Num()>0,"empty pattern");
            for(int hz:{24,30,60,90,120,144,240}){
                Rate=hz;
                for(Fault=0;Fault<3;++Fault){
                    auto Reference=Run(Pattern,false);
                    auto Active=Run(Pattern,true);
                    Require(Active==Reference,"effects changed the impact frame");
                }
            }
        }
    }
    std::printf("%zu attack patterns, %lld runs, %lld ticks, %lld mark reads, %lld identical landing frames\n",
        UE_ARRAY_COUNT(Cases),Scenarios,Ticks,Marks,Hits);
}
"""


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--seeds",type=int,default=1)
    p.add_argument("--only")
    args=p.parse_args()
    if not 1<=args.seeds<=128:
        p.error("Use 1 to 128 seeds")
    args.signatures=False
    args.all=True
    args.mirrored=False
    gate_lab.WORK=WORK
    gate_lab.SHIM=gate_lab.SHIM.replace("void Append(const GateArray",r"""
        void RemoveAt(int i){this->V.erase(this->V.begin()+i);}
        void Append(const GateArray""")
    fx=read("Rules/GloamFx.cpp")
    clocks="namespace GloamWarningClock"+read("Foes/GloamWarningClock.h").split("namespace GloamWarningClock",1)[1]
    standin=block(SHELL,"uint64 GFrameCounter","struct AActor")+block(SHELL,"enum class EGloamCue","enum class EGloamMote")
    standin+=block(SHELL,"enum class EKind","struct FGloamOwnMark")
    standin+=block(SHELL,"namespace GloamGuard","namespace GloamBrainLocal")
    standin=standin.replace("/*stepfx*/",re.search(r"Effect.Age \+= bWarning [^;]+;",fx)[0])
    standin=standin.replace("/*sync*/",block(fx,"void UGloamFx::SyncWarning","int32 UGloamFx::Pool("))
    countdown=block(read("Foes/GloamBosses.cpp"),"TArray<FGloamFuse> Landed;","\n}")
    gate_lab.prepare(args,RUNNER.replace("/*countdown*/",countdown),[clocks,standin])
    result=subprocess.run([str(WORK/"lab.exe")],cwd=WORK,capture_output=True,text=True)
    (WORK/"results.txt").write_text(result.stdout+result.stderr,encoding="utf8")
    print(result.stdout,end="")
    print(result.stderr,end="",file=sys.stderr)
    return result.returncode


if __name__=="__main__":
    raise SystemExit(main())
