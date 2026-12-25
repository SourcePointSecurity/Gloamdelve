// Written by Tools/check_stories.py --write from Content/Stories. Do not edit: change the texts and run it again.

static const char* const StoryPieces[] =
{
	R"~(crossing DoorKnocks
name The Door That Knocks
wave 1
speaker Shield Bailiff
stand SK_Bailiff Guard
prop SM_BailiffDoor 200 0 170
say A shield bailiff stands with his back to a door.
say Behind it somebody knocks, patiently, always three times.
say "Counted, sealed and paid for," he says. "Move along."
answer Break | Break the door down | | The bailiff and his friend will fight
do fight ShieldBailiff 2
reply The seal cracks. So does the bailiff's patience.
echo KnockerHome 50 RobbedTrader 50
answer Pay | Pay the fine for the one inside | filings 80 | Somebody goes free
do power Office 4
do person Hanne
reply He counts it twice, then forgets to lock the door.
echo KnockerHome 30 ReceiptComes 35 RobbedTrader 35
answer Ask | Ask the one who knocks who they are | trade Listening 2 | A secret, told through wood
do show secrets
do show chests
reply A dry voice tells you where the good cupboards are.
echo RobbedTrader 45
echo KnockerHome
form visitor
mood good
when 2 5
why The one behind the door has not forgotten you.
speaker Hanne Latch
stand SK_Clockwright Talk
say "Three knocks means open up. You are the first who listened."
say She has brought you what the bailiff kept in his cupboard.
do chest 3 Gilded
do person Hanne
echo RobbedTrader
form visitor
mood bad
when 3 6
why What was behind that door has robbed a trader.
speaker Robbed Trader
stand SM_TraderFolk
say "Somebody opened a door they should have left alone."
say "My whole float is gone. They described your lantern."
answer Repay | Make good some of the loss | filings 90 | He calls you honest
do shop 80
reply He opens the one crate they did not find.
answer Shrug | Tell him doors open | | He will tell others
do loud 130
reply He tells them loudly. Foes on this floor hear you sooner.
echo ReceiptComes
form letter
mood mixed
when 2 4
why The bailiff has sent you a receipt.
speaker The Brass Office
say "One person, released. Paid in full. Kindly keep this paper."
say On the back somebody has drawn the way to a chest.
do show chests
do power Office 2
crossing HangingCart
name The Cart and the Gap
wave 1
speaker Sleeping Driver
stand SM_TraderFolk
prop SM_SmugglerCart 260 40 200
say The bridge ends in the middle. A cart hangs over the edge.
say Its driver sleeps on the seat, hat over his eyes.
say Each time he breathes in, a wheel moves.
answer Wake | Wake him, gently | | He pays in goods, if he does not jump
do loot 1 Etched
do heal -8
reply He jumps. You catch him, and most of a crate.
echo DriverTells 50 HunterKnows 50
answer Take | Take the load while he sleeps | | More goods. He will know your face
do loot 3 Etched
reply The cart rises, lighter. He smiles in his sleep.
echo HunterKnows 65
answer Pull | Pull cart and driver across together | trade Wayfinding 2 | A trader who owes you
do shop 75
reply He wakes on the far side and names you his price.
echo DriverTells 65 HunterKnows 25
echo DriverTells
form trader
mood good
when 2 6
why The driver you woke has told others.
speaker Grateful Trader
stand SM_TraderFolk
prop SM_SmugglerCart 260 40 200
say "You are the one who woke my cousin on the bridge."
say "Family price. Do not get used to it."
do shop 65
echo HunterKnows
form elite
mood bad
when 2 6
why Somebody described your face to a hunter.
speaker Hired Hunter
say The cart had an owner. The owner has a temper and money.
say Somebody waits on this floor, and it is not for the boat.
do elite The Cart Owner's Answer
crossing CountingMachine
name The Machine That Counts
wave 1
speaker Tally Usher
stand SK_Usher Fidget
prop SM_BrokenDial 130 -150 60
say An old usher blocks the way without lifting its maul.
say "Census," it says. "How many have you felled? Speak clearly."
say A pen waits over a very long paper.
answer Truth | Tell it the true number | | It respects numbers. Others can read them
do xp 6
do power Office 3
reply It writes for a long time. Then it salutes.
echo UsherAtSide 50 NumberSold 50
answer None | Say none, and look small | | It believes you, or it does not
do hush 70
reply "Harmless," it writes, and tells the floor to relax.
echo NumberSold 40 UsherAtSide 20
answer Open | Open its chest and look inside | class Clockwright | Parts, and a machine that is yours for a floor
do parts 3
do helper SK_Usher
reply Two screws later it asks you what it should count.
echo UsherAtSide 50 NumberSold 30
echo UsherAtSide
form help
mood good
when 2 7
why The counting machine has added you to its side.
speaker Tally Usher
stand SK_Usher Guard
say "Your number would have ended here. That is untidy."
do helper SK_Usher
echo NumberSold
form ambush
mood bad
when 2 5
why The machine has sold your number.
speaker A Bought Page
say A torn page lies on the floor. It has your number on it.
say Under it, in another hand: "Bring five of you."
do ambush any 5
crossing OneAirHose
name Two Divers, One Hose
wave 1
speaker Two Divers
stand SK_Diver Talk
stand SK_Diver Fidget
prop SM_PumpEngine 210 0 260
say Two divers pull at one air hose, helmet against helmet.
say Neither can hear the other, so both shout the same words.
say The hose is getting thinner in the middle.
answer Cut | Cut the hose in half | | Two short hoses, and hard feelings
do parts 2
do heal -6
reply Both breathe. Both are angry. It is a kind of peace.
echo DiverOwes 40 HoseGrudge 60
answer Give | Give it to the smaller one | | One friend, one enemy
do tonic 1
do fight DrownedDiver 1
reply The small one breathes. The big one looks for you.
echo DiverOwes 35 HoseGrudge 50
answer Share | Show them how to share one breath | origin RaftChild | Both will remember you kindly
do tonic 1
do show hatch
reply Ten breaths each. Your mother taught you that game.
echo DiverOwes 65 HoseGrudge 25
echo DiverOwes
form help
mood good
when 3 7
why One of the two divers owes you his life.
speaker The Smaller Diver
stand SK_Diver Guard
say A helmet lamp swings round the corner, just in time.
say "Breathe," he says. "I will hold them."
do helper SK_Diver
echo HoseGrudge
form ambush
mood bad
when 2 6
why Half a hose is still half a grudge.
speaker The Bigger Diver
say The bigger diver has found others with short hoses.
do ambush DrownedDiver 3
crossing TrappedOwl
name The Owl in the Net
wave 1
speaker Star Owl
stand SM_OwlBody
prop SM_Moor_Nets 180 0 90
say A star owl hangs in a net made for something larger.
say It has stopped fighting. It only looks at you.
say One of its feathers glows like a street far away.
answer Free | Cut the net | | It bites. It may also remember
do heal -10
reply It bites you once, for form's sake, and is gone.
echo OwlCarries 30 NetOwner 35 OwlFamily 35
answer Fell | Take the feathers | | Good parts, and a bad feeling
do parts 4
do loot 1 Gilded
reply The light goes out of the feathers one after another.
echo OwlFamily 55
answer Feed | Feed it first, then cut | trade Fieldcraft 3 | It will come when it is needed
do trust 6
do xp 4
reply It takes the fish from your fingers like a guest.
echo OwlCarries 55 OwlFamily 30
echo OwlCarries
form help
mood good
when 3 8
why The owl you cut free has found you again.
speaker Star Owl
say Wings without a sound. Somebody up there stops shooting.
do carry 1
do heal 15
echo OwlFamily
form ambush
mood bad
when 2 6
why The owl you plucked had a family.
speaker Star Owls
say There are more glowing feathers here. These are still in use.
do ambush StarOwl 3
echo NetOwner
form visitor
mood mixed
when 2 5
why The man who hung the net wants to talk.
speaker Net Setter
stand SK_Harrier Talk
prop SM_Moor_Nets 180 120 60
say "Eleven nights I waited for that owl. Then you came along."
say "I am not angry. I am only writing down who owes me."
answer Pay | Pay him for the net | filings 60 | He sells you what he has caught
do loot 2 Etched
reply He hands you his second best bag without a word.
answer Refuse | Tell him to weave a larger one | | He has other nets
do fight BombRunner 2
reply He whistles. The nets were not the only thing up there.
crossing NamedBell
name A Bell With Your Name
wave 1
speaker The Bell
stand SM_ChoirBell
say A bell hangs here that nobody has rung for years.
say The dust on it is old. The letters under it are new.
say They spell your name, and it is spelled correctly.
answer Ring | Ring it | | Everybody hears it, and so does something with your name
do wake 1600
do xp 8
reply It sounds exactly like being called in for supper.
echo NamesakeComes 60 BellFriend 40
answer Turn | Turn it to the wall | | A quiet floor
do hush 65
reply The room goes quieter than it was before.
echo NamesakeComes 30
answer Home | Unhook it and take it home | companion | Your companion carries half. A new sound at the harbor
do parts 3
do trust 4
reply It hums a little whenever you say something true.
echo BellFriend 55 NamesakeComes 30
echo NamesakeComes
form elite
mood bad
when 2 6
why Somebody else answers to the name on the bell.
speaker The Namesake
say It has your name. It says that you have been using it.
do elite The Other One of That Name
echo BellFriend
form gift
mood good
when 2 5
why The bell with your name has been heard.
speaker A Small Parcel
say A parcel hangs from a nail, addressed in new letters.
say "Heard you. Glad somebody still answers."
do lens 1
do tonic 1
crossing LampForSale
name One Lamp, Two Owners
wave 1
speaker Wick Priest
stand SK_Priest Talk
prop SM_VigilLamp 150 130 0
say A wick priest holds a burning lamp at arm's length.
say "It must go out," he says, "but I promised my sister."
say The whole room is as bright as that one flame.
answer Snuff | Put it out for him | | Dark for a while. The Low Choir likes that
do dark 40
do power Choir 5
do filings 40
reply He thanks you in the dark, and pays by feel.
echo SisterWrites 50 DarkFollows 50
answer Keep | Take the lamp yourself | | You are easier to see. So is everything else
do show secrets
do loud 120
reply It is warm. He walks away without looking back.
echo SisterWrites 40 DarkFollows 45
answer Trim | Trim it down to a spark | origin LampKeeper | Both promises kept
do show secrets
do hush 80
reply Burning and out, both at once. You know lamps.
echo SisterWrites 55 DarkFollows 30
echo SisterWrites
form letter
mood good
when 2 5
why The priest's sister has written to you.
speaker Sister Ebba
say "My brother says you were kind to a small light."
say "Kindness is out of tune down there. Take this, and sing."
do boon Hale
do tonic 1
do person Ebba
echo DarkFollows
form room
mood bad
when 2 5
why The dark you made has followed you here.
speaker The Dark
say The lamps on this floor have heard about you. They are nervous.
do dark 60
do ambush WickAngler 2
crossing ToyBoat
name The Boat That Is Too Small
wave 1
speaker Tam Oakum
stand SK_Runner Fidget
prop SM_Harbour_Life_Bucket 60 90 40
say A boy sits by a puddle with a boat made of two spoons.
say "It will not float," he says, "and I have told everybody it will."
say Behind him, something large breathes under the grating.
answer Help | Help him bend the spoons | | It takes time. He knows the pipes
do show hatch
do show chests
reply It floats. He draws you a map on your sleeve.
echo BoyRepays 50 GratingOpens 35
answer Send | Send him home by the safe way | | Whatever breathes comes to you instead
do fight KelpHound 3
do filings 50
reply He runs. The grating does not stay shut.
echo BoyRepays 40 GratingOpens 45
answer Hook | Fish under the grating with his net | trade Fieldcraft 1 | Something you can use
do parts 3
do person Tam
reply It was not breathing. It was snoring, and it had pockets.
echo GratingOpens 40
echo BoyRepays
form visitor
mood good
when 2 6
why The boy with the spoon boat has sailed after you.
speaker Tam Oakum
stand SK_Runner Cheer
say "She floats! I came down three floors in her!"
say He has filled the boat with things he thinks you need.
do tonic 2
do loot 1 Gilded
do person Tam
echo GratingOpens
form ambush
mood bad
when 2 4
why What breathed under the grating has found the stairs.
speaker Something Wet
say The grating was the only thing that had kept it polite.
do ambush KelpHound 4
)~",
	R"~(crossing SealedLetter
