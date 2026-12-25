"""Pictures of any body in any clip, clothes swinging, things in the hands: what the game will show, without Unreal.

  blender ... make_people.py -- view <picture.png> <yaw> <pitch> [folder=<where the drafts are>] [zoom=1] SK_X:Clip@0.45 SK_X:Stance@1.3:MF_Unarmed_Jog_Fwd:348 ...
Eight figures to a row. A body is looked for in the folder first, then in Art/Bodies.
"""
import math
import os

import bpy
from mathutils import Matrix, Vector

import kit_common as kc
import kit_people as K

# mesh: where it sits, shift. The same numbers as HeldRows in Hero/GloamBody.cpp.
HELD = {
    "SM_HeldLampstaff": ("r", (0, 0, 8)), "SM_HeldClapperMaul": ("r", (0, 0, 28)), "SM_DiverHarpoon": ("r", (0, 0, 26)), "SM_UsherMaul": ("r", (0, 0, 18)),
    "SM_CantorReed": ("r", (0, 0, 14)), "SM_ChimeBell": ("r", (0, 0, -5)), "SM_HeldReelBow": ("l", (-9, 0, 0)), "SM_HeldBarbQuiver": ("back", (17, 0, 2)),
    "SM_HeldWickKnives": ("r", (0, 0, 20)), "SM_HeldHookKnives": ("r", (0, 0, 18)), "SM_HeldGlassStilettos": ("r", (0, 0, 23)),
    "SM_HeldWindingKey": ("r", (0, 0, 14)), "SM_HeldSpringHammer": ("r", (0, 0, 21)), "SM_HeldRivetGun": ("r", (12.5, 0, 8)),
    "SM_BailiffDoor": ("l", (9.5, 0, 0)), "SM_BailiffClub": ("r", (0, 0, 23)), "SM_PriestCrook": ("r", (0, 0, 14)), "SM_ChoirBaton": ("r", (0, 0, 32)),
    "SM_OrlaGlass": ("r", (0, 0, 0)), "SM_BramHammer": ("r", (0, 0, 15)), "SM_PellLoupe": ("r", (0, 0, 9)), "SM_MarrowHook": ("r", (0, 0, 16)),
    "SM_TobitMug": ("r", (9, 0, 0)), "SM_HeldArrow": ("arrow", (31, 0, 0)), "SM_RunnerBarrel": ("chest", (0, 0, 0)),
    "SM_HeldGearCase": ("pack", (0, 0, 0)), "SM_HeldToolRoll": ("hipback", (0, 0, 0)), "SM_HeldSnuffLamp": ("hip", (0, 0, 0)), "SM_HeldThrowingBelt": ("breast", (0, 0, 0)),
    "SM_HeldTideGlobe": ("palm", (2, 14, 2))}
PAIRS = ("SM_HeldWickKnives", "SM_HeldHookKnives", "SM_HeldGlassStilettos")
CARRIED = dict(
    SK_Wizard=["SM_HeldLampstaff"], SK_Bellwarden=["SM_HeldClapperMaul"], SK_Harrier=["SM_HeldReelBow", "SM_HeldBarbQuiver"], SK_Diver=["SM_DiverHarpoon"],
    SK_Cantor=["SM_CantorReed"], SK_Usher=["SM_UsherMaul"], SK_Chime=["SM_ChimeBell"], SK_Lampwright=[],
    SK_Wickblade=["SM_HeldWickKnives", "SM_HeldSnuffLamp"], SK_Clockwright=["SM_HeldWindingKey", "SM_HeldGearCase"],
    SK_Bailiff=["SM_BailiffClub", "SM_BailiffDoor"], SK_Priest=["SM_PriestCrook"], SK_Runner=["SM_RunnerBarrel"], SK_Choirmaster=["SM_ChoirBaton"],
    SK_Orla=["SM_OrlaGlass"], SK_Bram=["SM_BramHammer"], SK_Pell=["SM_PellLoupe"], SK_Marrow=["SM_MarrowHook"], SK_Tobit=["SM_TobitMug"])


PLACES = dict(breast=("spine_04", (0, -1, 0), (0, -15.0, 134.0)), hip=("pelvis", (-1, -0.3, 0), (-22.5, -5.0, 82.0)), hipback=("pelvis", (0, 1, 0), (0, 19.0, 104.0)),
              pack=("spine_04", (0, 1, 0), (0, 22.0, 130.0)), chest=("spine_05", (0, -1, 0), (0, -31.0, 114.0)))


