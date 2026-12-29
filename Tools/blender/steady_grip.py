"""Stabilize the IK pole and hand roll at the sampled 60 Hz export rate.

A shaft aligned with the forearm has no unique palm roll. On a crossing, the
per-frame solution can flip. Spread that roll over the neighbouring frames,
conserving shaft direction, grip targets, limb lengths and the authored ready,
wind-up and impact samples. These helpers operate only on personal hero clips.
"""
import math
from copy import copy
import numpy as np

ARMS=("upperarm","lowerarm","hand","lowerarm_twist_01","lowerarm_twist_02")

def tr(m):
    return np.swapaxes(m,-1,-2)

def length(x):
    return np.linalg.norm(x,axis=-1)

def unit(x):
    return x/np.maximum(length(x),1e-10)[...,None]

def dot(x,y):
    return np.sum(x*y,axis=-1)

def transform(m,x):
    return (m@x[...,None])[...,0]

def skew(k):
    a,b,c=np.moveaxis(k,-1,0)
    z=np.zeros_like(a)
    return np.stack([z,-c,b,c,z,-a,-b,a,z],axis=-1).reshape(k.shape[:-1]+(3,3))

def turn(axis,r):
    k=skew(axis)
    return np.eye(3)+np.sin(r)[...,None,None]*k+(1-np.cos(r))[...,None,None]*(k@k)

def swivel(delta,axis):
    # Angle of the closest rotation to delta among rotations about axis.
    axis=np.broadcast_to(axis,delta.shape[:-1])
    sin=np.sum(delta*skew(axis),axis=(-1,-2))
    cos=np.trace(delta,axis1=-2,axis2=-1)-dot(axis,transform(delta,axis))
    return np.arctan2(sin,cos)

def steps(r):
    return np.degrees(np.arccos(np.clip((np.sum(r[1:]*r[:-1],axis=(-1,-2))-1)*.5,-1,1)))

def blend(start,finish,u):
    # Interpolate on SO(3), including the antipodal case.
    delta=tr(start)@finish
    c=np.clip((np.trace(delta)-1)*.5,-1,1)
    axis=np.array([delta[2,1]-delta[1,2],delta[0,2]-delta[2,0],delta[1,0]-delta[0,1]])
    if length(axis)<1e-5:
        if c>0: return np.broadcast_to(start,(len(u),3,3)).copy()
        a=(delta+np.eye(3))
        axis=a[:,np.argmax(np.diag(a))]
    return start@turn(unit(axis),math.acos(c)*u)

def spread(r,anchors,cap):
    bad=np.flatnonzero(steps(r)>cap)
    if not len(bad): return None
    out=r.copy()
    for begin,end in zip(anchors,anchors[1:]):
        zones=[]
        for at in bad[(bad>=begin)&(bad<end)]:
            lo,hi=max(begin,at-3),min(end,at+4)
            if zones and zones[-1][1]>=lo: zones[-1]=(zones[-1][0],hi)
            else: zones.append((lo,hi))
        for lo,hi in zones:
            if hi-lo<2: continue
            u=np.arange(1,hi-lo,dtype=float)/(hi-lo)
            u=.6*u+.4*u*u*(3-2*u)
            out[lo+1:hi]=blend(r[lo],r[hi],u)
    return out

def bend(a,b,c):
    return np.arccos(np.clip((a*a+c*c-b*b)/(2*a*c),-1,1))

def shoulder(U,F,e,w,old,goal):
    # Move the elbow in its existing bend plane. Rotating that plane to the
    # new reach vector prevents a second elbow-pole singularity at full reach.
    normal=unit(np.cross(old,transform(U,e)))
    dist=length(old)
    a,b=length(e),length(w)
    target=np.clip(length(goal),np.abs(a-b)+.5,(a+b)*.9985)
    before,after=unit(old),unit(goal)
    cross=np.cross(before,after)
    swing=turn(unit(cross),np.arctan2(length(cross),dot(before,after)))
    new_up=swing@turn(normal,bend(a,b,target)-bend(a,b,dist))@U
    new_fore=swing@turn(normal,bend(b,a,dist)-bend(b,a,target))@F
    return new_up,new_fore


