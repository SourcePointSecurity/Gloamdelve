#include "Rules/GloamJobs.h"

#include "Rules/GloamDice.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamTrust.h"
#include "Rules/GloamYoung.h"
#include "GloamRules.h"

#define LOCTEXT_NAMESPACE "GloamJobs"

namespace GloamJobsLocal
{
	// Own dice, see GloamDice::EWho: never changed.
	constexpr GloamDice::EWho OfferDice = static_cast<GloamDice::EWho>(0x4A6F6200);
	constexpr GloamDice::EWho EndDice = static_cast<GloamDice::EWho>(0x4A6F4500);
	constexpr GloamDice::EWho PayDice = static_cast<GloamDice::EWho>(0x4A6F5000);

	const FName Good(TEXT("Good"));
	const FName More(TEXT("More"));
	const FName Trouble(TEXT("Trouble"));

	// Freeze the destination while sending the companion. Their return may be many seals later.
	// Only the two regional rolls use these streams, so the other rewards keep their old sequence.
	uint8 Destination(const FGloamHeroSave& Hero, int32 Seed, int32 Lane)
	{
		const FGloamBiomeMask Seals = Hero.Below.Seals();
		const int32 Count = GloamAtlas::ClearedCount(Seals);
		if (!Count) { return 0; }
		int32 Which = GloamDice::Stream(Seed, PayDice, Lane).RandHelper(Count);
		for (int32 I = 0; I < GloamCount<EGloamBiome>(); ++I)
		{
			if (GloamAtlas::Cleared(Seals, static_cast<EGloamBiome>(I)) && Which-- == 0) { return static_cast<uint8>(I + 1); }
		}
		return 0;
	}

	EGloamPart AnyRegion(FRandomStream& Rng, int32 Level, uint8 Cargo)
	{
		// Consume the original die even with a sealed destination. This keeps Biscuit's foe drop identical.
		const int32 Old = Rng.RandHelper((FMath::Clamp(Level, 1, 35) + 4) / 5);
		const int32 Here = Cargo > 0 && Cargo <= GloamCount<EGloamBiome>() ? Cargo - 1 : Old;
		return GloamParts::OfRegion(static_cast<EGloamBiome>(Here));
	}
	EGloamPart AnyFoe(FRandomStream& Rng)
	{
		static const EGloamPart Some[] = { EGloamPart::ShellPlate, EGloamPart::EelNerve, EGloamPart::MothWax, EGloamPart::Quill, EGloamPart::BoarTusk, EGloamPart::ToothedWheel };
		return Some[Rng.RandHelper(UE_ARRAY_COUNT(Some))];
	}
	int32 FilingsAt(int32 Level) { return 24 + 6 * FMath::Clamp(Level, 1, 1000); }
}