name Not Addressed to You
wave 1
speaker Clerk Nineteen
stand SK_Usher Talk
prop SM_PostTube 220 -160 80
say An usher with a satchel stands before a broken post tube.
say "This letter is due on floor nine hundred," it says.
say "I am on the wrong floor. I have been for years."
answer Carry | Offer to carry it further down | | Light work. Letters attract readers
do filings 60
do power Office 4
reply It gives you the letter, the stamp and a small salute.
echo LetterArrives 50 LetterHunted 50
answer Open | Open it and read it aloud | | Secrets, and a broken law
do show secrets
do xp 5
do power Office -6
reply It is a shopping list. The last item is a hidden room.
echo LetterHunted 55
answer Stamp | Stamp it as delivered | trade Bargaining 2 | The clerk is free of it
do person Nineteen
do filings 90
reply It reads the stamp, sits down, and folds its hands.
echo LetterArrives 55 LetterHunted 30
echo LetterArrives
form gift
mood good
when 3 7
why The letter found the one it was meant for.
speaker A Thank You Note
say "It was nine hundred years late, and still good news."
do loot 2 Gilded
do filings 60
echo LetterHunted
form elite
mood bad
when 2 6
why Somebody wants that letter unread.
speaker Reader of Letters
say "You have read it," says a voice, "and I have not. Unfair."
do elite Reader of Other People's Letters
crossing ColdKitchen
name Soup for Seven
wave 1
speaker Lonely Cook
stand SM_TraderFolk
prop SM_Moor_FirePit 120 130 60
say A table is laid for seven. Six plates are clean.
say The cook stirs a pot that has not been warm for a long while.
say "Sit," she says. "They are only late."
answer Sit | Sit down and eat with her | | Warm food, a slow hour, and guests may come
do heal 30
do boon Hale
do wake 1100
reply It is good soup. Halfway through, something knocks a chair over.
echo CookFollows 50 LateGuests 35
answer Tell | Tell her they are not coming | | The truth costs her. She gives you their share
do loot 2 Etched
do tonic 1
reply She nods, and folds six napkins very neatly.
echo CookFollows 40 LateGuests 40
answer Cook | Take the spoon and warm the pot | origin Cook | The best meal on this floor
do heal 60
do boon Swift
do boon Hale
reply She tastes it. She writes something down. She tastes again.
echo CookFollows 70 LateGuests 20
echo CookFollows
form visitor
mood good
when 2 5
why The cook has moved her table to where people come.
speaker Lonely Cook
stand SM_TraderFolk
prop SM_Moor_FirePit 120 130 60
say "Two of them came after all. So I made more."
do heal 100
do tonic 2
do boon Hale
echo LateGuests
form ambush
mood bad
when 2 5
why The guests of the cold kitchen are late, and hungry.
speaker The Six Guests
say Six of them, in evening dress, and they remember the seventh chair.
do ambush people 5
crossing GlassDuel
name The Practice Partner
wave 1
speaker Bo Halloran
stand SK_Bellwarden Guard
prop SM_Stage 300 0 200
say A broad man taps his gloves together on an empty stage.
say "Everyone down here fights as if they meant it," he says.
say "Show me one round where nobody has to die."
answer Spar | Fight him for the fun of it | | An elite who hits hard, with a prize
do elite Bo's Best Friend
do xp 6
reply "Not me," he laughs. "Him. I only hold the towels."
echo BoxerCheers 30 BadLoser 55
answer Watch | Watch him box his shadow | | You learn something small
do boon Sharp
reply His shadow is better. He knows. He bows to it.
echo BoxerCheers 30 BadLoser 55
answer Duel | Offer him a proper salute first | origin Duelist | He teaches you his guard
do boon Sharp
do boon Hale
do person Bo
reply He has waited eleven years for someone to do that.
echo BoxerCheers 70 BadLoser 20
echo BoxerCheers
form help
mood good
when 2 7
why The boxer has bet on you.
speaker Bo Halloran
stand SK_Bellwarden Cheer
say "Get up! I have money on you!"
do helper SK_Bellwarden
do person Bo
echo BadLoser
form elite
mood bad
when 2 5
why Bo's best friend does not like losing.
speaker Bo's Other Friend
say "The first round was friendly. That was the first round."
do elite The Second Round
crossing PearlScales
name The Honest Scales
wave 1
speaker Mirelle Glasseye
stand SK_Wickblade Talk
prop SM_Moor_LensBench 170 0 150
say A woman weighs a lens against a dead moth.
say "The moth wins," she says. "Shall we weigh something of yours?"
say The pointer already leans a little toward you.
answer Purse | Put your purse on the scales | filings 60 | A thing of the same weight
do loot 1 Gilded
reply The pointer trembles. "Fair," she says, almost sadly.
echo ScalesTip 50 FalseWeight 50
answer Blood | Weigh a drop of your blood | | It costs health. A thing of the same weight
do heal -15
do loot 1 Gilded
reply It weighs more than it should. She does not say why.
echo FalseWeight 50 ScalesTip 30
answer Thumb | Show her where her thumb is | trade Bargaining 3 | She pays for your silence
do loot 1 Gilded
do lens 1
do person Mirelle
reply She lifts the thumb, looks at it, and laughs.
echo ScalesTip 55 FalseWeight 30
echo ScalesTip
form letter
mood good
when 2 6
why The honest scales have moved in your favor.
speaker Mirelle Glasseye
say "I weighed it again at home. I owe you the difference."
do lens 1
do filings 80
do person Mirelle
echo FalseWeight
form price
mood bad
when 2 5
why The thing you bought weighed more than she said.
speaker The Pointer
say The difference has to come from somewhere. Today it is you.
do heal -20
do loud 120
crossing DrownedChoir
name Three Voices, One Missing
wave 1
speaker Tide Cantor
stand SK_Cantor Conduct
stand SK_Cantor Kneel
prop SM_OrganPipes 240 0 240
say Three singers stand around a gap where a fourth should be.
say Every time they reach the high note, they stop and look at it.
say They look at you now.
answer Sing | Take the empty place and sing | | Badly, but with feeling
do heal 25
do power Choir 5
do wake 1200
reply You are terrible. The note is held. They weep a little.
echo ChoirRemembers 45 WrongNote 40
answer Hush | Tell them the fourth has drowned | | They stop singing. All of them
do fight TideCantor 2
do power Choir -5
reply They knew. They had agreed not to say it.
echo WrongNote 60
answer Fourth | Sing the high note as you were taught | origin ChoirOrphan | They open the old way for you
do open
do show secrets
do power Choir 6
reply You swore you had forgotten it. Your throat had not.
echo ChoirRemembers 50 WrongNote 30
echo ChoirRemembers
form help
mood good
when 3 7
why The choir has kept a place for you.
speaker Tide Cantor
stand SK_Cantor Conduct
say Three voices start up in the wall, and hold you upright.
do heal 60
do helper SK_Cantor
echo WrongNote
form room
mood bad
when 2 6
why You left a wrong note behind, and it has grown.
speaker The Wrong Note
say The whole floor hums half a tone too low. Foes like it.
do loud 140
do ambush TideCantor 2
crossing CaptainsGame
name The Captain Bets Again
wave 1
speaker Captain Lorn Weir
stand SK_Harrier Sit
prop SM_Moor_Barrels 140 100 60
say A captain without a ship deals cards on a barrel.
say "High card wins," he says. "I have lost only once."
say He looks at the place where his ship would be.
answer Play | Play for what is on the table | filings 50 | Half the time you win
do gamble 150
reply The cards are damp and tell nobody anything.
echo CaptainPays 50 CaptainOwes 50
answer Listen | Let him tell you how he lost her | | He knows the way down
do show hatch
do xp 5
reply It was the tide, and his brother, and the tide again.
echo CaptainPays 35 CaptainOwes 50
answer Watch | Watch his sleeves, not his cards | trade Listening 2 | You will not lose
do filings 120
reply "Ah," he says, and puts four queens back on the barrel.
echo CaptainOwes 50
echo CaptainPays
form visitor
mood good
when 2 6
why The captain has won, and wants to tell you.
speaker Captain Lorn Weir
stand SK_Harrier Cheer
say "I won a boat! It has no bottom, but it is a boat."
say He insists that you take half of what was inside.
do chest 2 Gilded
do person Weir
echo CaptainOwes
form ambush
mood bad
when 2 5
why The captain has bet with your name.
speaker Card Players
say "The captain says you will pay for him," says the first of them.
do ambush BombRunner 3
crossing WaxFigure
name Somebody Made of Wax
wave 1
speaker Wax Figure
stand SK_Wickblade Fidget
prop SM_TallMirror 220 0 170
say A wax figure stands before a mirror. It has your coat.
say It does not have your face yet. It has started on the ears.
say When you lift your hand, it lifts its own a little early.
answer Finish | Let it finish the face | | You will have company, for good or bad
do xp 7
reply It works quickly. It makes you a little better looking.
echo TwinHelps 50 TwinHunts 50
answer Melt | Melt it down | | Wax, a wick, and something hidden inside
do loot 1 Gilded
do parts 2
reply There was a small brass key where the heart goes.
echo TwinHunts 30
answer Teach | Teach it your best trick | habit Showman | It becomes your second pair of hands
do helper SK_Wickblade
do boon Sharp
reply It bows to an audience you had not noticed.
echo TwinHelps 55 TwinHunts 30
echo TwinHelps
form help
mood good
when 3 8
why Your wax double has been looking for you.
speaker Your Wax Double
stand SK_Wickblade Guard
say It wears your face, slightly melted, and stands in front of you.
do helper SK_Wickblade
echo TwinHunts
form elite
mood bad
when 2 6
why Your wax double thinks there should be only one.
speaker Your Wax Double
say It has finished the face. Now it only needs the rest.
do elite The Better Looking One
crossing StuckHarrier
name Rope's End
wave 1
speaker Perrin Caul
stand SK_Harrier Use
prop SM_AnchorFallen 210 0 180
say A man hangs upside down from an anchor chain, reading a map.
say "I am not stuck," he says. "I am looking at it from here."
say It is your map. You had not missed it yet.
answer Down | Let him down | | You get the map back, with more on it
do show secrets
do show chests
reply He has drawn in three things that you had walked past.
echo ThiefTips 45 ThiefSells 40
answer Leave | Take the map and leave him hanging | | Whoever hung him there may return
do show hatch
do fight BombRunner 2
reply "Fair," he says. Then, louder: "They are over here!"
echo ThiefSells 50
answer Knot | Tie a better knot, then talk | trade Wayfinding 3 | He answers every question
do show secrets
do show chests
do person Perrin
reply He admires the knot for some time. Then he tells you all.
echo ThiefTips 70 ThiefSells 20
echo ThiefTips
form letter
mood good
when 2 5
why The map thief has sent you a map.
speaker Perrin Caul
say "I drew this floor for you. I hardly took anything."
do show secrets
do show chests
do open
do person Perrin
echo ThiefSells
form ambush
mood bad
when 2 5
why The map thief has sold the way you walk.
speaker Buyers of Maps
say They hold a drawing of this floor. You are on it, as a cross.
do ambush BombRunner 4
crossing SleepingEngine
name The Engine Dreams
wave 1
speaker Old Engine
stand SM_PumpEngine
prop SM_ValveWheel 80 150 60
say An engine the size of a chapel turns over in its sleep.
say Every few breaths it mutters a number and lets out steam.
say The red wheel says STOP. Somebody has added: please don't.
answer Stop | Turn the red wheel | | Quiet, and whoever lived off its warmth
do hush 60
do fight any 3
reply It stops in the middle of a number. Something had been listening.
echo EngineDebt 60
answer Oil | Oil it and let it sleep | tonic 1 | It works better, and somewhere below too
do boon Swift
do filings 70
reply It purrs. The whole floor walks a little lighter.
echo EngineHelps 50 EngineDebt 35
answer Wake | Wake it, one valve after another | class Clockwright | It clears a room for you
do carry 3
do parts 3
reply "Forty one," it says, wide awake, and clears its throat.
echo EngineHelps 55 EngineDebt 30
echo EngineHelps
form room
mood good
when 3 7
why The engine you were kind to is warm down here too.
speaker Warm Pipes
say The pipes on this floor are warm, and they point somewhere.
do boon Hale
do boon Swift
do chest 2 Etched
echo EngineDebt
form price
)~",
	R"~(mood bad
