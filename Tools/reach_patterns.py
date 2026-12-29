"""Combat tuning at rank 1. 'Reach' and 'radius' are centimetres, time is seconds.
A zero means the corresponding lens is inapplicable. Route behaviour lives in GloamReachCasts.
"""
# Form: (damage per hit, cost, recast, reach, radius, duration, count, plain, A name, A rule, B name, B rule)
from aurora_heroes import PATTERNS as AURORA_PATTERNS
PATTERNS = {
# Basic attacks
"Ray": (1.06,-4,.39,1260,32,0,0,"Send a narrow ray through the whole enemy line.","Split","Split the ray into a V. Each beam deals 70% damage.","Furnace","Focus the beam. The first enemy struck erupts for 55% damage."),
"Needle": (1.09,-5,.4,1510,0,0,1,"Launch a fast needle that passes through two foes.","Thread","Needles travel back through foes for 70% damage each way.","Sting","Fire a pair of angled needles at 65% damage each."),
"Arrow": (.94,-4,.35,1690,0,0,1,"Loose a swift arrow. Each hit restores your gauge.","Barb","Pierce three more foes and slow every target.","Flight","Send two side arrows for 45% damage apiece."),
"Sweep": (1.43,-7,.53,233,0,0,0,"Swing in a wide arc. The third swing smashes the ground.","Circle","Hit all around you with each swing at 85% damage.","Anvil","Narrow your arc and crush the foe in front for 45% more."),
"Twin": (.72,-3,.27,186,0,0,0,"Cut across nearby foes. Every third slash hits twice.","Step","Step in with each strike and reach 30% farther.","Siphon","Steal 2% health on every third strike that lands."),
"Spark": (.97,-4,.36,1440,0,0,1,"Flick a small charge into the first foe ahead.","Relay","Add a short beam to the closest foe for 45% damage.","Overload","Send a heavier bolt through three foes and stagger them."),
# Attacks at range
"Fan": (1.04,15,2.7,1010,0,0,5,"Throw a broad fan of elemental shards.","Swarm","Scatter three extra shards in a wider fan.","Bore","Narrow the fan. Shards pierce two more enemies."),
"Bolts": (.88,17,3.4,1250,0,0,4,"Fire a quick succession of individually aimed bolts.","Barrage","Fire three extra bolts in a longer burst.","Fork","Fire every bolt as a pair at 72% damage each."),
"Line": (2.36,20,4,1240,98,0,0,"Cut a broad line through the pack, stopping at walls.","Rebound","Trace the line in reverse for 65% damage.","Rupture","Detonate a shock at the far end and stun nearby prey."),
"Chain": (1.32,19,4.8,1060,445,0,5,"Jump from foe to foe in a chain. The final link hits harder.","Surge","Jump three more times. Seek enemies farther apart.","Bridge","The last link snaps back to you, striking the whole line."),
"Hook": (2.22,13,3.8,1030,93,0,0,"Haul enemies along a line toward you and stagger them.","Barb","Root foes after a stronger pull.","Drag","Your hook ends with a close sweep for 70% damage."),
"Piercer": (2.82,19,4.5,1790,62,0,0,"Drill a narrow bore that passes through a whole line.","Crater","The first hit also bursts for 60% damage.","Drill","Damage rises by 28% with each foe along the line, up to double."),
"Hunt": (1.12,18,5.1,1280,205,0,3,"Hunting lights dive on the closest enemies in succession.","Prey","Concentrate every dive on one target until it falls.","Flock","Call two more lights. Each dive weakens its targets."),
"SweepRay": (.96,27,8.9,1230,80,0,7,"Rake a beam through an arc, striking at each angle.","Scythe","Repeat the sweep in reverse at 65% strength.","Focus","Halve the arc and add two more strikes."),
# Close combat and defence
"Cone": (2.33,16,3.5,510,0,0,0,"Blast a cone ahead, pushing foes out of reach.","Funnel","Pull enemies in and leave them exposed.","Roar","Send a second blast with greater reach and 60% power."),
"Cross": (1.21,14,2.9,340,65,0,0,"Cross two slashes in front of you. The center catches both.","Seal","A third blow strikes the crossing point.","Scissor","Cross wider blades. Each cut chills the enemies it strikes."),
"Slam": (2.58,19,4.3,635,278,0,0,"Smash the ground at your aim point and stagger the pack.","Hammer","Slam the same spot again after a short delay for 72% damage.","Fault","The ground cracks back toward you, dealing 55% damage."),
"Ring": (2.04,17,5.2,0,395,0,0,"Strike a circle around you and force the pack back.","Gravity","Pull inward instead. Trigger a second ring at half power.","Silence","Weaken the pack and gain a ward for each foe struck."),
"Shell": (1.68,18,12.7,0,318,4.4,0,"Gain a ward for 24% of your health. It explodes as it expires.","Bastion","Raise the ward to 36% and brace against enemy fire.","Burst","Burst on casting as well and root the foes it catches."),
"Parry": (2.2,15,10.5,0,345,3.1,0,"Brace for a blow. Block the first and answer with a shockwave.","Riposte","Every block can counter, once per second.","Thorns","Send the first blow back at double strength. Heal 7% on a block."),
"Veil": (1.64,16,11.9,0,331,3.5,0,"Slip through danger briefly, then move faster until the veil breaks.","Fade","Double the safe window and leave a burst behind.","Vanish","Become faster and your next attack deals 50% more damage."),
"Mantle": (1.76,18,12,0,362,4.2,0,"Cut incoming damage by 35% and strike around you at the end.","Harbor","Cut damage by 55% and gain a small ward.","Wings","Move faster. Each hit you take sends out a short shock."),
# Repositioning
"Dash": (1.85,13,4.7,510,116,0,0,"Dash through foes and slice a path. Evade blows during the dash.","Fury","Finish with a burst for 65% damage.","Afterglow","Echo the dash along its old path a moment later."),
"Lunge": (2.22,15,5,455,185,0,0,"Drive forward and slam the ground as you land.","Ram","Strike the whole path and push foes away.","Anchor","Root the landing zone and gain a ward for 12% health."),
"Retreat": (1.28,12,4.6,340,245,0,0,"Leap away and leave a snaring explosion at your old position.","Decoy","Leave another blast that draws pursuers in.","Tailwind","Shoot a three-way volley and gain speed as you land."),
"Blink": (1.48,17,5.4,585,231,0,0,"Blink ahead. Strike both ends of the jump.","Gate","After a delay, a beam links both ends.","Hush","Weaken foes at both ends. Stay safe a little longer."),
"Jump": (1.92,14,4.9,465,264,0,0,"Vault forward on a jet of sparks and daze foes on landing.","Lift","Leave a burning blast on takeoff.","Spring","Bounce a second blast farther along your path."),
# Delayed and persistent effects
"Field": (.64,21,6.6,882,303,4,0,"Set a pulsing ground field where you aim.","Tether","The field follows you. Move faster inside it.","Well","Pull toward the center at every pulse and root on the last."),
"Vortex": (.74,22,7.9,805,409,3.2,0,"Conjure a vortex that drags foes to its center.","Abyss","Contract the vortex into a final, heavy blast.","Current","Drive the vortex slowly forward. Each pulse chills."),
"Turret": (.8,23,8.8,807,760,5,0,"Place a sentry. It pivots to fire at the nearest enemy in range.","Twin","Two smaller sentries fire at 68% power each.","Spire","Fire through every foe in the line and end in a blast."),
"Trap": (3,17,4.6,805,304,4,0,"Lay a trap that bursts when a foe approaches or the fuse expires.","Mine","Plant two more traps in a line at 70% power.","Fuse","Detonate sooner, then repeat for half damage."),
"Snare": (2.24,16,5.1,845,331,2.6,0,"Tangle foes at your aim point. The knot bursts after a delay.","Knot","Pull inward as the snare tightens. Root foes again at the end.","Web","Spin a second snare beneath your feet."),
"Orbit": (1.02,32,13,0,345,6,3,"Set lights in orbit around you. They strike on contact.","Crown","Widen the orbit and add two more lights.","Center","Pull foes into the orbit and explode as it ends."),
"Rain": (1.19,42,16.4,1050,363,0,7,"Rain down repeated strikes on a large area.","Storm","Follow the closest enemy with each strike.","Hail","Land three extra impacts. The first and last freeze foes."),
"Quake": (1.42,32,12.8,810,351,0,4,"Send staggered quakes across the ground ahead.","Basin","Focus all impacts at your aim point.","Ridge","Widen each quake and add two impacts to the line."),
"Maelstrom": (1.07,40,16,0,514,5,0,"Gather enemies into a violent storm that moves with you.","Eye","Hold the storm still and take 40% less damage inside.","Typhoon","Gain speed. The last pulse scatters foes at triple power."),
"Cyclone": (.94,36,14,967,374,5,0,"Launch a cyclone. It tears through the pack and draws enemies along.","Twister","Send the cyclone back the same way after it reaches the end.","Cloud","Leave a stationary storm after the cyclone passes."),
"Volley": (.92,32,12.4,1440,0,0,8,"Fire a long volley. Turn while casting to guide the shots.","Hunt","Each shot seeks the nearest enemy and pierces one more.","Salute","Every third shot becomes a fan of five."),
"Star": (1.52,42,16.5,935,330,0,5,"Scatter strikes in a star. The last one crushes the center.","Nova","Ring the star with three more strikes.","Collapse","Draw foes into the star and double the central impact."),
"Wake": (1.16,29,10.8,891,252,0,4,"A rolling wake leaps from one impact to the next in a line.","Flood","Send a second wake backward at 60% strength.","Foam","Gain a ward and chill foes at each crest."),
}
PATTERNS.update(AURORA_PATTERNS)
