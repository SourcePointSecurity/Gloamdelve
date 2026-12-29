"""Read-only campaign audit. python Tools/circuit_matchups.py

This is a numerical cross-check, not a game simulation. The base map uses an
ordered, unmodified circuit without chart choices. Ordinary eligibility follows
minimum floor plus extended biome mask before pack costs. The defence model is
a conservative plain loadout with no heavy cut. The simple attack model omits
weapon moves, powers, mastery, crit chains, lenses, tuning, pet and skill rotations.
Use Gloamdelve.Gatekeepers.Matchups for actual sheets and a rolled two-circuit route.
"""
from collections import defaultdict, Counter
from pathlib import Path
import math
import re

ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'Source/Gloamdelve'


def text(name):
    return (SOURCE/name).read_text(encoding='utf8')


def enum(name):
    src=text('GloamTypes.h').split('enum class '+name+' ')[1].split('Count UMETA')[0].split('{',1)[1]
    return re.findall(r'(\w+)\s*,',re.sub(r'//[^\n]*','',src))


def floats(words):
    return tuple(float(v.strip().rstrip('f')) for v in words.split(','))


def roster():
    src=text('Rules/GloamTables.cpp')
    heroes={k:(weapon,float(hp),float(growth),float(speed)) for k,weapon,hp,growth,speed in re.findall(
        r'\bFill\(EGloamHeroClass::(\w+), TEXT\("(\w+)"\), TEXT\("SK_\w+"\), ([\d.]+)f, ([\d.]+)f, ([\d.]+)f',src)}
    for k,hp,growth,speed,weapon in re.findall(
        r'EGloamHeroClass::(\w+),[^\n]+\n[^\n]+FLinearColor\([^)]+\),([\d.]+)f,([\d.]+)f,([\d.]+)f,\s*\{[^\n]+,\s*\{TEXT\("(\w+)"\)',
        text('Rules/GloamReachCrews.inl')):
        heroes[k]=(weapon,float(hp),float(growth),float(speed))
    assert len(heroes)==60 and list(heroes)==enum('EGloamHeroClass'),(len(heroes),enum('EGloamHeroClass')[:2])
    abilities=defaultdict(list)
    src+='\n'+text('Rules/GloamVigilSpells.inl')
    for k,skill,element,at,per,data in re.findall(
        r'(?:PutFor\(EGloamHeroClass::(\w+),\s*)?MakeSpell\(EGloamSpell::(\w+),\s*EGloamElement::(\w+),\s*(\d+),\s*([\d.]+)f,\s*Numbers\(([^)]*)\)',src):
        abilities[k or 'Wizard'].append((skill,'native',element,int(at),float(per),floats(data)))
    for skill,k,form,element,data in re.findall(
        r'EGloamSpell::(\w+),EGloamHeroClass::(\w+),EForm::(\w+),EGloamElement::(\w+),\{([^}]+)\}',text('Rules/GloamReachTechniques.inl')):
        index=len(abilities[k])
        abilities[k].append((skill,form,element,(1,1,1,1,1,1,11,14)[index],(.10,.11,.11,.11,.11,.11,.11,.12)[index],floats(data)))
    assert set(abilities)==set(heroes)
    assert all(len(v)==8 for v in abilities.values())
    names=set()
    elements=Counter()
    forms=Counter()
    kits=set()
    for k,spells in abilities.items():
        role=[]
        for i,(skill,form,element,at,per,data) in enumerate(spells):
            damage,mana,cooldown,reach,radius,span,count=data
            assert skill not in names and at<=360 and mana<=100,(k,skill,at,mana)
            if i==0:
                assert at==1 and mana<=0 and damage>0 and cooldown>0,(k,skill)
            names.add(skill)
            elements[element]+=1
            forms[form]+=1
            role.append((element,form)+data)
        kits.add(tuple(role))
    uniqueforms={tuple(x[1] for x in abilities[k]) for k in list(heroes)[10:]}
    print(f'{len(heroes)} heroes, {len(kits)} action profiles ignoring names, {len(names)} active skills, {len(forms)-1} authored technique forms')
    print(f'{len(uniqueforms)} distinct eight-form sequences among the 50 data-driven kits')
    print('Elements',dict(elements))
    assert len(kits)==len(heroes) and len(names)==480 and len(elements)==10
    return heroes,abilities