const TArray<GloamJobs::FRow>& GloamJobs::Rows()
{
	static const TArray<FRow> All = {
		{ TEXT("Sluice"), LOCTEXT("Sluice", "Free the lower sluice"), LOCTEXT("SluiceA", "Something has grown into the gate below the slipway. It has to come out before the spring tide."),
			Strong | Water, 2, EPay::Filings, LOCTEXT("SluiceG", "The gate moves. It even closes."), LOCTEXT("SluiceM", "What had grown in there had a purse."),
			LOCTEXT("SluiceT", "It had not grown there. It lived there, and it took half the pay."), EGloamFoeKind::GlassUrchin },
		{ TEXT("Letters"), LOCTEXT("Letters", "Nine letters, nine doors"), LOCTEXT("LettersA", "The postman will not go below the third landing any more. Nine letters are still waiting for hands."),
			Quick | Talk, 2, EPay::Filings, LOCTEXT("LettersG", "Nine delivered. One of them was opened with a smile."), LOCTEXT("LettersM", "The ninth had been waiting eleven years. He paid for all of them."),
			LOCTEXT("LettersT", "Eight delivered. The ninth door was not a door."), EGloamFoeKind::MirrorEelet },
		{ TEXT("Wicks"), LOCTEXT("Wicks", "Lamps along the old stair"), LOCTEXT("WicksA", "Forty lamps, and half of them are out. Whoever lights them should not mind what the light shows."),
			Fire | Kind, 3, EPay::FoePart, LOCTEXT("WicksG", "Forty of forty. It is rather cozy down there now."), LOCTEXT("WicksM", "Forty-one. Nobody knows who built the last one."),
			LOCTEXT("WicksT", "At the thirtieth somebody blew the first ones out again."), EGloamFoeKind::CinderMoth },
		{ TEXT("LostGoat"), LOCTEXT("LostGoat", "The harbor mistress's goat"), LOCTEXT("LostGoatA", "It went down the wrong stair after a cabbage. It answers to its name when it likes."),
			Nose | Kind, 2, EPay::Filings, LOCTEXT("LostGoatG", "The goat is back. It has not apologized."), LOCTEXT("LostGoatM", "The goat is back, with somebody's money bag between its teeth."),
			LOCTEXT("LostGoatT", "The goat is back. It was followed."), EGloamFoeKind::KelpHound },
		{ TEXT("Wreck"), LOCTEXT("Wreck", "What the barge lost"), LOCTEXT("WreckA", "A barge lies on her side by the fourth pier. The crates are ours if somebody can hold their breath."),
			Water | Quick, 4, EPay::Item, LOCTEXT("WreckG", "One crate was dry. This was in it."), LOCTEXT("WreckM", "The captain's own crate. He had taste."),
			LOCTEXT("WreckT", "The crate is where it was. So is what sits on it."), EGloamFoeKind::InkRay },
		{ TEXT("Vault"), LOCTEXT("Vault", "A box nobody can lift"), LOCTEXT("VaultA", "It stands in the counting house, it hums, and it has cracked two floors. We want it out."),
			Strong | Talk, 3, EPay::Item, LOCTEXT("VaultG", "Out it went. Somebody had left the key in it."), LOCTEXT("VaultM", "It opened by itself. It only wanted to be asked."),
			LOCTEXT("VaultT", "It went through a third floor. There was company under it."), EGloamFoeKind::RustBoar },
		{ TEXT("Glass"), LOCTEXT("Glass", "Ground glass"), LOCTEXT("GlassA", "The grinder has lost a tray of lenses in the outflow. They roll. They are worth going after."),
			Nose | Water, 4, EPay::Lens, LOCTEXT("GlassG", "Found one that was not chipped."), LOCTEXT("GlassM", "Found one that he says was never his."),
			LOCTEXT("GlassT", "Something down there collects them. It does not share."), EGloamFoeKind::LanternCrab },
		{ TEXT("Nest"), LOCTEXT("Nest", "A nest in the boiler house"), LOCTEXT("NestA", "It cannot stay there: they light the boilers on Friday. Whoever goes should have warm hands."),
			Kind | Fire, 5, EPay::Egg, LOCTEXT("NestG", "One egg was still warm."), LOCTEXT("NestM", "One egg, still warm, and what had been lining the nest."),
			LOCTEXT("NestT", "The egg is safe. The parents see it differently."), EGloamFoeKind::StarOwl },
		{ TEXT("Stones"), LOCTEXT("Stones", "Stones for the breakwater"), LOCTEXT("StonesA", "Two hundred, from any floor, if nobody is standing on them. Good stone rings when it is struck."),
			Strong | Nose, 3, EPay::RegionPart, LOCTEXT("StonesG", "Two hundred. Some of them were not stone, so here."), LOCTEXT("StonesM", "Two hundred and a cellar full of something better."),
			LOCTEXT("StonesT", "A hundred. The rest got up."), EGloamFoeKind::LanternCrab },
		{ TEXT("Chart"), LOCTEXT("Chart", "Walk it and draw it"), LOCTEXT("ChartA", "The mapmaker pays for a landing he has only heard of. He wants the stairs counted, both ways."),
			Quick | Nose, 3, EPay::RegionPart, LOCTEXT("ChartG", "Up sixty, down sixty-one. He was delighted."), LOCTEXT("ChartM", "He paid twice when he saw where the last stair goes."),
			LOCTEXT("ChartT", "The landing had been heard of by others too."), EGloamFoeKind::StarOwl },
		{ TEXT("Patient"), LOCTEXT("Patient", "Sit with the old diver"), LOCTEXT("PatientA", "He talks in his sleep, in numbers. The doctor wants them written down, and somebody to hold his hand."),
			Kind | Talk, 2, EPay::Lens, LOCTEXT("PatientG", "He woke and gave away his good glass. He says he has seen enough."), LOCTEXT("PatientM", "The numbers were a place. The glass was in it."),
			LOCTEXT("PatientT", "Something came up the stairs to hear the numbers as well."), EGloamFoeKind::BellJelly },
		{ TEXT("Embers"), LOCTEXT("Embers", "Bring us fire"), LOCTEXT("EmbersA", "The bakery's oven has gone out for the first time in ninety years. It only takes fire from below."),
			Fire | Quick, 3, EPay::FoePart, LOCTEXT("EmbersG", "It burns. There is bread. Here is what the fire was sitting on."), LOCTEXT("EmbersM", "It burns blue. The bread is better. The whole street gave something."),
			LOCTEXT("EmbersT", "It burns. Whoever it belonged to would like it back."), EGloamFoeKind::CinderMoth },
		{ TEXT("Bell"), LOCTEXT("Bell", "The bell that rings at night"), LOCTEXT("BellA", "It hangs in a room without a door. It has to be talked down, or carried down."),
			Talk | Strong, 5, EPay::Item, LOCTEXT("BellG", "It is quiet. This had been stuck in it, that was all."), LOCTEXT("BellM", "It is quiet. It said thank you, and it meant it."),
			LOCTEXT("BellT", "It is quiet. What it was warning us of is not."), EGloamFoeKind::BellJelly },
		{ TEXT("Eels"), LOCTEXT("Eels", "Eels in the cellar"), LOCTEXT("EelsA", "They came up through the drain, they like the wine, and they light up when they are happy."),
			Water | Fire, 4, EPay::FoePart, LOCTEXT("EelsG", "All of them out. They were reasonable about it."), LOCTEXT("EelsM", "All of them out, and the drain gave up what was blocking it."),
			LOCTEXT("EelsT", "Most of them are out. The big one stays for the wine."), EGloamFoeKind::GutterEel },
		{ TEXT("Orphan"), LOCTEXT("Orphan", "Somebody small on the ninth landing"), LOCTEXT("OrphanA", "It cries at night and it has no feet that anyone has seen. It should not be alone."),
			Kind | Nose, 5, EPay::Egg, LOCTEXT("OrphanG", "Here it is. It has stopped crying. It has started chewing."), LOCTEXT("OrphanM", "Here it is, with everything it had saved up."),
			LOCTEXT("OrphanT", "Here it is. Somebody wanted it for other reasons."), EGloamFoeKind::KelpHound },
	};
	return All;
}

