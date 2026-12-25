#include "World/GloamCommissions.h"

#include "Gloamdelve.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Foes/GloamCompanion.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamStanding.h"
#include "Ui/GloamStyle.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamPowers.h"
#include "World/GloamUsable.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#if __has_include("World/GloamFloorExtras.h")
#include "World/GloamFloorExtras.h"
#endif
#if __has_include("Rules/GloamTrades.h")
#include "Rules/GloamTrades.h"
#define GLOAM_HAS_TRADES 1
#else
#define GLOAM_HAS_TRADES 0
#endif

#define LOCTEXT_NAMESPACE "GloamCommissions"

namespace GloamCommissionsLocal
{
	using namespace GloamDutyRules;
	using GloamPowerRules::EPower;

	TAutoConsoleVariable<bool> CommissionSwitch(TEXT("Gloam.Trial.Commissions"), true,
		TEXT("Trial: 1: the powers that know the hero ask something of him; takes effect on the next floor"));

	constexpr float RemindsAfter = 9.f;
	constexpr float PaysAfter = 2.5f;           // the last blow has its own sounds and lights

	// Never renamed: these names stand on the things heroes own.
	const TCHAR* const PieceNames[] = {
		TEXT("StampedSignet"), TEXT("ClerksSpectacles"), TEXT("GatekeepersGloves"), TEXT("SealedBreastplate"),
		TEXT("DrownedPitchpipe"), TEXT("ChoristersHood"), TEXT("NinthStepBoots"), TEXT("UndertowRing"),
		TEXT("LoosePocketCoat"), TEXT("KnottedCord"), TEXT("QuietSoles"), TEXT("BorrowedRing") };
	static_assert(UE_ARRAY_COUNT(PieceNames) == NumPieces, "A name for each piece");

	int32 HearsOf(const FGloamHeroSave& Hero) { return GloamTrades::GradeOf(Hero.Trades, GloamTrades::Listening); }

	FText KindText(FName Word, int32 Count)
	{
		const int64 Value = StaticEnum<EGloamFoeKind>()->GetValueByNameString(Word.ToString());
		const FText Name = Value >= 0 && Value < static_cast<int64>(EGloamFoeKind::Count) ? GloamRules::Foe(static_cast<EGloamFoeKind>(Value)).Name : FText::GetEmpty();
		return Count == 1 ? FText::Format(LOCTEXT("KindOnce", "Fell a {0}"), Name) : FText::Format(LOCTEXT("KindOften", "Fell a {0} {1} times"), Name, Count);
	}

	FText DeedText(const FDuty& Duty, FName Target)
	{
		const FText Them = GloamStanding::Name(Duty.Against);
		switch (Duty.Deed)
		{
		case EDeed::Thin:    return KindText(Target, Duty.Need);
		case EDeed::Stand:   return FText::Format(LOCTEXT("DoStand", "Fell {0} of {1}"), Duty.Need, Them);
		case EDeed::Marked:  return FText::Format(LOCTEXT("DoMarked", "Fell {0} {0}|plural(one=leader or champion,other=leaders or champions)"), Duty.Need);
		case EDeed::Open:    return FText::Format(LOCTEXT("DoOpen", "Open {0} {0}|plural(one=chest,other=chests)"), Duty.Need);
		case EDeed::Search:  return FText::Format(LOCTEXT("DoSearch", "Find {0} hidden {0}|plural(one=place,other=places)"), Duty.Need);
		case EDeed::Smash:   return FText::Format(LOCTEXT("DoSmash", "Smash {0} {0}|plural(one=thing,other=things)"), Duty.Need);
		case EDeed::Silence: return LOCTEXT("DoSilence", "Fell the boss of this descent");
		case EDeed::Carry:   return FText::Format(LOCTEXT("DoCarry", "Reach floor {0}"), FText::AsNumber(Duty.Until));
		default:             return FText::GetEmpty();
		}
	}

	FText TwistText(ETwist Twist)
	{
		switch (Twist)
		{
		case ETwist::Whole:      return LOCTEXT("TwWhole", "never lose a quarter of your health at one blow");
		case ETwist::NoFire:     return LOCTEXT("TwNoFire", "without ember skills");
		case ETwist::NoBrine:    return LOCTEXT("TwNoBrine", "without brine skills");
		case ETwist::NoVolt:     return LOCTEXT("TwNoVolt", "without volt skills");
		case ETwist::NoTonic:    return LOCTEXT("TwNoTonic", "drink no tonic");
		case ETwist::TellNobody: return LOCTEXT("TwTellNobody", "tell nobody, and no shrine");
		case ETwist::Soon:       return LOCTEXT("TwSoon", "and soon");
		case ETwist::Near:       return LOCTEXT("TwNear", "from close by, so that they see you");
		case ETwist::Far:        return LOCTEXT("TwFar", "from afar, so that they do not see you");
		case ETwist::Alone:      return LOCTEXT("TwAlone", "alone, without a companion");
		case ETwist::Upright:    return LOCTEXT("TwUpright", "do not fall");
		case ETwist::Steady:     return LOCTEXT("TwSteady", "while you have more than half your health");
		default:                 return FText::GetEmpty();
		}
	}