when 2 5
why The engine you stopped used to pump this floor.
speaker Cold Water
say Nobody has pumped here since you turned the wheel.
do heal -15
do ambush GutterEel 3
crossing MothFuneral
name A Small Funeral
wave 1
speaker Jory Bell
stand SK_Priest Kneel
prop SM_LanternStand 130 90 0
say A young man buries a moth in a matchbox.
say "She followed my lamp for six floors," he says.
say "Would you say a few words? I only know bells."
answer Speak | Say a few true words | | It takes a moment. Moths come to listen
do heal 20
do fight CinderMoth 3
reply You say them. The air fills with wings, not all of them sad.
echo MothsFollow 30 CasterRings 35 DarkFollows 35
answer Coin | Leave a coin for the ferry | filings 30 | He rings his bell for you
do boon Lucky
reply He rings once. It is exactly the right amount.
echo CasterRings 70
answer Light | Let your lamp follow the box down | class Wickblade | The moths know you now
do carry 1
do boon Sharp
reply For a moment the matchbox is the brightest thing on the floor.
echo MothsFollow 55 DarkFollows 30
echo MothsFollow
form help
mood good
when 2 6
why The moths have decided whose lamp to follow.
speaker The Moths
say They come in a cloud, from every side, and sit on your foes.
do carry 2
do dark 10
echo CasterRings
form gift
mood mixed
when 2 6
why Somewhere above, a bell is cast in your name.
speaker Jory Bell
say "It came out a little loud. I hope you like loud."
do lens 1
do loud 125
do person Jory
crossing TwoHatches
name The Wrong Way Down
wave 1
speaker Lune Abery
stand SK_Wizard Fidget
prop SM_DescentHatch 220 0 200
say A woman walks in her sleep around a hatch that is painted on.
say "Not this one," she says, eyes shut. "This one bites."
say A second hatch, equally painted, smiles slightly.
answer Lead | Lead her away from it | | She talks while she walks
do show hatch
do show secrets
reply She tells the truth all the way, in the wrong order.
echo SleeperTells 30 HatchBites 55
answer Knock | Knock on the painted hatch | | Something opens it from the inside
do fight MirrorEelet 3
do chest 2 Gilded
reply "Told you," says the woman, and turns over standing up.
echo HatchBites 45
answer Dream | Ask her what she dreams | trade Listening 3 | The next floors, told in advance
do show chests
do xp 8
do person Lune
reply She describes your next bad day, and how it ends well.
echo SleeperTells 55 HatchBites 30
echo SleeperTells
form letter
mood good
when 1 4
why The sleepwalker has dreamed this floor for you.
speaker Lune Abery
say "I dreamed of the third room. Take the left side."
do show foes
do show chests
do show hatch
do person Lune
echo HatchBites
form room
mood bad
when 2 5
why The painted hatch has followed you down.
speaker The Painted Hatch
say One of the doors on this floor was not there yesterday.
do ambush MirrorEelet 4
crossing WidowsLedger
name The Widow's Ledger
wave 1
speaker Widow Sark
stand SK_Bellwarden Sit
prop SM_SealedCabinet 190 0 170
say A widow writes in a book as thick as a doorstep.
say "You are on page forty," she says. "You are not even late yet."
say She turns the book, so that you can see your name.
answer Settle | Pay page forty | filings 100 | A clean page, and a good word
do boon Lucky
do person Sark
reply She draws a line. It is the straightest you ever saw.
echo LedgerKind 40 LedgerDue 45
answer Tear | Tear out the page | | It burns well. She has a copy
do xp 5
do fight ShieldBailiff 2
reply "They all do that," she says, and rings for somebody.
echo LedgerDue 65
answer Read | Ask who else is in the book | origin Debtor | She trusts people who owe
do show chests
do filings 90
reply You know the names. One of them pays you on the spot.
echo LedgerKind 50 LedgerDue 25
echo LedgerKind
form gift
mood good
when 2 6
why The widow has written a kind word in the margin.
speaker Widow Sark
say "Paid on time. I had forgotten what that looks like."
do filings 160
do tonic 1
echo LedgerDue
form visitor
mood bad
when 3 6
why The widow keeps copies.
speaker The Widow's Clerk
stand SK_Usher Talk
say "Page forty," says the clerk. "And the price of the page."
answer Pay | Pay for both | filings 120 | The clerk leaves
do power Office 2
reply It thanks you and corrects a comma.
answer Fight | Tear the clerk's page out too | | It has brought company
do fight BrassUsher 3
reply It closes the book very slowly.
crossing FrozenArm
name A Hand in the Ice
wave 1
speaker Grist
stand SM_IceBlock
prop SM_LanternStand 130 -140 40
say A hand sticks out of a block of ice. It holds a ticket.
say The ticket says: THAW ON ARRIVAL. The date is long past.
say The fingers move when you read it aloud.
answer Thaw | Thaw it with your lamp | | It takes an age, and the dripping carries
do wake 1300
do person Grist
do parts 2
reply A diver steps out, coughs, and asks who won.
echo DiverThawed 45 ThawCrack 40
answer Ticket | Take the ticket | | It is still valid somewhere
do filings 70
reply The fingers close on nothing, then point downward.
echo ThawCrack 50
answer Break | Strike the ice along the grain | class Bellwarden | Out in one blow
do person Grist
do loot 1 Gilded
do parts 3
reply One clean blow. He was a wreck diver. He pays like one.
echo DiverThawed 65 ThawCrack 25
echo DiverThawed
form visitor
mood good
when 2 6
why The man from the ice has warmed up.
speaker Grist
stand SK_Diver Talk
say "I went back for my things. Take half. I have two of everything."
do parts 5
do loot 1 Gilded
do person Grist
echo ThawCrack
form room
mood bad
when 2 5
why Something else was in that ice.
speaker Meltwater
say Wet footprints cross this floor. They get larger as they go.
do ambush any 3
do elite What Was Under the Ice
crossing CatWithKey
name The Cat Has a Key
wave 1
speaker A Gray Cat
stand SM_CritterCat
prop SM_SealedCabinet 190 0 160
say A cat sits on a locked cabinet with a key on its collar.
say It looks at the lock, then at you, then at your lunch.
say It is quite clear who is in charge here.
answer Feed | Give it your lunch | health 8 | The cabinet opens
do chest 2 Gilded
do trust 3
reply It eats first. Then it lets you find the key yourself.
echo CatKeeper 25 CatBrings 25 CatGrudge 35
answer Grab | Reach for the key | | Scratches, and it knows other cats
do chest 1 Etched
do heal -12
reply You have the key. The cat has your opinion of yourself.
echo CatGrudge 50
answer Wait | Sit down and look elsewhere | trade Fieldcraft 2 | Cats like good manners
do chest 2 Gilded
do show secrets
reply After a while there is a cat on your knee, and a key.
echo CatBrings 60 CatGrudge 25
echo CatKeeper
form visitor
mood good
when 3 7
why The cat's keeper would like to thank you.
speaker Quince
stand SM_TraderFolk
prop SM_CritterCat 40 80 40
say "She speaks well of you. She speaks well of nobody."
do chest 2 Gilded
do show secrets
do person Quince
echo CatBrings
form gift
mood good
when 2 4
why The cat has left something for you.
speaker A Gray Cat
stand SM_CritterCat
say It is dead, it is shiny, and it was meant kindly.
do loot 1 Gilded
do parts 2
echo CatGrudge
form price
mood bad
when 2 5
why The cat has told the others.
speaker Many Cats
say Something was sick in your boot. Your steps are loud today.
do loud 130
do heal -8
crossing BrokenChoice
name The Lever Without a Label
wave 1
speaker The Lever
stand SM_Lever
say A lever stands in the middle of the room.
say Somebody has scratched off the label and left a note.
say "I pulled it. I am sorry. I would pull it again."
answer Pull | Pull it | | Half the time filings pour out
do gamble 120
do xp 4
reply Far away something large changes its mind.
echo LeverGood 50 LeverBad 50
answer Tie | Tie it so that nobody can | | Whoever wrote the note is grateful
do tonic 1
do filings 30
reply You feel responsible. It is an unusual feeling down here.
echo LeverGood 30 LeverBad 35
answer Follow | Follow the wire behind the wall | trade Salvaging 2 | You will know before you pull
do parts 3
do open
reply The wire ends in a hidden room. The lever only opens it.
echo LeverGood 40 LeverBad 30
echo LeverGood
form room
mood good
when 2 6
why The lever you touched did something here.
speaker An Open Wall
say A wall has slid aside. Behind it somebody has left the light on.
do chest 3 Gilded
echo LeverBad
form room
mood bad
when 2 6
why The lever you pulled did something here.
speaker An Open Cage
say On this floor all the cages are open. All of them are empty.
do ambush any 5
crossing TwoFlags
name A Flag on Each Side
wave 1
speaker Two Lookouts
stand SK_Bailiff Guard
stand SK_Runner Fidget
prop SM_Moor_Barrels 210 0 200
say A bailiff and a bomb runner guard the same six barrels.
say Each has painted a flag on his side. The paint has run together.
say "You," they both say. "Whose are these?"
answer Office | Say they belong to the Brass Office | | Friends in brass. The runner will not agree
do power Office 8
do power Hands -6
do fight BombRunner 1
do filings 60
reply The bailiff writes you a receipt while the runner lights a fuse.
echo OfficeThanks 40 HandsSting 45
answer Hands | Say they belong to whoever carries them | | Friends among the Free Hands, not in brass
do power Hands 8
do power Office -6
do fight ShieldBailiff 1
do loot 1 Etched
reply "I like this one," says the runner, and starts to carry.
echo HandsThanks 40 OfficeFine 45
answer Mine | Say they are yours, and mean it | power Hands 10 | Six barrels, no friends
do loot 2 Gilded
do power Office -4
do power Hands -4
reply They look at each other. Nobody had thought of that.
echo OfficeFine 50 HandsSting 50
echo OfficeThanks
form gift
mood good
when 2 6
why The Brass Office has filed you under Useful.
speaker The Brass Office
say "For six barrels, correctly assigned. Sign here, here and here."
do filings 140
do power Office 2
echo OfficeFine
form visitor
mood bad
when 2 6
why The Brass Office has found out about the barrels.
speaker Office Collector
stand SK_Bailiff Talk
say "Six barrels, wrongly described. There is a fine for that."
answer Pay | Pay the fine | filings 110 | He stamps your hand
do power Office 4
reply The stamp says: FORGIVEN, ONCE.
answer Fight | Describe him wrongly too | | He has brought a colleague
do fight ShieldBailiff 2
do power Office -4
reply He is still filling in the form when it begins.
echo HandsThanks
form trader
mood good
when 2 6
why The Free Hands remember who carried and who stamped.
speaker A Free Hand
stand SK_Runner Talk
prop SM_Moor_Barrels 180 0 160
say "For you, the price it had before it fell off the boat."
do shop 60
do power Hands 2
echo HandsSting
form ambush
mood bad
when 2 5
why The runner has told the others whose barrels they were.
speaker Free Hands
say Something rolls across the floor toward you. Then five more.
do ambush BombRunner 4
)~",
	R"~(crossing HarbourCat