const GloamJobs::FRow* GloamJobs::Row(FName Id) { return Rows().FindByPredicate([Id](const FRow& Each) { return Each.Id == Id; }); }

FText GloamJobs::TagName(uint32 Tag)
{
	switch (Tag)
	{
	case Strong: return LOCTEXT("Strong", "strong arms");
	case Quick:  return LOCTEXT("Quick", "quick feet");
	case Kind:   return LOCTEXT("Kind", "a kind hand");
	case Nose:   return LOCTEXT("Nose", "a good nose");
	case Water:  return LOCTEXT("Water", "at home in water");
	case Fire:   return LOCTEXT("Fire", "not afraid of fire");
	case Talk:   return LOCTEXT("Talk", "a way with words");
	default:     return FText();
	}
}

// ---------------------------------------------------------------- Who can go

uint32 GloamJobs::TagsOf(const FGloamHeroSave& Hero, const FWho& Who)
{
	switch (Who.Who)
	{
	case EGloamCompanion::Wenna:   return Strong | Talk;
	case EGloamCompanion::Isolt:   return Water | Quick;
	case EGloamCompanion::Corvin:  return Fire | Talk;
	case EGloamCompanion::Biscuit: return Nose | Quick | Kind;
	case EGloamCompanion::OldNan:  return Strong | Water;
	default: break;
	}
	const FGloamYoungOne* One = GloamYoung::Find(Hero, Who.Young);
	const GloamYoung::FKind* Which = One ? GloamYoung::Kind(One->Kind) : nullptr;
	if (!Which) { return 0; }
	uint32 Out = 0;
	switch (Which->Foe)
	{
	case EGloamFoeKind::KelpHound:   Out = Nose | Quick; break;
	case EGloamFoeKind::LanternCrab: Out = Strong | Water; break;
	case EGloamFoeKind::BellJelly:   Out = Kind | Water; break;
	case EGloamFoeKind::RustBoar:    Out = Strong | Nose; break;
	case EGloamFoeKind::StarOwl:     Out = Quick | Nose; break;
	case EGloamFoeKind::GutterEel:   Out = Water | Fire; break;
	case EGloamFoeKind::InkRay:      Out = Water | Quick; break;
	default:                         Out = Fire | Kind; break;
	}
	return Out;
}