	FText Why(const FDuty& Duty)
	{
		const FText Them = GloamStanding::Name(Duty.Against);
		switch (Duty.Deed)
		{
		case EDeed::Thin:    return FText::Format(LOCTEXT("WhyThin", "There are too many of them, and {0} counts on it."), Them);
		case EDeed::Stand:   return FText::Format(LOCTEXT("WhyStand", "We want {0} off these floors."), Them);
		case EDeed::Marked:  return FText::Format(LOCTEXT("WhyMarked", "Whoever gives the orders on these floors gives them for {0}."), Them);
		case EDeed::Open:    return FText::Format(LOCTEXT("WhyOpen", "{0} hides something of ours. Look into every chest."), GloamStanding::Title(Duty.Against));
		case EDeed::Search:  return FText::Format(LOCTEXT("WhySearch", "{0} has walled something in."), GloamStanding::Title(Duty.Against));
		case EDeed::Smash:   return FText::Format(LOCTEXT("WhySmash", "What stands about here belongs to {0}. It should not."), Them);
		case EDeed::Silence: return FText::Format(LOCTEXT("WhySilence", "The one at the bottom has signed with {0}."), Them);
		case EDeed::Carry:   return FText::Format(LOCTEXT("WhyCarry", "This has to be further down before {0} hears of it."), Them);
		default:             return FText::GetEmpty();
		}
	}

	EGloamElement Forbidden(ETwist Twist)
	{
		return Twist == ETwist::NoFire ? EGloamElement::Ember : Twist == ETwist::NoBrine ? EGloamElement::Brine : Twist == ETwist::NoVolt ? EGloamElement::Volt : EGloamElement::Count;
	}

	FText Pays(const FDuty& Duty)
	{
		const FGloamItemBase* Thing = GloamCommissions::OwnBase(GloamCommissions::PieceId(Duty.Piece));
		return FText::Format(LOCTEXT("Pays", "It pays {0} filings and one thing of ours: {1}."), GloamRules::ShortNumber(Duty.Filings), Thing ? Thing->Name : FText::GetEmpty());
	}
}

// ---------------------------------------------------------------- Rules on the save

FName GloamCommissions::PieceId(int32 Piece) { return Piece >= 0 && Piece < GloamDutyRules::NumPieces ? FName(GloamCommissionsLocal::PieceNames[Piece]) : FName(); }

int32 GloamCommissions::PieceFrom(FName Id)
{
	for (int32 i = 0; i < GloamDutyRules::NumPieces; ++i) { if (!Id.IsNone() && PieceId(i) == Id) { return i; } }
	return INDEX_NONE;
}

