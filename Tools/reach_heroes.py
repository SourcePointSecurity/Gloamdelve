"""Original combat sheets. The row order is the save-compatible order in GloamTypes.h.
The skill order is basic, X, Y, RB, LB, LT and the two late choices.
Each row lists the attack shape, element and the hero's eight named techniques.
"""
from reach_gear import NAMES, PEOPLE, gear, ROOT, MOTIFS, words
import re

CASES = [
    ("Sunweaver","Dawn","Radiance","Ember","Sunfire","Lattice","Zenith",
     "Weaves sunlight into fire","Every fourth cast calls a solar flare on the nearest foe and heals you.",
     "Ray:Sunbeam Fan:Corona Field:GoldenHour Dash:Daystride Shell:Sunshield Line:SolarWind Orbit:CrownOfNoon Rain:StarShower"),
    ("Anchorite","Resolve","Earth","Force","Granite","Cairns","Bedrock",
     "Holds the line with stone","Stay still to build resolve. Your fourth cast calls a shockwave twice as wide if you stood your ground.",
     "Sweep:RockPick Slam:FaultHammer Cone:CragRoar Lunge:StonePlunge Parry:LivingWall Trap:SunkenPit Quake:DeepTremor Maelstrom:MountainHeart"),
    ("Falconer","Trust","Wind","Force","Talon","Wings","Flock",
     "Hunts beneath circling wings","Every fourth cast sends a trained hawk diving through the enemy line. Moving builds Trust.",
     "Arrow:Pinion Bolts:TalonFan Hunt:StoopingHawk Retreat:Wingbeat Mantle:Feathercloak Snare:JessLine Volley:HighFlock Cyclone:EyrieStorm"),
    ("Rimeblade","Rime","Frost","Shade","Glacier","Blades","Whiteout",
     "Cuts between frozen foes","Each fourth cast freezes nearby pursuers. A clean dodge shortens the wait for the next freeze.",
     "Twin:IceFlick Cross:ShiverCut Fan:ShatterKnives Dash:FrostSkate Veil:Snowblind Ring:GlacialRing Blink:FrozenMirror Rain:BlackHail"),
    ("Glasswright","Clarity","Radiance","Volt","Prisms","Refraction","Spires",
     "Splits beams over the field","Each fourth cast breaks a prism into a wide fan of piercing shards. Place traps where they cross.",
     "Spark:PrismShot Line:SplitLight Turret:LensTower Jump:MirrorHop Parry:SilverBacking Field:PrismGarden SweepRay:SunDial Star:FractureStar"),
    ("Mistseer","Mist","Brine","Venom","Dew","Fog","Rain",
     "Draws enemies into poison","Every fourth cast pulls foes into a pool of toxic rain. Your veil keeps you safe inside it.",
     "Needle:Dewdrop Field:SporeMist Chain:FeverDream Vortex:LostHorizon Veil:FogCurtain Retreat:VanishingTide Hunt:MarshLights Maelstrom:ChokingSea"),
    ("Wreckdiver","Air","Brine","Earth","Breach","Salvage","Depth",
     "Drags foes into heavy blows","Every fourth cast hauls enemies close and supplies a fresh ward. Hammer them before they scatter.",
     "Sweep:KeelSwing Hook:SalvageHook Quake:HullBreach Lunge:DeepDescent Shell:PressureSeal Cone:BilgeBlast Wake:DredgeLine Star:Shipbreaker"),
    ("Dunestalker","Grit","Earth","Wind","Grit","Mirage","Dune",
     "Lures enemies into quicksand","Every fourth cast traps the closest quarry in sand. Dodge to load another charge.",
     "Arrow:FlintArrow Snare:GlassSand Cone:Sandblast Retreat:MirageStep Mantle:DustVeil Piercer:NeedleDune Cyclone:DevilWind Rain:StoneRain"),
    ("Mothdancer","Silk","Shade","Venom","Silk","Lure","Wings",
     "Slips through poisoned prey","Every fourth cast strips health from foes nearby. Your dodge adds a charge.",
     "Twin:WingEdge Bolts:SilkNeedles Vortex:LanternLure Blink:VelvetRush Veil:Cocoon Cross:SeverThreads Orbit:MidnightDance Volley:MothSwarm"),
    ("Sparkmason","Flux","Volt","Ember","Copper","Charge","Surge",
     "Chains sparks between foes","Every fourth cast sends a current between nearby enemies. Static builds as you run.",
     "Spark:CopperBolt Chain:LiveCircuit Trap:FuseBox Dash:RailRush Parry:ShockMesh Turret:SparkTower SweepRay:ArcWelder Star:GridFailure"),
    ("Starcaller","Orbit","Shade","Radiance","Orbit","Gravity","Comets",
     "Bends gravity around a star","Every fourth cast drags nearby enemies into a crushing point. Strike the gathered group with a comet.",
     "Ray:NightRay Vortex:GravityWell Slam:CometDrop Blink:StarSkip Shell:EventHorizon Fan:SilverStreaks Orbit:Planetarium Quake:Skyfall"),
    ("Saltknight","Oath","Radiance","Brine","Salt","Oath","Beacon",
     "Breaks their line and heals","Every fourth cast grants a ward and restores gauge. Stand still to gather power faster.",
     "Sweep:ShellStrike Ring:Consecrate Hook:TideChain Lunge:ShoreCharge Parry:SeaGlass Cone:BrightDecree Wake:PillarOfSalt Maelstrom:HighTide"),
    ("Marshwarden","Moss","Venom","Brine","Fen","Nettle","Thicket",
     "Sets traps in rising water","Every fourth cast summons grasping reeds at your feet. Poison reaches rooted foes twice.",
     "Arrow:ReedArrow Trap:PitcherTrap Field:BlackBog Retreat:BogBound Mantle:ReedWall Hunt:Fireflies Volley:PlagueFlock Cyclone:ReedWhirl"),
    ("Emberfox","Cinders","Ember","Wind","Kindling","Pursuit","Flame",
     "Sprints through burning packs","Every fourth cast scatters a circle of sparks. Keep moving to feed the fire.",
     "Twin:FoxBite Fan:FoxSparks Ring:AshCircle Dash:RedStreak Veil:CinderTail Cross:ClawFlurry Wake:FlameTrail Star:WildBlaze"),
    ("Brewkeeper","Brew","Venom","Ember","Flasks","Vapour","Boiling",
     "Brews volatile ground effects","Every fourth cast shatters a healing vial at your feet. Stay close to make its fumes hurt foes.",
     "Spark:AcidGlob Slam:FireFlask Field:VapourCloud Jump:BottleRocket Shell:CorkArmour Snare:GluePot Turret:Distiller Rain:CausticRain"),
    ("Hymnist","Verse","Radiance","Wind","Verse","Chorus","Finale",
     "Builds a chorus of echoes","Every fourth cast echoes as two waves of sound. Keeping your feet still quickens the refrain.",
     "Needle:ClearNote Cone:Rebuke Chain:ChoirCall Ring:ResonantCry Mantle:QuietHymn SweepRay:HighNote Orbit:SevenVoices Maelstrom:FinalChorus"),
    ("Ironclad","Steam","Force","Ember","Rivets","Pressure","Forge",
     "Turns defense into force","Every fourth cast vents steam and softens incoming blows. Hold your ground to build pressure.",
     "Sweep:RivetStrike Slam:StampingPress Wake:SteelMarch Lunge:BoilerRam Parry:IronGate Cone:SteamVent Quake:HammerMill Star:FoundryFall"),
    ("Moonhunter","Moonlight","Frost","Radiance","Dusk","Quiver","Eclipse",
     "Picks off distant targets","Every fourth cast sends a lunar arrow at the nearest enemy. Its light fragments on impact.",
     "Arrow:CrescentShot Piercer:MoonSpike Hunt:TrackingStars Retreat:TwilightLeap Shell:SilverMoon Bolts:StarQuiver Volley:DarkMoon Rain:LunarFall"),
    ("Revenant","Hunger","Shade","Frost","Hunger","Passage","Harvest",
     "Steals life at close range","Every fourth cast tears a spirit from your closest foe to restore health. A dodge adds a charge.",
     "Twin:GhostBite Cross:SoulScissors Hook:GraveHook Dash:PaleStep Veil:DeathMask Vortex:ColdGrave Blink:NightPassage Orbit:SpiritHarvest"),
    ("Runesmith","Ink","Earth","Volt","Marks","Script","Seals",
     "Detonates a field of sigils","Every fourth cast leaves a timed sigil below the nearest enemy. Mark the ground and draw them in.",
     "Spark:RuneBolt Trap:StoneScript Chain:SealedSpark Line:GlyphLine Shell:BronzeSeal Turret:RunicPillar Wake:WordOfStorms Cyclone:AwakenedScript"),
]
from aurora_heroes import CASES as AURORA_CASES
CASES.extend(AURORA_CASES)
assert [r[0] for r in CASES] == NAMES[:len(CASES)]

def skills(i):
    return [tuple(s.split(":")) for s in CASES[i][-1].split()]

# Primary and secondary elements share a gauge. Moving a skill keeps its element.
def element(i,j):
    return CASES[i][2 if j in (0,1,4,6) or (j==3 and i%2) else 3]

def key_name(i,j):
    return CASES[i][0] + CASES[i][4+j]

if __name__=="__main__":
    ids=[s for i in range(len(CASES)) for _,s in skills(i)]
    assert len(ids)==len(set(ids))==400
    prev=(ROOT/'Source/Gloamdelve/GloamTypes.h').read_text().split("enum class EGloamSpell :")[1].split("Count UMETA")[0]
    print(len(ids), "skills;", len(set(x for i in range(len(CASES)) for x,_ in skills(i))), "forms")
    prev=prev.split("// Reach Spell")[0]
    print([s for s in ids if re.search(r"\b"+s+r"\b",prev)])
