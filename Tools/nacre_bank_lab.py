"""Check the live wall setup and production shell planner against rectangular rooms.
Run python Tools/nacre_bank_lab.py. Numeric sweeps approximate a static, flat wall.
The rendered wall tour is still essential for room collision and charge playback.
The movement check uses a 500 cm/s walking speed, 0.5 s reaction, nominal
dodge motion and wall slides. It samples actor steps at 30 and 120 Hz,
without gear, enemies or hazards in the lane. A missed simple direction
is not mathematical proof that every reasonable escape is blocked.
The separate travel test uses 2-120 Hz, guarded frames, hitches and contact interrupts.
"""
from pathlib import Path
import re
import subprocess

from gate_lab import SHIM, block
from sound_lab import read, compile_all

ROOT=Path(__file__).resolve().parents[1]
WORK=ROOT/"Saved"/"NacreBankLab"

HELPERS=r"""
struct FHitResult {float Distance=0.f;bool bStartPenetrating=false;FVector ImpactNormal;};
struct FCollisionShape {double R;static FCollisionShape MakeSphere(double n){return {n};}};
enum {ECC_WorldStatic=1};
struct FCollisionObjectQueryParams {explicit FCollisionObjectQueryParams(int){}};
struct FCollisionQueryParams {FCollisionQueryParams(int,bool){}};
struct FQuat {enum{Identity};};
#define SCENE_QUERY_STAT(n) 0

struct UWorld {
    double X,Y;
    bool SweepSingleByObjectType(FHitResult& result,FVector start,FVector end,int,
        const FCollisionObjectQueryParams&,FCollisionShape shape,const FCollisionQueryParams&) const {
        const FVector dir=(end-start).GetSafeNormal2D();
        double best=(end-start).Size2D();
        bool hit=false;
        for(auto n:{FVector(1,0),FVector(-1,0),FVector(0,1),FVector(0,-1)}){
            double margin=(n.X==0?Y:X)-(n|start)-shape.R;
            if(margin<0.){result.bStartPenetrating=true;return true;}
            double rate=n|dir;
            if(rate<=0. || margin>best*rate)continue;
            result.ImpactNormal=-n;
            best=margin/rate;hit=true;
        }
        result.Distance=static_cast<float>(best);
        return hit;
    }
    double Clearance(FVector at)const{return std::min(X-std::abs(at.X),Y-std::abs(at.Y));}
};
enum class EGloamFoeKind {MotherNacre};
struct AGloamGameMode;
struct Pawn {
    UWorld* Room;
    FVector At;
    float R;
    bool IsUp()const{return true;}
    FVector GetActorLocation()const{return At;}
    float GetSimpleCollisionRadius()const{return R;}
    Pawn* GetCapsuleComponent(){return this;}
    Pawn* GetCharacterMovement(){return this;}
    void StopMovementImmediately(){}
    float GetScaledCapsuleHalfHeight()const{return R+4.f;}
    bool TeleportTo(FVector p,FVector::Angle) {
        if(Room->Clearance(p)<R)return false;
        At=p;
        return true;
    }
    FVector Feet()const{return {At.X,At.Y};}
    UWorld* GetWorld()const{return Room;}
};
struct AGloamWizard:Pawn {
    static AGloamWizard* Find(UWorld*);
};
struct AGloamBrain {bool done=false;void EndStrike(){done=true;}};
enum class EGloamCue {FoeStrike};
enum class EGloamMote {Dust,Chip};
enum class EGloamElement {Force};
struct UGloamFx {
    template<class... T> void Motes(T...){}
    template<class... T> void Ring(T...){}
    template<class... T> void Cue(T...){}
};
struct AGloamMotherNacre:Pawn {
    FRandomStream Dice{1234};
    TArray<FVector> Track;
    int32 TrackAt=0;
    FVector AimPoint;
    EGloamFoeKind GetKind()const{return EGloamFoeKind::MotherNacre;}
    FVector FacingTo(FVector p)const{return (p-At).GetSafeNormal2D();}
    void PlanCharge();
    AGloamBrain Mind;
    int Stage=0, Hits=0, Collisions=0;
    bool bCharging=true, Interrupt=false;
    double Walked=0.,MaxSweep=0.;
    float ChargeRest=0.f,Rolled=0.f;
    float LastHit=-3.f, Now=0.f;
    bool Bad=false;
    AGloamBrain* GetBrain(){return &Mind;}
    int GetStage()const{return Stage;}
    void SetActorRotation(FRotator){}
    void SyncChargeWarnings(){}
    void StrikeTick(float Elapsed,float DeltaTime,AGloamWizard* Hero);
    void StrikeOne(AGloamWizard*,float amount){
        if(Now-LastHit<.899f || std::abs(amount-1.2f)>.0001f)Bad=true;
        LastHit=Now;
        if(Interrupt)bCharging=false;
        ++Hits;
    }
    float GapTo(const AGloamWizard* h)const{return static_cast<float>(FVector::Dist2D(h->Feet(),Feet())-R-h->R);}
    float MakeHit(float damage,EGloamElement,float){return damage;}
    bool Glide(AGloamMotherNacre*,FVector delta,bool){
        Walked+=delta.Size2D(); MaxSweep=std::max(MaxSweep,delta.Size2D());
        FHitResult hit;
        if(Room->SweepSingleByObjectType(hit,At,At+delta,FQuat::Identity,FCollisionObjectQueryParams(ECC_WorldStatic),FCollisionShape::MakeSphere(R),FCollisionQueryParams(0,false))){
            ++Collisions;
            At=At+delta.GetSafeNormal2D()*std::max(0.f,hit.Distance-.05f);
            return false;
        }
        At=At+delta;
        return true;
    }
};
using AGloamFoe=AGloamMotherNacre;
AGloamFoe shell;
AGloamWizard hero;
struct AGloamGameMode {
    AGloamFoe* GetBoss()const{return &shell;}
    static AGloamGameMode* Get(UWorld*){static AGloamGameMode gm;return &gm;}
    bool IsWalkable(FVector point)const{return shell.Room->Clearance(point)>60.;}
};
AGloamWizard* AGloamWizard::Find(UWorld*){return &hero;}
FVector measured,normal;
void Capture(double x,double y,double u,double v){measured={x,y};normal={u,v};}
#define UE_LOG(tag,kind,msg,...) Capture(__VA_ARGS__)
"""

