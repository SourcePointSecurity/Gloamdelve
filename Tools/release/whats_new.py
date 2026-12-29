"""Build an offline, controller-friendly picture tour from original 1080p game captures.

    python -B Tools/release/whats_new.py Saved/GuidePreview

All captures are from disposable heroes. Keep personal save data out of this folder.
"""
from html import escape
from pathlib import Path
import re
import shutil
import struct
import sys

HERE = Path(__file__).resolve().parent
ART = HERE.parents[1] / "Docs" / "Release_2_0"
PAGE = "WHAT'S NEW.html"
PAGES = [
    # id, short title, heading, copy, illustration, link, link label
    ("opening", "Welcome", "Under the drowned observatory",
     "A light has appeared above the harbor. Pick a hero, step through the first hatch and find out what woke beneath it. The first boss waits on floor 5.",
     "A traveler lifts a lantern toward the flooded observatory beneath an enormous brass orrery.",
     "HOW TO PLAY.html", "Learn the controls"),
    ("controls", "Xbox controls", "Six attacks at your fingertips",
     "[RT] fires your basic attack. [X] [Y] [RB] [LB] [LT] cast five more skills. Move and aim independently with the sticks. [B] dodges and [A] interacts. Try Controller check in Options to see both sticks and triggers move.",
     "The controller check records all 18 inputs, both trigger peaks and eight directions on each stick.",
     "HOW TO PLAY.html", "See every button"),
    ("heroes", "Hero finder", "Which hero suits you?",
     "Each of the 60 classes starts with a weapon and six skills. Two more unlock at levels 11 and 14. Press [L3] on the roster to find a hero by element, weapon or play style. Try Ember and press [X] for a surprise.",
     "The hero finder highlights the Wizard’s Lamp Dart and Lodestar alongside the starting Lampstaff.",
     "FIELD_GUIDE.html", "Browse all 60 classes"),
    ("motion", "Hero preview", "Watch a hero move",
     "On the roster, press [Y] then [R3] to open the live preview. Turn and zoom with the right stick as you browse with the left. Try [X] to switch between idle and casting. Press [LB] or [RB] to compare another class.",
     "The Stagcaller draws the Antler Bow beside eight illustrated skills in the live character preview.",
     "FIELD_GUIDE.html", "Explore all eight skills per hero"),
    ("names", "Name a hero", "Write a name with the controller",
     "On the roster, press [R3]. Pick letters with the D-pad and [A]. New words start with a capital. Use [RT] for a space and [X] to erase. Press [Menu] to keep the name, then choose Begin to save your hero.",
     "The on-screen keyboard shows a new hero’s name, Iris Gale, and the controller shortcuts.",
     "HOW TO PLAY.html", "Manage all 15 hero slots"),
    ("paths", "Skill paths", "A beam or a wall of glass?",
     "Press [Y] on the roster, then [L3] in the preview. Each of the 480 skills splits into two paths at rank 6. The Wizard can hold Glass Lance as a beam or plant a line of glass and shatter it with a second press.",
     "Two illustrated choices for Glass Lance show the beam and the line of standing glass.",
     "FIELD_GUIDE.html", "Compare skill paths"),
    ("masteries", "Masteries", "Give your hound a share of the hunt",
     "Press [L3] again to see three mastery branches. The Harrier can teach a hound to copy part of each hit on a trapped foe. From level 30, borrow three skills from a second class and tap [L3] in combat to switch hands.",
     "The Harrier’s three mastery choices include Pack Bond, Cold Patience and Quick Reel.",
     "FIELD_GUIDE.html", "Plan a second calling"),
    ("elements", "Reactions", "Make the second hit count",
     "Hit the same enemy with two different elements within 3.25 seconds. A Wizard can fire Lamp Dart with [RT] and follow with Glass Lance on [X] for Flashpoint. Press [Menu] then [RB] to compare all 45 reactions.",
     "The guide shows five discoveries, Flashpoint and both equipped buttons that trigger it.",
     "HOW TO PLAY.html", "Read about elements"),
    ("wheel", "Lens wheel", "Turn one skill into another element",
     "At the Mooring, visit Pell. Hold [A] to grind a lens. Press [Y] and choose a damaging skill, then select the lens in your tray and press [A]. There are 21 kinds of lens. You can remove one for free and try a different build.",
     "Pell’s wheel lists all 21 lenses. A Wizard has bought Earth and Wind for 40 filings apiece.",
     "HOW TO PLAY.html", "Learn about lenses"),
    ("transmute", "Discoveries", "Make Sandstorm with two lenses",
     "Give Lamp Dart an Earth lens and Glass Lance a Wind lens. Hit a foe with [RT] then [X]. Sandstorm adds 21% damage and weakens the target. A check marks each discovered reaction. Every fifth one earns a lens. Press [Y] to find an untried pair.",
     "The reaction guide has one check beside Sandstorm. The two spells on the right have changed to Earth and Wind.",
     "FIELD_GUIDE.html", "Find a pair for your class"),
    ("follow", "Combo hints", "Watch the line below your target",
     "Lock on with [R3] and hit a foe with Lamp Dart. The shrinking line shows your time to land the next hit. Here, [RB] can trigger Detonation for a 38% bonus. Another button may appear if that skill is still cooling down.",
     "A locked target has an Ember mark, a shrinking timer and a suggested next skill.",
     "HOW TO PLAY.html", "Learn reaction timing"),
    ("pinned", "Pin a reaction", "Practice a combo of your choice",
     "Press [Menu] then [RB]. Choose Steam and press [LT] to pin it. With a Wizard, fire Lamp Dart and look for the gold diamond. [Y] suggests Tidal Ring. If that is cooling down, [LB] can still make Steam with Still Pool. Press [LT] again in the guide to unpin.",
     "The locked Brass Usher has an Ember mark. A gold frame and diamond show that the next attack can make Steam.",
     "FIELD_GUIDE.html", "Find a new combo"),
    ("inspect", "Inspect a foe", "Which weapon cuts through this armor?",
     "Press [Menu] then [LB] to inspect a foe you’ve met. Compare the armor bonus for each kind of basic hit and check the material at the bottom. Choose [Y] for the journal or [LT] to filter by bosses or enemies you’ve met. Away from danger, the same shortcut opens the current region.",
     "The Field Book compares three attack styles with the armor of a Brass Usher.",
     "BESTIARY.html", "Plan your next fight"),
    ("familiar", "Pet commands", "Call down a shower of cinders",
     "Open Attributes with D-pad right to meet your five pets. Pip guards you and Bracken roots foes. Cinder, Rill and Vesper join at levels 5, 15 and 30. When the pet icon appears in a fight, hold [A] to call for help.",
     "Cinder calls a shower of glowing sparks onto an enemy group in the Drowned Halls.",
     "HOW TO PLAY.html", "Learn pet commands"),
    ("crate", "Tide seals", "Open it or break it?",
     "Watch for a double glint on crates from floor 3. Open one with [A] for a ward worth 15% of your health, or break it with an attack to catch up to six nearby enemies in the seal. Either way, the loot is yours.",
     "Beside a sealed crate the hero can choose a ward or a burst of cold.",
     "HOW TO PLAY.html", "Explore a floor"),
    ("boss", "Boss fights", "Step out of the Hook Marshal’s swing",
     "The red line shows where the hook will fall. Dodge past it with [B] and stay clear as it swings back. For the Twin Stars challenge, win without using a tonic or brew. Up to two eligible drops get matching star signs.",
     "The Hook Marshal telegraphs a sweeping hook with a long red line and a circle.",
     "BESTIARY.html", "Study 96 bosses and 97 enemy types"),
    ("gear", "Find gear", "Find a better weapon",
     "There are 535 weapons and 250 off-hands. Press [View] for your satchel, then [L3] to filter finds by slot, upgrades or star pairs. Press [Y] on an equipped slot to favor it in future drops.",
     "The gear finder compares a newly found Heron Lance to an equipped Reel Bow.",
     "FIELD_GUIDE.html", "Explore 1,720 pieces of gear"),
    ("jewelry", "Jewelry", "Choose a ring for each hand",
     "Compare the colored lines on the right before equipping a find. This signet adds 20.9% Volt power and 18.9% Wind power. Use [Y] to lock a favorite against salvage. Set aside two rings with matching star signs to earn a pair bonus.",
     "A Harrier compares the Heliac Signet with an open left ring slot. Three rows of rings and pendants fill the satchel.",
     "FIELD_GUIDE.html", "Compare rings and pendants"),
    ("fitting", "Fitting room", "Try on a pair of iron boots",
     "Highlight a find and press [R3]. Turn the model with the right stick, press [X] to watch an attack or [A] to compare your original outfit. There are 667 armor pieces. Wearing two items with the same star sign unlocks a bonus.",
     "The fitting room previews Kiln Sabatons on a Harrier and shows the change in toughness.",
     "FIELD_GUIDE.html", "Compare armor and sets"),
    ("raft", "Practice raft", "Try a level 150 build",
     "After reaching floor 20, visit the practice raft at the Mooring. Borrow levels, change skills and compare builds A, B and C. Leave the targets alone for three seconds to finish a run. Your real equipment and points return when you leave.",
     "The practice raft measures the share of damage from Reef Bolt and Coral Bed over ten seconds.",
     "HOW TO PLAY.html", "Try a build safely"),
    ("region", "World atlas", "Follow the storm to the Thunderhead",
     "The route winds through 72 regions of five floors each. Floor 361 starts a new cycle. Open the chart and press [LB] for the atlas. Press [RB] to find the next region with a missing boss seal.",
     "The floor of the Thunderhead is tiled in ice blues beneath golden lights.",
     "ATLAS.html", "Visit all 72 regions"),
    ("saves", "Hero slots", "Keep a company of 15 heroes",
     "Each hero has a numbered slot. Their skills, equipment and progress stay separate. Everyone shares the harbor, museum and chest. In Hero slots, [Y] shows older copies and [X] opens Lost heroes. Recovery needs a free slot.",
     "The third page of the hero list shows slots 11 to 15 and the selected hero’s return points.",
     "HOW TO PLAY.html", "Manage your saves"),
]