FText GloamJobs::NameOf(const FGloamHeroSave& Hero, const FWho& Who)
{
	switch (Who.Who)
	{
	case EGloamCompanion::Wenna:   return LOCTEXT("NameWenna", "Wenna");
	case EGloamCompanion::Isolt:   return LOCTEXT("NameIsolt", "Isolt");
	case EGloamCompanion::Corvin:  return LOCTEXT("NameCorvin", "Corvin");
	case EGloamCompanion::Biscuit: return LOCTEXT("NameBiscuit", "Biscuit");
	case EGloamCompanion::OldNan:  return LOCTEXT("NameOldNan", "Old Nan");
	default: break;
	}
	const FGloamYoungOne* One = GloamYoung::Find(Hero, Who.Young);
	return One ? FText::FromString(One->Name) : LOCTEXT("NameNobody", "Somebody");
}

int32 GloamJobs::AwayNow(const FGloamHeroSave& Hero)
{
	int32 Out = 0;
	for (const FGloamJobRun& Each : Hero.Company.Jobs) { Out += Each.Floors > 0 ? 1 : 0; }
	return Out;
}

bool GloamJobs::MayGo(const FGloamHeroSave& Hero, const FWho& Who, FText* OutWhy)
{
	const auto No = [OutWhy](const FText& Why) { if (OutWhy) { *OutWhy = Why; } return false; };
	if (Who.Young > 0)
	{
		const FGloamYoungOne* One = GloamYoung::Find(Hero, Who.Young);
		if (!One) { return No(LOCTEXT("WhyNobody", "Nobody is there")); }
		if (One->EggFloors > 0) { return No(LOCTEXT("WhyEgg", "It has not hatched")); }
		if (GloamYoung::StageOf(*One) < 2) { return No(LOCTEXT("WhySmall", "Still too small to go alone")); }
		if (Hero.With == EGloamCompanion::Young && Hero.Company.YoungAlong == Who.Young) { return No(LOCTEXT("WhyWith", "Is with you")); }
		const int32 Id = Who.Young;
		if (Hero.Company.Jobs.ContainsByPredicate([Id](const FGloamJobRun& Each) { return Each.Young == Id && Each.Floors > 0; })) { return No(LOCTEXT("WhyWork", "Is at work")); }
	}
	else
	{
		const FGloamCompanionState* State = Hero.Companions.Find(Who.Who);
		if (!GloamTrust::IsOneOfFive(Who.Who) || !State || !State->bKnown) { return No(LOCTEXT("WhyNobody", "Nobody is there")); }
		if (GloamTrust::Bond(Hero, Who.Who).bAway) { return No(LOCTEXT("WhyAway", "Has left")); }
		if (!GloamTrust::IsHere(Hero, Who.Who)) { return No(LOCTEXT("WhyWork", "Is at work")); }
		if (Hero.With == Who.Who) { return No(LOCTEXT("WhyWith", "Is with you")); }
	}
	if (AwayNow(Hero) >= MostAway) { return No(LOCTEXT("WhyTwo", "Two are away already")); }
	if (Hero.Company.Jobs.Num() >= MostWaiting) { return No(LOCTEXT("WhyFull", "Look first at what they have brought")); }
	return true;
}

