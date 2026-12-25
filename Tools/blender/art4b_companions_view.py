"""Round four, second half: the exported companions together, read back from their FBX files, in a pose and with their things in their hands.

  python Tools\\blender_gate.py -- --python Tools\\blender\\art4b_companions_view.py -- <picture.png>,<yaw>,<pitch> [more of them] [light] [zoom=1] [people|all]
  ... -- rest=<folder> SK_Wenna,SK_Isolt,SK_Corvin

This is also the test of what was written: bones, slots, sheets and joints all come from Art\\Export5\\Companions.
"""
import os
import sys

sys.dont_write_bytecode = True
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from art4b_companions_animals import *                        # noqa: E402,F401,F403
from art4b_companions_animals import GRIPS, RIGS, assemble, bounds_of   # noqa: E402
from art4b_companions_kit import HOME, H, K, fetch           # noqa: E402
import bpy                                                    # noqa: E402

K.ART, K.WORK = HOME, os.path.join(HOME, "Work")
import make_people as P                                       # noqa: E402
import people3_view as V                                      # noqa: E402

K.ART, K.WORK = HOME, os.path.join(HOME, "Work")


def rest(folder, names):
    """Each named body alone in its rest pose, from the exported file: front, back, the game's camera, face."""
    import types
    from art4b_companions_people import look
    for name in names:
        bpy.ops.wm.read_factory_settings(use_empty=True)
        bpy.ops.import_scene.fbx(filepath=os.path.join(HOME, name + ".fbx"), automatic_bone_orientation=False)
        mesh = next(o for o in bpy.data.objects if o.type == "MESH")
        next(o for o in bpy.data.objects if o.type == "ARMATURE").scale = (1, 1, 1)    # Blender reads centimetres as metres
        bpy.context.view_layer.update()
        print("SIZE", [round(v, 1) for v in (mesh.matrix_world.to_3x3() @ mesh.dimensions)], [round(v, 4) for v in mesh.matrix_world.to_scale()], flush=True)
        colour = bpy.data.images.load(os.path.join(HOME, "T_%s_C.png" % name[3:]))
        colour.alpha_mode = "CHANNEL_PACKED"
        bump = bpy.data.images.load(os.path.join(HOME, "T_%s_N.png" % name[3:]))
        bump.colorspace_settings.name = "Non-Color"
        for m in mesh.data.materials:
            V.skin(m, m.name.split(".")[0], colour, bump, mesh.data.uv_layers[0].name)
        mesh.data.calc_loop_triangles()
        print("READ", name, len(mesh.data.loop_triangles), "triangles", [m.name for m in mesh.data.materials], flush=True)
        look(types.SimpleNamespace(name=name), folder)


def main():
    words = sys.argv[sys.argv.index("--") + 1:]
    if words[0].startswith("rest="):
        return rest(words[0][5:], words[1].split(","))
    light, everyone = "light" in words, "people" not in words
    known = {}

    def prop(props, name):
        if name not in known:
            o = fetch(name, light)
            known[name] = o.data
            bpy.data.objects.remove(o)
        return known[name]
    V.prop = prop
    if not os.path.isfile(os.path.join(P.K.WORK if hasattr(P, "K") else K.WORK, "MM_Idle.fbx")):
        K.Poser.read = lambda self, clip, most=9999: [{} for _ in range(91)]       # no idle clip in this copy: the stance is built on the rest pose
        print("NOTE no MM_Idle, stances stand on the rest pose", flush=True)
    cover = V.skin

    def own(m, *rest_):                                       # else preview("Brass") would hand the body's sheet to a lantern
        cover(m, *rest_)
        m.name = "body_" + m.name
    V.skin = own
    end = "" if light else "_HD"
    for name, g in GRIPS.items():
        V.HELD[name] = ("l" if g["hand"] == "left" else "r", tuple(g["shift"]))
    for who, things in dict(SK_Wenna=["SM_WennaDoor", "SM_WennaKnocker"], SK_Isolt=["SM_IsoltHarpoon"], SK_Corvin=["SM_CorvinPole"]).items():
        V.CARRIED[who + end] = things
    floor = K.floor

    def with_animals(size):
        floor(size)
        for who, at, turn in (("Biscuit", (-300, -30, 0), -60), ("Nan", (325, -10, 0), -120)):
            shapes = {n: fetch(n, light) for n in {j[4] for j in RIGS[who]()}}
            objs = assemble(who, shapes, at, turn)
            for o in shapes.values():
                bpy.data.objects.remove(o)
            print("BODY", who, len(objs), "parts", flush=True)
    if everyone:
        K.floor = with_animals
    shots = ["SK_Wenna%s:Shield_Stance@0.4" % end, "SK_Isolt%s:Spear_Stance@0.8" % end, "SK_Corvin%s:Staff_Stance@1.2" % end]
    views = [w.split(",") for w in words if w.count(",") == 2]
    for picture in views:                                     # view() empties the scene each time
        known.clear()
        V.view(picture + [w for w in words if w.startswith("zoom=")] + ["folder=" + HOME] + shots, P.drape, P.moves)
    print("GLOAM view done", flush=True)


if __name__ == "__main__":
    main()