name A Raft Going Up
wave 2
speaker Dov Pitch
stand SM_TraderFolk
prop SM_TiltRaft 230 60 120
say A boat builder floats past on a raft, against the current.
say "Going up," he says. "Room for one parcel, or one passenger."
say He is not entirely sure how he does it either.
answer Parcel | Send a parcel up to the harbor | tonic 1 | It pays for itself on the way
do filings 130
reply He sniffs at it, nods, and is carried off upward.
echo RaftReturns 35 CurrentTurns 50
answer Ask | Ask him how he steers | | He draws you the currents
do show hatch
do show chests
reply "Mostly I lean," he says, and draws you where the water goes.
echo RaftReturns 40 CurrentTurns 45
answer Patch | Patch his raft while he talks | origin RaftChild | He will build for you one day
do person Dov
do loot 1 Gilded
reply He watches your knots with his mouth open.
echo RaftReturns 70 CurrentTurns 20
echo RaftReturns
form trader
mood good
when 3 7
why The raft that went up has come down again.
speaker Dov Pitch
stand SM_TraderFolk
prop SM_TiltRaft 230 60 120
say "Your parcel arrived. They sent things back. Most are for sale."
do shop 70
do person Dov
echo CurrentTurns
form room
mood bad
when 2 5
why The currents have turned since the raft came by.
speaker High Water
say What used to drift away from you now drifts toward you.
do ambush GutterEel 4
crossing JudgeAlone
name Court Is in Session
wave 2
speaker Old Bettany
stand SK_Priest Sit
prop SM_SeatRow 240 0 200
say An old judge sits before empty benches and hits a drum.
say "The case of the last loaf," she says. "You are the jury."
say A baker and a hungry child look at you. The loaf is gone.
answer Child | Find for the child | | The baker wants his money from somebody
do xp 6
do heal 15
reply "Justice has crumbs on its chin," says the judge.
echo JudgeWrites 35 BakerAngry 50
answer Baker | Find for the baker | | He pays his jurors well
do filings 90
reply He pays in small coins, one of them bitten.
echo BakerAngry 50 JudgeWrites 30
answer Loaf | Ask who ate the other half | trade Listening 2 | The truth, which is worth more
do filings 60
do loot 1 Gilded
do person Bettany
reply The judge goes red, and hides her napkin.
echo JudgeWrites 50 BakerAngry 30
echo JudgeWrites
form letter
mood good
when 2 6
why The old judge has put your name in her records.
speaker Old Bettany
say "Let it be known: this one may pass, and may keep the change."
do hush 60
do boon Lucky
do person Bettany
echo BakerAngry
form ambush
mood bad
when 2 5
why The baker has appealed.
speaker The Baker's Friends
say They have flour on their boots and rolling pins in their hands.
do ambush people 4
crossing PowderRoom
name Do Not Sneeze
wave 2
speaker Corrin Flint
stand SK_Runner Kneel
prop SM_OilBarrel 160 90 60
prop SM_OilBarrel 160 -90 60
say A powder maker crawls along the floor, sweeping black dust.
say "Eleven grams," she whispers. "I have lost eleven grams."
say You notice the dust on your own boots.
answer Stand | Stand very still and let her sweep | | It takes a while. She is generous with powder
do boon Sharp
reply She brushes your boots, thanks them, and forgets you.
echo PowderGift 30 PowderTrail 55
answer Stamp | Stamp your boots clean | | That is one way to find eleven grams
do heal -15
do wake 1400
do loot 2 Etched
reply There they are.
echo PowderGift 20 PowderTrail 55
answer Weigh | Sift it with a steady hand | class Clockwright | Powder for her, and some for you
do person Corrin
do carry 2
reply Eleven grams, and a twelfth that nobody mentions.
echo PowderGift 55 PowderTrail 30
echo PowderGift
form help
mood good
when 2 7
why The powder maker owes you a loud favor.
speaker Corrin Flint
stand SK_Runner Cheer
say "Heads down!" shouts somebody who sounds delighted.
do carry 3
do person Corrin
echo PowderTrail
form price
mood bad
when 1 3
why There was still some powder in your boots.
speaker Your Boots
say You have been leaving a black line for whole floors.
do loud 140
do ambush LanternCrab 2
crossing TwinsArgue
name Dunn and Dunn
wave 2
speaker Dunn and Dunn
stand SK_Bellwarden Talk
stand SK_Harrier Talk
say Two twins argue about which of them was hired first.
say "We guard this door," says one. "From the outside," says the other.
say The door behind them has been open for some time.
answer First | Say the left one was first | | One friend, and one who is not
do fight people 1
do filings 60
reply "Told you," says the left one, and steps aside politely.
echo TwinsHelp 45 TwinsSulk 45
answer Both | Hire both for one floor | filings 70 | One fights at your side, one keeps count
do helper SK_Bellwarden
reply They shake your hand at the same time.
echo TwinsHelp 40 TwinsSulk 45
answer Fee | Offer both the fee of one | trade Bargaining 2 | They are too busy counting to refuse
do helper SK_Harrier
do person Dunns
reply Each believes the other is paying.
echo TwinsHelp 65 TwinsSulk 25
echo TwinsHelp
form help
mood good
when 2 6
why The twins have agreed on something: you.
speaker Dunn and Dunn
stand SK_Bellwarden Guard
say "Left!" shouts one. "My left or yours?" shouts the other.
do helper SK_Bellwarden
do person Dunns
echo TwinsSulk
form price
mood bad
when 2 5
why The right twin has been talking about you.
speaker The Right Twin
say He tells everyone who will listen. On this floor everyone listens.
do loud 135
crossing HerbWoman
name Bitter Water
wave 2
speaker Ysmay Tarn
stand SK_Priest Use
prop SM_MurkyFont 170 0 150
say A woman drops leaves into a murky font and counts under her breath.
say "Nine makes you well," she says. "Ten makes you honest."
say She has clearly lost count.
answer Drink | Drink it | | Well, or honest
do heal 60
do loud 115
reply You feel wonderful, and tell her what you think of her hat.
echo HerbsGrow 30 BitterAfter 55
answer Count | Count the leaves with her | | You learn the mixture
do tonic 1
do parts 1
reply Nine. She holds the tenth up to the light and eats it.
echo HerbsGrow 35 BitterAfter 50
answer Pick | Bring her the leaf she is missing | trade Fieldcraft 2 | She fills your flasks
do tonic 3
do person Ysmay
reply She had been looking for that one since spring.
echo HerbsGrow 65 BitterAfter 25
echo HerbsGrow
form gift
mood good
when 2 5
why The herb woman's leaves have grown down to you.
speaker Ysmay Tarn
stand SM_Harbour_Plant_Tideleaf
say Between the stones grows something with your name on a label.
do heal 50
do tonic 2
do person Ysmay
echo BitterAfter
form price
mood bad
when 1 3
why It was ten leaves after all.
speaker An Honest Stomach
say Your stomach tells the whole floor exactly how it feels.
do heal -18
do loud 125
crossing RunawayBailiff
name Off Duty
wave 2
speaker Osk
stand SK_Bailiff Kneel
prop SM_BailiffDoor 150 90 200
say A bailiff has leaned his door against the wall and sits behind it.
say "If anyone asks," he says, "I am still guarding."
say Two pairs of brass boots come down the corridor.
answer Hide | Tell them he went the other way | | They go. The Office remembers liars
do power Office -4
do person Osk
reply They salute you and march off, in step, the wrong way.
echo OskReturns 50 BootsReturn 35
answer Point | Point at the door | | They pay for that. He will not forget it
do power Office 6
do filings 100
do fight ShieldBailiff 1
reply He stands up, sighs, and picks up his door.
echo BootsReturn 20 OskGrudge 50
answer Quit | Write him a resignation | origin Clerk | It holds. He is a free man
do person Osk
do power Hands 5
do xp 6
reply It has three seals and no mistakes. The boots read it and weep.
echo OskReturns 55 BootsReturn 30
echo OskReturns
form help
mood good
when 3 7
why The bailiff who quit still has his door.
speaker Osk
stand SK_Bailiff Guard
say A door you know slams down between you and the worst of it.
do helper SK_Bailiff
do person Osk
echo BootsReturn
form ambush
mood bad
when 2 5
why The brass boots have come back, less politely.
speaker Brass Boots
say "He did not go the other way," they say.
do ambush ShieldBailiff 3
echo OskGrudge
form elite
mood bad
when 3 6
why The bailiff you pointed at has a door and a long memory.
speaker Osk's Door
say The door comes round the corner first. It has your outline on it.
do elite The Door That Was Pointed At
crossing LampMaker
name Glass Blown Upward
wave 2
speaker Thessa Wick
stand SK_Clockwright Build
prop SM_PaperLantern 90 120 40
prop SM_Moor_LensBench 170 0 150
say A lamp maker blows glass. The bubble rises and will not come down.
say "It wants to be a moon," she says. "Everything I make does."
say Seven moons already hang under the ceiling.
answer Hold | Climb up and bring one down | | It burns your fingers and shows you things
do heal -8
do show secrets
do show chests
reply From up there the floor looks almost arranged.
echo MoonsLight 35 MoonsFall 50
answer Buy | Buy the smallest moon | filings 50 | A lens, still warm
do lens 1
reply It sits in your palm and tugs, very gently, toward the sky.
echo MoonsLight 30 MoonsFall 55
answer Smother | Close the vents for her | trade Salvaging 1 | They come down, all seven
do lens 1
do parts 2
do person Thessa
reply They settle on the bench like tired birds.
echo MoonsLight 65 MoonsFall 25
echo MoonsLight
form room
mood good
when 2 6
why One of the lamp maker's moons has drifted down here.
speaker A Small Moon
stand SM_PaperLantern
say It hangs over the way you should go, and shines on what is hidden.
do show secrets
do show hatch
do show chests
do person Thessa
echo MoonsFall
form room
mood bad
when 2 5
why One moon was too heavy.
speaker Broken Glass
say Somewhere a moon has come down, and it has woken people.
do wake 1500
do dark 15
crossing ArmourersLast
name The Left Glove
wave 2
speaker Una Strake
stand SK_Bellwarden Build
prop SM_Moor_Forge 230 0 200
say An armorer has made four hundred left gloves.
say "The order said a pair for everyone," she says. "I am half done."
say Nobody has come to collect them.
answer Wear | Try one on | | It fits, on the wrong hand
do loot 1 Gilded
reply You decide that it looks deliberate.
echo GlovesPaid 45 GloveOrder 40
answer Right | Tell her to start on the right ones | | She pays for good news
do boon Hale
do filings 40
reply She lays down her hammer, looks at it, and picks it up again.
echo GlovesPaid 40 GloveOrder 40
answer Melt | Melt fifty and sell her the bars | trade Salvaging 3 | She gets her iron. You get the rest
do parts 6
do person Una
reply Three hundred and fifty. "Better odds," she says.
echo GlovesPaid 70 GloveOrder 20
echo GlovesPaid
form visitor
mood good
when 3 7
why Somebody has collected four hundred gloves.
speaker Una Strake
stand SK_Bellwarden Talk
say "A regiment of left handed men. Can you believe it?"
do loot 2 Gilded
do person Una
echo GloveOrder
form ambush
mood bad
when 2 6
why The order for the gloves was never canceled.
speaker The Regiment
say They all wear one glove. They want to know about the other.
do ambush people 5
crossing DoctorsHands
name The Doctor Is Shaking
wave 2
speaker Pallas Moor
stand SK_Wizard Use
prop SM_SpecimenCrate 130 100 60
say A doctor holds a needle and cannot thread it.
say "My hands are fine," he says. "It is the room that shakes."
say His patient, a large hound, watches the needle.
answer Thread | Thread it for him | | The hound will remember your smell
do parts 1
do trust 3
reply One stitch each. The hound licks the needle, then you.
echo HoundThanks 30 HoundBites 55
answer Patient | Ask him to look at you first | | The hound waits. Not patiently
do heal 80
do fight KelpHound 2
reply He mends you in a minute. That was the hound's minute.
echo HoundBites 50 HoundThanks 20
answer Steady | Steady the room | class Bellwarden | You find out what is shaking it
do heal 60
do carry 2
do person Pallas
reply You set your maul down once. The room apologizes.
echo HoundThanks 70 HoundBites 20
echo HoundThanks
form help
mood good
when 2 7
why Somebody else has your smell in his nose.
speaker A Mended Hound
say He has five stitches, and knows who held the thread.
do carry 1
do heal 20
do person Pallas
)~",
	R"~(echo HoundBites