TArray<GloamJobs::FWho> GloamJobs::All(const FGloamHeroSave& Hero)
{
	TArray<FWho> Out;
	for (int32 Index = 1; Index <= GloamIndex(EGloamCompanion::OldNan); ++Index)
	{
		const EGloamCompanion Who = static_cast<EGloamCompanion>(Index);
		const FGloamCompanionState* State = Hero.Companions.Find(Who);
		if (State && State->bKnown) { FWho New; New.Who = Who; Out.Add(New); }
	}
	for (const FGloamYoungOne& Each : Hero.Company.Young) { if (Each.EggFloors <= 0) { FWho New; New.Young = Each.Id; Out.Add(New); } }
	return Out;
}

int32 GloamJobs::Suits(const FGloamHeroSave& Hero, const FRow& Row, const FWho& Who)
{
	return FMath::Min(static_cast<int32>(FMath::CountBits64(static_cast<uint64>(Row.Tags & TagsOf(Hero, Who)))), 2);
}

GloamJobs::FOdds GloamJobs::Odds(int32 Suited)
{
	FOdds Out;
	Out.More = Suited <= 0 ? 20 : Suited == 1 ? 26 : 33;
	Out.Trouble = 100 - Out.Good - Out.More;
	return Out;
}

// ---------------------------------------------------------------- The board

bool GloamJobs::Refresh(FGloamHeroSave& Hero)
{
	FGloamCompany& Board = Hero.Company;
	const bool bTime = Board.OfferedAt < 0 || Board.FloorsDone - Board.OfferedAt >= NewOffersAfter || Board.FloorsDone < Board.OfferedAt;
	if (!bTime) { return false; }
	++Board.OfferRound;
	Board.OfferedAt = Board.FloorsDone;
	TArray<FName> Fit;
	for (const FRow& Each : Rows())
	{
		const FName Id = Each.Id;
		const auto Same = [Id](const auto& Other) { return Other.Row == Id; };
		// Not what was offered just now and not what somebody is at.
		if (!Board.Offers.ContainsByPredicate(Same) && !Board.Jobs.ContainsByPredicate(Same)) { Fit.Add(Id); }
	}
	Board.Offers.Reset();
	const FRandomStream Rng = GloamDice::Stream(Hero.HeroSeed, GloamJobsLocal::OfferDice, Board.OfferRound);
	while (Board.Offers.Num() < Offered && Fit.Num() > 0)
	{
		const int32 Pick = Rng.RandHelper(Fit.Num());
		FGloamJobOffer& New = Board.Offers.AddDefaulted_GetRef();
		New.Row = Fit[Pick];
		New.Floors = Row(New.Row)->Floors;
		New.Seed = GloamDice::Number(Hero.HeroSeed, GloamJobsLocal::EndDice, Board.OfferRound, Board.Offers.Num());
		Fit.RemoveAt(Pick);
	}
	return true;
}

