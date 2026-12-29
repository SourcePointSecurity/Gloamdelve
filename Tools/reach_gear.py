"""Shared by the Blender artists and the Unreal rules table writer. Do not reorder items in a released set."""
from pathlib import Path
import re
TOOLS = Path(__file__).resolve().parent
ROOT = TOOLS.parent
PEOPLE = [line.split("|") for line in (TOOLS / "blender/vigil_roster.txt").read_text(encoding="utf-8-sig").splitlines() if line]
NAMES = [p[0] for p in PEOPLE]
# Families of armaments. The held mesh is fitted to the same grip as its parent skeleton.
ARMAMENTS = (
    "Wand Crozier Baton Pillar Sceptre Bough Rod Staff",
    "Mallet Gavel Pike Sledge Ram Hammer Breaker Maul",
    "Shortbow Hornbow Recurve Longbow Sling Flatbow Warbow Greatbow",
    "Razors Shivs Claws Sickles Daggers Stilettos Fangs Sabres",
    "Winder Ratchet Slinger Mortar Crank Welder Spanner Auger",
)
GUARDS = (
    "Lamp Mirror Scroll Orb",
    "Shield Target Targe Buckler",
    "Quiver Horn Net Whistle",
    "Vial Charm Scabbard Snare",
    "Drum Coil Gauge Gearbox",
)
OUTFITS = (
    "Hood Vest Grips Slippers",
    "Cowl Coat Gloves Treads",
    "Helm Plate Gauntlets Sabatons",
)
TRINKETS = "Signet Band Ring Chain Pendant".split()
# A family motif, three other local makes and three native materials for each specialist.
MOTIFS = [
    "Heliac Horizon Daybreak Meridian Shell Amber Brass",
    "Cairn Steadfast Quarry Basalt Basalt Teal Steel",
    "Osprey Hatchling Eyrie Peregrine Wood Amber Bone",
    "Icefall Glacier Hailstone Winter Glass Glow Steel",
    "Vitreous Opaline Crystal Rainbow Coral Teal Shell",
    "Fogbound Dewdrop Veiled Seafoam Water Teal Kelp",
    "Shipwreck Shipwright Deckhand Admiral Rust Amber Steel",
    "Scarab Dune Windworn Sunscald Shell Teal Brass",
    "Nightwing Cocoon Silkwing Monarch Ink Crystal Bone",
    "Dynamo Magnet Relay Induction Steel Teal Rust",
    "Meteor Galaxy Orbit Heaven Starstone Glow Steel",
    "Salted Brineward Conch Oathbound Bone Glow Brass",
    "Croaker Hummock Heron Bogthorn Moss Amber Wood",
    "Foxfire Brushfire Vixen Wildfire Cloth Amber Basalt",
    "Elixir Tonic Distiller Apothecary Kelp Crystal Brass",
    "Choral Chapel Vesper Vigilant Cloth Amber Brass",
    "Lockplate Riveter Blacksmith Foundry Basalt Cinder Steel",
    "Lunar Waxing Crescent Eclipse Starstone Glow Shell",
    "Wraith Apparition Phantom Undertaker Ink Teal Bone",
    "Glyph Copperplate Carver Inscribed Rust Crystal Brass",
]
assert len(PEOPLE) == len(MOTIFS) == 20
from aurora_gear import AURORA, MOTIFS as EXTRA_MOTIFS
PEOPLE.extend(AURORA)
MOTIFS.extend(EXTRA_MOTIFS)
NAMES=[p[0] for p in PEOPLE]


def gear(i):
    names = MOTIFS[i].split()
    family = i % 5
    out = [PEOPLE[i][2]]
    out += [names[v % 4] + noun for v, noun in enumerate(ARMAMENTS[family].split())]
    out += [names[v] + noun for v, noun in enumerate(GUARDS[family].split())]
    for layer, pattern in enumerate(OUTFITS):
        out += [names[layer+1] + noun for noun in pattern.split()]
    out += [names[v % 4] + noun for v, noun in enumerate(TRINKETS)]
    return out


def words(name):
    return re.sub(r"(?<=[a-z])([A-Z])",r" \1",name)


if __name__ == "__main__":
    from collections import Counter
    names = [n for i in range(20) for n in gear(i)]
    print(len(names),[n for n,c in Counter(names).items() if c>1])
    print("Possible collisions", [n for n in names if (ROOT / ("Art/Export/T_Item_"+n+".png")).exists()])
