"""Headless range tests of all 29 early foe move selectors. python Tools/classic_pack_lab.py

Compile real PickMove bodies, timing constants, Unhurried and FGloamFoeMove
from this checkout. The small fixture supplies *inputs*, including sight,
single-axis geometry, group membership, actor state and deterministic dice.
The game tour in pack_tours.py handles real perception, meshes, hits and movement.
No generator writes game code or assets. All build products stay in Saved.
"""
from pathlib import Path
import re
import subprocess
import sys
sys.dont_write_bytecode=True
from sound_lab import compile_all, read
from gate_lab import block
from pack_tours import ORIGINAL

ROOT=Path(__file__).resolve().parent.parent
WORK=ROOT/'Saved/ClassicPackLab'
FILES=['GloamFoeKinds','GloamAnimals','GloamAnimals3','GloamFolk','GloamFolk3','GloamTownFolk','GloamMawFolk','GloamFreeHands']

FIXTURE=r"""
struct FVector {
    float X;
    static float Dist2D(FVector A,FVector B) { return FMath::Abs(A.X-B.X); }
    static float DistSquared2D(FVector A,FVector B) { return (A.X-B.X)*(A.X-B.X); }
    float operator|(FVector B) const { return X*B.X; }
};
struct FThinkMath : FMath {
    static float Square(float A) {return A*A;}
    static FVector ClosestPointOnSegment(FVector Q,FVector A,FVector B) {
        return FVector{Clamp(Q.X,Min(A.X,B.X),Max(A.X,B.X))};
    }
};
#define FMath FThinkMath
struct FScenario;
using AActor=FScenario;
using AGloamWaxDancer=FScenario;
using AGloamWizard=FScenario;
using AGloamMirrorEelet=FScenario;
struct UGloamHero { int Data() const { return 0; } };
struct UGloamGameInstance { static const UGloamHero* HeroOf(const FScenario*) { return nullptr; } };
struct GloamErrands { static float HeronWait(int) { return 0.f; } };
struct FGloamFoeHand { static bool IsBusy(const FScenario&) { return false; } };
struct GloamHeroBonds {
    // <cap>
    static int NumClinging(const FScenario&);
};
struct FRef {
    FScenario* Who=nullptr;
    bool IsValid() const { return Who!=nullptr; }
    FScenario* Get() { return Who; }
};
struct FDice {
    float Roll;
    float FRand() const {return Roll;}
    float FRandRange(float A,float B) const {return A+(B-A)*Roll;}
};

struct FScenario {
    FDice Dice{};
    float Pace=1.f, Pos=0.f;
    float DownFor=2.f, UpFor=2.f, DriftLeft=0.f, CalledLeft=0.f, SongRest=0.f;
    float Struck=0.f, ShutRest=0.f, SlateRest=0.f, ThreadRest=0.f;
    float NacreRest=0.f, DiveRest=0.f, SighRest=0.f, FleeLeft=0.f;
    bool bAngry=false, bArmed=true, bLit=false, bSeen=true, bWhistled=true;
    bool bGreeted=true, bLead=true, bAlone=false, bStoneFlies=false, bDreaming=false, bEcho=false;
    bool Group=false, Buried=true, Wait=false, Face=true;
    FRef Partner, Patient;
    FScenario* Target=nullptr;
    int32 Attached=0;
    float AttackPace() const {return Pace;}
    // <unhurried>
    int CheerNearby(float,float,float,float) const {return Group?1:0;}
    bool IsBuried() const {return Buried;}
    void School(TArray<FScenario*>& Mates) {Mates.Add(this);}
    int RaisedUp() const {return 0;}
    FVector GetActorLocation() const {return {Pos};}
    FVector GetActorForwardVector() const {return {Face?1.f:-1.f};}
    FVector FacingTo(FVector At) const {return {At.X>=Pos?1.f:-1.f};}
    FVector Feet() const {return {Pos};}
    FVector FeetOf(const AActor* Other) const {return Other->Feet();}
    const AActor* TargetActor() const {return Target;}
    const AGloamWizard* GetHeroUp() const {return Target;}
    int CountGraves(const FScenario*,FVector,float) const {return Group?1:0;}
    bool IsUp() const {return true;}
    bool IsPairUp() const {return Partner.IsValid();}
    bool SeesPoint(FVector) const {return true;}
    FRef FindPatient() const {return Partner;}
    bool MayRush() const {return !Wait;}
    // <selectors>
};
int GloamHeroBonds::NumClinging(const FScenario& Hero) { return Hero.Attached; }
"""