form ambush
mood bad
when 2 5
why The hound had to wait, and it told its brothers.
speaker Impatient Hounds
say They have followed the smell of clean bandages.
do ambush KelpHound 4
crossing NobodyCounted
name Nim
wave 2
speaker Nim
stand SK_Wickblade Fidget
say Somebody is standing next to you. You are not sure since when.
say "Do not worry," says the small person. "Nobody ever counts me."
say Your satchel is a little lighter, or a little heavier.
answer Count | Count them. Out loud. One | | It means more than you would think
do xp 5
do tonic 1
reply They look at you for a long time. "One," they say.
echo NimLeaves 30 NamesakeComes 55
answer Search | Search your satchel | | Something has been taken, or put in
do gamble 130
reply By the time you look up there is nobody there again.
echo NimLeaves 30 NimTakes 35 NamesakeComes 35
answer Hide | Show them how you walk unheard | habit SoftFeet | A pupil. Pupils bring things
do hush 50
do person Nim
reply They were behind you the whole time. So you both learn something.
echo NimLeaves 60 NamesakeComes 25
echo NimLeaves
form gift
mood good
when 2 4
why Somebody has been here and left no steps.
speaker Nobody
say On a clean stone lies something small, useful and slightly warm.
do tonic 1
do loot 1 Gilded
do person Nim
echo NimTakes
form price
mood mixed
when 2 4
why Something small is missing. Something small is there instead.
speaker Nobody
say Seventy filings are gone. In their place lies a drawing of you, smiling.
do fine 70
do show secrets
do boon Lucky
crossing PassengerWaits
name The Passenger
wave 2
speaker The Passenger
stand SK_Wizard Sit
prop SM_Moor_Seat 90 0 40
say A passenger sits on a trunk, where no line has ever run.
say "It is only a little late," they say. Their watch has no hands.
say The air smells of coal, very faintly.
answer Wait | Wait with them for a while | | Something changes. Nothing that hurts
do heal 40
do boon Swift
do person Passenger
reply Nothing comes. It is somehow a relief for both of you.
echo TrunkOpens 35 LateTrain 50
answer Trunk | Ask what is in the trunk | | They let you look, once
do loot 1 Moonlit
do dark 25
reply You remember opening it. You do not remember closing it.
echo TrunkOpens 30 LateTrain 50
answer Clock | Put hands on the watch | class Wizard | It begins to run, forward
do xp 12
do lens 1
reply "Ah," they say. "So that is what time it was."
echo TrunkOpens 70 LateTrain 20
echo TrunkOpens
form gift
mood good
when 3 8
why The passenger's trunk stands here. There is no passenger.
speaker A Trunk
stand SM_SeaChest
say A label says: FOR WHOEVER WAITED WITH ME.
do loot 2 Moonlit
echo LateTrain
form room
mood bad
when 3 8
why Something that was very late has arrived.
speaker The Late One
say Two lights at the end of a corridor that has no end.
do elite What Was Only a Little Late
crossing BarrelThief
name It Rolled Off by Itself
wave 2
speaker Free Hand
stand SK_Runner Talk
prop SM_SmugglerCart 220 0 190
say A bomb runner pushes a cart. It drips brass filings.
say "Found it," she says. "It was only slightly locked."
say Behind you somebody blows a very official whistle.
answer Hide | Hide the cart with her | | She shares. The whistle remembers
do power Hands 6
do power Office -4
do filings 80
reply Under a tarpaulin all carts look alike.
echo HandsThanks 45 OfficeFine 40
answer Whistle | Answer the whistle | | The Office pays finders. She throws things
do power Office 6
do power Hands -5
do fight BombRunner 2
do filings 60
reply She gives you a look, and then a lit fuse.
echo OfficeThanks 45 HandsSting 40
answer Buy | Buy the cart as it stands | trade Bargaining 1, filings 70 | Whatever is in it
do loot 3 Etched
do power Hands 4
reply She throws in the tarpaulin. You did not know that you wanted it.
echo HandsThanks 60 OfficeFine 25
crossing WetWill
name Last Will of a Living Man
wave 2
speaker Damp Gentleman
stand SK_Diver Sit
prop SM_InkVat 130 120 60
say A man in a diving suit writes his will on a wet wall.
say The letters run down as fast as he writes them.
say "Quick," he says. "You are the witness. What did I say first?"
answer Truth | Tell him what you read | | It was to give it all to charity
do heal 25
do filings 50
reply "Did I? How good of me," he says, and looks taller.
echo WillFound 40 NephewsCome 45
answer Lie | Say he left it to you | | He believes you. His nephews will not
do loot 2 Gilded
reply "Then you must be dear to me," he says, and shakes your hand.
echo NephewsCome 65 WillFound 20
answer Dry | Give him something dry to write on | origin TwiceDrowned | He sees that you know the water too
do tonic 2
do show secrets
reply You both look at the water, and neither of you says it.
echo WillFound 50 NephewsCome 30
echo WillFound
form letter
mood good
when 2 7
why A will has been read, and you are in it.
speaker Damp Gentleman
say "To the witness, who was there: my second best pocket."
do loot 1 Gilded
do filings 110
echo NephewsCome
form ambush
mood bad
when 2 6
why The nephews have read the will.
speaker Four Nephews
say They all have the same chin, and the same opinion of you.
do ambush DrownedDiver 4
crossing QuietLibrary
name Silence, Please
wave 2
from 6
speaker Page Keeper
stand SK_Priest Guard
prop SM_BookTower 200 150 160
say A keeper sits among the book towers, one finger on his lips.
say A sign says: THIS ROOM HAS BEEN QUIET FOR 212 YEARS.
say Your boots squeak.
answer Tiptoe | Take them off and tiptoe through | | He lets you read one page
do hush 60
do xp 6
reply 212 years and one day. He makes a small mark.
echo PageRead 45 DustSettles 40
answer Cough | Cough | | Two hundred years of dust come down
do heal -10
do loot 2 Etched
do wake 1300
reply Something falls off every shelf. Some of it is valuable.
echo DustSettles 60
answer Return | Return a book that is long overdue | trade Salvaging 1 | He had given up hope
do show secrets
do lens 1
reply He holds it to his chest and forgets the rule about crying.
echo PageRead 70 DustSettles 20
echo PageRead
form letter
mood good
when 2 5
why The page you read was about this floor.
speaker A Page
say You know this corridor. It was in the third paragraph.
do show secrets
do show foes
do xp 6
echo DustSettles
form room
mood bad
when 2 5
why The dust from the library has settled here.
speaker The Silence
say It is very quiet here. It is the kind of quiet that listens.
do loud 135
do ambush InkRay 2
crossing PumpOrDoor
name One Valve for Two
wave 2
speaker Pump Hand
stand SK_Runner Use
prop SM_ValveWheel 90 100 60
prop SM_PumpEngine 210 -120 220
say A pump hand holds a wheel with both arms. His feet slide.
say "Left floods the cellar," he pants, "right floods the shop."
say "I was going to have a sandwich."
answer Left | Turn it left, into the cellar | | Whatever lives in the cellar comes up
do fight GutterEel 3
do shop 85
reply The shop stays dry. The cellar comes upstairs.
echo PumpThanks 30 CellarFolk 35 RobbedTrader 35
answer Right | Turn it right, into the shop | | Goods float well
do loot 3 Etched
reply The shop goes by, item by item. You keep what stops.
echo CellarFolk 20 RobbedTrader 45
answer Hold | Hold it in the middle | class Bellwarden | He eats. Then he has a better idea
do tonic 1
do filings 90
reply You hold it. He eats, slowly, and looks at you with love.
echo PumpThanks 50 RobbedTrader 30
echo PumpThanks
form gift
mood good
when 2 5
why The pump hand has told his shift about you.
speaker Pump Hand
say Half a sandwich, wrapped in a map, wrapped in a pay packet.
do heal 40
do show chests
do filings 90
echo CellarFolk
form room
mood mixed
when 2 6
why The people from the cellar have moved here.
speaker Cellar Folk
stand SK_Diver Fidget
say Wet, cross, and with all their furniture. They leave a chest behind.
do ambush DrownedDiver 2
do chest 2 Etched
crossing MirrorSale
name Yesterday, Slightly Used
wave 2
speaker Seller of Mirrors
stand SM_TraderFolk
prop SM_TallMirror 200 130 150
prop SM_TallMirror 200 -130 150
say A trader sells mirrors that are one day late.
say In the first you see yourself come in. You look tired.
say In the second there is nobody yet.
answer First | Look into the first one | | You remember something you missed
do show chests
do xp 6
reply Yesterday you walked straight past it. Today you know.
echo MirrorLearns 45 TwinHunts 40
answer Second | Wait in front of the second one | | Somebody arrives, and means harm
do fight MirrorEelet 2
do loot 1 Gilded
reply It was not you. It was very nearly you.
echo MirrorLearns 30 TwinHunts 40
answer Price | Offer him yesterday's price | trade Bargaining 2 | He cannot argue with that
do shop 60
reply He opens his mouth, looks into a mirror, and closes it.
echo MirrorLearns 55 TwinHunts 30
echo MirrorLearns
form letter
mood good
when 1 3
why The late mirror has shown you today.
speaker A Late Mirror
say You have seen this floor. You came out of it alive, on the left.
do show hatch
do show foes
do boon Lucky
crossing KiteString
name A Kite Under Water
wave 2
speaker Kite Flier
stand SK_Harrier Use
say A woman flies a kite up a shaft full of water.
say "It is not a kite any more," she says. "It is the string now."
say Something on the other end is pulling back, politely.
answer Pull | Help her pull | | You will see what is on the hook
do fight InkRay 2
do parts 3
do loot 1 Etched
reply The kite comes down with somebody still attached.
echo KiteReturns 30 StringLoose 55
answer Cut | Cut the string | | It is hers. She is relieved, she says
do filings 50
do heal 15
reply She stands there with empty hands and learns how it feels.
echo KiteReturns 40 StringLoose 40
answer Tune | Listen to the string | trade Listening 1 | It carries voices from below
do show foes
do show hatch
reply They are talking about you. Not badly, on the whole.
echo KiteReturns 55 StringLoose 30
echo KiteReturns
form gift
mood good
when 2 6
why A kite has come down the shaft with your lamp painted on it.
speaker A Kite
say On its tail hang three things, tied with good knots.
do loot 1 Gilded
do tonic 1
do lens 1
echo StringLoose
form room
mood bad
when 2 5
why What was on the string is no longer on the string.
speaker The Other End
say It was polite for as long as it was tied.
do elite The Other End of the String
crossing GraveDigger
name Room for One More
wave 2
speaker Grave Digger
stand SK_Bellwarden Use
prop SM_SiltMound 170 0 170
say A man digs. The hole is your length. He looks up and measures.
say "Nothing personal," he says. "I like to be ahead of things."
say He has made it a comfortable one.
answer Lie | Lie down in it and rest | | You sleep well. The ground is thin
do heal 100
do wake 1000
reply Best sleep in weeks. You climb out, and he sighs.
echo DiggerWaits 50 EarlyGuests 50
answer Fill | Help him fill it in | | He finds what he buried by mistake
do chest 2 Gilded
reply "My lunch," he says. "And somebody's chest."
echo EarlyGuests 30 DiggerWaits 20
answer Joke | Tell him you have already used one | origin TwiceDrowned | He strikes you off the list
do boon Hale
do xp 8
reply He leafs through his book and finds you, crossed out, twice.
echo EarlyGuests 30 DiggerWaits 55
echo DiggerWaits
form help
mood good
when 3 8
why The grave digger would like you to be late.
speaker Grave Digger
stand SK_Bellwarden Guard
say "Not yet," says somebody with a shovel. "I have no room today."
do heal 50
do carry 1
echo EarlyGuests
form ambush
mood bad
when 2 5
why Somebody was already lying in that hole.
speaker Disturbed Sleepers
say They had only just got comfortable.
do ambush Siltling 6
crossing CrabOrchestra
name Music for Ten Claws
wave 2
speaker Bandleader
stand SK_Cantor Conduct
prop SM_Bandstand 260 0 280
say A bandleader has taught four crabs to clap in time.
say The fifth crab claps when it likes. It is the best of them.
say "One of them has to go," he says. "Which?"
answer Fifth | Send the fifth one away | | It leaves angry. It is quite large
do fight LanternCrab 1
do filings 80
reply The music is perfect now, and nobody listens.
echo FifthCrab 60
)~",
	R"~(answer Leader | Send the bandleader away | | The crabs are for it