const FGloamItemBase* GloamCommissions::OwnBase(FName Id)
{
	static const TArray<FGloamItemBase> Rows = []()
	{
		TArray<FGloamItemBase> Out;
		const auto Put = [&Out](EGloamSlot Slot, const FText& Label, EGloamStat FirstStat, float FirstValue, EGloamStat SecondStat, float SecondValue)
		{
			FGloamItemBase& Row = Out.AddDefaulted_GetRef();
			Row.Id = PieceId(Out.Num() - 1);
			Row.Slot = Slot;
			Row.Name = Label;
			FGloamAffix& One = Row.Stats.AddDefaulted_GetRef();
			One.Stat = FirstStat;
			One.Value = FirstValue;
			FGloamAffix& Two = Row.Stats.AddDefaulted_GetRef();
			Two.Stat = SecondStat;
			Two.Value = SecondValue;
		};
		using S = EGloamStat;
		// In the order of PieceNames. Each has a second line that no other thing of its place begins with.
		Put(EGloamSlot::RingLeft, LOCTEXT("StampedSignet", "Stamped Signet"), S::Armour, 4.f, S::StillGuard, 0.05f);
		Put(EGloamSlot::Amulet, LOCTEXT("ClerksSpectacles", "Clerk's Spectacles"), S::Insight, 2.f, S::VersusOpen, 0.05f);
		Put(EGloamSlot::Gloves, LOCTEXT("GatekeepersGloves", "Gatekeeper's Gloves"), S::Armour, 4.f, S::VersusClose, 0.05f);
		Put(EGloamSlot::Chest, LOCTEXT("SealedBreastplate", "Sealed Breastplate"), S::Armour, 12.f, S::VersusLone, 0.05f);
		Put(EGloamSlot::Amulet, LOCTEXT("DrownedPitchpipe", "Drowned Pitchpipe"), S::Mana, 8.f, S::FullGauge, 0.05f);
		Put(EGloamSlot::Helmet, LOCTEXT("ChoristersHood", "Chorister's Hood"), S::Armour, 5.f, S::VersusAiling, 0.05f);
		Put(EGloamSlot::Boots, LOCTEXT("NinthStepBoots", "Boots of the Ninth Step"), S::Armour, 4.f, S::AfterDodge, 0.05f);
		Put(EGloamSlot::RingLeft, LOCTEXT("UndertowRing", "Undertow Ring"), S::Mana, 6.f, S::LowGauge, 0.05f);
		Put(EGloamSlot::Chest, LOCTEXT("LoosePocketCoat", "Coat of Loose Pockets"), S::Armour, 8.f, S::Luck, 0.04f);
		Put(EGloamSlot::Amulet, LOCTEXT("KnottedCord", "Knotted Cord"), S::Health, 8.f, S::Weave, 0.05f);
		Put(EGloamSlot::Boots, LOCTEXT("QuietSoles", "Quiet Soles"), S::Armour, 3.f, S::VersusFar, 0.05f);
		Put(EGloamSlot::RingLeft, LOCTEXT("BorrowedRing", "Borrowed Ring"), S::Health, 6.f, S::PerFoeNear, 0.02f);
		return Out;
	}();
	return Id.IsNone() ? nullptr : Rows.FindByPredicate([Id](const FGloamItemBase& Row) { return Row.Id == Id; });
}

FName GloamCommissions::LooksLike(FName Base)
{
	static const TMap<FName, FName> Likes =
	{
		{ FName(TEXT("StampedSignet")), FName(TEXT("CogRing")) }, { FName(TEXT("ClerksSpectacles")), FName(TEXT("PlumbPendant")) },
		{ FName(TEXT("GatekeepersGloves")), FName(TEXT("LinesmansGrips")) }, { FName(TEXT("SealedBreastplate")), FName(TEXT("BoilerplateCoat")) },
		{ FName(TEXT("DrownedPitchpipe")), FName(TEXT("CordedVial")) }, { FName(TEXT("ChoristersHood")), FName(TEXT("ReadingHood")) },
		{ FName(TEXT("NinthStepBoots")), FName(TEXT("SiltWaders")) }, { FName(TEXT("UndertowRing")), FName(TEXT("KelpBand")) },
		{ FName(TEXT("LoosePocketCoat")), FName(TEXT("NetmendersVest")) }, { FName(TEXT("KnottedCord")), FName(TEXT("PlumbPendant")) },
		{ FName(TEXT("QuietSoles")), FName(TEXT("FeltSlippers")) }, { FName(TEXT("BorrowedRing")), FName(TEXT("HawserRing")) },
	};
	const FName* Like = Likes.Find(Base);
	return Like ? *Like : Base;
}

FGloamItem GloamCommissions::MakePiece(FName Id, int32 Floor, uint32 Seed, EGloamHeroClass For)
{
	FRandomStream Rng(static_cast<int32>(Seed));
	FGloamItem Item = GloamRulesInner::PlainItem(Id, FMath::Max(Floor, 1));
	if (!Item.IsValid()) { return Item; }
	Item.Rarity = EGloamRarity::Gilded;
	GloamRulesInner::RollAffixes(Rng, Item, For);
	GloamRulesInner::NameItem(Item);
	return Item;
}

int32 GloamCommissions::Listening(const FGloamHeroSave& Hero) { return GloamCommissionsLocal::HearsOf(Hero); }

uint32 GloamCommissions::Banned(const FGloamHeroSave& Hero)
{
	using GloamDutyRules::ETwist;
	uint32 Out = 0;
	const EGloamElement Own = Hero.Buttons.Num() > 0 ? GloamRules::Spell(Hero.Buttons[0]).Element : EGloamElement::Count;
	const EGloamElement Basic = GloamRules::Spell(GloamRules::Class(Hero.HeroClass).Spells[0]).Element;     // see UGloamSpellCaster::SetHeroClass
	for (const ETwist Twist : { ETwist::NoFire, ETwist::NoBrine, ETwist::NoVolt })
	{
		const EGloamElement Which = GloamCommissionsLocal::Forbidden(Twist);
		if (Which == Own || Which == Basic) { Out |= 1u << static_cast<uint32>(Twist); }
	}
	return Out;
}