bool GloamJobs::Send(FGloamHeroSave& Hero, int32 Offer, const FWho& Who, int32 FloorsLess)
{
	if (!Hero.Company.Offers.IsValidIndex(Offer) || !MayGo(Hero, Who)) { return false; }
	const FGloamJobOffer Taken = Hero.Company.Offers[Offer];
	const FRow* What = Row(Taken.Row);
	if (!What) { return false; }
	FGloamJobRun Run;
	Run.Row = Taken.Row;
	Run.Who = Who.Young > 0 ? FName() : GloamTrust::IdOf(Who.Who);
	Run.Young = FMath::Max(Who.Young, 0);
	Run.Floors = FMath::Clamp(Taken.Floors - FMath::Max(FloorsLess, 0), 1, 5);
	Run.Seed = Taken.Seed;
	Run.Level = FMath::Max(Hero.DeepestFloor, 1);
	if (What->Pays == EPay::RegionPart) { Run.RegionalCargo = GloamJobsLocal::Destination(Hero, Run.Seed, 2); }
	if (Who.Young <= 0 && Who.Who == EGloamCompanion::Biscuit) { Run.BiscuitCargo = GloamJobsLocal::Destination(Hero, Run.Seed, 3); }
	const FOdds Fair = Odds(Suits(Hero, *What, Who));
	const int32 Roll = FRandomStream(static_cast<int32>(GloamDice::Stir(static_cast<uint32>(Taken.Seed)))).RandHelper(100);
	Run.End = Roll < Fair.Good ? GloamJobsLocal::Good : Roll < Fair.Good + Fair.More ? GloamJobsLocal::More : GloamJobsLocal::Trouble;
	Hero.Company.Offers.RemoveAt(Offer);
	Hero.Company.Jobs.Add(Run);
	return true;
}

void GloamJobs::FloorDone(FGloamHeroSave& Hero, TArray<int32>& OutBack)
{
	for (int32 Index = 0; Index < Hero.Company.Jobs.Num(); ++Index)
	{
		FGloamJobRun& Each = Hero.Company.Jobs[Index];
		if (Each.Floors > 0 && --Each.Floors == 0) { OutBack.Add(Index); }
	}
	Refresh(Hero);
}

// ---------------------------------------------------------------- What they bring

bool GloamJobs::IsBack(const FGloamJobRun& Run) { return Run.Floors <= 0; }
bool GloamJobs::HasTrouble(const FGloamJobRun& Run) { return IsBack(Run) && Run.End == GloamJobsLocal::Trouble && !Run.bTroubleMet; }