def creatures():
    src=text('Rules/GloamTables.cpp')+'\n'+text('Rules/GloamSeaBestiary.inl')
    regions=enum('EGloamBiome')
    ancestors={region:{region,one,two} for region,one,two in re.findall(
        r'\{\s*B::(\w+),\s*TEXT\("\w+"\),\s*B::(\w+),\s*B::(\w+)',text('Rules/GloamAtlas.cpp'))}
    assert len(regions)==72 and len(ancestors)==61
    aliases=dict(re.findall(r'constexpr FGloamBiomeMask (\w+) = BiomeBit\(EGloamBiome::(\w+)\);',src))
    rows={}
    for k,args,habitat in re.findall(r'MakeFoe\(EGloamFoeKind::(\w+),\s*LOCTEXT\([^)]+\),\s*([^)]*)\)(.*)',src):
        fields=args.split(',')
        hp,hit,xp,speed,radius,height,weight,cost,at=floats(','.join(fields[:9]))
        boss=len(fields)>9 and fields[9].strip()=='true'
        if not habitat.startswith(',') or 'Anywhere' in habitat:
            live=set(regions)
        else:
            raw=re.sub(r'BiomeBit\(EGloamBiome::(\w+)\)',r'\1',habitat.split(',')[1])
            homes={aliases.get(v.strip(),v.strip()) for v in raw.split('|')}
            assert homes<=set(regions),(k,homes)
            live=homes|{r for r,a in ancestors.items() if a&homes}
        assert min(hp,hit,xp,radius,height,cost)>0 and (weight==0)==boss and live,(k,fields)
        rows[k]=(hp,hit,weight,cost,int(at),boss,live)
    assert len(rows)==193 and set(rows)==set(enum('EGloamFoeKind'))
    bosses={k for k,v in rows.items() if v[5]}
    assert len(bosses)==96
    locals_={}
    for r in regions:
        locals_[r]={k for k,v in rows.items() if not v[5] and r in v[6]}
    sets={tuple(sorted(v)) for v in locals_.values()}
    print(f'{len(bosses)} bosses, {len(rows)-len(bosses)} ordinary. {len(sets)} different full spawn pools across {len(regions)} regions.')
    scores={r:len(v) for r,v in locals_.items()}
    print(f'Late eligible pools from {min(scores.values())} in {min(scores,key=scores.get)} to {max(scores.values())} in {max(scores,key=scores.get)}')
    all_regular=set(rows)-bosses
    print('Common to every region:',','.join(sorted(set.intersection(*locals_.values()))))
    for cycle in range(2):
        floors=[]
        for i in range(360):
            r=regions[i//5]
            floor=cycle*360+i+1
            if floor%5!=0: floors.append({k for k in locals_[r] if rows[k][4]<=floor})
        union=set.union(*floors)
        print(f'Ordered circuit {cycle+1}: {len(union)} different eligible of {len(all_regular)} ordinary types, at least {min(map(len,floors))} choices on each ordinary floor.')
        assert min(map(len,floors))>=2
        if cycle:
            assert union==all_regular,all_regular-union
    return rows


def training(floor,vigor,growth):
    # Reference for the current delayed health ramp. Check both abrupt
    # changes and the late class spread in Gatekeepers.DepthHealth.
    share=min(1.,max(0.,(floor-100)/75.))
    rate=min(3.,max(0.,(vigor-5)/max(1,floor-1)))
    target=32.+4.*growth+4.*rate
    return (45.+share*(target-45.))*min(1.,max(0.,(floor-40)/44.))


def probe(heroes,abilities,rows):
    # Plain Diver's Cowl + Usher's Coat + Waxed Gloves + Silt Waders
    # + Corded Vial = 26 armour, 28 health and 4% cast rate.
    toughest=max((v[0],k) for k,v in rows.items())
    hardest=max((v[1],k) for k,v in rows.items())
    print(f'Maximum main blow {hardest}, highest base life {toughest}')
    baseline={}
    peaks={}
    for floor in range(1,721):
        n=floor-1
        middle=max(0.,min(1.,(n-2.)/7.,(59.-n)/20.))
        early=min(n,99)
        life=1.085**early*1.07**(n-early)*(1.+.06*n)*(1.+.35*middle)
        hit=1.055**n*(1.+.04*min(n,29))*(1.+.4*middle)
        defence=1.055**n
        offence=1.07**n
        rank=min(1+floor//4,20)
        rates=[]
        resilience=[]
        exposed=[]
        for k,(weapon,hp,growth,speed) in heroes.items():
            assert speed>=500,(k,speed)
            base,_,_,_,per,data=abilities[k][0]
            crit=1+.05*.5
            insight=1+.01*(5+math.floor(n*1.5+.5))
            basic={'MaulSwing':1.2,'WickCut':(3+1.6/.7)/4}.get(base,1)
            weapon_base=12.5 if weapon in ('ClapperMaul','ReelBow') else 12.
            damage=offence*weapon_base*insight*data[0]*(1+per*(rank-1))*crit*basic*1.04
            interval=data[2]*(1-min(.2,.01*(rank-1)))
            rates.append(life*interval/damage)
            if floor==100:
                baseline[k]=rates[-1]
            if floor>=100:
                ratio=rates[-1]/baseline[k]
                assert .96<=ratio<=1.50,(floor,k,ratio)
                peaks[k]=max(peaks.get(k,0.),ratio)
            vigor=5+math.floor(.9*n+.5)
            bare=hp+growth*floor+4*vigor+training(floor,vigor,growth)*defence
            ehp=(bare+28*defence)*(1.+26./60.)
            resilience.append(ehp/(hit*hardest[0]))
            exposed.append(bare/(hit*hardest[0]))
        assert min(resilience)>1. and max(rates)<100.
        if floor>=175:
            assert min(resilience)>2. and min(exposed)>1.055**2 and max(resilience)/min(resilience)>1.13
        if floor in (1,40,100,175,180,360,361,540,720):
            print(f'F{floor:03d} {min(resilience):.2f}..{max(resilience):.2f} main hits vs 26, bare min {min(exposed):.2f}; base-only seconds vs 46 HP {min(rates)*46:.3f}..{max(rates)*46:.3f}')
    print(f'Largest damage-time ratio to floor 100 at equal training and on-level gear {max(peaks.values()):.4f}')
    print('Numerical proxy only. Run Gloamdelve.Gatekeepers.Matchups for actual sheet and placement checks.')


if __name__=='__main__':
    probe(*roster(),creatures())