bool GloamCommissions::FromSave(const FGloamDutySave& Saved, GloamDutyRules::FDuty& Out)
{
	using namespace GloamDutyRules;
	Out = FDuty();
	Out.Giver = GloamStanding::FromId(Saved.Power);
	Out.Against = GloamStanding::FromId(Saved.Against);
	Out.Deed = DeedOf(TCHAR_TO_ANSI(*Saved.Deed.ToString()));
	Out.Twist = TwistOf(TCHAR_TO_ANSI(*Saved.Twist.ToString()));
	Out.Need = Saved.Need;
	Out.Until = Saved.Until;
	Out.Filings = Saved.Filings;
	Out.Piece = PieceFrom(Saved.Piece);
	Out.bLie = Saved.bLie;
	return Out.Giver < EPower::Count && Out.Against < EPower::Count && Out.Deed < EDeed::Count && Out.Twist < ETwist::Count;
}

FGloamDutySave GloamCommissions::ToSave(const GloamDutyRules::FDuty& Duty)
{
	FGloamDutySave Out;
	Out.Power = GloamStanding::Id(Duty.Giver);
	Out.Against = GloamStanding::Id(Duty.Against);
	Out.Deed = FName(ANSI_TO_TCHAR(GloamDutyRules::WordOf(Duty.Deed)));
	Out.Twist = FName(ANSI_TO_TCHAR(GloamDutyRules::WordOf(Duty.Twist)));
	if (Duty.Target < GloamPowerRules::EBody::Count) { Out.Target = FName(StaticEnum<EGloamFoeKind>()->GetNameStringByValue(static_cast<int64>(GloamStanding::KindOf(Duty.Target)))); }
	Out.Piece = PieceId(Duty.Piece);
	Out.Need = Duty.Need;
	Out.Until = Duty.Until;
	Out.Filings = Duty.Filings;
	Out.bLie = Duty.bLie;
	return Out;
}

FText GloamCommissions::TaskLine(const FGloamDutySave& Saved)
{
	using namespace GloamCommissionsLocal;
	FDuty Duty;
	if (!FromSave(Saved, Duty)) { return FText::GetEmpty(); }
	const FText What = Saved.bBroken ? DeedText(Duty, Saved.Target) : FText::Format(LOCTEXT("TaskTwist", "{0}, {1}"), DeedText(Duty, Saved.Target), TwistText(Duty.Twist));
	return Duty.Need > 1 ? FText::Format(LOCTEXT("TaskCount", "{0}: {1} of {2}"), What, Saved.Done, Duty.Need) : What;
}

FText GloamCommissions::Letter(const FGloamDutySave& Saved, int32 Grade)
{
	using namespace GloamCommissionsLocal;
	FDuty Duty;
	if (!FromSave(Saved, Duty)) { return FText::GetEmpty(); }
	const FText Body = FText::Format(LOCTEXT("Letter", "{0} {1}, {2}. Until floor {3}. {4}"), Why(Duty), DeedText(Duty, Saved.Target), TwistText(Duty.Twist), FText::AsNumber(Duty.Until), Pays(Duty));
	return Duty.bLie && Grade >= HearsLies ? FText::Format(LOCTEXT("Lie", "{0} (Whoever wrote this does not believe a word of it.)"), Body) : Body;
}

// ---------------------------------------------------------------- In the world

UGloamCommissions* UGloamCommissions::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamCommissions>() : nullptr;
}

bool UGloamCommissions::IsOn() { return GloamCommissionsLocal::CommissionSwitch.GetValueOnGameThread() && UGloamPowers::IsOn(); }

TStatId UGloamCommissions::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamCommissions, STATGROUP_Tickables); }

bool UGloamCommissions::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamCommissions::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Listening = GloamDeeds::OnDeed().AddUObject(this, &UGloamCommissions::Heard);
}

void UGloamCommissions::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Listening);
	Super::Deinitialize();
}

