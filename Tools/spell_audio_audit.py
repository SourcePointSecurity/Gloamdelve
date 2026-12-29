"""Audit cast routing and, optionally, actual synthesized samples and main-mix measurements.

    python Tools/sound_lab.py Saved/SpellAudioAudit cue
    python Tools/spell_audio_audit.py --table Saved/SpellAudioAudit/table.tsv
    python Tools/spell_audio_audit.py --mix Saved/VigilMix.log

Source checks include 40 handwritten casts (and their spawned instruments) plus 440
gesture rows. The mix log comes from Tools/tours/atlas_mix.txt with -NonRealtimeAudio for offscreen runs.
"""
import argparse
import csv
import math
from pathlib import Path
import re
from collections import defaultdict

from reach_audio import cast_cue

ROOT = Path(__file__).resolve().parents[1] / "Source/Gloamdelve"


def read(relative):
    return (ROOT / relative).read_text(encoding="utf-8")


def check(value, message):
    if not value:
        raise ValueError(message)


def enum(name):
    text = read("GloamTypes.h").split("enum class EGloam" + name + " : uint", 1)[1]
    text = re.sub(r"//.*", "", text[text.index("{") + 1:text.index("Count UMETA")])
    return [entry.strip() for entry in text.split(",") if entry.strip()]


# Unlike the 55 newer characters, these use individual methods and actors.
# Verify one characteristic sound for each, at cast, in flight, or on impact.
HAND = {
    "SpellCaster": """
        LampDart CastDart DartCast
        GlassLance CastLance LanceCast
        TidalRing RingWave RingCast
        VoltTether CastTether TetherCast
        StillPool CastPool PoolCast
        LensWard CastWard WardCast
        Lodestar CastLodestar LodestarCall
        LittleOrrery CastOrrery OrreryCast""",
    "WardenKit": """
        MaulSwing Begin MaulSwing
        AnchorToss Toss AnchorThrow
        BellSlam Ring BellSlam
        BreakerCharge Charge ChargeRush
        BrassGuard Guard GuardUp
        Riptide StepSpin RiptideSpin
        DeepToll Toll DeepToll
        FaultLine AGloamFault::Erupt FaultLine""",
    "HarrierKit": """
        BarbShot Shoot BowShot
        FanVolley Volley BowVolley
        ReelSnare Snare SnareSet
        HoundCall CallHound HoundBark
        SmokeLamp Lamp SmokePuff
        PinningHarpoon Spear HarpoonHit
        GullFlock Flock GullCry
        BarbRain AGloamBarbRain::Tick BarbRain""",
    "WickKit": """
        WickCut CutOnce KnifeCut
        FlickerStep Flicker Flicker
        LampToss Lamps KnifeThrow
        HeelTurn HeelTurn KnifeThrow
        GutterOut Gutter GutterOut
        HookAndPull Hook HookThrow
        ThousandWicks Flurry ThousandCuts
        LastLight MarkFoes MarkSet""",
    "WrightKit": """
        RivetShot Rivet RivetShot
        SpitterTurret AGloamTurret::Shoot TurretShot
        ClockworkMice AGloamMouse::Burst MouseBurst
        CoilPost Posts CoilHum
        Overwind Overwind Overwind
        WalkingEngine AGloamEngine::Strike EngineStomp
        MagnetCrank AGloamMagnet::Work MagnetPull
        GreatOrrery Orrery OrreryCast""",
}


def native():
    methods = {}
    for stem in [*HAND, "Machine", "KitActors"]:
        source = read("Hero/Gloam" + stem + ".cpp")
        methods.update(re.findall(r"^\w+[*&\w ]* (\w+::\w+)\([^{};]*\)(?: const)?\s*\n\{(.*?)^\}",
                                  source, re.MULTILINE | re.DOTALL))
    result = {}
    for stem, table in HAND.items():
        owner = "UGloam" + stem + "::"
        dispatch = methods[owner + ("GoOff" if stem == "SpellCaster" else "Cast")]
        for row in table.strip().splitlines():
            spell, method, cue = row.split()
            body = methods[method if "::" in method else owner + method]
            check(f"case EGloamSpell::{spell}:" in dispatch, spell + " missing cast")
            check(f"EGloamCue::{cue}" in body and "::Say(" in body, spell + " missing cue in " + method)
            result[spell] = cue
    return result


