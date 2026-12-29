"""Exercise the production brain, boss phases, fuses and actor-driven marks.

python Tools/phase_lab.py
python Tools/phase_lab.py --nacre Saved/VigilNacre.log --shots Saved/QA_VigilNacre/Saved/Tour
python Tools/phase_lab.py --nacre Saved/VigilNacreWall.log --require-bounce --shots Saved/QA_VigilNacreWall/Saved/Tour

Compile the combat and timing code against small stand-ins for the engine.
Compare each hit and transition frame with no FX, full FX and a depleted
pool. World geometry is synthetic. The Nacre tour uses actual room walls.
"""
import argparse
from pathlib import Path
import re
import math
import subprocess

ROOT=Path(__file__).resolve().parents[1]
WORK=ROOT/"Saved"/"PhaseLab"

SHELL=r"""
#include <utility>
using Frames=std::vector<std::pair<int,int>>;
uint64 GFrameCounter=0;
struct UObject {};
struct AActor {};
struct AGloamWizard {};
struct FRotator {FRotator(float,float,float){}};
enum class EGloamCue {FoeWindup,FoeStrike};
enum class EGloamMote {Dust,Chip};
enum class EGloamElement {Force};
enum class EGloamBossMood {Normal,EarlyRage};
enum class EGloamBossFloor {None,Pool};
enum class EKind {WarnCircle,WarnLine,Ordinary};
struct FEffect {
    int Handle;
    EKind Kind;
    float Age,Life;
    uint64 WarningFrame;
};
struct UGloamFx {
    static UGloamFx* Instance;
    static UGloamFx* Get(const UObject*) {return Instance;}
    TArray<FEffect> Effects;
    int Serial=0,Mode=1;
    int Add(float Time,bool Line=false) {
        int key=++Serial;
        if(Mode==2 && (key%2)==0)return 0;
        Effects.Add({key,Line?EKind::WarnLine:EKind::WarnCircle,0.f,Time,GFrameCounter});
        return key;
    }
    int WarnLine(FVector,FVector,float,float time) {return Add(time,true);}
    int WarnCircle(FVector,float,float time) {return Add(time);}
    template<class... T> void Motes(T...){}
    template<class... T> void Ring(T...){}
    template<class... T> void Cue(T...){}
    int FindEffect(int h)const{
        for(int i=0;i<Effects.Num();++i) if(Effects[i].Handle==h) return i;
        return INDEX_NONE;
    }
    void EndEffect(int i){Effects.RemoveAt(i);}
    void CancelWarning(int32);
    void SyncWarning(int32,float);
    void SyncWindup(int32,float);
    void Tick(float LocalStep){
        for(int i=Effects.Num()-1;i>=0;--i){
            FEffect& Effect=Effects[i];
            bool bWarning=true;
            /*stepfx*/
            if(Effect.Age>=Effect.Life)EndEffect(i);
        }
    }
};
UGloamFx* UGloamFx::Instance=nullptr;
/*sync*/
struct FGloamOwnMark {
    float Left=0.f;
    int Handle=0;
    bool Step(float,const UObject*);
};
/*own*/

namespace GloamGuard { template<class T> int OwnMark(const T&,int handle){return handle;} }
namespace GloamBrainLocal {constexpr float AimLock=.5f;}
namespace GloamPackTrial {template<class... T> void Report(T...){}}
struct FGloamFoeMove {
    float Windup,Strike,Recover,Cooldown;
    bool bTrack=false;
    float TurnRate=0;
};
struct AGloamBrain;
struct AGloamMotherNacre;
using AGloamFoe=AGloamMotherNacre;
enum class Pattern {Spot,Rain,Voices,Spin,Early,Nacre};
namespace GloamGreatBossesLocal {
    /*speed*/
}
constexpr float DropGap=/*dropgap*/;
constexpr int DropCount=/*dropcount*/;
constexpr float VoiceSecond=/*voice*/;
struct FGloamFuse {
    int Id; float Delay,Fuse;
    bool bLane=false, bAnnounced=false,bAtHero=false,bQuiet=true,bWarned=false;
    int Warning=0;
    FVector At,To;
    float Radius=120.f;
    EGloamBossFloor Lays=EGloamBossFloor::None;
};
struct AGloamMotherNacre : UObject {
    Pattern Which;
    int Stage=0,DropsDone=0;
    float ChargeRest=0.f,Rolled=0.f;
    bool bCharging=true;
    TArray<int> ChargeWarnings,RainWarnings,Warnings;
    TArray<FVector> Track;
    int TrackAt=1;
    FVector Here,AimPoint;
    Frames Events;
    AGloamBrain* BrainPtr=nullptr;
    bool EarlyCollision=false;
    FVector Feet()const{return Here;}
    AGloamBrain* GetBrain()const{return BrainPtr;}
    bool IsUp()const{return true;}
    void DropToken(){Record(90);}
    void Record(int e){Events.emplace_back(e,int(GFrameCounter));}
    int GetStage()const{return Stage;}
    void SetActorRotation(FRotator){}
    float GetSimpleCollisionRadius()const{return 170.f;}
    FVector FacingTo(FVector v)const{return (v-Here).GetSafeNormal2D();}
    bool Glide(AGloamFoe*,FVector d,bool){
        if(EarlyCollision && TrackAt==1 && Here.X>185.)return false;
        Here=Here+d;
        return true;
    }
    float GapTo(AGloamWizard*)const{return float(FVector::Dist2D({210.,47.},Here))-175.f;}
    float MakeHit(float f,EGloamElement,float){return f;}
    void StrikeOne(AGloamWizard*,float){Record(22);}
    const AActor* TargetActor()const{return nullptr;}
    FVector FeetOf(const AActor*)const{return {};}
    void Warn(float life){
        if(auto* fx=UGloamFx::Get(this))Warnings.Add(fx->Add(life,true));
    }
    void CancelWarnings(){
        if(auto* fx=UGloamFx::Get(this))for(int h:Warnings)fx->CancelWarning(h);
        Warnings.Reset();
    }
    float Speed()const{
        using namespace GloamGreatBossesLocal;
        return ChargeSpeed*(Stage>=2?FastCharge:1.f);
    }
    void Launch(const FGloamFoeMove& Move){
        Record(10);
        if(Which==Pattern::Nacre){
            Track.Add({0.,0.}); Track.Add({1340.,0.});
            Track.Add({1340.,130.}); Track.Add({590.,570.});
            for(int i=1;i<Track.Num();++i)Warn(Move.Windup+GloamWarningClock::TimeToLeg(Track,1,i,Here,Speed()));
        }else if(Which==Pattern::Rain){
            for(int i=0;i<DropCount;++i)Warn(/*rainlife*/);
        }else if(Which==Pattern::Early)Warn(Move.Windup+Move.Strike);
        else Warn(Move.Windup);
    }
    void StrikeBegan(const FGloamFoeMove&);
    void StrikeTick(const FGloamFoeMove&,float,float);
    void MoveEnded(const FGloamFoeMove&,bool){Record(80);}
    void SyncChargeWarnings();
};
struct AGloamBrain {
    EGloamMind Mind=EGloamMind::Windup;
    FGloamFoeMove Move;
    float StateSeconds=0,StateTime=0,RestLeft=0;
    int WindupMarks=0;
    struct {AGloamFoe* P=nullptr;AGloamFoe* Get(){return P;}} Body;
    void TurnTowards(AGloamFoe&,FVector,float,float){}
    void Stun(float){}
    void Enter(EGloamMind,float);
    void TimeOwnWarnings(TArray<int32>& Handles);
    /*endstrike*/
    void Tick(float DeltaTime){
        auto* Foe=Body.Get();
        StateTime+=DeltaTime;
        switch(Mind){
            /*cases*/
            default:break;
        }
    }
};
/*enter*/
/*track*/
/*charge*/
void AGloamMotherNacre::StrikeBegan(const FGloamFoeMove& Move){
    Record(11);
    if(Which==Pattern::Nacre){
        BrainPtr->TimeOwnWarnings(ChargeWarnings);
        SyncChargeWarnings();
    }else if(Which==Pattern::Rain){
        BrainPtr->TimeOwnWarnings(RainWarnings);
    }else if(Which==Pattern::Voices)Warn(VoiceSecond);
    else if(Which==Pattern::Spin)for(int i=0;i<9;++i)Warn(Move.Strike);
}
void AGloamMotherNacre::StrikeTick(const FGloamFoeMove& Move,float Elapsed,float DeltaTime){
    if(Which==Pattern::Rain){
        /*rainclock*/
        while(DropsDone<DropCount && Elapsed>=DropsDone*DropGap)Record(30+DropsDone++);
    }else if(Which==Pattern::Voices && DropsDone==0 && Elapsed>=VoiceSecond){
        ++DropsDone;
        Record(41);
    }else if(Which==Pattern::Early && Elapsed>=.35f)BrainPtr->EndStrike();
    if(Which!=Pattern::Nacre)return;
    using namespace GloamGreatBossesLocal;
    AGloamWizard Target;
    AGloamWizard* Hero=&Target;
    UGloamFx* Fx=UGloamFx::Get(this);
    /*travel*/
}
struct AGloamBoss: UObject {
    TArray<FGloamFuse> Fuses;
    Frames Events;
    int Stage=0,RoundAt=3,Case=0;
    float EntranceLeft=.17f,HP=1.f;
    struct {EGloamBossMood Mood=EGloamBossMood::Normal;} Fight;
    struct {void Broadcast(AGloamBoss*,int){}} OnStage;
    void TickEntrance(float dt){EntranceLeft-=dt;}
    bool MayTurn()const{return true;}
    bool IsUp()const{return true;}
    void NoteFuses(){}
    float HealthFraction()const{return HP;}
    float TurnsAt(int stage){return stage==1?.67f:.33f;}
    void Roar(){}
    AGloamBrain* GetBrain(){return nullptr;}
    void TickMood(float){}
    void Record(int e){Events.emplace_back(e,int(GFrameCounter));}
    void StageBegan(int stage){Record(200+stage);Arm();}
    void Arm(){
        for(int i=0;i<9;++i){
            FGloamFuse f{10*Stage+i,.03125f*i,.16f+.07f*i,bool(i%2)};
            if(i==8)f.Lays=EGloamBossFloor::Pool;
            Fuses.Add(f);
        }
    }
    const AGloamWizard* GetHeroUp(){return nullptr;}
    FVector FeetOf(const AGloamWizard*){return {};}
    bool LandNew(const FGloamFuse&){return false;}
    void FuseLanded(const FGloamFuse& f){Record(f.Id);}
    void AfterLanding(const FGloamFuse&){}
    void PourBegins(const FGloamFuse&){}
    void AwakeTick(float);
    void ClearFuses();
};
/*boss*/

int Checks=0,Scenarios=0,Transitions=0;
int Rate,Guard,Stall,Stage,Type;
float World=0.f;
void require(bool value,const char* what){
    if(!value){
        std::printf("FAIL %s: rate %d guard %d stall %d stage %d type %d frame %llu\n",
            what,Rate,Guard,Stall,Stage,Type,(unsigned long long)GFrameCounter);
        std::exit(1);
    }
}
float delta(){
    ++GFrameCounter;
    World=1.f/Rate;
    if(Stall && (GFrameCounter==4 || GFrameCounter==Rate+1 || GFrameCounter==Rate*2+5))
        World=Stall==1?.19f:.46f;
    bool slow=Guard==1 || (Guard==2 && (GFrameCounter%(Rate+13)<.7f*Rate));
    return World*(slow?.4f:1.f);
}
void observed(Frames& baseline,const Frames& now,int mode){
    if(!mode){baseline=now;Transitions+=int(now.size());}
    else require(now==baseline,"a hit or phase changed frame with effects enabled");
}
void move_test(int mode,Frames& baseline){
    UGloamFx fx;
    UGloamFx::Instance=mode?&fx:nullptr;
    fx.Mode=mode;
    AGloamBrain b;
    AGloamFoe f;
    b.Body.P=&f; f.BrainPtr=&b;
    f.Stage=Stage;
    f.EarlyCollision=Stall==2;
    f.Which=Pattern(Type);
    bool rain=f.Which==Pattern::Rain;
    float pace=Stage==1?1.35f:Stage==2?.8f:1.f;
    float active=f.Which==Pattern::Voices?1.15f:rain?(DropGap*DropCount+.05f)/pace:
        f.Which==Pattern::Nacre?5.f:.95f/pace;
    b.Move={1.25f/pace,active,.4f/pace,.55f};
    b.StateSeconds=b.Move.Windup;
    GFrameCounter=0;
    f.Launch(b.Move);
    double wind=0.,strike=0.;
    for(int i=0;i<Rate*40;++i){
        float dt=delta();
        auto phase=b.Mind;
        int priorLeg=f.TrackAt;
        b.Tick(dt);
        if(f.TrackAt!=priorLeg)f.Record(50+f.TrackAt);
        // Exercise the real updates with the wrong FX pace throughout.
        fx.Tick(dt==World?World*.4f:World);
        if(phase==EGloamMind::Windup)wind+=dt;
        if(phase==EGloamMind::Strike)strike+=dt;
        if(phase==EGloamMind::Windup && b.Mind!=phase)
            require(wind+.0001>=b.Move.Windup && wind<=b.Move.Windup+dt+.0001,"short or extended windup");
        if(phase==EGloamMind::Strike && b.Mind!=phase && Type!=int(Pattern::Early) && Type!=int(Pattern::Nacre))
            require(strike+.0001>=active && strike<=active+dt+.0001,"short or extended strike");
        if(mode==1){
            int expected=0;
            if(b.Mind==EGloamMind::Windup)expected=f.Warnings.Num();
            if(b.Mind==EGloamMind::Strike){
                switch(f.Which){
                case Pattern::Rain: expected=DropCount-f.DropsDone; break;
                case Pattern::Voices: expected=f.DropsDone?0:1;break;
                case Pattern::Spin: expected=9;break;
                case Pattern::Early: expected=1;break;
                case Pattern::Nacre: expected=std::max(0,f.Track.Num()-f.TrackAt-1);break;
                default:break;
                }
            }
            if(expected!=fx.Effects.Num())
                std::printf("expected %d marks, got %d, %.9f into phase %d\n",expected,fx.Effects.Num(),b.StateTime,int(b.Mind));
            require(expected==fx.Effects.Num(),"wrong active indicator count");
        }
        ++Checks;
        if(b.Mind==EGloamMind::Chase)break;
    }
    require(b.Mind==EGloamMind::Chase && !fx.Effects.Num(),"stalled attack or stale marks");
    if(rain)require(f.DropsDone==DropCount,"a rain drop was lost");
    if(f.Which==Pattern::Voices)require(f.DropsDone==1,"missing second voice");
    if(f.Which==Pattern::Nacre)require(f.TrackAt==4,"charge did not complete both turns");
    observed(baseline,f.Events,mode);
}
void phases_test(int mode,Frames& baseline){
    UGloamFx fx;
    UGloamFx::Instance=mode?&fx:nullptr;
    fx.Mode=mode;
    AGloamBoss boss;
    boss.Arm();
    FGloamOwnMark trap;
    trap.Left=.95f;
    GFrameCounter=0;
    if(mode)trap.Handle=fx.Add(trap.Left);
    float time=0.f;
    bool sprung=false;
    for(int i=0;i<Rate*40;++i){
        float dt=delta();
        time+=dt;
        if(time>3.f) boss.HP=.2f;
        else if(time>1.6f && Stage==0) boss.HP=.55f;
        else if(time>1.1f && Stage==2)boss.HP=.2f;
        if(trap.Step(dt,&boss)){
            require(!sprung && time>=.94999f,"trap hit twice or early");
            sprung=true;
            boss.Record(100);
        }
        boss.AwakeTick(dt);
        fx.Tick(dt==World?World*.4f:World);
        for(auto& f:boss.Fuses)if(mode==1 && f.bWarned){
            auto idx=fx.FindEffect(f.Warning);
            require(idx!=INDEX_NONE,"live boss attack lost its warning");
            auto& e=fx.Effects[idx];
            require(std::abs(e.Life-e.Age-f.Fuse)<.00002f,"boss fuse drift");
        }
        ++Checks;
        if(boss.Stage==2 && !boss.Fuses.Num() && sprung)break;
    }
    require(boss.Stage==2 && !fx.Effects.Num() && !boss.Fuses.Num(),"unresolved boss phases");
    int one=-1,two=-1,hits=0;
    for(auto [event,frame]:boss.Events){
        if(event==201)one=frame;
        if(event==202)two=frame;
        if(event>=20 && event<29)++hits;
    }
    require(one>0 && two>one && hits==9,"boss skipped a phase or lost a final-stage hit");
    observed(baseline,boss.Events,mode);
}
int main(){
    for(auto rate:{24,30,60,90,120,144,240})for(int guard=0;guard<3;++guard)
    for(int stall=0;stall<3;++stall)for(int stage=0;stage<3;++stage)
    for(int type=0;type<=6;++type){
        Rate=rate;Guard=guard;Stall=stall;Stage=stage;Type=type;
        Frames baseline;
        for(int mode=0;mode<3;++mode){
            if(type==6)phases_test(mode,baseline);
            else move_test(mode,baseline);
            ++Scenarios;
        }
    }
    std::printf("%d attack/phase runs, %d actor ticks, %d reference hit and transition frames; identical with no FX, full FX and a depleted pool\n",Scenarios,Checks,Transitions);
}
"""