GloamJobs::FPay GloamJobs::PayOf(const FGloamHeroSave& Hero, const FGloamJobRun& Run)
{
	FPay Out;
	Out.Seed = GloamDice::Number(Run.Seed, GloamJobsLocal::PayDice, 1);
	Out.Level = FMath::Max(Run.Level, 1);
	const FRow* What = Row(Run.Row);
	if (!What) { Out.Filings = GloamJobsLocal::FilingsAt(Out.Level); return Out; }
	FRandomStream Rng = GloamDice::Stream(Run.Seed, GloamJobsLocal::PayDice, 0);
	const bool bMore = Run.End == GloamJobsLocal::More;
	const bool bHalf = HasTrouble(Run);
	// A job of five floors pays what five floors are worth.
	const float Long = What->Floors / 3.f;
	const float Share = bMore ? 1.6f : bHalf ? 0.5f : 1.f;
	const int32 Money = FMath::RoundToInt32(GloamJobsLocal::FilingsAt(Out.Level) * Long * Share);
	const int32 Heap = FMath::Max(FMath::RoundToInt32((3.f + Out.Level * 0.04f) * Long * Share), 1);
	switch (What->Pays)
	{
	case EPay::Filings:    Out.Filings = Money * 2; break;
	case EPay::RegionPart: Out.Parts.FindOrAdd(GloamJobsLocal::AnyRegion(Rng, Out.Level, Run.RegionalCargo)) += Heap * 2; break;
	case EPay::FoePart:    Out.Parts.FindOrAdd(GloamJobsLocal::AnyFoe(Rng)) += Heap; break;
	// One thing cannot be halved: with trouble there is money first and the thing when the guards are felled.
	case EPay::Item:       Out.Filings = Money / 2; Out.bItem = !bHalf; Out.Rarity = bMore && Out.Level >= 15 ? EGloamRarity::Storied : EGloamRarity::Gilded; break;
	case EPay::Lens:       Out.Filings = Money / 2; Out.bLens = !bHalf; break;
	case EPay::Egg:        Out.Filings = Money / 2; Out.bEgg = !bHalf; break;
	}
	// What this one brings that another would not have brought.
	const EGloamCompanion Who = GloamTrust::WhoIs(Run.Who);
	switch (Who)
	{
	case EGloamCompanion::Wenna:   Out.Filings += Money / 3; break;                                          // she reads the small print
	case EGloamCompanion::Isolt:   Out.Parts.FindOrAdd(EGloamPart::EelNerve) += 1; Out.Parts.FindOrAdd(EGloamPart::KelpCord) += 1; break;
	case EGloamCompanion::Corvin:  Out.Parts.FindOrAdd(EGloamPart::MothWax) += 1; Out.Parts.FindOrAdd(EGloamPart::ArchiveVellum) += 1; break;
	case EGloamCompanion::Biscuit: Out.Parts.FindOrAdd(GloamJobsLocal::AnyFoe(Rng)) += 1; Out.Parts.FindOrAdd(GloamJobsLocal::AnyRegion(Rng, Out.Level, Run.BiscuitCargo)) += 1; break;
	case EGloamCompanion::OldNan:  Out.Parts.FindOrAdd(EGloamPart::ShellPlate) += 2; break;
	default:
		if (const FGloamYoungOne* One = GloamYoung::Find(Hero, Run.Young))
		{
			const GloamYoung::FKind* Kin = GloamYoung::Kind(One->Kind);
			const EGloamPart Own = Kin ? GloamParts::OfFoe(Kin->Foe) : EGloamPart::None;
			if (Own != EGloamPart::None) { Out.Parts.FindOrAdd(Own) += 1; }
		}
		break;
	}
	Out.Trust = bMore ? 3.f : 2.f;
	return Out;
}

FText GloamJobs::Promise(const FRow& Row, const FGloamHeroSave& Hero, int32 Seed)
{
	const int32 Level = FMath::Max(Hero.DeepestFloor, 1);
	const int32 Money = FMath::RoundToInt32(GloamJobsLocal::FilingsAt(FMath::Max(Level, 1)) * Row.Floors / 3.f);
	const int32 Heap = FMath::Max(FMath::RoundToInt32((3.f + FMath::Max(Level, 1) * 0.04f) * Row.Floors / 3.f), 1);
	switch (Row.Pays)
	{
	case EPay::RegionPart:
	{
		// Only the size of the haul depends on how the job ends. Show the material before choosing a companion.
		FRandomStream Rng = GloamDice::Stream(Seed, GloamJobsLocal::PayDice, 0);
		const EGloamPart Part = GloamJobsLocal::AnyRegion(Rng, Level, GloamJobsLocal::Destination(Hero, Seed, 2));
		return FText::Format(LOCTEXT("CargoFromRegion", "{0} x {1}    ({2} owned)"), Heap * 2, GloamParts::Name(Part), GloamParts::Have(Hero, Part));
	}
	case EPay::FoePart:    return FText::Format(LOCTEXT("PaysFoe", "{0} parts of a foe"), Heap);
	case EPay::Item:       return FText::Format(LOCTEXT("PaysItem", "A piece of gear and {0} filings"), GloamRules::ShortNumber(Money / 2));
	case EPay::Lens:       return FText::Format(LOCTEXT("PaysLens", "A lens and {0} filings"), GloamRules::ShortNumber(Money / 2));
	case EPay::Egg:        return FText::Format(LOCTEXT("PaysEgg", "An egg and {0} filings"), GloamRules::ShortNumber(Money / 2));
	default:               return FText::Format(LOCTEXT("PaysFilings", "{0} filings"), GloamRules::ShortNumber(Money * 2));
	}
}