MAIN=r"""

struct FTrail {
    FVector samples[640];
    int used=0;
};
FVector pad[32];

// Hold a stick direction after a half-second reaction. Clamp the axes
// at the walls, like a slide. Reject paths through the stationary shell
// before it switches off pawn collision at the start of its charge.
int escape(const FTrail& path,float dt,float windup){
    const auto& room=*hero.Room;
    const double xlim=room.X-hero.R, ylim=room.Y-hero.R;
    const double reach=shell.R+hero.R+GloamNacreLane::ContactGap;
    const double pause=windup-GloamFair::FairReaction;
    const FVector origin=shell.Track[0], here=hero.At;
    auto position=[&](FVector start,FVector dir,double distance){
        FVector point=start+dir*distance;
        return FVector(std::clamp(point.X,-xlim,xlim),std::clamp(point.Y,-ylim,ylim));
    };
    auto clear=[&](FVector dir,double release,double dodge,int turn=-1){
        bool roll=dodge<6.;
        auto travel=[&](double t){
            if(t<dodge)return RunAndCoast(t,release);
            return RunAndCoast(dodge,release)+DodgeLength*std::min(1.,(t-dodge)/DodgeSeconds)
                +Distance(t-dodge-DodgeSeconds);
        };
        auto point=[&](double t){
            FVector first=position(here,dir,travel(t));
            if(turn<0)return first;
            // Full release, then accelerate from zero in the new direction.
            double stop=std::log(1.+double(StopFriction)/StopPull)/StopFriction;
            return position(first,pad[turn],Distance(t-release-stop));
        };
        for(int i=1;i<=20;++i){
            double now=pause*i/20.;
            if((now<dodge || now>dodge+DodgeSeconds) && FVector::DistSquared2D(point(now),origin)<FMath::Square(shell.R+hero.R))return false;
        }
        for(int n=0;n<path.used;++n){
            double now=pause+(n+1)*dt;
            if(roll && now>=dodge && now<dodge+DodgeSafe)continue;
            FVector there=point(now);
            if(FVector::DistSquared2D(there,path.samples[n])<reach*reach)return false;
        }
        return true;
    };
    for(int j=0;j<32;j+=4)if(clear(pad[j],20.,20.))return 0;
    for(int j=0;j<32;++j)if(j%4 && clear(pad[j],20.,20.))return 1;
    for(int j=0;j<32;++j)for(double stop:{.30,.50,.75,1.0,1.25})if(clear(pad[j],stop,20.))return 2;
    for(int j=0;j<32;j+=4)for(int k=0;k<32;k+=4)for(double stop:{.20,.30,.40,.50,.60,.70,.80,.90,1.0,1.1,1.2}){
        if(clear(pad[j],stop,20.,k))return 3;
    }
    for(int j=0;j<32;j+=4)for(double when:{0.,.20,.4,.55,.65,.75,.85,.95,1.05,1.15,1.25})if(clear(pad[j],20.,when))return 4;
    return 5;
}

int stress(bool tight){
    using namespace GloamGreatBossesLocal;
    FRandomStream dice(1176);
    int trials=0,bends=0,legs=0,shortLegs=0,overlaps=0,blocked=0,stuck=0;
    int hits[5]{},bad=0;
    double widestDodge=0.;
    int escapes[6]{};
    double longest=0.,maxTime=0.;
    for(int i=0;i<100000;++i){
        float lo=tight?202.f:1750.f,hi=tight?760.f:3900.f;
        UWorld world{dice.FRandRange(lo,hi),dice.FRandRange(lo,hi)};
        shell.Room=hero.Room=&world; shell.R=BossRadius; hero.R=GloamFair::HeroRadius;
        shell.At={(world.X-185.)*dice.FRandRange(-1.f,1.f),(world.Y-185.)*dice.FRandRange(-1.f,1.f)};
        hero.At=tight?FVector((world.X-44.)*dice.FRandRange(-1.f,1.f),(world.Y-44.)*dice.FRandRange(-1.f,1.f))
            :shell.At+GloamFoeTools::Way(dice.FRandRange(0.f,360.f))*720.;
        if(tight && FVector::Dist2D(shell.At,hero.At)<=330.)continue;
        if(!tight && world.Clearance(hero.At)<44.)hero.At=shell.At+(shell.At-hero.At);
        shell.AimPoint=hero.Feet();
        shell.Dice=FRandomStream(i+1827);
        shell.PlanCharge();
        auto& t=shell.Track;
        ++trials;
        if(t.Num()>2)++bends;
        double beforeLast=0.;
        for(int j=1;j<t.Num();++j){
            double len=FVector::Dist2D(t[j-1],t[j]);
            if(j+1<t.Num())beforeLast+=len;
            if(len<59.99 || len>1500.01) ++shortLegs;
            if(world.Clearance(t[j])<BossRadius-.01)++overlaps;
            ++legs;
        }
        for(int stage:{0,2}){
            float speed=ChargeSpeed*(stage==2?FastCharge:1.f);
            longest=std::max(longest,ChargeWarning+beforeLast/speed);
            shell.Stage=stage;shell.At=t[0];shell.TrackAt=1;
            shell.LastHit=-3.f; shell.ChargeRest=0.f;shell.Hits=0;
            shell.Bad=false;shell.Collisions=0;shell.Mind.done=false;
            float dt=1.f/(i%2?30.f:120.f);
            FTrail path;
            for(int n=1;n<=int(5.1f/dt) && !shell.Mind.done;++n){
                shell.Now=n*dt;
                shell.StrikeTick(shell.Now,dt,&hero);
                path.samples[path.used++]=shell.Feet();
            }
            if(shell.Hits){
                int kind=escape(path,dt,ChargeWarning/GloamFair::Hurry);
                if(kind==4)widestDodge=std::max(widestDodge,2.*std::min(world.X,world.Y));
                if(++escapes[kind]<6 && kind==5){
                    std::printf("No simple path %d/%d in %.0fx%.0f cm, from %.0f %.0f at %.0f %.0f\n",i,stage,
                        world.X*2,world.Y*2,t[0].X,t[0].Y,hero.At.X,hero.At.Y);
                }
            }
            maxTime=std::max(maxTime,double(shell.Now));
            if(!shell.Mind.done || shell.Now>5.f || shell.TrackAt<t.Num())++stuck;
            if(shell.Bad || shell.Hits>3)++bad;
            blocked+=shell.Collisions;
            ++hits[std::min(shell.Hits,4)];
        }
    }
    std::printf("%s: %d layouts, %d banked paths, %d legs, %d clipped ends, %d short legs, %d blocked steps, %d stuck, %d damage errors; 0/1/2/3/4 hits %d/%d/%d/%d/%d, longest cue %.4f s, longest travel %.4f s\n",
        tight?"Tight":"Open",trials,bends,legs,overlaps,shortLegs,blocked,stuck,bad,hits[0],hits[1],hits[2],hits[3],hits[4],longest,maxTime);
    std::printf("Held 8-way %d, finer %d, release %d, turn %d, dodge %d, no simple answer %d\n",escapes[0],escapes[1],escapes[2],escapes[3],escapes[4],escapes[5]);
    if(widestDodge>0.)std::printf("Widest pinch requiring dodge with this input set %.2f cm\n",widestDodge);
    // A central shell and two hero-width edges need 484 cm to pass.
    const double passing=2.*(BossRadius+GloamNacreLane::ContactGap+2.*GloamFair::HeroRadius);
    return shortLegs || overlaps || stuck || blocked || bad || escapes[5] || widestDodge>passing || longest>1.25+3000./1050.+.0001 || ChargeWarning!=1.25f;
}

// Use the production StrikeTick and the full actor time passed by the
// brain. Move through the longest legal course, a trial-style rebound,
// very tight bends, and a typical track. A post-hit interruption must
// cancel the remainder of a hitch without spending a second impact.
int hitches(){
    using namespace GloamGreatBossesLocal;
    UWorld world{3600.,3600.};
    const int rates[]={2,3,4,5,8,10,12,15,18,20,24,30,60,120};
    const float jumps[]={.261f,.018f,.317f,.05f,.289f,.015f,.004f,.097f,.425f,.017f};
    int cases=0,interrupted=0,errors=0,priorShort=0,profiles=0;
    int legs[][3]={{1499,1499,1500},{1100,1500,0},{60,66,77},{1340,130,940},{1500,0,0}};
    double longest=0.,maxSweep=0.;
    for(auto& lane:legs) for(int stage:{0,2}) for(int rate:rates) for(int profile=0;profile<4;++profile)
    for(bool interrupt:{false,true}){
        AGloamMotherNacre me;
        AGloamWizard target;
        me.Stage=stage;me.At={};me.Room=target.Room=&world;me.R=BossRadius;target.R=GloamFair::HeroRadius;
        target.At={.5*lane[0],0.};
        me.Track.Add({0.,0.});
        me.Track.Add({double(lane[0]),0.});
        if(lane[1])me.Track.Add({double(lane[0]),double(lane[1])});
        if(lane[2])me.Track.Add({double(lane[0]-lane[2]),double(lane[1])});
        me.TrackAt=1;me.Interrupt=interrupt;
        double speed=ChargeSpeed*(stage==2?FastCharge:1.f);
        double total=lane[0]+lane[1]+lane[2];
        double oldTime=0.;
        float t=0.f;
        bool failed=false;
        for(int i=0;i<2000 && t<GloamNacreLane::StrikeLimit;++i){
            float dt=1.f/rate;
            if(profile==1)dt*=i%7<2?.4f:1.f;
            if(profile==2 && i%3==0)dt=jumps[i%10];
            if(profile==3)dt=jumps[(i+rate)%10]*(i%5==0?.4f:1.f);
            t+=dt; oldTime+=std::min(.05f,dt);
            if(!me.bCharging || me.Mind.done)continue;
            int before=me.Hits;
            me.Now=t;
            me.StrikeTick(t,dt,&target);
            failed|=me.Hits-before>1 || me.Walked>speed*t+.05 || me.MaxSweep>speed*.05+.01;
            if(dt<=.05f && me.Hits-before>0)failed|=me.GapTo(&target)>=GloamNacreLane::ContactGap+.01f;
            maxSweep=std::max(maxSweep,me.MaxSweep);
        }
        failed|=me.Collisions!=0 || me.Bad || !me.Hits;
        if(interrupt){
            ++interrupted;
            failed|=me.bCharging || me.Hits!=1 || me.GapTo(&target)>=GloamNacreLane::ContactGap+.01f;
        }else{
            ++profiles;
            if(oldTime*speed+12.<total)++priorShort;
            longest=std::max(longest,double(me.Now));
            failed|=!me.Mind.done || me.TrackAt!=me.Track.Num() || FVector::Dist2D(me.At,me.Track.Last())>4.01;
        }
        if(failed && ++errors<6){
            std::printf("Bad charge %d/%d/%d Hz/profile %d/counter %d walked %.2f/%g, hit %d, t %.4f\n",
                lane[0],stage,rate,profile,interrupt,me.Walked,total,me.Hits,me.Now);
        }
        ++cases;
    }
    std::printf("Slow frames: %d routes, %d interruptions, %d errors, max step %.2f cm, longest travel %.4f s, prior 50 ms cap short on at least %d of %d routes\n",
        cases,interrupted,errors,maxSweep,longest,priorShort,profiles);
    return errors || priorShort==0;
}

int main(){
    for(int j=0;j<32;++j)pad[j]=Stick(j);
    FRandomStream random(34915);
    int chosen=0, skipped=0, wrong=0;
    double minClear=1e6, worst=0.;
    for(int trial=0;trial<5000;++trial){
        UWorld world{random.FRandRange(1750.f,3900.f),random.FRandRange(1750.f,3900.f)};
        shell.Room=hero.Room=&world; shell.R=BossRadius; hero.R=GloamFair::HeroRadius;
        shell.At={world.X*random.FRandRange(-.7f,.7f),world.Y*random.FRandRange(-.7f,.7f)};
        for(int wave=0;wave<2;++wave){
            if(!NacreBank(&world,wave==1)){++skipped;continue;}
            ++chosen;
            auto approach=(hero.At-shell.At).GetSafeNormal2D();
            // Off-center by at most four centimeters as the boss settles.
            shell.At=shell.At+approach*random.FRandRange(0.f,160.f)+FVector(-approach.Y,approach.X)*random.FRandRange(-4.f,4.f);
            shell.AimPoint=hero.Feet();
            shell.PlanCharge();
            auto& track=shell.Track;
            double error=track.Num()>1?FVector::Dist2D(measured,track[1]):1e6;
            worst=std::max(worst,error);
            double clear=1e6;
            for(auto p:track)clear=std::min(clear,world.Clearance(p)-shell.R);
            minClear=std::min(minClear,clear);
            if(track.Num()!=3 || error>90. || clear<0. || std::abs(FVector::Dist2D(track[1],track[2])-1500.)>.02){
                if(++wrong<=3)std::printf("Invalid wall case %d/%d: %d points, %.3f cm error, %.2f cm clearance\n",trial,wave,track.Num(),error,clear);
            }
            shell.At=track.Last();
        }
    }
    UWorld tiny{410.,410.};
    shell.Room=hero.Room=&tiny; shell.At={};
    bool refused=!NacreBank(&tiny,false);
    std::printf("5000 synthetic rooms, %d valid setups, %d no wall, %d mismatches, %.2f cm max turn offset, %.2f cm minimum clearance, blocked room %s\n",chosen,skipped,wrong,worst,minClear,refused?"refused":"accepted");
    int open=stress(false),tight=stress(true);
    int slow=hitches();
    return skipped || wrong || !refused || open || tight || slow || !checkHalls();
}
"""

