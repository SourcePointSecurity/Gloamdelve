"""GLOAMDELVE town foes: names, joints and pivots of Tin Warden, Shutterback and Wax Dancers. Plain data, no Blender needed.

Everything here is in Unreal's axes: centimetres, +X forward, +Y to the right, +Z up; turns are FRotator (pitch, yaw, roll).
Every mesh is drawn so that its pivot IS the joint: AddPart needs no Seated(). Parts of a pair are drawn for the right side (+Y);
the left one is the same mesh with bMirrorY = true.
  python Tools\\blender\\art4b_town_foes_rig.py      writes the section "town-foes" of Docs/ART_V4B.md and puppets_town_foes.json
"""
import json
import os
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
OUT = os.path.join(ROOT, "Art", "Export5", "TownFoes")
MANIFEST = os.path.join(OUT, "manifest_town_foes.json")
V = ("A", "B", "C")

# joint, parent, offset, rest turn, remark. {v} in a mesh name is the variant letter.
FOES = {
    "TinWarden": dict(
        title="Tin Warden", height=198, radius=40,
        looks={"A": "bottle green tin, custodian's dome with a comb, truncheon", "B": "cream and dark red, square carriage lantern under a peaked roof, wooden rattle", "C": "rust and brass, tall crooked stovepipe with a rain cap, lamplighter's hook"},
        gait="SetGait(EGloamGait::Walk, 150.f, Row.Speed); Style.StepHeight = 17; Style.FootWeight = 0.35; Style.Breath = 0.5; Style.ArmRaise = 0.75; Style.Loose = 0.7; Style.HeadYaw = 75",
        joints=[
            ("Body", None, (0, 0, 92), (0, 0, 0), "waist"),
            ("Head", "Body", (2, 0, 62), (0, 0, 0), "top of the neck"),
            ("Lamp", "Head", (22, 0, 17), (0, 0, 0), "no mesh: middle of the lens. Put the spot light and the cone on the floor here; it looks along +X"),
            ("ArmL", "Body", (0, -26, 47), (5, 0, 7), "shoulder"),
            ("ArmR", "Body", (0, 26, 47), (5, 0, -7), "shoulder"),
            ("Baton", "ArmR", (10, 0, -63), (18, 0, 0), "palm; the thing points along +X"),
            ("LegL", "Body", (0, -10.5, -6), (8, 0, 0), "hip, under the coat"),
            ("LegR", "Body", (0, 10.5, -6), (8, 0, 0), ""),
            ("KneeL", "LegL", (0, 0, -41), (-16, 0, 0), ""),
            ("KneeR", "LegR", (0, 0, -41), (-16, 0, 0), ""),
            ("FootL", "KneeL", (0, 0, -37), (8, 0, 0), "ankle, 8 above the floor"),
            ("FootR", "KneeR", (0, 0, -37), (8, 0, 0), ""),
            ("HangTailL", "Body", (-12, -8, -8), (0, 0, 0), "coat tail; the default spring is right"),
            ("HangTailR", "Body", (-12, 8, -8), (0, 0, 0), ""),
            ("HangWhistle", "Body", (18, -9, 36), (0, 0, 0), "whistle on its chain; AddSpring(tip (0,0,-20), 90, 5, 4)"),
            ("SpinKey", "Body", (-18, 0, 26), (82, 0, 0), "winding key; turns by itself (role Spin) about its shaft"),
        ],
        parts=[
            ("Body", "SM_WardenTorso_{v}", False), ("Head", "SM_WardenHead_{v}", False), ("Head", "SM_WardenLens", False),
            ("ArmL", "SM_WardenArm_{v}", True), ("ArmR", "SM_WardenArm_{v}", False), ("Baton", "SM_WardenBaton_{v}", False),
            ("LegL", "SM_WardenThigh", True), ("LegR", "SM_WardenThigh", False), ("KneeL", "SM_WardenShin", True), ("KneeR", "SM_WardenShin", False),
            ("FootL", "SM_WardenBoot", True), ("FootR", "SM_WardenBoot", False),
            ("HangTailL", "SM_WardenTail_{v}", True), ("HangTailR", "SM_WardenTail_{v}", False),
            ("HangWhistle", "SM_WardenWhistle", False), ("SpinKey", "SM_WardenKey", False),
        ],
        notes=[
            "The lens is a mesh of its own (slot Amber) so that code can dim it on the round, brighten it on seeing you and put it out on a stagger, without touching the rest.",
            "Winding up after the dash: turn SpinKey faster by hand, or play Motes at it. Head, baton and coat may be mixed freely: 3 torsos (with arms and tails of the same letter) x 3 heads x 3 batons.",
            "Collapse with Loose 0.7: it falls apart into cans.",
        ]),
    "Shutterback": dict(
        title="Shutterback", height=172, radius=66,
        shift={"Peep": {"B": (63, 0, 37)}},
        looks={"A": "a front door: steep slate gable, cream walls, dark green louvred shutters, step and lantern", "B": "a pile of hat boxes with ribbons; two flaps with thumb holes in the largest box", "C": "a narrow hat shop: round zinc roof, striped awning, dark wooden folding doors"},
        gait="SetGait(EGloamGait::Walk, 130.f, Row.Speed); Style.StepHeight = 12; Style.FootWeight = 0.8; Style.Breath = 1.6; Style.Twist = 0.2; Style.HeadYaw = 35; Style.JawOpen = 34; Style.Loose = 0.05",
        joints=[
            ("Body", None, (0, 0, 62), (0, 0, 0), "middle of the beast"),
            ("House", "Body", (-6, 0, -36), (0, 0, 0), "middle of the house's floor. Role Still: may be tilted by its owner"),
            ("ShutterL", "House", (56, -31, 5), (0, -150, 0), "hinge. Yaw -150 open, 0 shut"),
            ("ShutterR", "House", (56, 31, 5), (0, 150, 0), "hinge. Yaw 150 open, 0 shut"),
            ("Peep", "House", (56, 0, 37), (0, 0, 0), "eyes for the shut house only: hide it when open. For look B at x 63"),
            ("BackDoor", "House", (-56, 19, 7), (0, -48, 0), "hinge. Never shuts: yaw between -30 and -75, let it flap"),
            ("Neck", "Body", (50, 0, -4), (0, 0, 0), "role Still. Open x 50, shut x -14 (the head goes in behind the shutters)"),
            ("Head", "Neck", (0, 0, 0), (0, 0, 0), ""),
            ("Jaw", "Head", (4, 0, -9), (0, 0, 0), ""),
            ("Leg1", "Body", (30, -36, -14), (-14, 0, 0), "front left"),
            ("Knee1", "Leg1", (0, 0, -26), (24, 0, 0), ""),
            ("Leg2", "Body", (30, 36, -14), (-14, 0, 0), "front right"),
            ("Knee2", "Leg2", (0, 0, -26), (24, 0, 0), ""),
            ("Leg3", "Body", (-36, 36, -12), (26, 0, 0), "back right"),
            ("Knee3", "Leg3", (0, 0, -28), (-40, 0, 0), ""),
            ("Leg4", "Body", (-36, -36, -12), (26, 0, 0), "back left"),
            ("Knee4", "Leg4", (0, 0, -28), (-40, 0, 0), ""),
            ("Tail1", "Body", (-54, 0, -4), (12, 0, 0), "hangs out of the back door: a bell pull"),
        ],
        parts=[
            ("Body", "SM_ShutterBody", False), ("House", "SM_ShutterHouse_{v}", False), ("ShutterL", "SM_ShutterLeaf_{v}", True), ("ShutterR", "SM_ShutterLeaf_{v}", False),
            ("BackDoor", "SM_ShutterBackDoor_{v}", False), ("Head", "SM_ShutterHead_{v}", False), ("Head", "SM_ShutterEyes", False), ("Peep", "SM_ShutterPeep", False), ("Jaw", "SM_ShutterJaw", False),
            ("Leg1", "SM_ShutterArm", True), ("Knee1", "SM_ShutterFore", True), ("Leg2", "SM_ShutterArm", False), ("Knee2", "SM_ShutterFore", False),
            ("Leg3", "SM_ShutterThigh", False), ("Knee3", "SM_ShutterShank", False), ("Leg4", "SM_ShutterThigh", True), ("Knee4", "SM_ShutterShank", True),
            ("Tail1", "SM_ShutterTail", False),
        ],
        extra=[("SM_ShutterSlate_{v}", "what it throws: A a roof slate, B a hat box lid, C a zinc shingle. Pivot in the middle, flat, 26 to 30 wide")],
        notes=[
            "SHUT (doorway or boxes): SetSag(26) so that the house stands on the floor over the folded legs; both shutters yaw 0; Neck to x -14. OPEN: SetSag(0), shutters -150 and 150 in 0.15 s, Neck to x 50 (for the bite to x 62).",
            "SM_ShutterPeep (slot Amber) is a second pair of eyes that sits in the round holes of the shut shutters, 37 above the floor. Show it only when shut, blink it by hiding it for 0.1 s. SM_ShutterEyes belongs to the head and may stay on.",
            "Variant A is meant to stand with its back to a wall, B anywhere as a pile of boxes, C at a wall or a corner. Beside real SM_Town_Breakable boxes B is half as large again: a fair sign.",
            "Slates come off the roof: throw SM_ShutterSlate_{v} from House (0, 0, 120). There is no roof with holes.",
        ]),
    "WaxLead": dict(
        title="Wax Dancer, he (tail coat)", height=190, radius=34,
        looks={"A": "dark red tail coat, hair a wave of wax", "B": "green coat, top hat melting over the brim", "C": "no coat: bare wax over a brass frame, half the chest run off, a crown of drips"},
        gait="SetGait(EGloamGait::Walk, 165.f, Row.Speed); Style.StepHeight = 20; Style.Breath = 1.2; Style.ArmRaise = 0.45; Style.Bend = 0.8; Style.LeanShare = 1.6; Style.Loose = 0.25",
        joints=[
            ("Body", None, (0, 0, 94), (0, 0, 0), "waist"),
            ("Head", "Body", (0, 0, 54), (0, 0, 0), "top of the neck"),
            ("Flame", "Head", (-2, 0, 0), (0, 0, 0), "see the table of wicks below"),
            ("ArmL", "Body", (0, -20, 43), (-34, 0, 14), "free hand, held behind"),
            ("ArmR", "Body", (0, 20, 43), (18, 0, -72), "the hand of the thread, held out to the right"),
            ("PalmR", "ArmR", (10, 0, -54), (0, 0, 0), "no mesh: the thread of light starts here"),
            ("LegL", "Body", (0, -9, -5), (7, -10, 0), "hip"),
            ("LegR", "Body", (0, 9, -5), (7, 10, 0), ""),
            ("KneeL", "LegL", (0, 0, -43), (-13, 0, 0), ""),
            ("KneeR", "LegR", (0, 0, -43), (-13, 0, 0), ""),
            ("HangTailL", "Body", (-10, -6, -4), (-6, 0, 0), "swallow tail; default spring"),
            ("HangTailR", "Body", (-10, 6, -4), (-6, 0, 0), ""),
        ],
        parts=[
            ("Body", "SM_WaxLeadBody_{v}", False), ("Head", "SM_WaxLeadHead_{v}", False), ("Flame", "SM_WaxFlame", False),
            ("ArmL", "SM_WaxLeadArm_{v}", True), ("ArmR", "SM_WaxLeadArm_{v}", False),
            ("LegL", "SM_WaxLeadThigh", True), ("LegR", "SM_WaxLeadThigh", False), ("KneeL", "SM_WaxLeadShin", True), ("KneeR", "SM_WaxLeadShin", False),
            ("HangTailL", "SM_WaxLeadTail_{v}", True), ("HangTailR", "SM_WaxLeadTail_{v}", False),
        ],
        flames={"A": [(-2, 0, 41)], "B": [(-1, 0, 50)], "C": [(0, 0, 38)]},
        notes=["The pirouette: turn the whole actor, or SetTurn; the tails fly out by themselves.",
               "Soft from ember: scale Body's mesh z to 0.93 and lean with SetTurn. Fallen: SM_WaxPuddle grows from scale 0.2 to 1 in 0.8 s."]),
    "WaxPartner": dict(
        title="Wax Dancer, she (gown)", height=188, radius=34,
        looks={"A": "three tiers of run wax over a green silk bell, hair piled up with three wicks", "B": "dark red pleated bell under a lace of wax, wide hat", "C": "gown burnt away on one side: brass crinoline and the spindle of a music box inside"},
        gait="SetGait(EGloamGait::Float, 200.f, Row.Speed); Style.Breath = 0.8; Style.ArmRaise = 0.45; Style.Bend = 0.7; Style.LeanShare = 1.5; Style.Loose = 0.15",
        joints=[
            ("Body", None, (0, 0, 104), (0, 0, 0), "waist. The hem hangs at 94 below: 10 above the floor, because Float sways by 7"),
            ("Skirt", "Body", (0, 0, 0), (0, 0, 0), "role Still: turn it by yaw, 60 to 120 degrees a second while she glides, 900 in the pirouette"),
            ("Head", "Body", (0, 0, 45), (0, 0, 0), "top of the neck"),
            ("Flame", "Head", (-2, 0, 0), (0, 0, 0), "see the table of wicks below"),
            ("ArmL", "Body", (0, -16, 37), (18, 0, 74), "the hand of the thread, held out to the left"),
            ("ArmR", "Body", (0, 16, 37), (42, 0, -34), "free hand, raised before her"),
            ("PalmL", "ArmL", (10, 0, -54), (0, 0, 0), "no mesh: the thread of light ends here"),
        ],
        parts=[
            ("Body", "SM_WaxPartnerBody_{v}", False), ("Skirt", "SM_WaxPartnerSkirt_{v}", False), ("Head", "SM_WaxPartnerHead_{v}", False), ("Flame", "SM_WaxFlame", False),
            ("ArmL", "SM_WaxPartnerArm", True), ("ArmR", "SM_WaxPartnerArm", False),
        ],
        flames={"A": [(-4, 0, 45), (-6, -8, 38), (-6, 8, 38)], "B": [(-1, 0, 41)], "C": [(-3, 0, 40)]},
        extra=[("SM_WaxPuddle", "wax on the floor where one fell. Pivot on the floor, 110 wide, 10 high, its rim a little under the floor"), ],
        notes=["Always one he and one she of different letters: 9 pairs. Thread: PalmR of him to PalmL of her.",
               "The flame is a mesh of its own (slot Amber): out when frozen, larger when the thread is about to burn."]),
}