FText GloamJobs::Tale(const FGloamJobRun& Run)
{
	const FRow* What = Row(Run.Row);
	if (!What || !IsBack(Run)) { return FText(); }
	return Run.End == GloamJobsLocal::More ? What->More : Run.End == GloamJobsLocal::Trouble ? What->Trouble : What->Good;
}

int32 GloamJobs::NextTrouble(const FGloamHeroSave& Hero) { return Hero.Company.Jobs.IndexOfByPredicate([](const FGloamJobRun& Each) { return HasTrouble(Each) && Row(Each.Row); }); }

bool GloamJobs::Settle(FGloamHeroSave& Hero, int32 Index)
{
	if (!Hero.Company.Jobs.IsValidIndex(Index) || !HasTrouble(Hero.Company.Jobs[Index])) { return false; }
	Hero.Company.Jobs[Index].bTroubleMet = true;
	return true;
}

bool GloamJobs::Collect(FGloamHeroSave& Hero, int32 Index, FPay& OutPay)
{
	if (!Hero.Company.Jobs.IsValidIndex(Index) || !IsBack(Hero.Company.Jobs[Index])) { return false; }
	const FGloamJobRun Run = Hero.Company.Jobs[Index];
	OutPay = PayOf(Hero, Run);
	Hero.Company.Jobs.RemoveAt(Index);
	float Free = 0.f;
	const EGloamCompanion Who = GloamTrust::WhoIs(Run.Who);
	if (GloamTrust::IsOneOfFive(Who)) { GloamTrust::Move(Hero, Who, OutPay.Trust, Free); }
	else if (FGloamYoungOne* One = GloamYoung::Find(Hero, Run.Young))
	{
		if (Hero.Company.YoungAlong == One->Id) { GloamTrust::Move(Hero, EGloamCompanion::Young, OutPay.Trust, Free); }
		else { One->Trust = FMath::Clamp(One->Trust + OutPay.Trust, 0.f, GloamTrust::Most); }
	}
	return true;
}

// ---------------------------------------------------------------- Any save

void GloamJobs::Repair(FGloamHeroSave& Hero)
{
	FGloamCompany& Board = Hero.Company;
	Board.OfferRound = FMath::Max(Board.OfferRound, 0);
	Board.Offers.RemoveAll([](const FGloamJobOffer& Each) { return Each.Row.IsNone(); });
	if (Board.Offers.Num() > Offered) { Board.Offers.SetNum(Offered); }
	for (FGloamJobOffer& Each : Board.Offers) { Each.Floors = FMath::Clamp(Each.Floors, 1, 5); }
	Board.Jobs.RemoveAll([](const FGloamJobRun& Each) { return Each.Row.IsNone(); });
	for (FGloamJobRun& Each : Board.Jobs)
	{
		Each.Floors = FMath::Clamp(Each.Floors, 0, 5);
		Each.Level = FMath::Clamp(Each.Level, 1, 1000000);
		Each.Young = FMath::Max(Each.Young, 0);
		if (Each.RegionalCargo > GloamCount<EGloamBiome>()) { Each.RegionalCargo = 0; }
		if (Each.BiscuitCargo > GloamCount<EGloamBiome>()) { Each.BiscuitCargo = 0; }
		if (Each.End.IsNone()) { Each.End = GloamJobsLocal::Good; }
	}
	// Nobody is at two places, and never more than two are away: whoever is one too many is home, with the pay.
	int32 Away = 0;
	for (int32 Index = 0; Index < Board.Jobs.Num(); ++Index)
	{
		FGloamJobRun& Each = Board.Jobs[Index];
		if (Each.Floors <= 0) { continue; }
		bool bTwice = false;
		for (int32 Before = 0; Before < Index; ++Before)
		{
			const FGloamJobRun& Other = Board.Jobs[Before];
			bTwice = bTwice || (Other.Floors > 0 && Other.Who == Each.Who && Other.Young == Each.Young);
		}
		if (bTwice || ++Away > MostAway) { Each.Floors = 0; }
	}
}

#undef LOCTEXT_NAMESPACE