do power Choir -4
do xp 6
do tonic 1
reply He bows, leaves, and is clapped out, almost in time.
echo FifthCrab 20 WrongNote 30 BellFriend 30
answer Join | Clap with the fifth | habit Showman | Something new is played tonight
do boon Swift
do boon Sharp
reply The other four stop. Then, one by one, they join in.
echo FifthCrab 20 BellFriend 55 WrongNote 25
echo FifthCrab
form elite
mood mixed
when 2 6
why The fifth crab has gone solo.
speaker The Fifth Crab
say You can hear it practice two rooms away. It has got better.
do elite The Fifth Crab, Solo
do chest 2 Gilded
crossing IcePostman
name Neither Snow
wave 2
speaker Frozen Postman
stand SK_Usher Fidget
prop SM_Icicles 160 0 120
say A postman has frozen in the middle of a step.
say His bag is full. The top letter is still steaming.
say Only his eyes move. They move to the bag.
answer Deliver | Deliver the top one yourself | | It is soup. Somebody is grateful
do heal 35
do person Tam
reply It says TAM, PIPES, THIRD GRATING. A small hand takes it.
echo BoyRepays 35 LetterHunted 50
answer Keep | Go through the bag | | Good things. The Office counts its letters
do loot 3 Etched
do power Office -6
reply His eyes follow you until you have left the room.
echo LetterHunted 55 OfficeFine 30
answer Thaw | Breathe on his key and wind him | class Clockwright | He finishes the step
do power Office 5
do filings 110
reply He completes the step, salutes, and is eleven years late.
echo LetterArrives 50 LetterHunted 30
crossing WheelOfPlates
name The Last Clean Plate
wave 2
speaker Plate Spinner
stand SK_Wickblade Conduct
prop SM_Stage 280 0 220
say A juggler keeps nine plates in the air and is very tired.
say "If I stop, they break," she says. "If I go on, I do."
say The tenth plate stands ready on the floor.
answer Catch | Catch as many as you can | | Six or seven. The rest is noise
do heal -6
do wake 1000
do filings 90
reply Seven. She looks at the two on the floor and laughs.
echo SpinnerRests 45 LateGuests 40
answer Tenth | Throw her the tenth | | She cannot help it. It is magnificent
do xp 9
do boon Swift
reply Ten. Nobody has ever done ten. Nobody saw it but you.
echo SpinnerRests 20 PlatesFall 55
answer Order | Tell her which one to drop first | companion | Your companion catches them all
do trust 6
do filings 110
reply One by one, into waiting hands. It is over in a minute.
echo SpinnerRests 60 PlatesFall 25
echo SpinnerRests
form visitor
mood good
when 2 6
why The plate spinner has slept, and has gone shopping.
speaker Plate Spinner
stand SK_Wickblade Cheer
say "I bought things that cannot break. Here, one is for you."
do loot 1 Moonlit
do heal 30
echo PlatesFall
form room
mood bad
when 1 4
why Ten plates have come down at once.
speaker The Plates
say You hear it from three floors away. So does everybody else.
do wake 2000
crossing TollOfTruth
name Pay With a Secret
wave 2
speaker Toll Keeper
stand SK_Cantor Sit
prop SM_ArenaGate 260 0 220
say The toll is one secret, spoken into a jar.
say The jar is nearly full. It whispers when you come close.
say "It must be true," says the keeper. "The jar can taste it."
answer Small | Tell it a small one | | The jar gives change
do filings 60
do hush 85
reply You never liked the hat. The jar is amused.
echo JarTells 45
answer Large | Tell it a large one | | It is lighter to carry afterwards
do boon Hale
do boon Swift
do xp 5
reply You feel lighter by exactly one secret.
echo JarTells 60 JarKeeps 40
answer Listen | Put your ear to the jar | trade Listening 2 | Everybody else's secrets
do show secrets
do show chests
do open
reply Most of them are about soup. One is about a wall.
echo JarKeeps 50 JarTells 30
echo JarTells
form ambush
mood bad
when 2 6
why The jar has been dropped, and your secret is out.
speaker Those Who Know
say They grin when they see you. They know about the hat.
do ambush people 4
echo JarKeeps
form letter
mood good
when 2 6
why The jar has kept its word, and sends you another's.
speaker The Toll Keeper
say "Yours is safe. Here is one that nobody needs any more."
do open
do show secrets
crossing WhaleTooth
name A Tooth the Size of a Door
wave 2
from 6
speaker Tooth Puller
stand SK_Runner Use
prop SM_WhaleRib 300 0 260
say Three ropes, one tooth, and a man who has done this once before.
say "He is asleep," he says. "Mostly. Take the third rope."
say The wall breathes in.
answer Rope | Take the third rope | | It comes out, or he wakes up
do parts 4
do wake 1500
reply It comes out. The wall breathes out, for a long time.
echo ToothPays 50 WallWakes 50
answer Sing | Hum it something first | | He sleeps deeper. So does the floor
do hush 55
do xp 4
reply You hum. The wall hums back, half a mile deep.
echo ToothPays 35 WallWakes 50
answer Leave | Persuade him to leave it in | trade Bargaining 1 | He sells you his ropes, and a story
do show secrets
do tonic 1
reply "It is a perfectly good tooth," he admits.
echo WallWakes 25 ToothPays 40
echo ToothPays
form trader
mood good
when 3 7
why The tooth has been sold, and there are shares.
speaker Tooth Puller
stand SK_Runner Cheer
say "It is a door now. A very good one. Look what I bought!"
do shop 70
do filings 60
echo WallWakes
form room
mood bad
when 2 6
why The wall has woken up with a toothache.
speaker The Wall
say The floor shakes itself like a wet dog.
do heal -12
do ambush ClingLamprey 3
crossing BrideOfBrass
name An Usher at the Altar
wave 2
speaker Brass Groom
stand SK_Usher Fidget
stand SK_Priest Talk
prop SM_LanternStand 130 160 60
say An usher waits at an altar with a flower in its rivets.
say "She is a turnstile," whispers the priest. "She lets everybody through."
say The groom asks whether you have brought the ring.
answer Ring | Give it a cog for a ring | | Weddings make friends
do power Office 6
do parts 1
do heal 20
reply It fits. Everybody pretends that this was planned.
echo WeddingGuest 50 NamesakeComes 35
answer Object | Say that you object | | You may keep the presents, if you can
do fight BrassUsher 2
do loot 2 Etched
do power Office -4
reply The organ stops. Somewhere a turnstile clicks, once.
echo OfficeFine 30 UsherAtSide 20 NamesakeComes 30
answer Dance | Dance with the turnstile | origin Duelist | She lets you through, too
do open
do boon Swift
do power Office 5
reply She clicks in perfect time. The groom is very proud.
echo WeddingGuest 50 NamesakeComes 30
echo WeddingGuest
form gift
mood good
when 3 7
why The brass wedding has sent you cake.
speaker The Happy Pair
say The cake is made of brass. The box it came in is lovely.
do chest 2 Gilded
do power Office 3
crossing GhostLift
name Going Down?
wave 2
speaker Lift Attendant
stand SK_Chime Guard
prop SM_Lever 110 80 40
say A lift stands open. The attendant holds a bell and a list.
say "Seventh, eighth and nowhere," it says. "Mind the gap."
say There is no shaft above the lift, and none below.
answer Ride | Step in and say "nowhere" | | It takes you, and brings something back
do xp 10
do fight ChimeTender 2
reply It was a short trip. Two others got off with you.
echo LiftStops 35 LateTrain 50
answer List | Read the list | | Everybody who went down before you
do show hatch
do show foes
reply Your name is there, in pencil.
echo LiftStops 40 LateTrain 45
answer Ring | Ring for the ground floor | class Harrier | Your gull knows this trick
do show secrets
do carry 1
reply You whistle. Something with wings brings the lift back.
echo LiftStops 60 LateTrain 25
echo LiftStops
form room
mood good
when 2 6
why The lift from nowhere has stopped on this floor.
speaker Lift Attendant
stand SK_Chime Talk
prop SM_Lever 110 80 40
say "Lost property," it says, and pushes out a chest with its foot.
do chest 3 Gilded
crossing SaltMerchant
name Salt for Sale, No Salt
wave 2
speaker Salt Merchant
stand SM_TraderFolk
prop SM_LootSatchel 60 90 60
say A merchant sits behind an empty table and weeps quietly.
say "I had salt," she says. "It was under me when I started."
say The puddle at her feet is very salty.
answer Boil | Boil the puddle dry | | Some of it comes back, and so does the smell
do filings 60
do wake 1100
do shop 80
reply A handful is left. She cries again, carefully, to one side.
echo SaltGift 50 BitterAfter 35
answer Buy | Buy a glass of the puddle | filings 20 | Not the worst thing you ever drank
do heal 25
do tonic 1
reply She writes: one customer. She underlines it.
echo SaltGift 35 BitterAfter 50
answer Tide | Tell her when the tide turns | trade Wayfinding 1 | She packs in time, for once
do shop 60
do loot 1 Etched
reply "Tuesday!" she says. "Of course it is Tuesday."
echo SaltGift 70 BitterAfter 20
echo SaltGift
form trader
mood good
when 2 6
why The salt merchant is dry again, and knows your price.
speaker Salt Merchant
stand SM_TraderFolk
say "Customer number one! For you, everything is number one."
do shop 60
crossing WickContest
name Who Can Stay in the Dark
wave 2
speaker Three Priests
stand SK_Priest Guard
stand SK_Priest Kneel
prop SM_VigilLamp 150 0 160
say Three wick priests play a game. The lamp goes out.
say Whoever lights it first has lost. They have played for nine days.
say "A fourth player," says one. You hear him smile.
answer Play | Sit down and play | | Dark, for a while. They respect it
do dark 45
do power Choir 6
do xp 5
reply You last longer than two of them. The third was asleep.
echo SisterWrites 40 DarkFollows 40
answer Light | Light the lamp | | You lose. They take losing seriously
do fight WickPriest 2
do show chests
do power Choir -5
reply "Ha!" says one. "You lose," say the others, and stand up.
echo DarkFollows 50 HunterKnows 20
answer Bluff | Rattle a matchbox | origin Smuggler | One of them loses his nerve, and his purse
do filings 140
do power Choir 2
reply Somebody gasps, a match flares, and you hold out your hand.
echo SisterWrites 40 CaptainOwes 20
crossing EggOfBrass
name It Ticks When You Hold It
wave 2
speaker The Egg
stand SM_Gears
prop SM_KelpChest 120 90 40
say In a nest of cogs lies an egg of brass. It is warm.
say It ticks faster when you come close.
say Something has walked round and round this nest, many times.
answer Warm | Hold it until it hatches | | Small, new, and it thinks you are its mother
do trust 5
do helper SM_MachMouse
reply It opens. It looks at you. It ticks, once, very loudly.
echo MouseGrows 40 MotherComes 45
answer Take | Take the nest and leave the egg | | Good parts. Somebody will count them
do parts 5
reply You leave the egg on your folded scarf. It is only fair.
echo MotherComes 60
answer Return | Follow the tracks and call its mother | trade Fieldcraft 2 | She shows you where she keeps things
do chest 2 Gilded
do xp 5
reply She is the size of a wardrobe, and very polite.
echo MouseGrows 70 MotherComes 20
echo MouseGrows
form help
mood good
when 3 8
why Something small and brass has grown, and followed you.
speaker Not So Small
stand SM_MachMouse
say It ticks. It remembers the scarf.
do carry 2
do trust 3
echo MotherComes
form elite
mood bad
when 2 5
why Somebody has counted the nest.
speaker The Mother
say The floor ticks. It is not a clock.
do elite The One Who Went Round and Round
crossing StageWithoutPlay
name You Are On
wave 2
speaker Prompter
stand SK_Chime Talk
prop SM_StageCurtain 300 0 220
say A hand pulls you behind a curtain. "You are late," it whispers.
say "You are the villain. The line is: I shall never pay!"
say In the dark, forty seats creak.
answer Villain | Play the villain | | They throw things. Some are worth keeping
do loot 2 Etched
do heal -6
reply You are booed for a whole minute. It is wonderful.
echo CriticWrites 45 LedgerDue 40
answer Hero | Play the hero instead | | The real hero minds
do fight people 2
do xp 9
reply The house gasps. The real hero steps out of the wings, armed.
echo CriticWrites 30 BadLoser 55
answer Prompt | Whisper everybody their lines | habit LongStare | The play is saved. Nobody knows by whom
do boon Lucky
do filings 100
reply You see each mouth begin to fail, and get there first.
)~",
	R"~(echo CriticWrites 70 BadLoser 20