def names(foe=None):
    """All mesh names (light version), in order."""
    out = []
    for key, f in FOES.items():
        if foe and key != foe:
            continue
        for pattern in [p[1] for p in f["parts"]] + [e[0] for e in f.get("extra", [])]:
            for v in V if "{v}" in pattern else ("",):
                n = pattern.replace("{v}", v)
                if n not in out:
                    out.append(n)
    return out


def section():
    have = json.load(open(MANIFEST, encoding="utf-8")) if os.path.exists(MANIFEST) else {}
    L = ["<!-- town-foes: begin -->", "## town-foes: Tin Warden, Shutterback, Wax Dancers", "",
         "Files: `Art/Export5/TownFoes/SM_*.fbx`, `manifest_town_foes.json`, pictures of the light versions in `Art/Export5/TownFoes/Textures`. The same joints as below for machines: `puppets_town_foes.json`.",
         "Maker: `Tools/blender/art4b_town_foes.py`; names and joints: `art4b_town_foes_rig.py`. Pictures: `Docs/ArtSheets/art4b_town_foes*.jpg`.", "",
         "- `<name>` is the light version (stands alone; `T_<name without SM_>_N` = normal in the piece's own space, `_P` = paint, as for the `_HDL` pieces of round four). `<name>_HD` is the rich one, opaque slots only, so Nanite may be on although it moves.",
         "- **The pivot of every mesh is its joint.** Use `AddPart`, not `Seated`. Pairs are drawn for the right side (+Y); the left one is the same mesh with `bMirrorY = true`.",
         "- Unreal axes: +X forward, +Y right, +Z up. Turns are `FRotator(pitch, yaw, roll)`. No collision on any of them: the capsule does that.",
         "- `{v}` is the look: A, B or C. Choose it from the seed of the foe.", ""]
    for key, f in FOES.items():
        L += [f"### {f['title']} (`{key}`), {f['height']} high", ""]
        L += [f"- Look {v}: {t}." for v, t in f["looks"].items()]
        L += [f"- `{f['gait']}`"] + ["- " + n for n in f["notes"]]
        L += ["", "| Joint | On | Offset | Rest (pitch, yaw, roll) | Mesh | |", "|---|---|---|---|---|---|"]
        for j, parent, at, turn, note in f["joints"]:
            mesh = ", ".join(f"`{m}`" + (" mirrored" if mir else "") for jj, m, mir in f["parts"] if jj == j) or "none"
            L.append(f"| {j} | {parent or 'feet'} | {at[0]:g}, {at[1]:g}, {at[2]:g} | {turn[0]:g}, {turn[1]:g}, {turn[2]:g} | {mesh} | {note} |")
        L.append("")
        for v, rows in f.get("flames", {}).items():
            L.append(f"- Wicks of {v}: `SM_WaxFlame` on Head at " + " and ".join("(%g, %g, %g)" % r for r in rows) + (" (the small ones at scale 0.7)" if len(rows) > 1 else "") + ".")
        for e, note in f.get("extra", []):
            L.append(f"- Also `{e}`: {note}.")
        L.append("")
    L += ["### Every mesh", "", "Size, low and high corner in Unreal's axes, from the pivot. Triangles: light / rich." if have else "Sizes follow when the files are there.", "",
          "| Mesh | Size | From | To | Triangles | Slots |", "|---|---|---|---|---|---|"]
    n3 = lambda x: ", ".join(f"{a:.0f}" for a in x)
    for n in names():
        d, r = have.get(n), have.get(n + "_HD")
        L.append(f"| `{n}` | {n3(d['size'])} | {n3(d['low'])} | {n3(d['high'])} | {d['tris']} / {r['tris'] if r else '-'} | {', '.join(d['slots'])} |" if d else f"| `{n}` | - | | | | |")
    return "\n".join(L + ["<!-- town-foes: end -->", ""])


def write_section(path=os.path.join(ROOT, "Docs", "ART_V4B.md")):
    text = open(path, encoding="utf-8").read() if os.path.exists(path) else "# Art of round four, second half: names, sizes, pivots\n\nEvery artist adds one section and changes only that.\n"
    a, b = "<!-- town-foes: begin -->", "<!-- town-foes: end -->\n"
    new = section()
    text = text[:text.index(a)] + new + text[text.index(b) + len(b):] if a in text else text.rstrip("\n") + "\n\n" + new
    with open(path, "w", encoding="utf-8", newline="\n") as f:
        f.write(text)


if __name__ == "__main__":
    sys.dont_write_bytecode = True
    write_section()
    with open(os.path.join(OUT, "puppets_town_foes.json"), "w", encoding="utf-8") as f:
        json.dump({k: dict(joints=[dict(name=j, parent=p, offset=o, rest=r) for j, p, o, r, _ in x["joints"]],
                           parts=[dict(joint=j, mesh=m, mirror=i) for j, m, i in x["parts"]], flames=x.get("flames", {})) for k, x in FOES.items()}, f, indent=1)
    print(len(names()), "meshes")