def frame(ahead, up, at):
    return Matrix.Translation(at) @ K.upright(ahead, up).to_4x4()


def seat(rest, where, shift):
    """Bone and rest place, in Blender's axes (Unreal's y turned round)."""
    shift = Vector((shift[0], -shift[1], shift[2]))
    at = lambda n: rest[n].translation
    if where in ("r", "l", "palm", "arrow"):
        s = "_r" if where in ("r", "arrow") else "_l"
        wrist = at("hand" + s)
        f = (at("middle_01" + s) - wrist).normalized()
        a = at("index_01" + s) - at("pinky_01" + s)
        a = (a - f * a.dot(f)).normalized()
        n = f.cross(a)
        if n.dot(at("middle_03" + s) - at("middle_01" + s)) < 0:
            n = -n
        M = frame(f, a, wrist + f * 8.2 + n * 2.6)
        if where == "palm":
            M = Matrix.Translation(f * shift.x + n * abs(shift.y) + a * shift.z) @ M
            shift = Vector()
        return "hand" + s, M @ Matrix.Translation(shift)
    if where == "back":
        return "spine_04", frame(Vector((0, 1, 0)), Vector((-0.42, 0, 1)), at("spine_04")) @ Matrix.Translation(shift)
    bone, ahead, at = PLACES[where]                          # the same places stand in GloamBody.cpp, with y turned round
    return bone, frame(Vector(ahead), Vector((0, 0, 1)), Vector(at)) @ Matrix.Translation(shift)