def buttons(text):
    return re.sub(r"\[([A-Za-z0-9]+)\]", r"<kbd>\1</kbd>", escape(text))


def build(target):
    target = Path(target)
    folder = target / "FirstDescent"
    folder.mkdir(parents=True,exist_ok=True)
    cards, rail = [], []
    for i,(slug,title,heading,body,alt,url,link) in enumerate(PAGES):
        src = ART / (slug+".png")
        with src.open("rb") as file:
            head = file.read(24)
        if head[:8] != b"\x89PNG\r\n\x1a\n" or struct.unpack(">II",head[16:24]) != (1920,1080):
            raise ValueError(f"Capture must be 1920 by 1080 pixels. Check {src}")
        shutil.copyfile(src, folder / src.name)
        state = ' aria-current="page"' if i==0 else ''
        rail.append(f'<a href="#{slug}"{state}><span>{i+1:02}</span>{escape(title)}</a>')
        cards.append(f"""<article id="{slug}" aria-labelledby="t{i}">
  <a class="picture" href="FirstDescent/{slug}.png" aria-label="Enlarge {escape(title)}">
    <img src="FirstDescent/{slug}.png" alt="{escape(alt)}" width="1920" height="1080" decoding="async">
    <span class="zoom" aria-hidden="true">＋</span>
  </a>
  <div class="copy">
    <p class="count">Plate {i+1:02} of {len(PAGES):02} &nbsp; / &nbsp; {escape(title)}</p>
    <h2 id="t{i}">{escape(heading)}</h2>
    <p>{buttons(body)}</p>
    <a class="read" href="{url}">{escape(link)} <span aria-hidden="true">↗</span></a>
  </div>
</article>""")
    template = HERE / "first_descent.html"
    page = template.read_text(encoding="utf-8").replace("<!-- articles -->","\n".join(cards)).replace("<!-- rail -->","\n".join(rail))
    (target / PAGE).write_text(page,encoding="utf8")
    print(f"Installed the first descent tour with {len(PAGES)} original captures.")


if __name__ == "__main__":
    build(sys.argv[1])