def halls():
    """Use the same predicates that carve each of the three arenas."""
    shape=read("World/GloamLayout.cpp").split("TArray<FIntPoint> ArenaShape(",1)[1]
    arena=read("World/GloamArenas.cpp")
    holds=arena.split("bool GloamArenas::Holds(",1)[1]
    first=re.search(r"case EGloamFoeKind::MotherNacre:.*?bIn = (.*?);",shape,re.S)[1]
    tests=block(arena,"bool GloamArenas::IsCore(","bool GloamArenas::Holds(").replace("GloamArenas::","")
    rule=block(holds,"case EGloamFoeKind::MotherNacre:","case EGloamFoeKind::ChoirmasterEbb:").split(":",3)[-1]
    size=re.search(r"inline constexpr float CellSize = [^;]+;",read("GloamTypes.h"))[0]
    return tests+size+"""
bool occupied(int Hall,int Reach,int x,int y){
    FIntPoint Off(x,y);
""" + block(holds,"const int32 X = Off.X;","if (IsCore(")+"""
    if(Hall==0)return """+first+""";
    if(IsCore(Off,R))return true;
""" + block(holds,"const bool bFirst = Hall == 1;","switch (Boss)")+rule+"""
}
bool checkHalls(){
    int cells=0,thin=0;
    for(int hall:{0,1,2})for(int r:{5,6})for(int y=-r-2;y<=r+2;++y)for(int x=-r-2;x<=r;++x){
        if(!occupied(hall,r,x,y))continue;
        ++cells;
        bool free=false;
        for(int dx=-2;dx<=0 && !free;++dx)for(int dy=-2;dy<=0 && !free;++dy){
            bool open=true;
            for(int j=0;j<3;++j)for(int k=0;k<3;++k)open&=occupied(hall,r,x+dx+j,y+dy+k);
            free=open;
        }
        if(!free)++thin;
    }
    std::printf("Six carved arena outlines, %d tiles, %d without %.0f cm square of floor\\n",cells,thin,CellSize*3);
    return cells>0 && thin==0 && CellSize*3>=1200.;
}
"""


