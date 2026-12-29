"""Render a named proof of the equipped cast, including cloth bones and timed attacks.

python Tools/blender_gate.py -- --python-exit-code 7 -P Tools/blender/coast_gallery.py -- --motion cast
The first row uses the Vigil suits and each remaining row the next five Reach heroes.
Use --page 1 to --page 6 for a 16:9 rotation through the complete in-game roster,
or --page 0 for all six, likewise rendered directly from posed, equipped meshes.
"""
import argparse
import math
from pathlib import Path
import sys

sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.dont_write_bytecode=True
import bpy
from mathutils import Vector,Matrix
from coast_people import IDS,ROSTER,COLOURS,HOLDS
import coast_moves as moves
import vigil_bodies as first
import vigil_figures as show
from vigil_bodies import K,P,V

def material(name,rgb,glow=0):
    m=bpy.data.materials.new(name)
    m.use_nodes=True
    bsdf=next(n for n in m.node_tree.nodes if n.type=="BSDF_PRINCIPLED")
    bsdf.inputs["Base Color"].default_value=(*rgb,1)
    bsdf.inputs["Roughness"].default_value=.8
    if glow:
        bsdf.inputs["Emission Color"].default_value=(*rgb,1)
        bsdf.inputs["Emission Strength"].default_value=glow
    return m

def gallery(rows,style,width,samples,out,*,page=None,optix=False):
    rig=K.Rig()
    poser=K.Poser(rig)
    scene=bpy.context.scene
    pitch=17.
    y=math.sin(math.radians(pitch))
    z=math.cos(math.radians(pitch))
    up=Vector((0,y,z))
    facing=Vector((0,-z,y))
    def add(obj):
        scene.collection.objects.link(obj)
        return obj
    # All lettering is generated in the 3D scene. Use Blender's built-in font on non-Windows machines.
    file=Path("C:/Windows/Fonts/georgiab.ttf")
    font=bpy.data.fonts.load(str(file)) if file.exists() else None
    gold=material("Old gold",(.72,.54,.28),.38)
    alabaster=material("Sandstone",(.83,.72,.47),.32)
    granite=material("Plinth",(.035,.045,.059))
    def words(text,centre,size,mat):
        curve=bpy.data.curves.new(text,"FONT")
        curve.align_x="CENTER"
        curve.align_y="CENTER"
        curve.size=size
        curve.space_character=1.05
        curve.body=text
        if font: curve.font=font
        curve.materials.append(mat)
        o=add(bpy.data.objects.new(text,curve))
        o.location=centre
        o.rotation_euler=facing.to_track_quat("Z","Y").to_euler()
        o.visible_shadow=False
    # Pitch and spacing are in projected centimetres, keeping distant silhouettes the same size.
    wide=222
    high=272
    total=high*rows+116
    if page is not None:
        from aurora_actions import IDS as roster,suit
        start=(page-1)*10
        heroes=roster[start:start+10]
        assert rows==2 and len(heroes)==10
    else: heroes=(first.HEROES+IDS)[:rows*5]
    for n,hero in enumerate(heroes):
        row,col=divmod(n,5)
        if page is not None:
            clan,outfit,tone,source=suit(hero)
        else:
            source=moves
            clan=col if n!=4 else 0
            old=n<5
            tone=first.LIGHT[n] if old else COLOURS[n-5][3]
            if old: outfit=(hero,first.G.PIECES[n].split()[0],first.HOLDS[n])
            else: outfit=(hero,ROSTER[n-5][2],HOLDS[clan])
        x=(col-2)*wide
        yp=((rows-1)*.5-row)*high
        centre=Vector((x,yp/y,0))
        # Give bows and mauls enough angle to show the hand spacing.
        yaw=(18,15,-26,21,-24)[clan]
        if style!="stance": yaw=(39,37,52,27,33)[clan]
        if style=="cast":
            from aurora_actions import VIEWS
            if hero in VIEWS:yaw=-VIEWS[hero][0]
        transform=Matrix.Translation(centre)@Matrix.Rotation(math.radians(yaw),4,"Z")
        act,move=source.make_moves(hero,K,P)[{"stance":0,"cast":1,"second":2,"signature":3}[style]]
        fraction=.35 if move.loop else act.wind if clan==2 else act.blow
        from aurora_finish import equipped
        move,fraction=equipped(move,fraction)
        before=set(scene.objects)
        mesh,changes=show.dressed(clan,move,fraction,outfit=outfit,stage=(rig,poser),draw=clan==2 and not move.loop)
        if clan==2 and not move.loop:
            # Reproduce UGloamBody::StepArrow from the two actual hand sockets.
            rest={b.name:b.matrix_local.copy() for b in mesh.parent.data.bones}
            def palm(side):
                bone,at=V.seat(rest,side,(0,0,0))
                return (changes[bone]@at).translation
            string=palm("r")
            direction=(palm("l")-string).normalized()
            arrow=add(bpy.data.objects.new("Arrow",V.prop({},"SM_HeldArrow")))
            arrow.matrix_world=V.frame(direction,Vector((0,0,1)),string+direction*38.5)
        for item in list(scene.objects):
            if item in before or item.parent is not None: continue
            if item.type in ("MESH","ARMATURE"): item.matrix_world=transform@item.matrix_world
        light=bpy.data.lights.new(hero+" rim","AREA")
        light.energy=730000.
        light.color=tone
        light.size=108.
        o=add(bpy.data.objects.new(hero+" rim",light))
        o.location=centre+Vector((16,96,174))
        o.rotation_euler=(centre+Vector((0,0,116))-o.location).to_track_quat("-Z","Y").to_euler()
        bpy.ops.mesh.primitive_cylinder_add(vertices=64,radius=68,depth=3,location=centre-Vector((0,0,1.5)))
        bpy.context.object.data.materials.append(granite)
        bpy.ops.mesh.primitive_torus_add(major_radius=66,minor_radius=.87,major_segments=64,minor_segments=8,location=centre)
        bpy.context.object.data.materials.append(material(hero+" light",tone,.68))
        words(hero.upper(),centre-up*38+facing*205,14.1,alabaster)
        K.say(f"{hero} on {move.name} at {fraction:.2f}")
    K.floor(12000,(.012,.016,.026))
    floor=bpy.context.object
    floor.location.z=-4
    shader=next(n for n in floor.data.materials[0].node_tree.nodes if n.type=="BSDF_PRINCIPLED")
    shader.inputs["Roughness"].default_value=1
    shader.inputs["Specular IOR Level"].default_value=0
    # Header lies in front of the back row at camera-normal orientation.
    mark=Vector((0,(rows-1)*.5*high/y,0))
    words("GLOAMDELVE",mark+up*295+facing*235,39,gold)
    for side in (-1,1):
        bpy.ops.mesh.primitive_cube_add(size=1,location=mark+up*295+facing*235+Vector((326*side,0,0)))
        bar=bpy.context.object
        bar.scale=(329,1,1.3)
        bar.data.materials.append(gold)
        bar.visible_shadow=False
    tag={"stance":"THE VIGIL  /  THE REACH","cast":"FIRST STRIKES","second":"SECOND SKILLS","signature":"SIGNATURE SKILLS"}[style]
    if page is not None: tag=f"HEROES   {start+1:02d} - {start+10:02d}      /      {tag}"
    words(tag,mark+up*256+facing*235,14.2,alabaster)
    width_cm=total*16./9. if page is not None else wide*5
    K.studio((width,round(width*total/width_cm)),samples)
    scene.render.threads=4
    scene.view_settings.exposure=.25
    scene.render.image_settings.file_format="PNG"
    from aurora_render import configure,shoot
    configure(optix)
    shoot(K,out,up*134,0,pitch,6000,ortho=max(width_cm,total))

