// The tables of the animals to raise: eight kinds, sixteen traits, twelve colours and the names to choose from.
#include "Rules/GloamYoung.h"

#define LOCTEXT_NAMESPACE "GloamYoungRows"

namespace GloamYoungRowsLocal
{
	using EDo = GloamYoung::EDo;
	using GloamYoung::FKind;
	using GloamYoung::FSkill;

	FGloamBiomeMask Bits(std::initializer_list<EGloamBiome> List)
	{
		FGloamBiomeMask Out;
		for (const EGloamBiome Each : List) { Out |= FGloamBiomeMask::Bit(Each); }
		return Out;
	}

	FSkill Skill(const FText& Name, const FText& Blurb, float Every, EDo Do)
	{
		FSkill Out;
		Out.Name = Name;
		Out.Blurb = Blurb;
		Out.Every = Every;
		Out.Do = Do;
		return Out;
	}

	TArray<FKind> MakeKinds()
	{
		TArray<FKind> Out;
		{
			FKind& K = Out.AddDefaulted_GetRef();
			K.Id = TEXT("Hound");
			K.Foe = EGloamFoeKind::KelpHound;
			K.Name = LOCTEXT("Hound", "kelp hound");
			K.Story = LOCTEXT("HoundStory", "Hunts anything that runs, and is astonished when it stops.");
			K.Homes = Bits({ EGloamBiome::KelpGardens, EGloamBiome::Maw });
			K.Health = 0.95f; K.Blow = 0.36f; K.Every = 0.85f; K.Reach = 95.f; K.Run = 760.f; K.BodyRadius = 28.f; K.BodyHalf = 44.f;
			K.Skills[0] = Skill(LOCTEXT("HoundOne", "Bring"), LOCTEXT("HoundOneB", "Brings you what lies about."), 4.f, EDo::Fetch);
			K.Skills[1] = Skill(LOCTEXT("HoundTwo", "Round Up"), LOCTEXT("HoundTwoB", "Runs round a group of foes and drives them together."), 17.f, EDo::Herd);
			K.Skills[2] = Skill(LOCTEXT("HoundThree", "Call of the Pack"), LOCTEXT("HoundThreeB", "You move 10% faster and strike 8% harder for 5 seconds."), 26.f, EDo::Howl);
		}
		{
			FKind& K = Out.AddDefaulted_GetRef();
			K.Id = TEXT("Crab");
			K.Foe = EGloamFoeKind::LanternCrab;
			K.Name = LOCTEXT("Crab", "lantern crab");
			K.Story = LOCTEXT("CrabStory", "Walks sideways round every difficulty and pinches it from behind.");
			K.Homes = Bits({ EGloamBiome::DrownedHalls, EGloamBiome::GlassReef });
			K.Health = 1.5f; K.Blow = 0.52f; K.Every = 1.6f; K.Reach = 115.f; K.Run = 660.f; K.BodyRadius = 38.f; K.BodyHalf = 42.f;
			K.Skills[0] = Skill(LOCTEXT("CrabOne", "Lid"), LOCTEXT("CrabOneB", "Takes half the harm of one large blow that was meant for you."), 14.f, EDo::Shell);
			K.Skills[1] = Skill(LOCTEXT("CrabTwo", "Own Lamp"), LOCTEXT("CrabTwoB", "Its lamp shows hidden ways, traps and buried foes close by. Always."), 0.f, EDo::Lamp);
			K.Skills[2] = Skill(LOCTEXT("CrabThree", "Pinch"), LOCTEXT("CrabThreeB", "Twice weapon damage. Plates and shields come apart."), 15.f, EDo::Snip);
		}
		{
			FKind& K = Out.AddDefaulted_GetRef();
			K.Id = TEXT("Jelly");
			K.Foe = EGloamFoeKind::BellJelly;
			K.Name = LOCTEXT("Jelly", "bell jelly");
			K.Story = LOCTEXT("JellyStory", "Has no head and no worries. Drifts toward whoever is kind to it.");
			K.Homes = Bits({ EGloamBiome::KelpGardens, EGloamBiome::GlassReef, EGloamBiome::Maw });
			K.Health = 0.8f; K.Blow = 0.32f; K.Every = 1.1f; K.Reach = 640.f; K.Element = EGloamElement::Brine; K.bThrows = true;
			K.Run = 660.f; K.BodyRadius = 34.f; K.BodyHalf = 62.f;
			K.Skills[0] = Skill(LOCTEXT("JellyOne", "Cool Hand"), LOCTEXT("JellyOneB", "Mends 5% of your health when you are under half."), 18.f, EDo::Mend);
			K.Skills[0].Share = 0.05f;
			FSkill& Rain = K.Skills[1] = Skill(LOCTEXT("JellyTwo", "Small Rain"), LOCTEXT("JellyTwoB", "Makes every foe around its quarry wet. Volt likes that."), 14.f, EDo::Round);
			Rain.Harm = 0.3f; Rain.Reach = 260.f; Rain.Element = EGloamElement::Brine; Rain.bWets = true;
			FSkill& Ring = K.Skills[2] = Skill(LOCTEXT("JellyThree", "Threads"), LOCTEXT("JellyThreeB", "Its threads hold every foe around its quarry for 1.2 seconds."), 24.f, EDo::Round);
			Ring.Harm = 0.5f; Ring.Reach = 240.f; Ring.Seconds = 1.2f; Ring.Element = EGloamElement::Volt; Ring.bRoots = true;
		}
		{
			FKind& K = Out.AddDefaulted_GetRef();
			K.Id = TEXT("Boar");
			K.Foe = EGloamFoeKind::RustBoar;
			K.Name = LOCTEXT("Boar", "rust boar");
			K.Story = LOCTEXT("BoarStory", "Has one idea, and it is straight ahead.");
			K.Homes = Bits({ EGloamBiome::BoilerDeeps, EGloamBiome::FrostedPumps, EGloamBiome::Town });
			K.Health = 1.35f; K.Blow = 0.46f; K.Every = 1.3f; K.Reach = 110.f; K.Run = 700.f; K.BodyRadius = 40.f; K.BodyHalf = 58.f;
			FSkill& Run = K.Skills[0] = Skill(LOCTEXT("BoarOne", "Straight Ahead"), LOCTEXT("BoarOneB", "Runs through everything between itself and its quarry."), 13.f, EDo::Rush);
			Run.Harm = 0.7f; Run.Reach = 620.f; Run.bStaggers = true;
			K.Skills[1] = Skill(LOCTEXT("BoarTwo", "Here I Am"), LOCTEXT("BoarTwoB", "Foes close by turn to it for 3 seconds, and it takes half the harm."), 18.f, EDo::Lure);
			K.Skills[1].Reach = 420.f; K.Skills[1].Seconds = 3.f; K.Skills[1].Share = 0.5f;
			FSkill& Stamp = K.Skills[2] = Skill(LOCTEXT("BoarThree", "Stamp"), LOCTEXT("BoarThreeB", "Everything around it loses its footing."), 22.f, EDo::Round);
			Stamp.Harm = 0.9f; Stamp.Reach = 230.f; Stamp.bStaggers = true;
		}
		{
			FKind& K = Out.AddDefaulted_GetRef();
			K.Id = TEXT("Owl");
			K.Foe = EGloamFoeKind::StarOwl;
			K.Name = LOCTEXT("Owl", "star owl");
			K.Story = LOCTEXT("OwlStory", "Sees everything and tells you by looking disappointed.");
			K.Homes = Bits({ EGloamBiome::StarVault, EGloamBiome::FrostedPumps, EGloamBiome::Town });
			K.Health = 0.75f; K.Blow = 0.38f; K.Every = 1.1f; K.Reach = 100.f; K.Run = 780.f; K.BodyRadius = 30.f; K.BodyHalf = 60.f;
			FSkill& Dive = K.Skills[0] = Skill(LOCTEXT("OwlOne", "Drop"), LOCTEXT("OwlOneB", "Drops on its quarry from above and goes straight through."), 11.f, EDo::Rush);
			Dive.Harm = 0.75f; Dive.Reach = 720.f;
			K.Skills[1] = Skill(LOCTEXT("OwlTwo", "Tidy"), LOCTEXT("OwlTwoB", "Carries what lies about over to you."), 5.f, EDo::Fetch);
			FSkill& Dust = K.Skills[2] = Skill(LOCTEXT("OwlThree", "Night Feathers"), LOCTEXT("OwlThreeB", "Foes around it deal 60% less harm for 2 seconds."), 26.f, EDo::Round);
			Dust.Harm = 0.2f; Dust.Reach = 280.f; Dust.Seconds = 2.f; Dust.Share = 0.6f;
		}
		{
			FKind& K = Out.AddDefaulted_GetRef();
			K.Id = TEXT("Eel");
			K.Foe = EGloamFoeKind::GutterEel;
			K.Name = LOCTEXT("Eel", "gutter eel");
			K.Story = LOCTEXT("EelStory", "Lives in your sleeve when it is cold. It is always cold.");
			K.Homes = Bits({ EGloamBiome::DrownedHalls, EGloamBiome::FrostedPumps, EGloamBiome::Maw });
			K.Health = 0.85f; K.Blow = 0.30f; K.Every = 0.8f; K.Reach = 105.f; K.Element = EGloamElement::Volt; K.Run = 720.f; K.BodyRadius = 26.f; K.BodyHalf = 28.f;
			FSkill& Leap = K.Skills[0] = Skill(LOCTEXT("EelOne", "Crackle"), LOCTEXT("EelOneB", "A spark that jumps to three foes."), 11.f, EDo::Bolts);
			Leap.Harm = 0.4f; Leap.Reach = 420.f; Leap.Count = 3; Leap.Element = EGloamElement::Volt;
			K.Skills[1] = Skill(LOCTEXT("EelTwo", "Slippery"), LOCTEXT("EelTwoB", "Foes close by turn to it for 3 seconds, and it takes half the harm."), 18.f, EDo::Lure);
			K.Skills[1].Reach = 380.f; K.Skills[1].Seconds = 3.f; K.Skills[1].Share = 0.5f;
			FSkill& Storm = K.Skills[2] = Skill(LOCTEXT("EelThree", "Short Circuit"), LOCTEXT("EelThreeB", "Everything around it is jolted and held for a moment."), 24.f, EDo::Round);
			Storm.Harm = 0.7f; Storm.Reach = 240.f; Storm.Seconds = 0.8f; Storm.bRoots = true; Storm.Element = EGloamElement::Volt;
		}
		{
			FKind& K = Out.AddDefaulted_GetRef();
			K.Id = TEXT("Ray");
			K.Foe = EGloamFoeKind::InkRay;
			K.Name = LOCTEXT("Ray", "ink ray");
			K.Story = LOCTEXT("RayStory", "Writes in the air with its tail. Nobody has been able to read it.");
			K.Homes = Bits({ EGloamBiome::InkArchive, EGloamBiome::GlassReef });
			K.Health = 0.8f; K.Blow = 0.34f; K.Every = 1.0f; K.Reach = 100.f; K.Element = EGloamElement::Brine; K.Run = 740.f; K.BodyRadius = 36.f; K.BodyHalf = 44.f;
			FSkill& Glide = K.Skills[0] = Skill(LOCTEXT("RayOne", "Long Glide"), LOCTEXT("RayOneB", "Glides through everything on the way and leaves it wet."), 12.f, EDo::Rush);
			Glide.Harm = 0.5f; Glide.Reach = 700.f; Glide.Element = EGloamElement::Brine; Glide.bWets = true;
			FSkill& Blot = K.Skills[1] = Skill(LOCTEXT("RayTwo", "Blot"), LOCTEXT("RayTwoB", "Foes around it deal 50% less harm for 2 seconds."), 17.f, EDo::Round);
			Blot.Harm = 0.25f; Blot.Reach = 260.f; Blot.Seconds = 2.f; Blot.Share = 0.5f; Blot.Element = EGloamElement::Brine;
			K.Skills[2] = Skill(LOCTEXT("RayThree", "Following Wind"), LOCTEXT("RayThreeB", "You move 14% faster and strike 5% harder for 6 seconds."), 26.f, EDo::Cheer);
			K.Skills[2].Speed = 0.14f; K.Skills[2].Share = 0.05f; K.Skills[2].Seconds = 6.f;
		}
		{
			FKind& K = Out.AddDefaulted_GetRef();
			K.Id = TEXT("Moth");
			K.Foe = EGloamFoeKind::CinderMoth;
			K.Name = LOCTEXT("Moth", "cinder moth");
			K.Story = LOCTEXT("MothStory", "Is in love with your lamp and has told everybody.");
			K.Homes = Bits({ EGloamBiome::BoilerDeeps, EGloamBiome::InkArchive, EGloamBiome::Town, EGloamBiome::StarVault });
			K.Health = 0.65f; K.Blow = 0.33f; K.Every = 0.9f; K.Reach = 600.f; K.Element = EGloamElement::Ember; K.bThrows = true;
			K.Run = 740.f; K.BodyRadius = 26.f; K.BodyHalf = 42.f;
			FSkill& Dust = K.Skills[0] = Skill(LOCTEXT("MothOne", "Hot Dust"), LOCTEXT("MothOneB", "Embers fall on everything around its quarry."), 12.f, EDo::Round);
			Dust.Harm = 0.4f; Dust.Reach = 230.f; Dust.Element = EGloamElement::Ember;
			K.Skills[1] = Skill(LOCTEXT("MothTwo", "Warm Light"), LOCTEXT("MothTwoB", "Mends 5% of your health when you are under half."), 20.f, EDo::Mend);
			K.Skills[1].Share = 0.05f;
			K.Skills[2] = Skill(LOCTEXT("MothThree", "Lamp Dance"), LOCTEXT("MothThreeB", "You move 6% faster and strike 9% harder for 5 seconds."), 25.f, EDo::Cheer);
			K.Skills[2].Speed = 0.06f; K.Skills[2].Share = 0.09f; K.Skills[2].Seconds = 5.f;
		}
		return Out;
	}
}