// The letters are actors and go with the floor; what they say stands in the save.
void UGloamCommissions::LeaveFloor(const UObject* WorldContext)
{
	UGloamCommissions* Me = Get(WorldContext);
	if (!Me) { return; }
	Me->Letters.Reset();
	Me->bArrived = false;
	Me->Clock = 0.f;
	// Done on the last step of a floor: it is paid all the same.
	if (Me->ToPay >= 0.f) { if (UGloamHero* Hero = UGloamGameInstance::HeroOf(Me)) { Me->Pay(*Hero); } }
	Me->ToPay = -1.f;
}

void UGloamCommissions::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Mode || !Hero || !Mode->IsFloorReady() || Mode->IsAtMooring() || !IsOn()) { return; }
#if __has_include("World/GloamFloorExtras.h")
	if (FGloamExtrasHand::IsInside(this)) { return; }
#endif
	const float Before = Clock;
	Clock += DeltaTime;
	if (!bArrived)
	{
		bArrived = true;
		Arrive(*Mode, *Hero);
	}
	if (Before < GloamCommissionsLocal::RemindsAfter && Clock >= GloamCommissionsLocal::RemindsAfter && !Hero->Data().Powers.Duty.Power.IsNone() && ToPay < 0.f)
	{
		const FText Line = GloamCommissions::TaskLine(Hero->Data().Powers.Duty);
		UGloamUi* Ui = UGloamUi::Get(this);
		if (Ui && !Line.IsEmpty()) { Ui->Toast(Line, GloamStanding::Colour(GloamStanding::FromId(Hero->Data().Powers.Duty.Power))); }
	}
	if (ToPay >= 0.f)
	{
		ToPay -= DeltaTime;
		if (ToPay < 0.f) { Pay(*Hero); }
	}
}

void UGloamCommissions::Arrive(AGloamGameMode& Mode, UGloamHero& Hero)
{
	using namespace GloamCommissionsLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FGloamDutySave& Now = Hero.Data().Powers.Duty;
	if (!Now.Power.IsNone())
	{
		if (Now.Done >= Now.Need)
		{
			ToPay = PaysAfter;                                  // the game was left between the deed and the pay
			return;
		}
		if (Info.Floor <= Now.Until) { return; }
		const EPower Giver = GloamStanding::FromId(Now.Power);
		Hero.Change([](FGloamHeroSave& Data) { Data.Powers.Duty = FGloamDutySave(); return true; });
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Denied); }
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("Late", "Too late for the commission"), GloamStanding::Colour(Giver)); }
		GloamStanding::Tell(this, Giver, -LateCost);
	}
	const int32 Descent = GloamPowerRules::DescentOf(Info.Floor);
	if (Info.Floor < GloamPowerRules::WarFrom || Info.bBossFloor) { return; }
	if (Hero.Data().Powers.OffersOf != Descent)
	{
		if (GloamPowerRules::StepOf(Info.Floor) > LastStep) { return; }
		int32 Points[GloamPowerRules::NumPowers];
		for (int32 i = 0; i < GloamPowerRules::NumPowers; ++i) { Points[i] = GloamStanding::Get(Hero.Data(), static_cast<EPower>(i)); }
		const EPower Giver = GiverOf(static_cast<uint32>(Hero.Data().HeroSeed), Descent, Points);
		if (Giver >= EPower::Count) { return; }                 // asked again on the next floor
		uint32 Has = 0;
		for (const FName Piece : Hero.Data().Powers.Pieces) { const int32 i = GloamCommissions::PieceFrom(Piece); if (i != INDEX_NONE) { Has |= 1u << i; } }
		FDuty Hand[NumOffers];
		Deal(static_cast<uint32>(Hero.Data().HeroSeed), Info.Floor, Giver, GloamCommissions::Banned(Hero.Data()), Has, Hand);
		Hero.Change([&Hand, Descent](FGloamHeroSave& Data)
		{
			Data.Powers.OffersOf = Descent;
			Data.Powers.Offers.Reset();
			for (const FDuty& One : Hand) { Data.Powers.Offers.Add(GloamCommissions::ToSave(One)); }
			return true;
		});
	}
	// They wait on the first floors of the descent, until he has taken one or gone on too far for them to make sense.
	if (GloamPowerRules::StepOf(Info.Floor) <= LastStep && Hero.Data().Powers.Offers.Num() > 0 && Hero.Data().Powers.Duty.Power.IsNone()) { LayOut(Mode, Hero); }
}