def fit_chain(U,L,H,e,w,thumb,pivot,locks,repair=None):
    # Only each elbow's swivel about shoulder-to-wrist and the palm's roll
    # around a tool are free. Search those two dimensions in short windows.
    # The shortest path among these exact IK solutions avoids snapping from
    # one branch to another without relaxing a two-handed grip.
    results=np.stack([U,L,H],axis=1).copy()
    count=len(U)
    refine=repair is not None
    if not refine:
        repair=np.zeros(count,bool)
        for bone in (U,L,H):
            for k in np.flatnonzero(steps(bone)>42):
                repair[max(1,k-5):min(count-1,k+7)]=True
        repair[locks]=False
        if not repair.any(): return U,L,H
    F=U@L
    hand=F@H
    wrist=transform(U,e)+transform(F,w)
    grip=wrist+transform(hand,pivot)
    angles=np.radians(np.arange(-20,21,5.) if refine else np.arange(-180,180,30.))
    roll=turn(thumb,angles)
    def candidates(i):
        if not repair[i]: return results[i:i+1]
        tip=hand[i]@roll
        goal=grip[i]-transform(tip,pivot)
        # Keep only grips within reach. Zero roll is always feasible.
        a,b=length(e[i]),length(w[i])
        keep=(length(goal)>=abs(a-b)+.5-.001)&(length(goal)<=(a+b)*.9985+.001)
        keep[len(angles)//2]=True
        tip=tip[keep]
        goal=goal[keep]
        up,fore=shoulder(U[i],F[i],e[i],w[i],wrist[i],goal)
        slot=turn(unit(goal)[:,None],angles)
        up=slot@up[:,None]
        fore=slot@fore[:,None]
        return np.stack([up,tr(up)@fore,tr(fore)@tip[:,None]],axis=2).reshape(-1,3,3,3)
    start=np.flatnonzero(repair&~np.roll(repair,1))
    finish=np.flatnonzero(repair&~np.roll(repair,-1))
    for a,b in zip(start,finish):
        past=results[a-1:a]
        score=np.zeros(1)
        history=[]
        for i in range(a,b+2):
            opts=candidates(i)
            prev=past.reshape(len(past),3,9).transpose(1,0,2)
            nxt=opts.reshape(len(opts),3,9).transpose(1,0,2)
            # One minus cosine is half the squared chordal distance.
            dist=(3-prev@tr(nxt))*.5
            bias=(3-np.sum(opts*results[i],axis=(2,3)))*.5
            charge=np.sum(dist+22*np.maximum(dist-.13,0)**2,axis=0)+score[:,None]
            pick=np.argmin(charge,axis=0)
            score=charge[pick,np.arange(len(opts))]+.027*np.sum(bias,axis=1)
            history.append((i,opts,pick))
            past=opts
        j=0
        for i,opts,pick in history[::-1]:
            results[i]=opts[j]
            j=pick[j]
    # Refine the path to 5 degrees without the combinatorial expense of
    # evaluating all possible swivel and roll pairs at that spacing.
    if not refine:
        return fit_chain(results[:,0],results[:,1],results[:,2],e,w,thumb,pivot,locks,repair)
    return results[:,0],results[:,1],results[:,2]


def stabilize(rot,loc,palm,anchors):
    """Arguments are arm-local bone matrices at each frame, in ARMS order."""
    U,L,H,T1,T2=rot
    _,e,w,*_=loc
    thumb,pivot=palm
    locked=np.array(sorted(set(anchors)))
    # Thumb and finger landmarks are in hand-local coordinates.
    origH=H.copy()
    F=U@L
    hand=F@H
    original=transform(U,e)+transform(F,w)+transform(hand,pivot)
    before=max(steps(a).max() for a in rot)
    if before<=44: return rot,False,0.
    U,L,H=fit_chain(U,L,H,e,w,thumb,pivot,locked)
    # Re-distribute hand roll across the two sleeve helper joints. The old
    # modular angle can wrap even while the wrist itself moves smoothly.
    axis=unit(w)
    roll=swivel(H@tr(origH),axis)
    result=[U,L,H]
    for base,strength in ((T1,.68),(T2,.34)):
        new=turn(axis,roll*strength)@base
        smoothed=spread(new,locked,44)
        result.append(smoothed if smoothed is not None else new)
    out=np.asarray(result)
    out[:,locked]=rot[:,locked]
    final_wrist=transform(out[0],e)+transform(out[0]@out[1],w)
    final_hand=out[0]@out[1]@out[2]
    gap=length(final_wrist+transform(final_hand,pivot)-original).max()
    assert np.isfinite(out).all()
    assert length(transform(final_hand,thumb)-transform(hand,thumb)).max()<.003
    return out,bool(np.max(np.abs(out-rot))>.001),float(gap)


def bake(poser,act,move,*,changed_only=False,backup=None,existing=None,fps=60):
    """Prepare one clip in memory, then let the project's FBX exporter write it."""
    from mathutils import Matrix
    from shutil import copy2
    count=round(move.seconds*fps)
    stops=[0,count]
    if not move.loop: stops.extend([round(act.wind*count),round(act.blow*count)])
    samples=[move.pose(poser,i/count,i/fps) for i in range(count+1)]
    changed=False
    for side in ("l","r"):
        bones=[part+"_"+side for part in ARMS]
        raw=np.asarray([[p.local[b]for p in samples] for b in bones],dtype=float)
        angles=raw[...,:3,:3]
        loc=raw[...,:3,3]
        if max(steps(r).max() for r in angles)<=44: continue
        # FBX bind and mocap matrices can contain small float drift. Remove
        # scale before computing distances, never change any key's translation.
        u,_,v=np.linalg.svd(angles)
        angles=u@v
        front,thumb,normal,depth,offset=poser.palm[side]
        palm=np.asarray(thumb),np.asarray(front*depth+normal*offset)
        out,edited,error=stabilize(angles,loc,palm,stops)
        if not edited: continue
        changed=True
        before=max(steps(a).max() for a in angles)
        after=max(steps(a).max() for a in out)
        print(f"GLOAM grip {move.name} {side} peak {before:.1f} -> {after:.1f} degrees; error {error:.5f} cm",flush=True)
        assert error<.01 and after<=before+.1,(move.name,before,after,error)
        for joint,name in enumerate(bones):
            for frame in np.flatnonzero(np.max(np.abs(out[joint]-angles[joint]),axis=(1,2))>.00001):
                if frame in stops: continue
                p=samples[frame]
                p.local[name]=Matrix.Translation(p.local[name].translation)@Matrix(out[joint,frame].tolist()).to_4x4()
    if changed_only and not changed: return False
    if backup is not None and existing and existing.is_file():
        backup.mkdir(parents=True,exist_ok=True)
        target=backup/existing.name
        if not target.exists(): copy2(existing,target)
    # Reuse the prepared frames. The original move remains unmodified so the
    # live action renderer can still sample authored fractional key times.
    baked=copy(move)
    baked.pose=lambda p,t,sec: samples[round(t*count)]
    baked.bake(poser,fps=fps)
    return True
