"""Measures the five hero bodies for the armour of round four and keeps them, at rest and in some poses, for the fitting pictures.

blender ... art4b_armour_fit.py -- <folder with SK_*.fbx, T_*_C.png and clips> <folder for the results>
"""
import json
import os
import sys

import bpy
import numpy as np

SRC, OUT = sys.argv[sys.argv.index("--") + 1:][:2]
CLIPS = {"Wizard": "A_Staff_Stance", "Bellwarden": "A_Maul_Stance", "Harrier": "A_Bow_Stance", "Wickblade": "A_Knife_Stance", "Clockwright": "A_Key_Stance"}


def clip_pose(name, share):
    before = set(bpy.data.objects)
    bpy.ops.import_scene.fbx(filepath=os.path.join(SRC, name + ".fbx"), automatic_bone_orientation=False)
    new = [o for o in bpy.data.objects if o not in before]
    arm = next(o for o in new if o.type == "ARMATURE")
    lo, hi = arm.animation_data.action.frame_range
    bpy.context.scene.frame_set(int(lo + (hi - lo) * share))
    bpy.context.view_layer.update()
    rest = {b.name: b.matrix_local.copy() for b in arm.data.bones}
    out = {b.name: b.matrix.copy() @ rest[b.name].inverted() for b in arm.pose.bones}     # moves rest space to the posed one
    for o in new:
        bpy.data.objects.remove(o)
    return out


def main():
    os.makedirs(OUT, exist_ok=True)
    facts = {}
    for who, stance in CLIPS.items():
        bpy.ops.wm.read_factory_settings(use_empty=True)
        s = bpy.context.scene
        s.unit_settings.system, s.unit_settings.scale_length = "METRIC", 0.01
        bpy.ops.import_scene.fbx(filepath=os.path.join(SRC, "SK_%s.fbx" % who), automatic_bone_orientation=False)
        arm, mesh = next(o for o in bpy.data.objects if o.type == "ARMATURE"), next(o for o in bpy.data.objects if o.type == "MESH")
        me = mesh.data
        n = len(me.vertices)
        V = np.empty(n * 3, np.float32)
        me.vertices.foreach_get("co", V)
        V = V.reshape(-1, 3)
        me.calc_loop_triangles()
        T = np.empty(len(me.loop_triangles) * 3, np.int32)
        me.loop_triangles.foreach_get("vertices", T)
        L = np.empty(len(me.loop_triangles) * 3, np.int32)
        me.loop_triangles.foreach_get("loops", L)
        M = np.empty(len(me.loop_triangles), np.int32)
        me.loop_triangles.foreach_get("material_index", M)
        uv = np.empty(len(me.loops) * 2, np.float32)
        me.uv_layers[0].data.foreach_get("uv", uv)
        uv = uv.reshape(-1, 2)[L]
        rest = {b.name: np.array(b.matrix_local) for b in arm.data.bones}
        parent = {b.name: b.parent.name if b.parent else None for b in arm.data.bones}
        names = [g.name for g in mesh.vertex_groups]
        W = np.zeros((n, len(names)), np.float32)
        for v in me.vertices:
            for g in v.groups:
                W[v.index, g.group] = g.weight
        W /= np.maximum(W.sum(1, keepdims=True), 1e-6)
        sets = {"V_rest": V}
        moves = {}
        for tag, clip, share in (("stance", stance, 0.3), ("jog", "MF_Unarmed_Jog_Fwd", 0.25), ("up", "A_Staff_CastUp" if who != "Bellwarden" else "A_Maul_Slam", 0.42)):
            G = {k: np.array(m) for k, m in clip_pose(clip, share).items()}

            def of(b):                                       # cloth bones follow the next standard one
                while b not in G:
                    b = parent[b]
                return G[b]
            H = np.concatenate([V, np.ones((n, 1), np.float32)], 1)
            P = np.zeros((n, 3), np.float32)
            for j, name in enumerate(names):
                hit = W[:, j] > 0
                if hit.any():
                    P[hit] += (H[hit] @ of(name).T[:, :3]) * W[hit, j:j + 1]
            sets["V_" + tag] = P
            moves[tag] = {k: m.tolist() for k, m in G.items() if not any(w in k for w in ("index", "middle", "ring", "pinky", "thumb", "ik_"))}
        np.savez_compressed(os.path.join(OUT, "body_%s.npz" % who), T=T.reshape(-1, 3), M=M, uv=uv.astype(np.float32), **sets)
        facts[who] = dict(slots=[m.name.split(".")[0] for m in me.materials], joints={k: [round(float(x), 3) for x in m[:3, 3]] for k, m in rest.items()}, moves=moves,
                          rest={k: m.tolist() for k, m in rest.items()})
        main_bone = np.array(names)[W.argmax(1)]
        for part, bones in dict(head=("head",), chest=("spine_03", "spine_04", "spine_05"), pelvis=("pelvis", "spine_01", "spine_02"), upperarm_l=("upperarm_l", "upperarm_twist_01_l", "upperarm_twist_02_l", "clavicle_l"),
                                lowerarm_l=("lowerarm_l", "lowerarm_twist_01_l", "lowerarm_twist_02_l"), calf_l=("calf_l", "calf_twist_01_l", "calf_twist_02_l"), foot_l=("foot_l", "ball_l")).items():
            hit = np.isin(main_bone, bones)
            if hit.any():
                print("FIT %-11s %-10s lo %s hi %s" % (who, part, np.round(V[hit].min(0), 1), np.round(V[hit].max(0), 1)), flush=True)
        # Widths by height, as the game's camera will see them
        for z in range(82, 194, 6):
            q = V[(np.abs(V[:, 2] - z) < 2) & (np.abs(V[:, 0]) < (24 if z < 150 else 30))]
            if len(q):
                print("ROW %-11s z %3d x %5.1f %5.1f y %5.1f %5.1f" % (who, z, q[:, 0].min(), q[:, 0].max(), q[:, 1].min(), q[:, 1].max()))
    with open(os.path.join(OUT, "bodies.json"), "w") as f:
        json.dump(facts, f)
    J = facts["Wizard"]["joints"]
    for k in ("pelvis", "spine_01", "spine_02", "spine_03", "spine_04", "spine_05", "neck_01", "neck_02", "head", "clavicle_l", "upperarm_l", "lowerarm_l", "hand_l", "middle_01_l", "index_01_l", "pinky_01_l", "thigh_l", "calf_l", "foot_l", "ball_l", "upperarm_r", "calf_r"):
        print("JOINT", k, J[k])


main()