MAIN=r"""
struct FSpecies {
    const char* Name;
    bool (FScenario::*Pick)(float,bool,FGloamFoeMove&);
    int Required;
};
int main() {
    FSpecies Species[] = {
        // <rows>
    };
    int Failures=0, Plans=0, Holds=0, Moves=0;
    for (const FSpecies& S:Species) {
        unsigned Seen=0;
        int Hits=0;
        float Low=30.f;
        for(int State=0;State<9;++State)
        for(float Pace:{0.75f,1.f,1.35f,1.70f})
        for(float Roll:{0.1f,0.48f,0.90f})
        for(float D:{65.f,95.f,116.f,145.f,205.f,237.f,310.f,425.f,581.f,710.f,890.f,1010.f,1510.f})
        for(bool Clear:{false,true}) {
            FScenario A,B,H;
            H.Pos=D; B.Pos=D*2.f;
            A.Target=&H; A.Pace=Pace; A.Dice.Roll=Roll;
            switch(State) {
            case 1: A.Group=true; A.Partner.Who=&B; break;
            case 2: A.bAngry=true; A.bArmed=false; A.bWhistled=false; A.bGreeted=false; A.bEcho=true; break;
            case 3: A.DownFor=0.f; A.UpFor=0.f; A.bLit=true; A.bSeen=false; A.Struck=9; A.FleeLeft=1.f; break;
            case 4: A.Buried=false; A.SlateRest=1.f; H.Attached=GloamHeroBonds::MostClinging; A.bDreaming=true; A.DiveRest=1.f; break;
            case 5: A.CalledLeft=1.f; A.Face=false; A.Group=true; A.bStoneFlies=true; A.Wait=true; break;
            case 6: A.SongRest=1.f; A.DriftLeft=2.f; A.NacreRest=1.f; A.SighRest=1.f; A.bLead=false; A.Partner.Who=&B; break;
            case 7: A.Partner.Who=&B; A.bAlone=true; A.ThreadRest=1.f; A.bGreeted=false; break;
            case 8: A.Group=true; A.SongRest=1.f; A.bStoneFlies=true; A.DiveRest=1.f; A.Target=nullptr; break;
            }
            FGloamFoeMove M;
            const bool Got=(A.*S.Pick)(D,Clear,M);
            if (!Got) {++Holds; continue;}
            ++Plans; ++Hits;
            if (!(M.Id>=0 && M.Id<31 && M.Windup>0.f && M.Strike>0.f && M.Recover>0.f && M.Cooldown>=0.f
                && M.Windup+M.Strike+M.Recover+M.Cooldown<40.f && M.TurnRate>=0.f)) {
                if (++Failures<=10) std::printf("FAIL invalid interval %s %d %f\n",S.Name,State,D);
                continue;
            }
            // All unaided hostiles respect a wall. A group, alarm, welcome
            // or below-ground cue can act independently and is tested above.
            if ((!Clear || D>1400.f) && State==0) {
                if (++Failures<=10) std::printf("FAIL unseen or distant %s %d %f\n",S.Name,M.Id,D);
            }
            // Verify that archetype-specific exclusions are still active.
            const std::string K(S.Name);
            if ((K=="BombRunner" && A.bLit) || (K=="ClingLamprey" && H.Attached>=GloamHeroBonds::MostClinging)
                || (K=="ShieldBailiff" && !A.Face) || (K=="LampThief" && A.FleeLeft>0.f)
                || (K=="StarOwl" && (!A.Buried || A.UpFor<1.3f)) || (K=="GutterEel" && (!A.Buried || A.DownFor<1.1f))
                || (K=="TinWarden" && !A.bSeen) || (K=="Dreamcalf" && (A.Wait || A.bDreaming))) {
                if (++Failures<=10) std::printf("FAIL ignored exclusion %s %d %f\n",S.Name,State,D);
            }
            Low=FMath::Min(Low,M.Windup/Pace);
            Seen |= 1u<<M.Id;
        }
        int Choices=0;
        for (unsigned Bits=Seen;Bits;Bits>>=1u) Choices+=Bits&1u;
        if (Choices!=S.Required) {
            std::printf("FAIL incomplete choices %s got %d of %d\n",S.Name,Choices,S.Required);
            ++Failures;
        }
        Moves+=Choices;
        std::printf("TRACE\t%s\t%d\t%d\t%.3f\n",S.Name,Hits,Choices,Low);
    }
    std::printf("%zu early creatures, %d move choices, %d ready plans, %d holds, %d failures\n",
        UE_ARRAY_COUNT(Species),Moves,Plans,Holds,Failures);
    return Failures>0;
}
"""