void UGloamCommissions::LayOut(AGloamGameMode& Mode, const UGloamHero& Hero)
{
	using namespace GloamCommissionsLocal;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const FVector Began = Info.CellToWorld(Info.Start);
	const TArray<FGloamDutySave>& Hand = Hero.Data().Powers.Offers;
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	EPower Giver = EPower::Count;
	for (int32 i = 0; i < Hand.Num(); ++i)
	{
		FDuty Duty;
		if (!GloamCommissions::FromSave(Hand[i], Duty) || Duty.Until <= Info.Floor) { continue; }
		Giver = Duty.Giver;
		// In a bow at the edge of the room he comes into, far enough from each other that the nearest one is clear.
		const FVector Way = FRotator(0.0, 160.0 + 55.0 * i, 0.0).Vector();
		const FVector At = Mode.ClampToFloor(Began, Began + Way * 330.0);
		AGloamErrandThing* Thing = GetWorld()->SpawnActor<AGloamErrandThing>(AGloamErrandThing::StaticClass(), FVector(At.X, At.Y, 0.0), FRotator(0.f, GloamConst::CameraYaw + 180.f, 0.f), Params);
		if (!Thing) { continue; }
		Thing->Configure(EGloamUsable::Loot);
		Thing->Show(TEXT("SM_PowerLetter"), 62.f, 0.f);
		Thing->SetReach(150.f);
		Thing->SetLight(GloamStanding::Colour(Duty.Giver), 60.f, 260.f);
		Thing->SetVerb(LOCTEXT("Read", "Read the letter"));
		Thing->OnUsed.BindUObject(this, &UGloamCommissions::Used, i);
		Mode.Usables.Add(Thing);
		FLetter& One = Letters.AddDefaulted_GetRef();
		One.Thing = Thing;
		One.Index = i;
	}
	UGloamUi* Ui = UGloamUi::Get(this);
	if (Letters.Num() > 0 && Ui) { Ui->Toast(FText::Format(LOCTEXT("Waiting", "{0} has left you letters"), GloamStanding::Title(Giver)), GloamStanding::Colour(Giver)); }
}

void UGloamCommissions::TakeAway()
{
	for (const FLetter& One : Letters) { if (AGloamUsable* Thing = One.Thing.Get()) { Thing->Destroy(); } }
	Letters.Reset();
}

void UGloamCommissions::Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	UGloamUi* Ui = UGloamUi::Get(this);
	FLetter* Mine = Letters.FindByPredicate([Thing](const FLetter& One) { return One.Thing.Get() == Thing; });
	if (!Mode || !Hero || !Ui || !Wizard || !Mine || !Hero->Data().Powers.Offers.IsValidIndex(Index)) { return; }
	if (Mode->CountAwakeNear(Wizard->GetActorLocation(), 1500.f) > 0)
	{
		Ui->Toast(LOCTEXT("NotNow", "Not while somebody is after you"));
		return;
	}
	const FGloamDutySave Offer = Hero->Data().Powers.Offers[Index];
	const GloamPowerRules::EPower Giver = GloamStanding::FromId(Offer.Power);
	if (!Mine->bRead)
	{
		// Reading costs nothing, and the same press takes it afterwards.
		Mine->bRead = true;
		Ui->Caption(GloamStanding::Title(Giver), GloamCommissions::Letter(Offer, GloamCommissions::Listening(Hero->Data())), true);        // read before it can be agreed to
		Thing->SetVerb(FText::Format(LOCTEXT("Take", "Agree: {0}"), GloamCommissions::TaskLine(Offer)));
		return;
	}
	Hero->Change([&Offer](FGloamHeroSave& Data)
	{
		Data.Powers.Duty = Offer;
		Data.Powers.Offers.Reset();
		return true;
	});
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::PageRustle, Thing->GetActorLocation()); }
	Ui->Caption(FText::GetEmpty(), FText::GetEmpty());
	Ui->Toast(GloamCommissions::TaskLine(Offer), GloamStanding::Colour(Giver));
	TakeAway();
}

// ---------------------------------------------------------------- Counting

