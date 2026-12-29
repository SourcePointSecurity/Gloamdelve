"""Equip a class starter at the same socket as Hero/GloamGrip.h.

The original five keep their existing hand origins. The new bows all have
the riser centered, with the string on positive X. The newer knife hilts
span -15..10 cm, lower than the guard, with a pommel below the little finger.
"""
import math
import numpy as np

BOW_YAW=168.0  # Blender looks down -Y. In Unreal, yaw is -168 degrees.
KNIFE_GRIP=9.0

def placement(name,family,old):
    if family==2 and name!="ReelBow": return (0.,0.,0.),BOW_YAW
    if family==3 and name!="WickKnives": return (0.,0.,KNIFE_GRIP),0.
    return old,0.

def for_probe(points,name,family,old):
    """Apply a mesh's rotation and translate relative to the family's neutral grip."""
    here,yaw=placement(name,family,old)
    if yaw:
        angle=math.radians(yaw)
        c,s=math.cos(angle),math.sin(angle)
        points=points@np.array(((c,s,0.),(-s,c,0.),(0.,0.,1.)))
    return points+np.subtract(here,old)
