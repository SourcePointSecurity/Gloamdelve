"""Bow nocks and string segments during the draw, matching UGloamBody."""
from math import radians, atan2
import bmesh
import bpy
from mathutils import Vector, Matrix


def stretch(bow, draw, name):
    """Roll the riser around the grip and bring both string ends to the nock."""
    old = name=="SM_HeldReelBow"
    pivot = Vector((9.,0.,0.) if old else (0.,0.,0.))
    pull = bow.matrix_world.inverted() @ draw - pivot
    way = -pull if old else pull
    angle = max(radians(-82.),min(radians(82.),atan2(way.y,way.x)))
    bow.matrix_world = (bow.matrix_world @ Matrix.Translation(pivot)
                        @ Matrix.Rotation(angle,4,"Z") @ Matrix.Translation(-pivot))
    # Keep the rope wrapped on the Harrier's brass reel. Only the long cords
    # need replacing. Each bow here has its own imported mesh datablock.
    m=bow.data
    bm=bmesh.new()
    bm.from_mesh(m)
    cord=[f for f in bm.faces if m.materials[f.material_index].name.split(".")[0]=="Linen"
          and (not old or all(p.co.x<0 for p in f.verts))]
    assert len(cord)>=4,name
    vertices={v for face in cord for v in face.verts}
    tip=max(v.co.z for v in vertices)
    end=sum((v.co.copy()for v in vertices if v.co.z>=tip-1.),Vector())/sum(v.co.z>=tip-1. for v in vertices)
    if old:end=Vector((-6.6,0.,69.5))
    bmesh.ops.delete(bm,geom=list(vertices),context="VERTS")
    bm.to_mesh(m)
    bm.free()
    silk=bpy.data.materials.get("Drawn silk")
    if not silk:
        silk=bpy.data.materials.new("Drawn silk")
        silk.use_nodes=True
        bsdf=next(n for n in silk.node_tree.nodes if n.type=="BSDF_PRINCIPLED")
        bsdf.inputs["Base Color"].default_value=(.64,.48,.28,1.)
        bsdf.inputs["Roughness"].default_value=.54
    coords=[bow.matrix_world @ Vector((end.x,0.,-end.z)), draw, bow.matrix_world @ Vector((end.x,0.,end.z))]
    # Straight sinew, cut at the nock. Using mesh cylinders includes the
    # strands in turntable fitting and in the assembled cast gallery.
    for start in coords[::2]:
        delta=draw-start
        bpy.ops.mesh.primitive_cylinder_add(vertices=8, radius=.54, depth=delta.length,location=(draw+start)*.5)
        line=bpy.context.object
        line.name="DrawnCord"
        line.rotation_euler=delta.to_track_quat("Z","Y").to_euler()
        line.data.materials.append(silk)
