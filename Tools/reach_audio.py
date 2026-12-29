"""Compose the Reach cast palettes. First choice follows the sound of the
action, then elemental and weapon variations. AirBell belongs to the fourth
cast signature, ThunderFar to the delayed meteor, neither to the gesture.
"""
# Only short, responsive cues for strikes a player can hold down.
FORMS = {
    "Ray":"DartCast",
    "Needle":"DartCast",
    "Sweep":"MaulSwing",
    "Arrow":"BowShot",
    "Twin":"KnifeCut",
    "Spark":"RivetShot DartCast",
    "Slam":"MaulHit BellSlam",
    "Scissor":"KnifeCross ThousandCuts",
    "Cross":"KnifeCross KnifeThrow",
    "Harvest":"MarkBurst KnifeCross",
    "Execution":"ThousandCuts MarkBurst",
    "Fan":"KnifeThrow BowVolley",
    "Bolts":"BowVolley KnifeThrow",
    "Fork":"LampSpin KnifeThrow",
    "Piercer":"LanceCast TetherCast",
    "Ricochet":"RivetShot KnifeThrow",
    "Hook":"HookThrow AnchorThrow",
    "Tether":"TetherCast MagnetPull",
    "Chain":"TetherCast CoilHum",
    "Hunt":"MarkSet WispChime",
    "Ring":"RingCast LampSpin",
    "Line":"LanceCast CoilHum",
    "Cone":"RingCast SmokePuff",
    "Field":"PoolCast CoilHum",
    "Flood":"Plunge PoolCast",
    "Vortex":"MagnetPull RiptideSpin",
    "SweepRay":"LanceCast LampSpin",
    "Cascade":"LampSpin CoilHum",
    "Blossom":"BudOpen GroundFreeze",
    "Snare":"SnareSet HookThrow",
    "Trap":"SnareSet MarkSet",
    "Mine":"MachineFold SnareSet",
    "Nest":"MachineBuild SnareSet",
    "Cairn":"CrustCrack StoneShake",
    "Stake":"AnchorHit SnareSet",
    "Turret":"MachineBuild Overwind",
    "Jaw":"ChargeRush KnifeCross",
    "Retreat":"Slipstep Flicker",
    "Dash":"ChargeRush Slipstep",
    "Lunge":"ChargeRush MaulHit",
    "Jump":"Slipstep ChargeRush",
    "Blink":"Flicker Slipstep",
    "Parry":"GuardUp GuardHit",
    "Veil":"GutterOut SmokePuff",
    "Mantle":"WardCast GuardUp",
    "Shell":"GuardUp WardCast",
    "Garden":"RootCreak BudOpen TapRoot",
    "Haven":"WardCast PoolCast",
    "Orbit":"OrreryCast LampSpin",
    "Orrery":"OrreryCast Overwind",
    "Star":"LodestarCall OrreryCast",
    "Meteor":"LodestarCall LodestarLand",
    "Meridian":"DeepToll LodestarCall",
    "Lattice":"CoilHum TetherCast Overwind",
    "Rain":"BarbRain LodestarCall",
    "Volley":"BarbRain BowVolley",
    "Barrage":"BarbRain ThousandCuts",
    "Hurricane":"WindGust RiptideSpin",
    "Cyclone":"RiptideSpin WindGust",
    "Maelstrom":"MagnetPull RingCast",
    "Wake":"Plunge FaultLine",
    "Avalanche":"StoneDrop CrustCrack",
    "Quake":"FaultLine StoneShake",
}

# Keep distinctive physical movements recognizable. A frost parry is still
# a guarding blow, a frost field sounds like spreading ice.
ELEMENTS = {
    "Earth": {
        "Slam Cone Line Wake":"CrustCrack", "Shell":"StoneShake", "Avalanche":"StoneDrop",
        "Tether":"HookThrow", "Sweep":"MaulSwing",
        "Blossom":"TapRoot", "Lunge":"ChargeRush",
    },
    "Ember": {
        "Slam Mine Harvest":"BlastSmall", "Cone Field":"LampLit", "Ricochet":"RivetShot", "Fan":"LampSpin", "Veil":"SmokePuff",
        "Star Wake":"FurnaceLight", "Rain":"BarbRain", "Jump":"SmokePuff",
    },
    "Brine": {
        "Spark":"DartCast", "Cascade Field Veil":"PoolCast", "Haven Meridian":"Surfacing",
        "Cone Jump Fork":"Plunge", "Maelstrom":"WaterDrain", "Cyclone":"RiptideSpin",
        "Nest":"ShoalRush", "Flood":"WaterRise", "Wake":"ShoalRush",
    },
    "Frost": {
        "Blossom Flood Shell Cascade Cairn Veil":"GroundFreeze",
        "Fork Cone Dash Parry Cross":"IceCrack", "Haven":"WardCast",
        "Vortex Meridian Avalanche":"PaneFall",
    },
    "Volt": {
        "Spark":"RivetShot", "Cascade Harvest Dash":"TetherCast",
        "Field Lattice":"CoilHum", "Hurricane Star":"ThunderStrike",
        "Parry":"GuardHit", "Orrery":"Overwind",
    },
    "Venom": {
        "Spark":"DartCast", "Veil":"SmokePuff", "Stake":"TapRoot", "Turret Nest":"BudOpen", "Mantle Shell":"RootClose",
        "Mine Harvest":"MarkBurst", "Maelstrom":"RootCreak", "Garden":"TapRoot",
    },
    "Shade": {
        "Spark":"DartCast", "Harvest Execution":"MarkBurst", "Veil":"GutterOut", "Blink":"Flicker",
        "Tether Lattice":"WispChime", "Maelstrom Garden":"DeepToll",
    },
    "Force": {
        "Cone":"BlastSmall", "Slam":"BellSlam", "Scissor":"KnifeCross",
        "Maelstrom":"MagnetPull", "Parry":"GuardUp",
    },
    "Radiance": {
        "Fan":"LampSpin", "Blossom Field":"LampLit", "Cone Ring":"RingCast", "Mantle Shell":"WardCast",
        "Hunt Cascade Veil":"WispChime", "Quake":"BellSlam", "Star Rain":"LodestarCall",
    },
    "Wind": {
        "Cone Fork":"RiptideSpin", "Fan":"BowVolley", "Flood Hunt Maelstrom":"WindGust",
        "Chain":"HookThrow", "Lattice":"OrreryCast", "Star":"LodestarCall",
    },
}

def cast_cue(form, element, chosen):
    """Order is stable. Resolve clashes inside one eight-skill kit only."""
    options = FORMS[form].split()
    for group, preference in ELEMENTS[element].items():
        if form in group.split():
            options.insert(0, preference)
    for cue in options:
        if cue not in chosen:
            chosen.add(cue)
            return cue
    raise ValueError(f"{element} {form} needs a different casting sound in {chosen}")