def routes():
    spells = enum("Spell")[1:]
    heroes = enum("HeroClass")
    check(len(spells) == len(heroes) * 8 == 480, "hero coverage")
    casts = native()
    check(list(casts) == spells[:40], "hand-authored spell order")
    reach = re.findall(r"EGloamSpell::(\w+),EGloamHeroClass::(\w+),EForm::(\w+),EGloamElement::(\w+)",
                       read("Rules/GloamReachTechniques.inl"))
    vigil = read("Hero/GloamVigilKit.cpp")
    check("GloamKitLib::Say(this, Motion->Cue" in vigil, "gesture audio is disconnected")
    rows = re.findall(r"EGloamSpell::(\w+),\s*EGloamAct::(\w+),\s*EGloamCue::(\w+),\s*EGloamMote::(\w+)",
                      vigil + read("Hero/GloamReachGestures.inl"))
    check([row[0] for row in rows] == spells[40:], "gesture order, duplicate or missing entry")
    check([row[0] for row in reach] == spells[80:], "technique order")
    for spell, _, cue, _ in rows:
        casts[spell] = cue
    known = set(enum("Cue"))
    check(set(casts.values()) <= known, "unknown cast sound")
    for i in range(5, len(heroes)):
        names = spells[8 * i:8 * (i + 1)]
        check(len({casts[name] for name in names}) == 8, heroes[i] + " repeats cast sounds")
    for i, (spell, hero, form, element) in enumerate(reach):
        check(hero == heroes[10 + i // 8], spell + " wrong hero")
        if i % 8 == 0:
            chosen = set()
        expected = cast_cue(form, element, chosen)
        check(casts[spell] == expected, f"{spell} should use {expected}, found {casts[spell]}")
        check(expected not in {"AirBell", "ThunderFar"}, spell + " masks its signature or meteor")
    print(f"Cast routes: {len(casts)} spells on {len(heroes)} heroes, 40 hand-authored and {len(rows)} gestures.")
    print(f"Reach: {len({casts[s] for s in spells[80:]})} cues, {len({casts[s] for s in spells[87::8]})}"
          " distinct final casts. All 55 gesture kits have eight different cues.")
    return casts


def samples(table, casts):
    takes = defaultdict(list)
    with table.open(encoding="utf-8") as stream:
        for row in csv.DictReader(stream, delimiter="\t"):
            if row["family"] == "cue":
                takes[row["name"]].append(row)
    check(set(takes) == set(enum("Cue")), "missing or extra rendered sound")
    for name, rows in takes.items():
        check(sorted(int(r["variant"]) for r in rows) == list(range(len(rows))), name + " variant gap")
        volumes = [float(r["loud"]) for r in rows]
        check(min(volumes) > -45 and max(volumes) - min(volumes) < 4.1, name + " loudness")
        for row in rows:
            check(-50 < float(row["peak"]) < 0 and float(row["seconds"]) > .03, name + " silence or overload")
            check(float(row["start"]) <= .02 and float(row["end"]) <= .006, name + " click")
    for spell, cue in list(casts.items())[80::8]:
        check(max(float(r["seconds"]) for r in takes[cue]) < .45, spell + " repeating attack too long")
    print(f"Sound bank: {len(takes)} cues, {sum(map(len, takes.values()))} rendered takes, all audible.")


def mix(log):
    data = log.read_text(encoding="utf-8", errors="replace")
    check("-nosound" not in data.lower(), "launch this tour with audio enabled")
    if "TOUR >" in data:
        check("TOUR ends with 0" in data, "incomplete or failed audio tour")
    check("Unknown probe sound" not in data and "Mix meter requires" not in data, "probe error")
    reports = re.findall(r"Game mix (\w+) samples (\d+) channels (\d+) rate (\d+) peak ([\d.]+) "
                         r"rms ([\d.]+) overs (\d+) invalid (\d+)", data)
    windows = "bed near middle beyond sunweaver parry eclipse swarm".split()
    check([r[0] for r in reports] == windows, "missing or repeated meter windows")
    check(any(float(r[4]) > 0 for r in reports),
          "Silent output. For an offscreen tour, use -NonRealtimeAudio and omit -NoSound.")
    levels = {}
    issues = []
    frames = 0
    seconds_total = 0
    for name, count, channels, rate, peak, rms, overs, invalid in reports:
        seconds = int(count) / max(1, int(channels) * int(rate))
        seconds_total += seconds
        frames += int(count) // max(1, int(channels))
        levels[name] = 20 * math.log10(max(1e-8, float(rms)))
        high = 20 * math.log10(max(1e-8, float(peak)))
        print(f"{name:10} {seconds:.2f}s  RMS {levels[name]:6.2f}  peak {high:6.2f} dBFS  "
              f"{overs} full-scale samples  {invalid} invalid")
        if seconds < .3:
            issues.append(f"{name} too short ({seconds:.3f}s). Check GPU load and frame rate")
        if int(channels) < 1 or int(rate) < 16000 or int(count) % int(channels):
            issues.append(name + " invalid channel count, sample count or rate")
        if int(overs) or int(invalid) or high >= 0:
            issues.append(name + " full-scale or invalid sample")
        if not 0 < float(rms) <= float(peak):
            issues.append(name + " silent or impossible level")
    print(f"Output: {frames:,} frames ({sum(int(row[1]) for row in reports):,} sample values), {seconds_total:.2f}s.")
    if "-nullrhi" in data.lower() or seconds_total > 120:
        issues.append("Use a rendering device for the spatial mix and cap the test at 30 fps")
    if not (levels["near"] > levels["middle"] > levels["beyond"]):
        issues.append("check distance falloff and changes to background audio")
    for label in ["near", "sunweaver", "parry", "eclipse", "swarm"]:
        if levels[label] <= levels["bed"]:
            issues.append(label + " submerged in ambience")
    check(not issues, ", ".join(issues))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--table", type=Path, help="sound_lab.py cue table.tsv")
    parser.add_argument("--mix", type=Path, help="atlas_mix tour log")
    args = parser.parse_args()
    found = routes()
    if args.table:
        samples(args.table, found)
    if args.mix:
        mix(args.mix)