echo CriticWrites
form letter
mood good
when 2 5
why There has been a review of your performance.
speaker The Critic
say "Wooden, loud, and I have not slept since. Four lamps out of five."
do filings 120
do boon Sharp
crossing SwappedShadow
name Mine Is Shorter
wave 2
speaker Woman With Your Shadow
stand SK_Wizard Fidget
prop SM_LanternStand 130 0 150
say A woman studies the floor behind her. Then the floor behind you.
say "I think that one is mine," she says. "Mine has a hat."
say Your shadow lifts its hat.
answer Swap | Swap back | | You will be yourself again. She pays for the use
do filings 70
do heal 20
reply Yours comes back slowly, like a dog that has been fed elsewhere.
echo ShadowWorks 30 TwinHunts 55
answer Keep | Keep the one with the hat | | It is good company. It is not yours
do boon Lucky
do dark 20
reply It tips its hat to her and stays where it is.
echo ShadowWorks 30 TwinHunts 50
answer Third | Offer her the lamp's shadow | class Wizard | Everybody gets one that fits
do lens 1
do xp 6
reply She tries it on, turns around twice, and is delighted.
echo ShadowWorks 70 TwinHunts 20
echo ShadowWorks
form help
mood good
when 2 7
why Your shadow has learned something while it was away.
speaker Your Shadow
say It gets up from the floor, and it is holding somebody's ankles.
do carry 2
do hush 70
crossing BottleShip
name The Crew in the Bottle
wave 2
speaker Bottled Captain
stand SM_LootTonic
prop SM_LanternStand 130 80 60
say In a green bottle sails a ship. Tiny people wave from the deck.
say One holds up a sign. You need your best lens to read it.
say It says: PLEASE DO NOT SHAKE.
answer Uncork | Pull the cork | | They sail out, a good deal larger
do fight people 2
do loot 2 Gilded
reply They were not grateful. They had been out of rum for years.
echo CrewPays 40 CaptainOwes 40
answer Turn | Turn it toward the light | | A better wind, a happier crew
do boon Swift
do filings 30
reply Three tiny cheers. They hoist a tiny flag. It has your lamp on it.
echo CrewPays 30 CaptainOwes 55
answer Chart | Show them the way out on your map | trade Wayfinding 2 | They fire a tiny salute
do show secrets
do show hatch
do tonic 1
reply By evening the bottle is empty, and smells of the open sea.
echo CrewPays 55 CaptainOwes 30
echo CrewPays
form gift
mood good
when 2 6
why A very small ship has put in here.
speaker A Tiny Crew
say They unload for an hour. It fits into one hand, and it glitters.
do lens 2
crossing StormGlass
name Rain Indoors
wave 2
from 6
speaker Weather Keeper
stand SK_Cantor Conduct
prop SM_GlobeStand 150 0 140
say It rains in this room. Only in this room.
say A keeper turns a globe, a hair at a time. "Nearly," she says.
say "Yesterday it was fish."
answer Turn | Give the globe a good spin | | All the weather at once
do heal -10
do carry 3
reply Hail, sun, fog, a gust. Somewhere foes fall over.
echo StormFinds 50 RainFriend 30
answer Umbrella | Hold your coat over her | | She works better dry
do heal 20
do hush 70
reply She finds the spot. The rain stops, almost shyly.
echo RainFriend 45 StormFinds 40
answer Volt | Read the globe by its sparks | class Wizard | You know where lightning will land
do boon Sharp
do carry 2
reply "Oh," she says. "It was the other way round."
echo RainFriend 60 StormFinds 25
echo RainFriend
form help
mood good
when 3 8
why The weather keeper has thought of you.
speaker Weather Keeper
say A small cloud drifts in, looks round, and chooses its side.
do carry 2
do heal 15
echo StormFinds
form room
mood bad
when 2 5
why The weather you let out has arrived here.
speaker Bad Weather
say All the lamps lean one way. Something enjoys it.
do dark 40
do ambush BellJelly 3
crossing LadderDown
name A Ladder of Spoons
wave 2
speaker Prisoner of Nobody
stand SK_Diver Kneel
prop SM_Moor_Nets 170 0 160
say A man digs with a spoon. He has been digging for eleven years.
say "Nobody locked me in," he says, "but I do not like to assume."
say The door behind him has never been shut.
answer Door | Show him the door | | It hurts him a little. Then he runs
do filings 60
do show hatch
reply He looks at the door. He looks at the spoon. He keeps the spoon.
echo SpoonDigger 30 DisturbedWall 55
answer Dig | Dig with him to the end | | One more hour. There is something behind it
do open
do wake 1100
reply The wall gives. He is out! In the room next door.
echo SpoonDigger 45 DisturbedWall 45
answer Lock | Lock the door, then pick it for him | trade Locks 1 | He gets the escape he has earned
do xp 6
do chest 2 Gilded
reply Click. He weeps with joy, and gives you all he had saved.
echo SpoonDigger 60 DisturbedWall 25
echo SpoonDigger
form room
mood good
when 2 7
why Somebody has dug a very narrow tunnel to this floor.
speaker Prisoner of Nobody
say Through a hole in the wall a hand waves a bent spoon.
do open
do show secrets
do loot 1 Gilded
echo DisturbedWall
form ambush
mood bad
when 2 5
why There were others behind that wall. They had liked the quiet.
speaker The Neighbors
say "Eleven years of scraping," they say. "Eleven years."
do ambush PearlDigger 2
crossing LastTram
name All Change
wave 2
speaker Tram Conductor
stand SK_Usher Talk
prop SM_SwallowedFerry 340 0 300
say A conductor stands beside a tram that is full of water.
say "This tram is going home," it says. "Tickets, or a good reason."
say The passengers are fish. They all have tickets.
answer Ticket | Buy a ticket | filings 40 | It takes you nowhere, but you are allowed to look
do show hatch
do show foes
do power Office 4
reply It punches a small fish-shaped hole in your ticket.
echo ConductorPasses 50 HatchBites 35
answer Reason | Say that nobody is waiting for you | | It is a reason. It lets everyone off
do heal 30
do fight GutterEel 2
reply "That is not good," it says, "but it is a reason."
echo ConductorPasses 35 HatchBites 50
answer Brake | Pull the brake that nobody has found | trade Salvaging 2 | It has been rolling for years
do parts 4
do filings 70
reply Now that it has stopped you notice how loud it was.
echo ConductorPasses 65 HatchBites 25
echo ConductorPasses
form gift
mood good
when 2 6
why The conductor has kept a seat for you.
speaker Tram Conductor
say On the seat lies a hat, a parcel and a dry newspaper.
do loot 2 Gilded
do power Office 2
crossing HatStand
name The Cloakroom
wave 2
speaker Cloakroom Usher
stand SK_Usher Guard
prop SM_BrokenDial 110 100 80
say A cloakroom, neatly kept. Nobody who left a coat came back.
say "Number, please," says the usher. It holds out its hand.
say On the last hook hangs a coat very much like yours.
answer Leave | Leave your worries here | | You go on lighter. They are kept for you
do boon Swift
do hush 80
reply It hangs up something you cannot see, and gives you a number.
echo LiftStops 30 TwinHunts 30
answer Take | Say that it is your coat | | There is something in the pockets
do loot 1 Gilded
do power Office -3
reply It fits. The gloves are still warm.
echo OfficeFine 40 LateTrain 20
answer Sort | Ask for the lost and found | trade Bargaining 1 | It has waited for somebody to ask
do chest 2 Gilded
do power Office 4
reply It has forty years of umbrellas, and one very good chest.
echo ConductorPasses 60 LateTrain 25
crossing SecondLantern
name Somebody Else's Light
wave 2
speaker Another Delver
stand SK_Harrier Kneel
prop SM_WizLantern 60 80 40
say A delver sits by a dead lantern, back against the wall.
say "Mine went out on floor four," she says. "I came on anyway."
say She looks at your light for a little too long.
answer Share | Light hers from yours | | It costs nothing, and it is never forgotten
do heal 10
do xp 5
reply Two lights. She does not say thank you. She just breathes.
echo LanternAlly 40 BootsReturn 45
answer Lead | Walk with her to the next lamp | | She fights well, but she is loud
do helper SK_Harrier
do loud 120
reply "I can hold a bow," she says. She can.
echo LanternAlly 35 BootsReturn 50
answer Name | Ask whether she knows your harbor | companion | Your companion knows her
do trust 5
do tonic 1
do show hatch
reply They fall into each other's arms. You study the ceiling.
echo LanternAlly 55 BootsReturn 30
echo LanternAlly
form help
mood good
when 3 8
why Somebody down here still carries your light.
speaker Another Delver
stand SK_Harrier Guard
say Two lanterns now, and an arrow past your ear, into something.
do helper SK_Harrier
do tonic 1
)~",
	R"~(talk KneelBailiff
