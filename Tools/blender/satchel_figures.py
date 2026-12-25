"""The hero in the middle of the satchel: the real body of each class, standing calmly, on nothing (alpha).

  python C:/Games/Gloamdelve/Ahead/Tools/low.py --limit 1800 -- "C:/Program Files/Blender Foundation/Blender 5.3/blender.exe" -b --factory-startup -t 6
      --python satchel_figures.py -- Wizard,Harrier out=<folder> [size=600] [samples=96]

The first time with sculpt=1 instead of out=: the kit's sculpts end at the hips, so the bodies are made once more down to the boots, into Art/Figures.

Out: T_Figure_<class>.png, size x size * 47 / 30 (the hole in the ring of slots is 300 x 470). Uses the portrait kit of V6 and its fine sculpts
(GLOAM_PORTRAITS, else C:/Games/Gloamdelve/Ahead/V6/portraits); nothing there is changed.
"""
import math
import os
import sys
import time

sys.dont_write_bytecode = True
KIT = os.environ.get("GLOAM_PORTRAITS", r"C:\Games\Gloamdelve\Ahead\V6\portraits")
WORK = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "Art", "Figures")
sys.path.insert(0, os.path.join(KIT, "Tools"))
SCULPT = "sculpt=1" in sys.argv
if SCULPT:
    import portraits_sculpt as sculpt                          # noqa: E402
else:
    import portraits_shoot as T                                # noqa: E402
import bpy                                                     # noqa: E402
from mathutils import Matrix, Vector                           # noqa: E402

EASY = dict(pel=(0, 0, -2), rcurl=(0.3,), lcurl=(0.3,), grip=(24, 12, 92), left=(-24, 12, 92), spine=(0, 2, 0), look=(-4, 0))


def S(**kw):
    return dict(EASY, **kw)


# high: centimetres from the lower to the upper edge. The boots always stand 14 units over the lower edge, above the two lower slots of the ring; the Wizard is
# taken from a little farther away, so that the staff ends under the two upper ones.
HIGH, YAW, PITCH = 216.0, -16, 2
SHOTS = {
    "Wizard": dict(stance=S(grip=(29, 14, 104), axis=(0.0, 0.0, 1), rcurl=(1,)), hold=["SM_HeldLampstaff"], dye=dict(hood=(0.9, 0.85, 0.9)), side=-1.5, high=236),
    "Bellwarden": dict(stance=S(grip=(28, 22, 112), axis=(0.05, -0.74, 0.67), rcurl=(1,), left=(-30, 22, 98), lcurl=(1,)), hold=["SM_HeldClapperMaul", ("SM_HeldTowerPlate", "l", (9.5, 0, 0))], fill=1.6, side=-1, high=232),
    "Harrier": dict(stance=S(left=(-29, 18, 100), laxis=(0.06, 0.1, 0.98), lcurl=(1,), spine=(3, 2, 0)), hold=["SM_HeldReelBow", "SM_HeldBarbQuiver"], skip=("hair",), groom=dict(hue=(0.21, 0.050, 0.014)), side=4, dye=dict(face=(0.80, 0.76, 0.74))),
    "Wickblade": dict(stance=S(grip=(29, 22, 98), axis=(0.25, 0.72, 0.5), rcurl=(1,), left=(-29, 20, 92), laxis=(-0.25, 0.72, 0.5), lcurl=(1,), spine=(5, 3, 0)), hold=[("SM_HeldWickKnives", "r"), ("SM_HeldWickKnives", "l")], fill=1.4, side=2),
    "Clockwright": dict(stance=S(grip=(29, 16, 96), axis=(0.15, 0.2, 1), rcurl=(1,)), hold=["SM_HeldWindingKey", "SM_HeldGearCase"], comb="back"),
}


def light(at, right, up, ahead, q):
    """The lamp of the portraits, moved back so that it reaches from the boots to the hair."""
    here = lambda x, y, z: Vector(at) + right * x + ahead * y + up * z
    k = q.get("key", 1.0)
    T.lamp(here(150, -230, 130), here(0, 0, 10), 900000 * k, (1.0, 0.70, 0.44), 60)
    T.lamp(here(-230, -190, 20), here(0, 0, -10), 420000 * q.get("fill", 1.0), (0.42, 0.62, 0.95), 200)
    T.lamp(here(-170, 180, 110), at, 700000 * q.get("rim", 1.0), T.COOL, 60)
    T.lamp(here(150, 210, 60), at, 420000 * q.get("rim", 1.0), (1.0, 0.50, 0.20), 50)


def make(name, size, samples):
    q = SHOTS[name]
    T.fresh()
    body = T.Body("SK_" + name)
    body.pose(q["stance"], "Talk", q.get("more"))
    body.rig.arm.hide_render = True
    body.show(skip=q.get("skip", ()), glow=q.get("glow", 0.8), dye=q.get("dye"), swap=q.get("swap"), comb=q.get("comb"), groom=q.get("groom"))
    for h in q.get("hold", ()):
        T.held(body, *((h,) if isinstance(h, str) else h))
    y = math.radians(q.get("yaw", YAW))
    right = Vector((math.cos(y), math.sin(y), 0))
    high = q.get("high", HIGH)
    at = Vector((0, 0, high * (0.5 - 14 / 470))) + right * q.get("side", 0.0)
    r, u, a = T.camera(at, q.get("yaw", YAW), PITCH, high, lens=110.0, size=(size, size * 47 // 30), samples=samples)
    bpy.context.scene.camera.data.dof.use_dof = False
    s = bpy.context.scene.render
    s.film_transparent, s.image_settings.color_mode = True, "RGBA"
    light(at, r, u, a, q)
    return s


def whole(names):
    """Whole bodies. Only the face stays as fine as in a portrait: a dot of this picture is a quarter of a centimetre."""
    import numpy as np
    K = sculpt.K

    def init(self, lo, hi, h=0.6):
        known = sculpt.MADE.get((tuple(np.round(np.array(lo, float), 3)), round(float(h), 6)))
        if known is not None:
            sculpt.old_init(self, lo, hi, h)
            self.n = known.copy()
            self.f = np.full(self.n, self.FAR, np.float32)
            return
        lo, hi = np.array(lo, float), np.array(hi, float)
        wide = float((hi - lo).max())
        fine = max(h * (0.5 if wide < 38 else 0.75), (float(np.prod(hi - lo)) / 22e6) ** (1 / 3), 0.09)
        sculpt.old_init(self, lo, hi, fine)
        sculpt.MADE[(tuple(np.round(self.lo.astype(float), 3)), round(float(self.h), 6))] = self.n

    K.Clay.__init__ = init
    sculpt.LOW, sculpt.WORK = -999.0, WORK
    sys.argv = ["--", ",".join("SK_" + n for n in names), "again"]
    sculpt.main()


def main():
    words = sys.argv[sys.argv.index("--") + 1:]
    opt = dict(w.split("=", 1) for w in words[1:] if "=" in w)
    if SCULPT:
        return whole(words[0].split(","))
    T.WORK = WORK
    out = opt["out"]
    os.makedirs(out, exist_ok=True)
    for name in words[0].split(","):
        began = time.time()
        s = make(name, int(opt.get("size", 600)), int(opt.get("samples", 96)))
        s.image_settings.file_format, s.image_settings.color_mode, s.image_settings.color_depth = "PNG", "RGBA", "8"
        s.filepath = os.path.join(out, "T_Figure_%s.png" % name)
        bpy.ops.render.render(write_still=True)
        print("GLOAM figure %s %.0f s" % (name, time.time() - began), flush=True)


if __name__ == "__main__":
    main()
