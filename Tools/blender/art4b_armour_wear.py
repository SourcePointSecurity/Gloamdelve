"""How the armour sits on each hero: scale and offset (cm, body space of Blender, left side) per class and kind.

The game has the same table in Source/Gloamdelve/Hero/GloamVisibleGear.cpp (there y is turned round). One place to look at, two to change.
"""
import numpy as np

SHOULDER = 0.45                                                # how much a shoulder piece follows the arm; the rest follows the collar bone

FIT = {
    "Wizard": dict(Head=((1.16, 1.22, 1.10), (0, 2.6, -1.0)), Shoulder=((1.12, 1.12, 1.10), (1.5, 0, 1.5)), Chest=((1.10, 1.24, 1.06), (0, -0.6, 0)), Glove=((1.12, 1.12, 1.05), (0, 0, 0)), Hand=((1.04, 1.04, 1.04), (0, 0, 0)), Boot=((1.22, 1.18, 1.0), (0, 0, 0)),
                   Foot=((1.06, 1.05, 1.06), (0, 0, 0)), Belt=((1.12, 1.24, 1.05), (0, -0.8, 2)), Back=((1.12, 1.02, 1.0), (0, 6.0, 0)), Lantern=((1.30, 1.30, 1.30), (-25.5, -5, 99))),
    "Bellwarden": dict(Head=((1.36, 1.24, 1.28), (0, -0.8, -1.5)), Shoulder=((1.28, 1.26, 1.24), (3.0, 0, 2.0)), Chest=((1.20, 1.26, 1.06), (0, 0.6, 0)), Glove=((1.22, 1.22, 1.05), (0, 0, 0)), Hand=((1.10, 1.10, 1.10), (0, 0, 0)), Boot=((1.29, 1.29, 1.05), (0, 0, 0)),
                       Foot=((1.16, 1.14, 1.12), (0, 0, 0)), Belt=((1.22, 1.32, 1.12), (0, 0, 2)), Back=((1.16, 1.05, 1.02), (0, 14.0, 0)), Lantern=((1.46, 1.46, 1.46), (28.5, -5, 98))),
    "Harrier": dict(Head=((0.96, 1.02, 0.97), (0, 0.6, 0)), Shoulder=((0.95, 0.95, 0.95), (-0.5, 0, 0)), Chest=((0.98, 1.12, 1.0), (0, -0.6, 0)), Glove=((0.98, 0.98, 1.0), (0, 0, 0)), Hand=((1.0, 1.0, 1.0), (0, 0, 0)), Boot=((1.0, 1.0, 1.0), (0, 0, 0)),
                    Foot=((1.0, 1.0, 1.0), (0, 0, 0)), Belt=((0.98, 1.05, 1.0), (0, 0, 0)), Back=((1.0, 1.0, 1.0), (0, 5.0, 0)), Lantern=((1.20, 1.20, 1.20), (-24.0, -4, 98))),
    "Wickblade": dict(Head=((1.0, 1.04, 1.0), (0, 0.4, 0.5)), Shoulder=((0.98, 0.98, 0.98), (0, 0, 0)), Chest=((1.0, 1.14, 1.0), (0, 0, 0)), Glove=((1.0, 1.0, 1.0), (0, 0, 0)), Hand=((1.0, 1.0, 1.0), (0, 0, 0)), Boot=((1.02, 1.02, 1.0), (0, 0, 0)),
                      Foot=((1.0, 1.0, 1.0), (0, 0, 0)), Belt=((1.0, 1.12, 1.0), (0, 0, 0)), Back=((1.02, 1.0, 1.0), (0, 7.0, 0)), Lantern=((1.20, 1.20, 1.20), (-23.0, -4, 98))),
    "Clockwright": dict(Head=((1.20, 1.36, 1.12), (0, 1.2, 1.0)), Shoulder=((1.05, 1.05, 1.05), (1.0, 0, 1.0)), Chest=((1.04, 1.30, 1.02), (0, -2.2, 0)), Glove=((1.08, 1.08, 1.0), (0, 0, 0)), Hand=((1.0, 1.0, 1.0), (0, 0, 0)), Boot=((1.08, 1.08, 1.0), (0, 0, 0)),
                        Foot=((1.05, 1.05, 1.05), (0, 0, 0)), Belt=((1.12, 1.24, 1.05), (0, -1.0, 1)), Back=((1.12, 1.03, 1.0), (0, 6.0, 0)), Lantern=((1.30, 1.30, 1.30), (26.0, -4, 99))),
}
OWN = {}                                                       # (class, piece) or piece: extra (scale, offset)


def fit(who, kind, name=""):
    s, o = FIT[who][kind]
    s, o = np.array(s, float), np.array(o, float)
    for key in ((who, name), name):
        if key in OWN:
            s, o = s * np.array(OWN[key][0]), o + np.array(OWN[key][1])
    return s, o


def between(a, b, pivot, t):
    """The move between two moves of a bone that share a pivot: turned part of the way."""
    from mathutils import Matrix
    A, B = Matrix(a[:3, :3].tolist()).to_quaternion(), Matrix(b[:3, :3].tolist()).to_quaternion()
    R = np.array(A.slerp(B, t).to_matrix())
    p = b[:3, :3] @ pivot + b[:3, 3]                           # where the arm has its root now
    out = np.eye(4)
    out[:3, :3], out[:3, 3] = R, p - R @ pivot
    return out


# The colour of a class for the Cloth of its pieces, and its Linen (linear). The game puts the same on as Tint.
LIVERY = {
    "Wizard": ((0.030, 0.062, 0.090), (0.34, 0.33, 0.29)),
    "Bellwarden": ((0.150, 0.090, 0.036), (0.33, 0.29, 0.22)),
    "Harrier": ((0.060, 0.092, 0.060), (0.35, 0.34, 0.28)),
    "Wickblade": ((0.040, 0.036, 0.042), (0.24, 0.21, 0.18)),
    "Clockwright": ((0.028, 0.110, 0.092), (0.36, 0.31, 0.22)),
}
