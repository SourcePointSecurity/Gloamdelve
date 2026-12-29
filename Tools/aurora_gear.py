"""The Aurora roster is appended after the Reach. The same ID order is used by both importers."""
from pathlib import Path
TOOLS=Path(__file__).resolve().parent
AURORA=[r.split("|") for r in (TOOLS/"blender/aurora_roster.txt").read_text(encoding="utf-8-sig").splitlines() if r]
MOTIFS=[
    "Zephyr Cloudtop Rainmaker Squall Water Teal Steel",
    "Mammoth Bloodtusk Walrus Northwind Bone Amber Steel",
    "Kestrel Tether Sirocco Headwind Cloth Glow Brass",
    "Oleander Hawthorn Nettle Viper Kelp Amber Bone",
    "Hourglass Sundial Saffron Solstice Shell Crystal Brass",
    "Hypnotic Sandman Starlit Midnight Ink Crystal Steel",
    "Motherpearl Grotto Clamshell Oyster Shell Glow Brass",
    "Blackpowder Gunsmoke Musketeer Flaring Rust Amber Steel",
    "Forfeit Deserter Forsworn Outcast Basalt Cinder Steel",
    "Honeycomb Drone Beekeeper Pollen Wood Amber Brass",
    "Bolide Icicle Solitary Astral Glass Glow Steel",
    "Eruption Basanite Pumice Cindercone Basalt Cinder Rust",
    "Bracken Willow Bullrush Pickerel Kelp Teal Wood",
    "Gleaming Sunspot Glimmer Oasis Coral Glow Brass",
    "Cable Tightrope Telegraph Conduit Steel Teal Brass",
    "Petal Poppy Jasmine Orchid Coral Crystal Kelp",
    "Harpy Swallow Soaring Feathery Cloth Teal Steel",
    "Stag Lindwood Alder Sylvan Wood Amber Bone",
    "Cuttle Nautilus Kraken Octopus Ink Crystal Shell",
    "Sidereal Nova Nebula Meteorite Starstone Glow Brass",
    "Tollgate Collector Treasurer Redseal Rust Amber Brass",
    "Fjord Tundra Arctic Hoarfrost Shell Glow Steel",
    "Seafoamcrest Skipper Estuary Lagoon Water Teal Wood",
    "Phoenix Wildspark Hearthfire Sunbird Rust Cinder Brass",
    "Mourner Reliquary Bonewheel Exhumed Bone Crystal Steel",
    "Polar Aurora Ribbon Shimmer Glass Teal Steel",
    "Minted Doubloon Regent Crowned Cloth Amber Brass",
    "Nocturne Owl Nightfall Twilight Ink Glow Steel",
    "Thundering Scarred Stormcloud Skyfire Steel Glow Glass",
    "Seastar Atoll Polyps Calypso Coral Teal Shell"
]
assert len(AURORA)==len(MOTIFS)==30