const TArray<GloamYoung::FKind>& GloamYoung::Kinds()
{
	static const TArray<FKind> All = GloamYoungRowsLocal::MakeKinds();
	return All;
}

const TArray<GloamYoung::FTrait>& GloamYoung::Traits()
{
	static const TArray<FTrait> All = {
		{ TEXT("ThickHide"), LOCTEXT("ThickHide", "Thick Hide"), LOCTEXT("ThickHideD", "a quarter more health") },
		{ TEXT("Quick"), LOCTEXT("Quick", "Quick"), LOCTEXT("QuickD", "strikes a fifth more often") },
		{ TEXT("SharpTeeth"), LOCTEXT("SharpTeeth", "Sharp Teeth"), LOCTEXT("SharpTeethD", "strikes 15% harder") },
		{ TEXT("KeenNose"), LOCTEXT("KeenNose", "Keen Nose"), LOCTEXT("KeenNoseD", "hidden ways glint when it is near") },
		{ TEXT("TrapWise"), LOCTEXT("TrapWise", "Trap-wise"), LOCTEXT("TrapWiseD", "shows you traps") },
		{ TEXT("NightEyes"), LOCTEXT("NightEyes", "Night Eyes"), LOCTEXT("NightEyesD", "shows what lies buried and waits") },
		{ TEXT("Magpie"), LOCTEXT("Magpie", "Magpie"), LOCTEXT("MagpieD", "brings you what lies about, or from further off if it does already") },
		{ TEXT("Dripping"), LOCTEXT("Dripping", "Dripping"), LOCTEXT("DrippingD", "its blows are Brine and leave foes wet") },
		{ TEXT("Sparky"), LOCTEXT("Sparky", "Sparky"), LOCTEXT("SparkyD", "its blows are Volt") },
		{ TEXT("Hotfoot"), LOCTEXT("Hotfoot", "Hotfoot"), LOCTEXT("HotfootD", "its blows are Ember") },
		{ TEXT("Loud"), LOCTEXT("Loud", "Loud"), LOCTEXT("LoudD", "whoever it strikes turns to it") },
		{ TEXT("Shy"), LOCTEXT("Shy", "Shy"), LOCTEXT("ShyD", "takes half the harm, strikes 10% softer") },
		{ TEXT("Stubborn"), LOCTEXT("Stubborn", "Stubborn"), LOCTEXT("StubbornD", "once a floor it does not fall but keeps a third of its health") },
		{ TEXT("Springer"), LOCTEXT("Springer", "Springer"), LOCTEXT("SpringerD", "every fifth blow throws its foe back") },
		{ TEXT("WarmSide"), LOCTEXT("WarmSide", "Warm Side"), LOCTEXT("WarmSideD", "out of a fight you mend 1% every 5 seconds beside it") },
		{ TEXT("BroadBack"), LOCTEXT("BroadBack", "Broad Back"), LOCTEXT("BroadBackD", "takes a third of one large blow meant for you, every 16 seconds") },
	};
	return All;
}