speaker Shield Bailiff
stand SK_Bailiff Kneel
say He puts his door down flat and kneels on it.
say "I was told to stand here. Nobody said until when."
talk KneelDiver
speaker Drowned Diver
stand SK_Diver Kneel
say He opens his helmet. A cup of water runs out, and a sigh.
say "My air is nearly gone. Please be quick, or be kind."
talk KneelCantor
speaker Tide Cantor
stand SK_Cantor Kneel
say The reed falls. Without the singing you hear how young the voice is.
say "I only know the third verse. I never liked it."
talk KneelPriest
speaker Wick Priest
stand SK_Priest Kneel
say He covers his own lamp with his hand and bows his head.
say "Do it in the dark, if you must. I prefer that."
talk KneelRunner
speaker Bomb Runner
stand SK_Runner Kneel
say She sets the barrel down very, very carefully.
say "That one is a dud," she says. "So am I. Truce?"
talk KneelAny1
speaker The Last One
stand SK_Diver Kneel
say The leader has fallen. This one looks at the empty place.
say "He said we could not lose. He said a lot of things."
talk KneelAny2
speaker The Last One
stand SK_Runner Kneel
say The weapon lands between you. The hands go up, open, shaking.
say "I have a sister on floor two. She thinks I am a baker."
talk KneelAny3
speaker The Last One
stand SK_Priest Kneel
say No words. Only a look at the way out, and then at you.
say Somewhere a lamp drips. You both listen to it.
echo SparedReturns
form help
mood good
when 3 8
why The one you let go has not gone far.
speaker Somebody You Spared
stand SK_Runner Guard
say "I am still not a baker," says a voice beside you.
do helper SK_Runner
echo SparedLetter
form letter
mood good
when 2 6
why The one you let go has learned to write.
speaker Somebody You Spared
say "I am home. Behind the grating by the stairs is what I hid."
do open
do show chests
do filings 80
echo SparedFriends
form ambush
mood bad
when 2 6
why The one you let go has told his friends where you walk.
speaker Old Comrades
say He would rather not have. But they asked, and they asked twice.
do ambush people 4
echo RobbedComesBack
form elite
mood bad
when 2 6
why The one you robbed on his knees has got up.
speaker Somebody You Robbed
say You took the thing and left the grudge. He has brought the grudge.
do elite The One Who Knelt
talk LenderDown
speaker The Trader
stand SM_TraderFolk
say "You are short," says the trader. It is not a question.
say "Take it now. Six floors. A fifth on top. I never forget."
talk LenderHome
speaker Marrow
say "Lend you something? I would rather sell you something."
say "Six floors. A fifth on top. After that it is not me who comes."
talk CollectorLate
speaker Madam Tally
stand SK_MadamTally Guard
say "Good evening. Six floors, I believe, and a little more."
say "I take filings. I never take things. I am not a thief."
talk CollectorAgain
speaker Madam Tally
stand SK_MadamTally Guard
say "You again. Me again. Shall we be sensible this time?"
say She has a new hat, and the same very large hammer.
echo OldPromise
form visitor
mood mixed
when 2 8
why An old friend has come to collect a promise.
speaker Your Oldest Friend
stand SK_Harrier Talk
say "We were nine," she says. "You said: whatever you need, whenever."
say "Well. I need it now."
answer Keep | Keep the promise, whatever it is | filings 70 | She has kept hers, too
do person Dov
do loot 1 Gilded
do helper SK_Harrier
reply It is only the fare home. She stays for one more fight.
answer Later | Ask for more time | | She knows that answer
do fight people 2
reply "That is what you said then," she says, and lets the others in.
echo EmptyDesk
form visitor
mood bad
when 2 8
why The Brass Office has not forgotten your desk.
speaker Your Old Superior
stand SK_Bailiff Talk
say "Your desk is as you left it. Your ink has dried."
say "There are six years of forms to sign."
answer Sign | Sign one of them | filings 60 | He leaves with a signature
do power Office 6
reply He blows on the ink. It is, he says, a beautiful hand.
answer Resign | Resign again, more clearly | | He has brought help with the forms
do fight ShieldBailiff 2
do power Office -4
reply "In triplicate, then," he says, and lifts the door.
echo OldHymn
form room
mood mixed
when 2 8
why Somebody is singing the hymn you were taught.
speaker The Old Hymn
say You know the words. You know what comes after them, too.
do heal 40
do ambush TideCantor 2
echo ThirdTime
form price
mood mixed
when 2 8
why The water remembers you. It has counted to two.
speaker The Water
say It rises to your knees, looks at you, and thinks better of it.
do heal -15
do boon Lucky
do tonic 1
echo LastCargo
form elite
mood bad
when 2 8
why Somebody wants the last cargo back.
speaker The Buyer
say He paid in advance. That was four years ago. He has kept the slip.
do elite The One Who Paid in Advance
do chest 2 Etched
echo OpenCage
form help
mood good
when 2 8
why You once left a cage open. Something has remembered it.
speaker An Old Acquaintance
say It has grown. It still has the bent ear.
do carry 2
do heal 15
echo OldMaster
form visitor
mood mixed
when 2 8
why Your old master has come to look at your work.
speaker Your Old Master
stand SK_Clockwright Talk
say "Show me your hands," he says. He turns them over twice.
say "Hm," he says. In eleven years you never heard him say more.
do parts 4
do lens 1
echo DarkTower
form room
mood bad
when 2 8
why The tower you once kept has gone dark, and blames you.
speaker The Dark Tower
say On this floor the lamps go out as you come near.
do dark 50
do ambush WickAngler 3
echo Second
form elite
mood mixed
when 2 8
why The second of the man you beat wants his own turn.
speaker The Second
say "He never got up properly," says a voice. "I have practiced since."
do elite The Second
do chest 2 Gilded
echo LostGalley
form gift
mood good
when 2 8
why A crate from your lost galley has washed up here.
speaker A Kitchen Crate
say The good knife, the bad knife, and the spice nobody could name.
do tonic 2
do boon Hale
do loot 1 Etched
)~",
	R"~(rumour LimpingBoar
put beast
say They say something with one bronze tusk limps through {where}.
found The tusk is real. So is the limp. So is the temper.
do elite Bronze Tusk
do chest 2 Gilded
rumour WhiteOwl
put beast
say A white owl nests on {where}. It steals only left boots.
found There it sits, on eleven left boots.
do elite The White Owl
do loot 2 Gilded
rumour GlassEel
put beast
say Divers on {where} speak of an eel you can read a paper through.
found You see the wall behind it. Then you see it move.
do elite The Eel of Glass
do parts 4
rumour OldCrab
put beast
say The crab on {where} is older than the stairs, they say.
found It has names scratched into its shell. One is a king's.
do elite Grandfather Crab
do lens 1
rumour HungryMoth
put beast
say Lamps go out on {where}, one by one. Something eats the light.
found It is full of light, right to the wings.
do elite The Lamp Eater
do loot 2 Gilded
rumour MusicalJelly
put beast
say On {where} a jelly hums the tune your mother hummed.
found It hums. It has the second line wrong.
do elite Mother's Jelly
do chest 2 Gilded
rumour TwoHeadedHound
put beast
say A hound on {where} barks and answers itself.
found Two hounds, very close together. Still.
do ambush KelpHound 5
do chest 2 Gilded
rumour InkWithEyes
put beast
say Whoever writes on {where} finds the ink looking back.
found The ink looks back.
do elite Ink With Eyes
do parts 4
rumour WarmStone
put gift
say There is a warm stone on {where}. Sick people sleep on it.
found It is warm. Somebody has left a blanket.
do heal 100
do boon Hale
do tonic 2
rumour LostCrate
put piece
say Marrow lost a crate on {where}. He says it was only turnips.
found It was not turnips.
do chest 4 Gilded
rumour SunkenBarge
put piece
say A barge went down on {where} with its bell still ringing.
found The bell has stopped. The cargo has not gone far.
do chest 3 Gilded
do lens 1
rumour BlindSmith
put piece
say A blind smith left her last work on {where}, for whoever trips on it.
found You trip on it.
do loot 1 Moonlit
rumour WeddingRing
put piece
say Somebody dropped a wedding ring on {where} and never went back.
found You find it. You decide not to ask.
do loot 2 Gilded
do boon Lucky
rumour SealedBottle
put piece
say A bottle floats on {where}. The letter in it is for tomorrow.
found The letter says what is behind the walls today.
do show secrets
do show chests
do lens 1
rumour TaxChest
put piece
say The Office buried a tax chest on {where} and lost the form.
found You have found the chest. The form will never be found.
do filings 220
do chest 2 Gilded
rumour WhaleSong
put piece
say When {where} is quiet, a wall sings. There is a room behind it.
found The wall sings. You knock. It opens.
do open
do show secrets
do loot 1 Gilded
rumour CoatInTree
put piece
say A good coat hangs in the kelp on {where}. Nobody can reach it.
found You can reach it.
do loot 1 Moonlit
rumour ThreeKeys
put piece
say Three keys were thrown away on {where}. All fit the same chest.
found One would have been enough.
do chest 5 Gilded
rumour Teacher
put person
say On {where} sits a teacher who asks only one question.
found "What did you do first when you came in?" You are not sure.
do xp 14
do boon Sharp
rumour TravellingTrader
put person
say A trader is hiding on {where}. She sells under price, and fast.
found "Quick," she says, "before my brother finds me."
do shop 55
rumour DrunkMapmaker
put person
say A mapmaker sobers up on {where}. He owes everybody a map.
found He draws you yours with both eyes shut.
do show secrets
do show chests
do show hatch
rumour LostPupil
put person
say A caster's son got lost on {where}. He whistles in fifths.
found He is not lost. He likes the echo.
do lens 1
do person Jory
rumour WoundedBailiff
put person
say A bailiff without a door is seeking work on {where}.
found "I hit things," he says. "I am between doors."
do helper SK_Bailiff
rumour OldDiver
put person
say An old diver on {where} knows the way down by its smell.
found He sniffs. He points. He is right.
do show hatch
do show foes
do parts 3
rumour HerbsAtNight
put person
say On {where} a woman sells leaves that open your eyes.
found They open something. Your flasks, mostly.
do tonic 3
do person Ysmay
rumour SilentGuard
put person
say A guard on {where} has not been relieved for thirty years.
found You relieve him. He walks with you for a while.
do helper SK_Bellwarden
do filings 60
rumour GoodCook
put person
say Follow your nose on {where}. Somebody down there can cook.
found The soup is as good as they said.
do heal 80
do boon Hale
do boon Swift
rumour BlindHarpist
put person
say Foes sit down and listen when she plays, on {where}.
found She plays. The whole floor holds its breath.
do hush 45
do power Choir 4
rumour HiredKnives
put ambush
say Somebody has paid for your ears, delivered to {where}.
found They were paid in advance. You keep the purse.
do ambush BombRunner 5
do filings 200
rumour FalseLight
put ambush
say A friendly light burns on {where}. Do not go near it.
found You went near it. It was never friendly, but it was rich.
do ambush WickAngler 3
do chest 3 Gilded
rumour OfficeAudit
put ambush
say The Office audits {where} this week. They bring doors.
found They have brought doors, and the week's takings.
do ambush ShieldBailiff 3
do filings 180
rumour ChoirPractice
put ambush
say There is choir practice on {where}. Listeners are not welcome.
found You listened. They stop in the middle of the bar.
do ambush TideCantor 3
do lens 1
rumour EmptyBoots
put ambush
say Empty boots walk on {where}. They keep in step.
found The boots are not empty. They are only short of people.
do ambush DrownedDiver 5
do loot 2 Gilded
rumour BadEgg
put ambush
say Something has laid eggs on {where}. In rows.
found The rows are gone. The eggs are not eggs any more.
do ambush Siltling 8
do parts 5
rumour OldFriend
put ambush
say Somebody on {where} asks after you, by name, with a list.
found He puts a line through the name before yours.
do elite The Man With the List
do chest 2 Gilded
rumour QuietFloor
put gift
say They say {where} has one floor on which nothing wakes.
found Nothing wakes. You start to whisper without knowing why.
do hush 40
rumour LuckyCorner
put gift
say Throw a coin into the third puddle on {where}, they say.
found You throw it. Something throws back more.
do boon Lucky
do filings 120
rumour WideDoor
put gift
say The hatch on {where} has been left on the latch.
found It is on the latch, and a lamp stands beside it.
do show hatch
do tonic 1
do boon Swift
rumour ThinWall
put gift
say The walls are thin on {where}. You can hear the neighbors.
found You hear them all, and where they keep things.
do show foes
do show secrets
rumour GoodOmen
put gift
say Orla found four feathers and a lens on {where}, in a dream.
found There are only three feathers.
do lens 1
do boon Lucky
)~",
};
