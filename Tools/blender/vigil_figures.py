"""Render the live body, gear and stance for the class chooser and satchel.

Uses the same bone/socket transforms and pose evaluation as the in-engine character.
Called by vigil_bodies.py -- --figures.
"""
import math
from pathlib import Path

import bpy
from mathutils import Vector, Matrix
import numpy as np
from vigil_bodies import HEROES, HOLDS, EXPORT, K, P, V, G, LIGHT

W, H = 600, 940
ANGLES = [(-16, 5), (-9, 7), (10, 5), (-14, 8), (12, 6)]


def dressed(i, move=None, fraction=0.32, *, outfit=None, stage=None, draw=False):
    if stage is None:
        rig = K.Rig()
        poser = K.Poser(rig)
    else:
        rig, poser = stage
    if outfit is None:
        hero, weapon, hold = HEROES[i], G.PIECES[i].split()[0], HOLDS[i]
    else:
        hero, weapon, hold = outfit
    from aurora_grips import placement
    clip, hand, shift = hold
    shift, yaw = placement(weapon, i, shift)
    root = Path(K.ART)
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=str(root / f"SK_{hero}.fbx"), automatic_bone_orientation=False)
    things = [o for o in bpy.data.objects if o not in before]
    arm = next(o for o in things if o.type == "ARMATURE")
    mesh = next(o for o in things if o.type == "MESH")
    colour = bpy.data.images.load(str(root / f"T_{hero}_C.png"))
    colour.alpha_mode = "CHANNEL_PACKED"
    bump = bpy.data.images.load(str(root / f"T_{hero}_N.png"))
    bump.colorspace_settings.name = "Non-Color"
    for slot, material in enumerate(mesh.data.materials):
        if material.users>1:
            material=material.copy()
            mesh.data.materials[slot]=material
        V.skin(material, material.name.split(".")[0], colour, bump, mesh.data.uv_layers[0].name)
        # Body materials sample a private atlas. Props share names such as Brass,
        # but their colour comes from a vertex channel and a material swatch.
        material.name = f"Suit_{hero}_{material.name}"
    if move is None:
        move = next(m for m in P.moves(poser) if m.name == "A_" + clip)
        if i in (0, 4):
            # Hold the shaft clear of the robe and present the crest in profile.
            grip = dict(P.STAFF, grip=(42, 24, 104), axis=(0.06, -0.04, 1), look=(3, 1))
            move = K.Move("Show", 3.0, grip, [(0, {})], loop=True)
        if i == 1:
            grip = dict(P.MAUL, grip=(13, 39, 118), axis=(0.71, 0.12, 0.81), haft=(-36,), look=(-3, 0))
            move = K.Move("Show", 3.0, grip, [(0, {})], loop=True)
    changes = P.drape(poser, arm, move, None, 0, move.seconds * fraction)
    rest = {b.name: b.matrix_local.copy() for b in arm.data.bones}
    now = {n: m @ rest[n] for n, m in changes.items()}
    for b in arm.data.bones:
        up = b.parent.name if b.parent else None
        own = (rest[up].inverted() @ rest[b.name]) if up else rest[b.name]
        local = (now[up].inverted() @ now[b.name]) if up else now[b.name]
        arm.pose.bones[b.name].matrix_basis = own.inverted() @ local
    arm.matrix_world = Matrix.Identity(4)
    arm.hide_render = rig.arm.hide_render = True
    weapon = "SM_Held" + weapon
    # FBX may introduce a neutral material with the same name as a slot.
    # Bind every swatch before importing, including basalt, coral and linen.
    for name in G.kc.MATS:
        old = bpy.data.materials.get(name)
        if old and (not old.node_tree or not any(n.type=="VERTEX_COLOR" for n in old.node_tree.nodes)):
            old.name="Imported_"+name
        G.kc.preview_material(name)
    prop = V.prop({}, weapon)
    assert prop is not None, "Missing " + weapon
    for material in prop.materials:
        assert material.node_tree and any(n.type=="VERTEX_COLOR"for n in material.node_tree.nodes), (hero,weapon,material.name)
    for side in ((hand, "l") if i == 3 else (hand,)):
        bone, at = V.seat(rest, side, shift)
        o = bpy.data.objects.new(weapon, prop)
        bpy.context.scene.collection.objects.link(o)
        o.matrix_world = changes[bone] @ at @ Matrix.Rotation(math.radians(yaw), 4, 'Z')
        if draw and i==2:
            from aurora_bows import stretch
            pull, right = V.seat(rest, "r", (0,0,0))
            stretch(o, (changes[pull] @ right).translation, weapon)
    bpy.context.view_layer.update()
    return mesh, changes


def framing(yaw, pitch):
    """Fit the whole silhouette, including extended weapon tips, with a consistent margin."""
    y, p = math.radians(yaw), math.radians(pitch)
    d = Vector((math.sin(y) * math.cos(p), -math.cos(y) * math.cos(p), math.sin(p)))
    q = (-d).to_track_quat("-Z", "Y")
    right, up = q @ Vector((1, 0, 0)), q @ Vector((0, 1, 0))
    projection = np.array([right, up])
    points = []
    deps = bpy.context.evaluated_depsgraph_get()
    for o in bpy.context.scene.objects:
        if o.type != "MESH" or o.hide_render:
            continue
        posed = o.evaluated_get(deps)
        m = np.array(posed.matrix_world)
        verts = K.verts_of(posed.data)
        points.append((verts @ m[:3, :3].T + m[:3, 3]) @ projection.T)
    all_points = np.concatenate(points)
    low, high = np.min(all_points, axis=0), np.max(all_points, axis=0)
    x, y = (high + low) / 2
    width, height = high - low
    assert height > 100 and width < 320, (low, high)
    target = right * float(x) + up * float(y)
    return target, float(max(height, width * H / W) * 1.065)


def light(i, samples=36, *, rim=None):
    K.studio((W, H), samples)
    scene = bpy.context.scene
    scene.render.threads = 4
    scene.render.film_transparent = True
    scene.render.image_settings.file_format = "PNG"
    scene.render.image_settings.color_mode = "RGBA"
    scene.view_settings.exposure = 0.45
    for position, colour, power in [
            ((-135, -185, 224), (1, 0.84, 0.68), 380000),
            ((37, 105, 205), rim or LIGHT[i], 850000)]:
        lamp = bpy.data.lights.new("Rim", "AREA")
        lamp.energy, lamp.color, lamp.size = power, colour, 112
        o = bpy.data.objects.new("Rim", lamp)
        o.location = position
        o.rotation_euler = (Vector((0, 0, 115)) - o.location).to_track_quat("-Z", "Y").to_euler()
        scene.collection.objects.link(o)


def render(heroes):
    for hero in heroes:
        i = HEROES.index(hero)
        dressed(i)
        light(i)
        yaw, pitch = ANGLES[i]
        target, height = framing(yaw, pitch)
        K.shoot(str(EXPORT / f"T_Figure_{hero}.png"), target, yaw, pitch, 1600, ortho=height)
        K.say(f"Figure of {hero} framed at {height:.1f} cm")
    manifest = Path(K.ROOT) / "Saved" / "vigil_hero_figures.txt"
    manifest.write_text("".join(f"T_Figure_{h}\n" for h in HEROES if (EXPORT / f"T_Figure_{h}.png").exists()), encoding="utf-8")