def view(args, drape, moves):
    picture, yaw, pitch = args[0], float(args[1]), float(args[2])
    folder, zoom, shots, bare = None, 1.0, [], False
    for a in args[3:]:
        if a.startswith("folder="):
            folder = a[7:]
        elif a.startswith("zoom="):
            zoom = float(a[5:])
        elif a == "bare":
            bare = True
        else:
            shots.append(a.split(":"))
    data = []
    bpy.ops.wm.read_factory_settings(use_empty=True)
    rig = K.Rig()
    poser = K.Poser(rig)
    table = {m.name[2:]: m for m in moves(poser)}
    known, props = {}, {}
    per = 8 if len(shots) > 6 else max(len(shots), 1)
    wide, deep = 190.0, 0.0
    y0, p0 = math.radians(yaw), math.radians(pitch)
    right = Vector((math.cos(y0), math.sin(y0), 0))
    back = Vector((-math.sin(y0), math.cos(y0), 0))           # away from the camera
    tall = 205 * math.cos(p0) + 110 * math.sin(p0)            # what a figure takes up of the picture, upwards
    deep = tall / max(math.sin(p0), 0.2)
    for i, shot in enumerate(shots):
        body = shot[0]
        if body not in known:
            home = folder if folder and os.path.isfile(os.path.join(folder, body + ".fbx")) else K.ART
            before = set(bpy.data.objects)
            bpy.ops.import_scene.fbx(filepath=os.path.join(home, body + ".fbx"), automatic_bone_orientation=False)
            new = [o for o in bpy.data.objects if o not in before]
            arm, mesh = next(o for o in new if o.type == "ARMATURE"), next(o for o in new if o.type == "MESH")
            colour = bpy.data.images.load(os.path.join(home, "T_%s_C.png" % body[3:]))
            colour.alpha_mode = "CHANNEL_PACKED"
            bump = bpy.data.images.load(os.path.join(home, "T_%s_N.png" % body[3:]))
            bump.colorspace_settings.name = "Non-Color"
            for m in mesh.data.materials:
                skin(m, m.name.split(".")[0], colour, bump, mesh.data.uv_layers[0].name)
            known[body] = (arm, mesh)
        arm0, mesh0 = known[body]
        arm = arm0.copy()
        arm.data = arm0.data
        mesh = mesh0.copy()
        for o in (arm, mesh):
            bpy.context.scene.collection.objects.link(o)
        mesh.parent = arm
        for m in mesh.modifiers:
            if m.type == "ARMATURE":
                m.object = arm
        clip, when = shot[1].split("@")
        walk, speed = (shot[2], float(shot[3])) if len(shot) > 3 else (None, 0.0)
        G = drape(poser, arm0, table[clip], walk, speed, float(when))
        rest = {b.name: b.matrix_local.copy() for b in arm0.data.bones}
        now = {n: M @ rest[n] for n, M in G.items()}
        for b in arm0.data.bones:
            up = b.parent.name if b.parent else None
            own = (rest[up].inverted() @ rest[b.name]) if up else rest[b.name]
            local = (now[up].inverted() @ now[b.name]) if up else now[b.name]
            arm.pose.bones[b.name].matrix_basis = own.inverted() @ local
        place = Matrix.Translation(right * ((i % per) - (per - 1) / 2) * wide * (0.62 if bare else 1) - back * (i // per) * deep)
        arm.matrix_world = place
        for name in ([] if bare else CARRIED.get(body, []) + (["SM_HeldArrow"] if clip.startswith("Bow_Shoot") and float(when) < 0.41 * table[clip].seconds else [])):
            where, shift = HELD[name]
            for side in ((where, "l") if name in PAIRS else (where,)):
                shape = prop(props, name)
                if shape is None:
                    continue
                bone, at = seat(rest, side, shift)
                o = bpy.data.objects.new(name, shape)
                bpy.context.scene.collection.objects.link(o)
                o.matrix_world = place @ G[bone] @ at
    for arm, mesh in known.values():
        arm.hide_render = mesh.hide_render = True
    rows = (len(shots) + per - 1) // per
    width = per * wide * (0.62 if bare else 1)
    if bare:
        tall = 70.0
        rows = 1
    px = min(1.55, 2000 / width, 1900 / (rows * tall)) if not bare else min(6.0, 2000 / width)
    K.studio((int(width * px), int(rows * tall * px)), 12)
    K.floor(9000)
    d = Vector((math.sin(y0) * math.cos(p0), -math.cos(y0) * math.cos(p0), math.sin(p0)))
    target = Vector((0, 0, 168 if bare else 88)) - back * (rows - 1) / 2 * deep
    cam = bpy.context.scene.camera
    cam.location = target + d * 4000
    cam.rotation_euler = (-d).to_track_quat("-Z", "Y").to_euler()
    cam.data.type = "ORTHO"
    cam.data.clip_end = 20000
    s = bpy.context.scene.render
    cam.data.ortho_scale = max(width, rows * tall) / zoom
    s.filepath = picture
    bpy.ops.render.render(write_still=True)
    K.say("picture " + picture)


def skin(m, slot, colour, bump, uv):
    tint, rough, metal, glow = K.SLOTS[slot]
    m.use_nodes = True
    nt = m.node_tree
    nt.nodes.clear()
    out, bsdf = nt.nodes.new("ShaderNodeOutputMaterial"), nt.nodes.new("ShaderNodeBsdfPrincipled")
    nt.links.new(bsdf.outputs[0], out.inputs[0])
    c, n, nm, sep, flip, com = (nt.nodes.new(k) for k in ("ShaderNodeTexImage", "ShaderNodeTexImage", "ShaderNodeNormalMap", "ShaderNodeSeparateColor", "ShaderNodeMath", "ShaderNodeCombineColor"))
    c.image, n.image, nm.uv_map = colour, bump, uv
    flip.operation = "SUBTRACT"
    flip.inputs[0].default_value = 1.0
    r = nt.nodes.new("ShaderNodeMath")
    r.operation = "MULTIPLY"
    r.inputs[1].default_value = rough * 2
    L = nt.links.new
    L(c.outputs["Color"], bsdf.inputs["Base Color"])
    L(c.outputs["Alpha"], r.inputs[0])
    L(r.outputs[0], bsdf.inputs["Roughness"])
    L(n.outputs["Color"], sep.inputs[0])
    L(sep.outputs[0], com.inputs[0])
    L(sep.outputs[1], flip.inputs[1])
    L(flip.outputs[0], com.inputs[1])
    L(sep.outputs[2], com.inputs[2])
    L(com.outputs[0], nm.inputs["Color"])
    L(nm.outputs["Normal"], bsdf.inputs["Normal"])
    bsdf.inputs["Metallic"].default_value = metal
    if glow:
        L(c.outputs["Color"], bsdf.inputs["Emission Color"])
        bsdf.inputs["Emission Strength"].default_value = glow


def prop(props, name):
    if name in props:
        return props[name]
    path = os.path.join(kc.ROOT, "Art", "Export", name + ".fbx")
    props[name] = None
    if os.path.isfile(path):
        before = set(bpy.data.objects)
        bpy.ops.import_scene.fbx(filepath=path)
        new = [o for o in bpy.data.objects if o not in before]
        mesh = next(o for o in new if o.type == "MESH")
        me = mesh.data
        me.transform(mesh.matrix_world)
        for i, m in enumerate(me.materials):
            me.materials[i] = kc.preview_material(m.name.split(".")[0])
        for o in new:
            bpy.data.objects.remove(o)
        props[name] = me
    return props[name]
