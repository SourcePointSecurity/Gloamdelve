"""Compare optional post-100 defensive ramps. No writes to the game or art.
Uses the same plain gear, hero training and scaling assumptions as circuit_matchups.
Adopted32 matches the second health ramp. Legacy45 is the previous curve.
"""
from circuit_matchups import roster
from contextlib import redirect_stdout
from io import StringIO
from math import floor

with redirect_stdout(StringIO()): heroes,skills=roster()
Top=900
D=[0]+[1.055**i for i in range(Top)]
cases={
    'Legacy45':(100,lambda h,g,v:45),
    'Lean':(100,lambda h,g,v:26+3.75*g+3.5*v),
    'Growth100':(100,lambda h,g,v:30+4*g+4*v),
    'Growth120':(120,lambda h,g,v:30+4*g+4*v),
    'Body100':(100,lambda h,g,v:31+.375*h+4*v),
    'Adopted32':(100,lambda h,g,v:32+4*g+4*v)
}
gear={'bare':(0,0,0),'fresh':(28,26,0),'stale5':(28,26,5),'stale10':(28,26,10),'no_vial':(16,26,0),'health_line':(36,26,0)}

def score(case,hero,n,points=.9,level_offset=0):
    start,make=cases[case]
    t=max(0.,min(1.,(n-start)/(175-start)))
    _,hp,growth,_=heroes[hero]
    level=max(1,n+level_offset)
    vigor=5+floor(points*(level-1)+.5)
    spend=max(0.,min(3.,(vigor-5)/max(1,n-1)))
    base=45*max(0.,min(1.,(n-40)/44))
    target=make(hp,growth,spend)
    own=(hp+growth*level+4*vigor)/D[n]+base+t*(target-base)
    middle=max(0.,min(1.,(n-3)/7.,(60.-n)/20.))
    damage=26*(1.+.04*min(n-1,29))*(1.+.4*middle)
    def survive(health,armour,lag):
        r=D[max(n-lag,1)]/D[n]
        return (own+health*r)*(1+armour*r/60)/damage
    return {name:survive(*v) for name,v in gear.items()}

def deep_check():
    """Cross-check the same anchors as the Unreal DepthHealth test."""
    print('Drowned road with no Vigor spend, no enhancements, nominal main hits')
    for n in (175,180,360,361,540,720,900):
        # The Drowned penalty cannot increase the exponent above rank 900.
        penalty=D[min(Top,n+2)]/D[n]
        rolls=[score("Adopted32",k,n) for k in heroes]
        no_spend=[score("Adopted32",k,n,0.) for k in heroes]
        bare=[x["bare"]/penalty for x in no_spend]
        plain=[x["fresh"]/penalty for x in no_spend]
        uplift=min(x["fresh"]/x["stale5"] for x in rolls)
        health=min(x["health_line"]/x["fresh"] for x in rolls)
        assert min(bare)>1. and min(plain)>2. and uplift>1.12 and health>1.065
        assert max(bare)>min(bare)*1.20 and max(plain)>min(plain)*1.13
        print(f' D{n:03d} bare {min(bare):.3f}..{max(bare):.3f}, plain {min(plain):.3f}..{max(plain):.3f}, refresh x{uplift:.3f}, health x{health:.3f}')


if __name__=='__main__':
    for case in cases:
        print(case)
        worst_bare=worst_geared=1e12
        at_bare=at_geared=0
        last_bare=0
        after=0
        step_up=0
        trough=0
        class_results={}
        for k in heroes:
            last=None
            for n in range(1,721):
                x=score(case,k,n)
                if n>=100:
                    if x['bare']<worst_bare: worst_bare=x['bare']; at_bare=n
                    if x['fresh']<worst_geared: worst_geared=x['fresh']; at_geared=n
                    if x['bare']<1: last_bare=max(n,last_bare)
                    if x['bare']<1.055**2: after=max(n,after)
                    if last is not None:
                        step_up=max(step_up,x['fresh']/last-1)
                        trough=min(trough,x['fresh']/last-1)
                last=x['fresh']
            class_results[k]=x
        print(f' post100 minimum bare {worst_bare:.3f} at {at_bare}, plain {worst_geared:.3f} at {at_geared}, last bare death {last_bare}, Drowned {after}, steps {trough:+.4f}..{step_up:+.4f}')
        print(' 720 main hits, '+' '.join(f'{g} {min(x[g] for x in class_results.values()):.3f}..{max(x[g] for x in class_results.values()):.3f}' for g in ['bare','fresh','stale5','stale10']))
        gain=lambda a,b:[x[a]/x[b]-1 for x in class_results.values()]
        gearvalue=gain('fresh','bare'); newg=gain('fresh','stale5'); line=gain('health_line','fresh')
        low=min(x['fresh'] for x in class_results.values());high=max(x['fresh'] for x in class_results.values())
        print(f' 720 class spread {100*(high/low-1):.1f}%, full gear +{100*min(gearvalue):.1f}..{100*max(gearvalue):.1f}%, upgrade five +{100*min(newg):.1f}..{100*max(newg):.1f}%, minimum health roll +{100*min(line):.1f}..{100*max(line):.1f}%')
        for spend in (0.,.9,3.):
            bounds=[score(case,k,720,spend)['bare'] for k in heroes]
            print(f' 720 vigor {spend:.1f}, bare {min(bounds):.3f}..{max(bounds):.3f}, Drowned {min(bounds)/1.055**2:.3f}..{max(bounds)/1.055**2:.3f}')
        print(' through floors',','.join(f'{n}={score(case,"Starcaller",n)["bare"]:.3f}' for n in (100,110,120,125,135,145,155,165,175,180,360,720)),flush=True)
    deep_check()