void UGloamCommissions::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	using namespace GloamCommissionsLocal;
	if (World != GetWorld() || bBusy || !IsOn()) { return; }
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Hero || Hero->Data().Powers.Duty.Power.IsNone() || ToPay >= 0.f) { return; }
	const FGloamDutySave& Saved = Hero->Data().Powers.Duty;
	FDuty Duty;
	if (!GloamCommissions::FromSave(Saved, Duty)) { return; }

	// What was promised.
	bool bBreaks = false;
	switch (Duty.Twist)
	{
	case ETwist::Whole:      bBreaks = Deed.What == EGloamDeed::HarmTaken && Deed.Amount >= WholeShare; break;
	case ETwist::NoFire:
	case ETwist::NoBrine:
	case ETwist::NoVolt:     bBreaks = Deed.What == EGloamDeed::SkillUsed && Deed.Skill != EGloamSpell::None && GloamRules::Spell(Deed.Skill).Element == Forbidden(Duty.Twist); break;
	case ETwist::NoTonic:    bBreaks = Deed.What == EGloamDeed::TonicDrunk; break;
	case ETwist::TellNobody: bBreaks = Deed.What == EGloamDeed::ShrineUsed; break;
	case ETwist::Upright:    bBreaks = Deed.What == EGloamDeed::HeroFell; break;
	default:                 break;
	}
	if (bBreaks && !Saved.bBroken) { Break(*Hero); }

	// What was asked.
	int32 By = 0;
	switch (Duty.Deed)
	{
	case EDeed::Thin:    By = Deed.What == EGloamDeed::FoeFell && FName(StaticEnum<EGloamFoeKind>()->GetNameStringByValue(static_cast<int64>(Deed.Foe))) == Saved.Target ? 1 : 0; break;
	case EDeed::Stand:   By = Deed.What == EGloamDeed::FoeFell && GloamStanding::OfKind(Deed.Foe) == Duty.Against ? 1 : 0; break;
	case EDeed::Marked:  By = Deed.What == EGloamDeed::FoeFell && (Deed.bLeader || Deed.bElite) ? 1 : 0; break;
	case EDeed::Open:    By = Deed.What == EGloamDeed::ChestOpened ? 1 : 0; break;
	case EDeed::Search:  By = Deed.What == EGloamDeed::SecretFound ? 1 : 0; break;
	case EDeed::Smash:   By = Deed.What == EGloamDeed::ThingSmashed ? FMath::Max(Deed.Count, 1) : 0; break;
	case EDeed::Silence: By = Deed.What == EGloamDeed::BossFell ? 1 : 0; break;
	case EDeed::Carry:   By = Deed.What == EGloamDeed::FloorEntered && Deed.Count >= Duty.Until ? 1 : 0; break;
	default:             break;
	}
	if (By <= 0) { return; }
	bool bCounts = true;
	switch (Duty.Twist)
	{
	case ETwist::Near:   bCounts = Wizard && FVector::DistSquared2D(Wizard->GetActorLocation(), Deed.At) <= FMath::Square(static_cast<double>(NearReach)); break;
	case ETwist::Far:    bCounts = Wizard && FVector::DistSquared2D(Wizard->GetActorLocation(), Deed.At) >= FMath::Square(static_cast<double>(FarReach)); break;
	case ETwist::Alone:  bCounts = AGloamCompanion::With(this) == nullptr; break;
	case ETwist::Steady: bCounts = Wizard && Wizard->HealthFraction() > SteadyShare; break;
	default:             break;
	}
	if (bCounts) { Count(*Hero, By); }
}

void UGloamCommissions::Count(UGloamHero& Hero, int32 By)
{
	Hero.Change([By](FGloamHeroSave& Data)
	{
		FGloamDutySave& Duty = Data.Powers.Duty;
		Duty.Done = FMath::Min(Duty.Done + By, Duty.Need);
		return true;
	});
	const FGloamDutySave& Now = Hero.Data().Powers.Duty;
	if (Now.Done >= Now.Need)
	{
		ToPay = GloamCommissionsLocal::PaysAfter;
		return;
	}
	// Every single step for a short task, the quarters of a long one.
	const int32 Step = FMath::Max(Now.Need / 4, 1);
	UGloamUi* Ui = UGloamUi::Get(this);
	if (Ui && Now.Done / Step != (Now.Done - By) / Step) { Ui->Toast(GloamCommissions::TaskLine(Now), GloamStanding::Colour(GloamStanding::FromId(Now.Power))); }
}

void UGloamCommissions::Break(UGloamHero& Hero)
{
	Hero.Change([](FGloamHeroSave& Data) { Data.Powers.Duty.bBroken = true; return true; });
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Denied); }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("Broken", "Not as agreed. It will pay half"), GloamStyle::Coral); }
}