def value(source,name):
    return re.search(r"constexpr (?:int32|float) "+name+r"\s*=\s*([^;]+);",source)[1]


def run():
    from gate_lab import SHIM, block
    from sound_lab import read, compile_all
    WORK.mkdir(parents=True,exist_ok=True)
    (WORK/"shim.h").write_bytes((ROOT/"Tools/sound_lab/shim.h").read_bytes())
    brain=read("Foes/GloamBrain.cpp")
    brain_head=read("Foes/GloamBrain.h")
    fx=read("Rules/GloamFx.cpp")
    own=read("Foes/GloamFoeHand.cpp")
    charge=read("Foes/GloamGreatBosses.cpp")
    drops=read("Foes/GloamMirrorHero.cpp")
    boss=read("Foes/GloamBosses.cpp")
    shim=SHIM.replace("void Append(const GateArray",r"""
        void Reset(){this->V.clear();}
        bool IsValidIndex(int i)const{return i>=0 && i<this->Num();}
        void RemoveAt(int i){this->V.erase(this->V.begin()+i);}
        void Append(const GateArray""")
    shim=shim.replace("ForwardVector,ZeroVector","ForwardVector,ZeroVector,UpVector")
    shim+='\nconst FVector FVector::UpVector(0,0,1);\n'
    script=shim+re.search(r"enum class EGloamMind [^;]+;",brain_head)[0]+"\n"
    script+="namespace GloamStrikeTravel"+read("Foes/GloamStrikeTravel.h").split("namespace GloamStrikeTravel",1)[1]
    script+="namespace GloamNacreLane"+read("Foes/GloamNacreLane.h").split("namespace GloamNacreLane",1)[1]
    script+="namespace GloamWarningClock"+read("Foes/GloamWarningClock.h").split("namespace GloamWarningClock",1)[1]
    regions={
        "stepfx":re.search(r"Effect.Age \+= bWarning [^;]+;",fx)[0],
        "sync":block(fx,"void UGloamFx::SyncWarning","int32 UGloamFx::Pool("),
        "own":block(own,"bool FGloamOwnMark::Step","void FGloamOwnMark::Cancel"),
        "speed":"\n".join("constexpr float "+k+"="+value(charge,k)+";" for k in ("ChargeSpeed","FastCharge")),
        "dropgap":value(drops,"DropGap"),
        "dropcount":value(read("Foes/GloamMirrorHero.h"),"DropCount"),
        "voice":value(read("Foes/GloamBossMoods.cpp"),"VoiceSecond"),
        "rainlife":re.search(r"WarnCircle\(Drops\[i\], Plan.Size, (.*)\);",drops)[1],
        "rainclock":block(drops.split("void AGloamMirrorHero::StrikeTick",1)[1],"if (UGloamFx* Fx =", "while (DropsDone <"),
        "endstrike":re.search(r"void EndStrike\([^\n]+",brain_head)[0],
        "cases":block(brain,"case EGloamMind::Windup:","case EGloamMind::Stagger:"),
        "enter":block(brain,"void AGloamBrain::Enter(","void AGloamBrain::Tick("),
        "track":block(brain,"void AGloamBrain::TimeOwnWarnings","void AGloamBrain::CutMove"),
        "charge":block(charge,"void AGloamMotherNacre::SyncChargeWarnings","void AGloamMotherNacre::WindupBegan"),
        "travel":block(charge.split("void AGloamMotherNacre::StrikeTick",1)[1],"AGloamBrain* Brain = GetBrain();","\n}"),
        "boss":block(boss,"void AGloamBoss::AwakeTick","void AGloamBoss::Fall").replace("Super::AwakeTick(DeltaTime);","")
    }
    code=SHELL
    for key,fragment in regions.items():
        key="/*"+key+"*/"
        assert code.count(key)==1,key
        code=code.replace(key,fragment)
    (WORK/"phases.cpp").write_text(script+code,encoding="utf8")
    compile_all(str(WORK),["phases.cpp"])
    return subprocess.run([str(WORK/"lab.exe")],cwd=WORK).returncode