if __name__=="__main__":
    args=sys.argv[sys.argv.index("--")+1:] if "--" in sys.argv else []
    p=argparse.ArgumentParser()
    p.add_argument("--rows",type=int,default=5,choices=range(1,6))
    p.add_argument("--width",type=int,default=2304)
    p.add_argument("--samples",type=int,default=12)
    p.add_argument("--motion",choices=("stance","cast","second","signature"),default="stance")
    p.add_argument("--out")
    pages=p.add_mutually_exclusive_group()
    pages.add_argument("--page",type=int,choices=range(7))
    pages.add_argument("--pages",type=int,nargs="+",choices=range(1,7))
    p.add_argument("--optix",action="store_true")
    p.add_argument("--skip",action="store_true")
    a=p.parse_args(args)
    target=Path(a.out).resolve() if a.out else Path(K.ROOT)/"Docs"/"ArtSheets"/("VigilHeroes_"+a.motion+".png")
    if a.page is None and not a.pages:
        gallery(a.rows,a.motion,a.width,a.samples,target,optix=a.optix)
    else:
        directory=Path(a.out).resolve() if a.out else Path(K.ROOT)/"Saved"/"aurora_gallery"
        directory.mkdir(parents=True,exist_ok=True)
        for page in a.pages or (range(1,7) if a.page==0 else (a.page,)):
            target=directory/f"Heroes_{page:02d}_{a.motion}.png"
            if a.skip and target.is_file(): continue
            gallery(2,a.motion,a.width,a.samples,target,page=page,optix=a.optix)