def main():
    WORK.mkdir(parents=True,exist_ok=True)
    (WORK/"shim.h").write_bytes((ROOT/"Tools/sound_lab/shim.h").read_bytes())
    shim=SHIM.replace("void Append(const GateArray","void Reset(){this->V.clear();} bool IsValidIndex(int i)const{return i>=0 && i<this->Num();} void Append(const GateArray")
    shim=shim.replace("ForwardVector,ZeroVector","ForwardVector,ZeroVector,UpVector")
    shim=shim.replace("    struct Angle {","""    bool IsNearlyZero()const{return Size2D()<.00001;}
    FVector RotateAngleAxis(double degrees,FVector)const{
        double c=std::cos(degrees*UE_PI/180.),s=std::sin(degrees*UE_PI/180.);
        return {X*c-Y*s,Y*c+X*s,Z};
    }
    struct Angle {""")
    shim+='\nconst FVector FVector::UpVector(0,0,1);\n'
    shim+="namespace GloamStrikeTravel"+read("Foes/GloamStrikeTravel.h").split("namespace GloamStrikeTravel",1)[1]
    shim+="namespace GloamNacreLane"+read("Foes/GloamNacreLane.h").split("namespace GloamNacreLane",1)[1]
    boss=read("Foes/GloamGreatBosses.cpp")
    bank=read("Dev/GloamTour.cpp")
    values=re.search(r'MakeFoe\(EGloamFoeKind::MotherNacre, LOCTEXT\([^\n]+?\), ([\d,.f ]+)',read("Rules/GloamTables.cpp"))[1]
    import stick_escape as stick
    fair=read("Foes/GloamFoeTools.h")
    shim+=block(fair,"namespace GloamFair","namespace GloamFoeTools")
    shim+="\n".join(stick.pad_support())+"\n"
    shim+=block(stick.RUN,"FVector Stick(","struct FAnswer")
    shim+="\n".join(re.search(r"inline constexpr float "+value+r" = [^;]+;",read("Hero/GloamFeel.h"))[0]
                      for value in ("DodgeLength","DodgeSeconds","DodgeSafe"))
    module=[shim,halls(),HELPERS,"constexpr float BossRadius="+values.split(",")[4]+";",
            "namespace GloamGreatBossesLocal {"+"\n".join(re.search(r"constexpr float "+key+r" = [^;]+;",boss)[0] for key in ("ChargeLeg","ChargeSpeed","FastCharge","ChargeWarning"))+"}",
            block(boss,"void AGloamMotherNacre::PlanCharge","void AGloamMotherNacre::SyncChargeWarnings"),
            "void AGloamMotherNacre::StrikeTick(float Elapsed,float DeltaTime,AGloamWizard* Hero){using namespace GloamGreatBossesLocal; UGloamFx* Fx=nullptr;",
            block(boss.split("void AGloamMotherNacre::StrikeTick",1)[1],"AGloamBrain* Brain = GetBrain();","\n}")+"\n}",
            block(bank,"bool NacreBank(","// Sample after the actor update."),MAIN]
    (WORK/"sweep.cpp").write_text("\n".join(module),encoding="utf8")
    compile_all(str(WORK),["sweep.cpp"])
    return subprocess.run([str(WORK/"lab.exe")],cwd=WORK).returncode

if __name__=="__main__":
    raise SystemExit(main())