def constants(code):
    names=re.findall(r'(?:inline )?constexpr (?:float|double|int32)\s+\w+\s*=\s*[^;]+;|enum [A-Za-z0-9_]+(?:\s*:\s*int32)?\s*\{[^}]+\};|using (?:namespace )?Gloam\w+(?:::\w+)?;',code)
    return '\n'.join(n for n in names if 'GloamFoeTools::' not in n)


def prepare():
    WORK.mkdir(parents=True,exist_ok=True)
    (WORK/'shim.h').write_bytes((ROOT/'Tools/sound_lab/shim.h').read_bytes())
    chunks=['#include "shim.h"\n#include <string>',block(read('Foes/GloamFoeTools.h'),'namespace GloamFair','namespace GloamFoeTools')]
    chunks.append(block(read('GloamFoe.h'),'struct FGloamFoeMove','// How a foe'))
    for key in ('GloamTownFolk','GloamMawFolk'):
        code=block(read('Foes/'+key+'.h'),'namespace '+key,'\n}')
        chunks.append('namespace '+key+' {\n'+constants(code)+'\n}')
    selectors,rows=[],{}
    for f in FILES:
        data=read('Foes/'+f+'.cpp')
        code=block(data,'namespace '+f+'Local','\n}')
        chunks.append('namespace '+f+'Local {\n'+constants(code)+'\n}')
        for name,body in re.findall(r'bool AGloam(\w+)::PickMove\([^\)]*\)[^{]*\{(.*?)\n\}',data,re.S):
            body=body.replace(', TInlineAllocator<12>','')
            selectors.append('bool Pick'+name+'(float Distance,bool bClear,FGloamFoeMove& Out) {'+body+'\n}')
            choices=max(1,len(set(re.findall(r'Out\.Id\s*=\s*(\w+)',body))))
            rows[name]='{"%s",&FScenario::Pick%s,%d},'%(name,name,choices)
    assert set(ORIGINAL)==set(rows)
    unhurried=re.search(r'float AGloamFoe::Unhurried\([^\n]*',read('Foes/GloamFoe.cpp'))[0].replace('AGloamFoe::','')
    cap=re.search(r'inline constexpr int32 MostClinging[^;]+;',read('Foes/GloamFoeHand.h'))[0].replace('inline ','inline static ')
    chunks.append(FIXTURE.replace('// <selectors>','\n'.join(selectors)).replace('// <unhurried>',unhurried).replace('// <cap>',cap))
    chunks.append(MAIN.replace('// <rows>','\n'.join(rows[n] for n in ORIGINAL)))
    (WORK/'classic.cpp').write_text('\n'.join(chunks),encoding='utf8')
    compile_all(str(WORK),['classic.cpp'])


if __name__=='__main__':
    prepare()
    p=subprocess.run([str(WORK/'lab.exe')],capture_output=True,text=True,cwd=WORK)
    (WORK/'measurements.tsv').write_text(p.stdout,encoding='utf8')
    for line in p.stdout.splitlines():
        if not line.startswith('TRACE'):
            print(line)
    if p.stderr:
        print(p.stderr)
    sys.exit(p.returncode)