def rebound(bank,points,section,wave):
    """Require the live shell to follow the reflected path, including its mark."""
    def unit(a,b):
        length=math.dist(a,b)
        if length<1.:
            raise ValueError("Empty Nacre lane")
        return tuple((y-x)/length for x,y in zip(a,b))

    def dot(a,b):
        return sum(x*y for x,y in zip(a,b))

    def progress(at,start,direction):
        delta=(at[0]-start[0],at[1]-start[1])
        return dot(delta,direction),abs(dot(delta,(-direction[1],direction[0])))

    if len(points)!=2 or len(bank)!=4:
        raise ValueError(f"Charge {wave} needs a single reflected lane")
    start,corner,end=points[0][:2],points[1][:2],points[1][2:4]
    normal=bank[2:]
    incoming,outgoing=unit(start,corner),unit(corner,end)
    length=math.dist(start,corner)
    mirror=tuple(d-2*dot(incoming,normal)*n for d,n in zip(incoming,normal))
    if math.dist(corner,bank[:2])>90. or not -0.97<dot(incoming,normal)<-.8 or math.dist(mirror,outgoing)>.01:
        raise ValueError(f"Charge {wave} did not reflect from the selected wall")
    if length<500. or abs(math.dist(corner,end)-1500.)>.02:
        raise ValueError(f"Charge {wave} had a truncated approach or departure")
    frames=[tuple(map(float,row.split())) for row in re.findall(r"NACRE RUN ([\d. -]+)",section)]
    if any(len(row)!=8 for row in frames):
        raise ValueError(f"Charge {wave} has incomplete live samples")
    last=2
    counts=[0,0,0]
    drift=0.
    near_wall=math.inf
    carried=0.
    for i,(x,y,count,early,late,u,v,pace) in enumerate(frames):
        if count not in (2,1,0) or count>last or early<0. or late<early:
            raise ValueError(f"Charge {wave}/{i} has unordered warnings")
        last=int(count)
        counts[last]+=1
        at=(x,y)
        if count and (math.dist((u,v),corner)>.02 or early<=0.):
            raise ValueError(f"Charge {wave}/{i} lost the return sign")
        if count==2:
            drift=max(drift,abs(late-early-length/1050.))
        elif count==1:
            along,off=progress(at,start,incoming)
            if along< -8. or along>length+8. or off>8. or late!=early:
                raise ValueError(f"Charge {wave}/{i} departed the marked approach")
            drift=max(drift,abs(late-math.dist(at,corner)/1050.))
            near_wall=min(near_wall,math.dist(at,corner))
        else:
            along,off=progress(at,corner,outgoing)
            if early or late or along< -8. or off>12.:
                raise ValueError(f"Charge {wave}/{i} returned outside the marked path")
            near_wall=min(near_wall,math.dist(at,corner))
            carried=max(carried,along)
    if min(counts)<2 or carried<1450. or (wave==1 and near_wall>57.):
        raise ValueError(f"Charge {wave} missing the actual turn or recovery ({counts}, {carried:.1f} cm)")
    slowed=any(row[7]<.95 for row in frames)
    if slowed!=(wave==1) or not any(row[7]==1. for row in frames):
        raise ValueError(f"Unexpected guard or release during charge {wave}")
    if drift>.0001:
        raise ValueError(f"Charge {wave} return sign drifted {drift*1000:.4f} ms")
    return len(frames),drift,carried