const TArray<GloamYoung::FColour>& GloamYoung::Colours()
{
	static const TArray<FColour> All = {
		{ TEXT("Kelp"), LOCTEXT("Kelp", "kelp green"), FLinearColor(0.10f, 0.42f, 0.18f), 0.20f },
		{ TEXT("Rust"), LOCTEXT("Rust", "rust red"), FLinearColor(0.58f, 0.17f, 0.06f), 0.24f },
		{ TEXT("Soot"), LOCTEXT("Soot", "soot black"), FLinearColor(0.03f, 0.03f, 0.05f), 0.45f },
		{ TEXT("Moon"), LOCTEXT("Moon", "moon white"), FLinearColor(0.80f, 0.84f, 0.92f), 0.30f },
		{ TEXT("Amber"), LOCTEXT("Amber", "amber"), FLinearColor(0.85f, 0.48f, 0.08f), 0.26f },
		{ TEXT("Harbour"), LOCTEXT("Harbour", "harbor blue"), FLinearColor(0.06f, 0.24f, 0.62f), 0.28f },
		{ TEXT("Rose"), LOCTEXT("Rose", "shell pink"), FLinearColor(0.82f, 0.38f, 0.42f), 0.24f },
		{ TEXT("Plum"), LOCTEXT("Plum", "plum"), FLinearColor(0.32f, 0.08f, 0.42f), 0.30f },
		{ TEXT("Brass"), LOCTEXT("Brass", "brass"), FLinearColor(0.62f, 0.45f, 0.16f), 0.28f },
		{ TEXT("Ice"), LOCTEXT("Ice", "ice blue"), FLinearColor(0.38f, 0.74f, 0.88f), 0.26f },
		{ TEXT("Moss"), LOCTEXT("Moss", "old moss"), FLinearColor(0.34f, 0.38f, 0.10f), 0.24f },
		{ TEXT("Glow"), LOCTEXT("Glow", "lamp glow"), FLinearColor(1.f, 0.82f, 0.45f), 0.60f },
	};
	return All;
}

const TArray<FString>& GloamYoung::NameList()
{
	static const TArray<FString> All = {
		TEXT("Pip"), TEXT("Barnaby"), TEXT("Cask"), TEXT("Tansy"), TEXT("Rivet"), TEXT("Mops"), TEXT("Junket"), TEXT("Halyard"), TEXT("Sprat"), TEXT("Clove"),
		TEXT("Bobbin"), TEXT("Umber"), TEXT("Tuppence"), TEXT("Gaffer"), TEXT("Noodle"), TEXT("Wick"), TEXT("Marl"), TEXT("Fennel"), TEXT("Dredge"), TEXT("Puddle"),
		TEXT("Captain"), TEXT("Soot"), TEXT("Lady Brine"), TEXT("Turnip"), TEXT("Skerry"), TEXT("Cinders"), TEXT("Moth"), TEXT("Gimlet"), TEXT("Osier"), TEXT("Quill"),
		TEXT("Bodkin"), TEXT("Haddock"), TEXT("Thimble"), TEXT("Vesper"), TEXT("Grommet"), TEXT("Teasel"), TEXT("Mister Tide"), TEXT("Nettle"), TEXT("Oddly"), TEXT("Button"),
	};
	return All;
}

#undef LOCTEXT_NAMESPACE