void UGloamCommissions::Pay(UGloamHero& Hero)
{
	using namespace GloamCommissionsLocal;
	const FGloamDutySave Done = Hero.Data().Powers.Duty;
	ToPay = -1.f;
	FDuty Duty;
	const bool bKnown = GloamCommissions::FromSave(Done, Duty);
	const TGuardValue<bool> Paying(bBusy, true);
	Hero.Change([bKnown, &Done, &Duty](FGloamHeroSave& Data)
	{
		Data.Powers.Duty = FGloamDutySave();
		if (bKnown) { ++Data.Powers.DutiesDone; }
		if (bKnown && !Duty.bLie && !Done.bBroken) { Data.Powers.Pieces.AddUnique(Done.Piece); }
		return true;
	});
	UGloamUi* Ui = UGloamUi::Get(this);
	if (!bKnown || !Ui) { return; }
	if (Duty.bLie)
	{
		// Nobody wanted this done, least of all those who asked for it. The others have seen who was fooled.
		Ui->Caption(GloamStanding::Title(Duty.Giver), FText::Format(LOCTEXT("WasLie", "A commission? We never wrote to you. But how good to know that you would do such a thing to {0}."), GloamStanding::Name(Duty.Against)));
		GloamStanding::Tell(this, Duty.Against, ClearGain);
		return;
	}
	const int32 Filings = Done.bBroken ? Duty.Filings / 2 : Duty.Filings;
	Hero.AddFilings(Filings);
	GloamStanding::Tell(this, Duty.Giver, Done.bBroken ? Gain / 2 : Gain);
	GloamStanding::Tell(this, Duty.Against, -Cost);
	Ui->Banner(LOCTEXT("Paid", "The commission is done"), FText::Format(LOCTEXT("PaidWith", "{0} filings from {1}"), GloamRules::ShortNumber(Filings), GloamStanding::Name(Duty.Giver)));
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::ContractDone); }
	if (Done.bBroken) { return; }
	const int32 Floor = FMath::Max(Hero.Data().DeepestFloor, 1);
	const FGloamItem Piece = GloamCommissions::MakePiece(Done.Piece, Floor, HashCombine(static_cast<uint32>(Hero.Data().HeroSeed), static_cast<uint32>(Hero.Data().Powers.DutiesDone)), Hero.Data().HeroClass);
	if (!Piece.IsValid() || Hero.AddItem(Piece)) { return; }
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	if (Wizard && Mode) { Mode->DropItem(Piece, Wizard->GetActorLocation()); }      // no room in the pack: it lies at his feet
}

// ---------------------------------------------------------------- Console

void UGloamCommissions::OfferNow(GloamPowerRules::EPower Giver)
{
	using namespace GloamCommissionsLocal;
	AGloamGameMode* Mode = AGloamGameMode::Get(this);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Mode || !Hero || Giver >= EPower::Count || !Mode->IsFloorReady() || Mode->IsAtMooring()) { return; }
	FDuty Hand[NumOffers];
	Deal(static_cast<uint32>(FMath::Rand()), FMath::Max(Mode->GetFloorInfo().Floor, GloamPowerRules::WarFrom), Giver, GloamCommissions::Banned(Hero->Data()), 0u, Hand);
	TakeAway();
	Hero->Change([&Hand](FGloamHeroSave& Data)
	{
		Data.Powers.Duty = FGloamDutySave();
		Data.Powers.Offers.Reset();
		for (const FDuty& One : Hand) { Data.Powers.Offers.Add(GloamCommissions::ToSave(One)); }
		return true;
	});
	LayOut(*Mode, *Hero);
}

void UGloamCommissions::WalkToLetter()
{
	const AGloamUsable* Thing = Letters.Num() > 0 ? Letters[0].Thing.Get() : nullptr;
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (!Thing || !Wizard) { return; }
	const FVector At = Thing->GetActorLocation() - FRotator(0.0, GloamConst::CameraYaw, 0.0).Vector() * 90.0;
	Wizard->TeleportTo(FVector(At.X, At.Y, Wizard->GetActorLocation().Z), Wizard->GetActorRotation(), false, true);
}

void UGloamCommissions::FinishNow()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (Hero && !Hero->Data().Powers.Duty.Power.IsNone()) { Count(*Hero, Hero->Data().Powers.Duty.Need); }
}

FString UGloamCommissions::Report() const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero) { return FString(); }
	const FGloamPowersSave& Powers = Hero->Data().Powers;
	FString Out = FString::Printf(TEXT("commission: %s%s; done so far %d; offers of descent %d:"), Powers.Duty.Power.IsNone() ? TEXT("none") : *GloamCommissions::TaskLine(Powers.Duty).ToString(),
		Powers.Duty.bLie ? TEXT(" (a lie)") : TEXT(""), Powers.DutiesDone, Powers.OffersOf);
	for (const FGloamDutySave& One : Powers.Offers) { Out += FString::Printf(TEXT(" [%s%s]"), *GloamCommissions::TaskLine(One).ToString(), One.bLie ? TEXT(", a lie") : TEXT("")); }
	return Out;
}

#undef LOCTEXT_NAMESPACE