def lanes(log,samples=None):
    if any(entry in log for entry in ("TOUR no Nacre charge lanes","BOSS CHECK FAIL","Assertion failed:","Fatal error:","Ensure condition failed:")):
        raise ValueError("The game reported a failed gameplay or engine check.")
    for phase in ("enter","down"):
        if log.count("BOSS CHECK OK MotherNacre "+phase+",")!=1:
            raise ValueError(f"Missing unique {phase} check")
    if log.count("TOUR > Gloam.BossMove Charge")!=2:
        raise ValueError("Expected two forced charges")
    chunks=log.split("TOUR > nacre ")[1:]
    if len(chunks)!=2:
        raise ValueError(f"Expected two lane readings, found {len(chunks)}")
    banks=[tuple(map(float,row.split())) for row in re.findall(r"NACRE BANK ([\d. -]+)",log)]
    if banks or "TOUR > nacrebank " in log or "NACRE RUN" in log:
        if len(banks)!=2 or re.findall(r"TOUR > nacrebank (\d+)",log)!=["1","2"]:
            raise ValueError("Expected two measured wall setups")
    paths=[]
    for wave,section in enumerate(chunks,1):
        raw=re.findall(r"NACRE MARK ([\d. -]+)",section.split("TOUR >",1)[0])
        points=[tuple(map(float,line.split())) for line in raw]
        if not 1<=len(points)<=3 or any(len(p)!=6 or min(p[4:])<0 for p in points):
            raise ValueError(f"Invalid marks for charge {wave}")
        # Each cue appears on the same tick. The first third of this
        # encounter uses the regular speed of 1050 cm/s.
        points.sort(key=lambda p:p[4]+p[5])
        launch=sum(points[0][4:])
        if launch<.92 or max(p[4] for p in points)-min(p[4] for p in points)>.00005:
            raise ValueError(f"Charge {wave} started short or staggered")
        total=0.
        for i,p in enumerate(points):
            if i and math.dist(p[:2],points[i-1][2:4])>.02:
                raise ValueError(f"Discontinuous wall bounce {wave}/{i}")
            expected=total/1050.
            observed=p[4]+p[5]-launch
            if abs(observed-expected)>.00005:
                raise ValueError(f"Charge {wave} leg {i+1} marked at {observed:.5f}s, expected {expected:.5f}s")
            total+=math.dist(p[:2],p[2:4])
        if banks:
            result=rebound(banks[wave-1],points,section,wave)
            if samples is not None:
                samples.append(result)
        paths.append((len(points),launch,total))
    return paths


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--nacre",type=Path,help="Live Unreal log for aurora_nacre or aurora_nacre_wall. Omitting it runs the C++ lab.")
    p.add_argument("--shots",type=Path,help="Optional matching Tour folder")
    p.add_argument("--require-bounce",action="store_true")
    opt=p.parse_args()
    if not opt.nacre:
        if opt.shots or opt.require_bounce:
            p.error("--shots and --require-bounce apply only to --nacre")
        return run()
    try:
        live=[]
        data=lanes(opt.nacre.read_text(encoding="utf8",errors="replace"),live)
    except ValueError as e:
        raise SystemExit(str(e)) from e
    for wave,(count,launch,total) in enumerate(data,1):
        print(f"Charge {wave} projected {count} leg(s) over {total:.1f} cm, launch warning {launch:.4f} s")
        if live:
            frames,drift,travel=live[wave-1]
            print(f"  {frames} actor readings, max drift {drift*1000:.4f} ms, {travel:.1f} cm after contact")
    if opt.shots:
        from pack_tours import check_frames
        tour="aurora_nacre_wall.txt" if live else "aurora_nacre.txt"
        script=(ROOT/"Tools/tours"/tour).read_text(encoding="utf8")
        issues=check_frames(opt.shots,script)
        if issues:
            raise SystemExit("\n".join(issues))
    if all(count==1 for count,_,_ in data):
        msg="Both charges went straight on this layout. No wall bounce was observed."
        if opt.require_bounce:
            raise SystemExit(msg)
        print(msg)
    return 0


if __name__=="__main__":
    raise SystemExit(main())
