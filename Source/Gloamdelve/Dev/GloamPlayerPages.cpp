#include "GloamPlayerPages.h"

#if !UE_BUILD_SHIPPING

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "Rules/GloamCalling.h"
#include "Rules/GloamPaths.h"
#include "Ui/GloamHeroScreens.h"
#include "Ui/GloamPages4.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Input/Events.h"
#include "Input/HittestGrid.h"
#include "Rendering/DrawElements.h"
#include "Types/PaintArgs.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Framework/Application/SlateApplication.h"
#include "GenericPlatform/GenericPlatformInputDeviceMapper.h"
#include "UObject/UObjectIterator.h"

namespace GloamPlayerPagesLocal
{
	// Automation under NullRHI has no active scene viewport. Keep all real
	// game bindings and input thresholds, but enter one step after Slate.
	bool SimulatePad()
	{
		static const bool bUse = FParse::Param(FCommandLine::Get(), TEXT("GloamHeadlessPad"));
		return bUse;
	}

	constexpr float LooksFirst = 0.8f;                          // seconds: a person reads a little before anything is pressed
	constexpr float Between = 0.26f;
	constexpr float LongestOpen = 90.f;
	constexpr int32 MostBeats = 260;
	constexpr int32 MostCloses = 6;
	constexpr int32 PackBase = 100;                             // the numbers of the boxes, as the pages give them
	constexpr int32 ClearPlain = 11;
	constexpr int32 SkillCards = 60;
	constexpr int32 KeepFree = 8;                               // cells

	// Asked for every time: a copy made while the program starts could be made before the keys themselves.
	const FKey& A() { return EKeys::Gamepad_FaceButton_Bottom; }
	const FKey& B() { return EKeys::Gamepad_FaceButton_Right; }
	const FKey& X() { return EKeys::Gamepad_FaceButton_Left; }
	const FKey& Y() { return EKeys::Gamepad_FaceButton_Top; }

	FKey PadKey(EGloamKey Way)
	{
		switch (Way)
		{
		case EGloamKey::Up:    return EKeys::Gamepad_DPad_Up;
		case EGloamKey::Down:  return EKeys::Gamepad_DPad_Down;
		case EGloamKey::Left:  return EKeys::Gamepad_DPad_Left;
		case EGloamKey::Right: return EKeys::Gamepad_DPad_Right;
		default:               return EKeys::Invalid;
		}
	}

	bool MayRaise(const UGloamHero& Hero, EGloamSpell Spell)
	{
		const FGloamHeroSave& Data = Hero.Data();
		return Spell != EGloamSpell::None && Data.SpellPoints > 0 && GloamCalling::Knows(Data, Spell) && Data.Level >= GloamRules::Spell(Spell).UnlockLevel
			&& Data.SpellRanks.FindRef(Spell) < GloamCalling::TopRank(Data, Spell);
	}

	// The row of the skill a point goes into: something new first, then what lies on the buttons, evenly. 0: nowhere.
	int32 SkillRow(const UGloamHero& Hero)
	{
		const FGloamClassInfo& Class = GloamRules::Class(Hero.HeroClass());
		int32 Best = 0;
		int32 Least = MAX_int32;
		for (int32 Index = 0; Index < GloamConst::ClassSpellCount; ++Index)
		{
			const EGloamSpell Spell = Class.Spells[Index];
			if (!MayRaise(Hero, Spell)) { continue; }
			const int32 Rank = Hero.Data().SpellRanks.FindRef(Spell);
			if (Rank == 0 && Index > 0) { return Index + 1; }
			int32 Cost = Rank * 2 + (Index == 0 ? 3 : 6);
			for (int32 Button = 0; Button < GloamConst::SpellButtons; ++Button) { if (Hero.SpellOn(Button) == Spell) { Cost -= 6 - Button; } }
			if (Cost < Least) { Least = Cost; Best = Index + 1; }
		}
		return Best;
	}

	int32 SkillWithoutPath(const UGloamHero& Hero, const TSet<int32>& Tried)
	{
		const FGloamClassInfo& Class = GloamRules::Class(Hero.HeroClass());
		for (int32 Index = 1; Index < GloamConst::ClassSpellCount; ++Index)
		{
			if (!Tried.Contains(1000 + Index) && GloamPaths::IsOpen(Hero.Data(), Class.Spells[Index]) && GloamPaths::Chosen(Hero.Data(), Class.Spells[Index]) == 0) { return Index + 1; }
		}
		return 0;
	}

	// The box of a mastery that takes a point now, as the page counts them. 0: none.
	int32 MasteryBox(const UGloamHero& Hero)
	{
		for (const FGloamMasteryNode& Node : GloamRules::Masteries(Hero.HeroClass()))
		{
			if (Hero.CanSpendMastery(Node.Id)) { return 100 + Node.Branch * (GloamConst::MasteryTiers + 1) + Node.Tier; }
		}
		return 0;
	}
}

// ---------------------------------------------------------------- Eyes

UGloamHost* FGloamPlayerEyes::HostOf(const UWorld* World)
{
	for (TObjectIterator<UGloamHost> It; It; ++It)
	{
		if (!It->IsTemplate() && It->GetWorld() == World && It->Page.IsValid()) { return *It; }
	}
	return nullptr;
}

const TArray<FGloamHot>& FGloamPlayerEyes::Boxes(const UGloamHost& Host) { return Host.Hots; }
const FSlateRect& FGloamPlayerEyes::Highlight(const UGloamHost& Host) { return Host.FocusBox; }
const FGloamQuestion* FGloamPlayerEyes::Question(const UGloamHost& Host) { return Host.Page ? Host.Page->Question.Get() : nullptr; }
float FGloamPlayerEyes::HoldFor(const UGloamHost& Host, EGloamKey Key) { return Host.Page ? Host.Page->HoldFor(Key) : 0.f; }

// NullRHI does not present a viewport. Use the actual UMG handlers and
// NativePaint pass for navigation in these accelerated development runs.
// No button gets an item ID, or direct access to the action behind it.
bool FGloamPlayerEyes::Send(UGloamHost& Host, const FKey& Key, bool bDown)
{
	const FGeometry Room = FGeometry::MakeRoot(FVector2f(1920.f, 1080.f), FSlateLayoutTransform());
	const FKeyEvent Event(Key, FModifierKeysState(), IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(), false, 0, 0);
	return (bDown ? Host.NativeOnKeyDown(Room, Event) : Host.NativeOnKeyUp(Room, Event)).IsEventHandled();
}

void FGloamPlayerEyes::Lay(UGloamHost& Host)
{
	const FGeometry Room = FGeometry::MakeRoot(FVector2f(1920.f, 1080.f), FSlateLayoutTransform());
	FHittestGrid Grid;
	FSlateWindowElementList Elements{ TSharedPtr<SWindow>() };
	const FPaintArgs Args(nullptr, Grid, FVector2f::ZeroVector, FPlatformTime::Seconds(), 0.f);
	Host.NativePaint(Args, Room, FSlateRect(0.f, 0.f, 1920.f, 1080.f), Elements, 0, FWidgetStyle(), true);
}

void FGloamPlayerEyes::Advance(UGloamHost& Host, float Real)
{
	// UI holds and the opening guard normally use wall time. With fixed
	// simulation steps, advance by the part a headless frame skipped.
	const float Virtual = Real;
	Host.OpenedAt -= Virtual;
	if (Host.HoldKey != EGloamKey::None) { Host.HoldFrom -= Virtual; }
}

// ---------------------------------------------------------------- The pad

void FGloamPlayerPad::Hold(const FKey& Key, bool bDown)
{
	if (!Key.IsValid() || bDown == Down.Contains(Key)) { return; }
	const IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	if (GloamPlayerPagesLocal::SimulatePad())
	{
		UWorld* World = InputWorld.Get();
		if (APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr)
		{
			if (bDown) { Down.Add(Key); }
			else { Down.Remove(Key); }
			if (const UGloamUi* Ui = UGloamUi::Get(World); Ui && Ui->GetScreen() != EGloamScreen::None)
			{
				if (UGloamHost* Host = FGloamPlayerEyes::HostOf(World))
				{
					if (FGloamPlayerEyes::Send(*Host, Key, bDown)) { return; }
				}
			}
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(Key, bDown ? IE_Pressed : IE_Released,
				bDown ? 1.f : 0.f, 1, Mapper.GetDefaultInputDevice()));
		}
		return;
	}
	if (!FSlateApplication::IsInitialized()) { return; }
	FSlateApplication& Slate = FSlateApplication::Get();
	if (bDown)
	{
		Down.Add(Key);
		Slate.OnControllerButtonPressed(Key.GetFName(), Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), false);
	}
	else
	{
		Down.Remove(Key);
		Slate.OnControllerButtonReleased(Key.GetFName(), Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), false);
	}
}

void FGloamPlayerPad::Tap(const FKey& Key, float Seconds)
{
	if (!Key.IsValid() || Taps.ContainsByPredicate([&Key](const FTap& One) { return One.Key == Key; })) { return; }
	Hold(Key, false);
	Hold(Key, true);
	Taps.Add({ Key, Seconds, 0 });
}

void FGloamPlayerPad::RawStick(bool bLeft, const FVector2D& Tilt)
{
	Axes.Add(bLeft ? EKeys::Gamepad_LeftX : EKeys::Gamepad_RightX, static_cast<float>(Tilt.X));
	Axes.Add(bLeft ? EKeys::Gamepad_LeftY : EKeys::Gamepad_RightY, static_cast<float>(Tilt.Y));
}

void FGloamPlayerPad::Stick(bool bLeft, const FVector& OnFloor)
{
	const FRotationMatrix Camera(FRotator(0.0, GloamConst::CameraYaw, 0.0));
	RawStick(bLeft, FVector2D(OnFloor | Camera.GetUnitAxis(EAxis::Y), OnFloor | Camera.GetUnitAxis(EAxis::X)));
}

void FGloamPlayerPad::Trigger(bool bLeft, bool bDown)
{
	Axes.Add(bLeft ? EKeys::Gamepad_LeftTriggerAxis : EKeys::Gamepad_RightTriggerAxis, bDown ? 1.f : 0.f);
	Hold(bLeft ? EKeys::Gamepad_LeftTrigger : EKeys::Gamepad_RightTrigger, bDown);
}

void FGloamPlayerPad::Step(float DeltaTime)
{
	const bool bHeadless = GloamPlayerPagesLocal::SimulatePad();
	if (!bHeadless && !FSlateApplication::IsInitialized()) { return; }
	const IPlatformInputDeviceMapper& Mapper = IPlatformInputDeviceMapper::Get();
	UWorld* World = InputWorld.Get();
	APlayerController* PC = bHeadless && World ? World->GetFirstPlayerController() : nullptr;
	for (auto It = Axes.CreateIterator(); It; ++It)
	{
		if (PC)
		{
			PC->InputKey(FInputKeyEventArgs::CreateSimulated(It.Key(), IE_Axis, It.Value(), 1, Mapper.GetDefaultInputDevice()));
		}
		else if (!bHeadless)
		{
			FSlateApplication::Get().OnControllerAnalog(It.Key().GetFName(), Mapper.GetPrimaryPlatformUser(), Mapper.GetDefaultInputDevice(), It.Value());
		}
		if (It.Value() == 0.f) { It.RemoveCurrent(); }          // the zero has been told once
	}
	// Letting go can open or shut a page, which may ask for a tap of its own: the list is changed first.
	TArray<FKey> Over;
	for (int32 Index = Taps.Num() - 1; Index >= 0; --Index)
	{
		FTap& One = Taps[Index];
		One.Left -= DeltaTime;
		if (++One.Frames < 2 || One.Left > 0.f) { continue; }
		Over.Add(One.Key);
		Taps.RemoveAt(Index);
	}
	for (const FKey& Key : Over) { Hold(Key, false); }
}

void FGloamPlayerPad::Calm()
{
	for (TPair<FKey, float>& Axis : Axes) { Axis.Value = 0.f; }
	Taps.Reset();
	for (const FKey& Key : Down.Array()) { Hold(Key, false); }
}

// ---------------------------------------------------------------- What waits for a page

bool FGloamPlayerPages::IsBetter(const UGloamHero& Hero, const FGloamItem& Item)
{
	if (!Item.IsValid() || !Hero.CanWear(Item)) { return false; }
	const EGloamSlot Slot = GloamHeroScreens::SlotFor(Hero, Item);
	if (Slot == EGloamSlot::None) { return false; }
	if (!Hero.Worn(Slot).IsValid()) { return true; }
	const FGloamSheet Then = Hero.Preview(Item, Slot);
	const FGloamSheet& Is = Hero.Sheet();
	return Then.DamagePerSecond * Then.Toughness > Is.DamagePerSecond * Is.Toughness * 1.02f;
}

int32 FGloamPlayerPages::BetterInPack(const UGloamHero& Hero)
{
	for (int32 Index = 0; Index < Hero.Data().Pack.Num(); ++Index) { if (IsBetter(Hero, Hero.Data().Pack[Index])) { return Index; } }
	return INDEX_NONE;
}

FGloamPlayerPages::FNeed FGloamPlayerPages::NeedOf(const UGloamHero& Hero) const
{
	using namespace GloamPlayerPagesLocal;
	const FGloamHeroSave& Data = Hero.Data();
	if (!Refused.Contains(EGloamScreen::Satchel) && (Hero.FreeCells() < KeepFree || BetterInPack(Hero) != INDEX_NONE)) { return { EGloamScreen::Satchel, EKeys::Gamepad_Special_Left }; }
	if (!Refused.Contains(EGloamScreen::Attributes) && Data.AttributePoints > 0) { return { EGloamScreen::Attributes, EKeys::Gamepad_DPad_Right }; }
	if (!Refused.Contains(EGloamScreen::Spells) && SkillRow(Hero) > 0) { return { EGloamScreen::Spells, EKeys::Gamepad_DPad_Left }; }
	if (!Refused.Contains(EGloamScreen::Masteries) && Data.MasteryPoints > 0 && MasteryBox(Hero) != 0)
	{
		// With a second calling the left stick turns the hand, and the masteries are the page after the attributes.
		return { EGloamScreen::Masteries, GloamPages4::IsPeekTaken(Data) ? EKeys::Gamepad_DPad_Right : EKeys::Gamepad_LeftThumbstick };
	}
	return FNeed();
}

// ---------------------------------------------------------------- One page

void FGloamPlayerPages::Forget()
{
	Now = Next = EGloamScreen::None;
	Open = Wait = 0.f;
	Beats = Closes = LastFocus = Still = Looks = 0;
	PointsThen = -1;
	bAsked = bOwnPage = false;
	Tried.Reset();
}

FGloamPlayerPages::FPress FGloamPlayerPages::OnBox(const UGloamHost& Host, int32 Id) const
{
	const FGloamHot* Box = FGloamPlayerEyes::Boxes(Host).FindByPredicate([Id](const FGloamHot& One) { return One.Id == Id; });
	return { GloamPlayerPagesLocal::A(), Box && Box->Hold > 0.f ? Box->Hold + 0.2f : 0.08f, Id };
}

FGloamPlayerPages::FPress FGloamPlayerPages::OneOf(const UGloamHost& Host, int32 From, int32 To)
{
	TArray<int32> There;
	for (const FGloamHot& One : FGloamPlayerEyes::Boxes(Host))
	{
		if (One.Id >= From && One.Id <= To && !One.bPointerOnly && !Tried.Contains(One.Id)) { There.AddUnique(One.Id); }
	}
	if (There.Num() == 0) { return FPress(); }
	return OnBox(Host, There[Dice.RandHelper(There.Num())]);
}

FGloamPlayerPages::FPress FGloamPlayerPages::Satchel(const UGloamHero& Hero, const UGloamHost& Host)
{
	using namespace GloamPlayerPagesLocal;
	const TArray<FGloamItem>& Pack = Hero.Data().Pack;
	for (int32 Index = 0; Index < Pack.Num(); ++Index)
	{
		if (!Tried.Contains(PackBase + Index) && IsBetter(Hero, Pack[Index])) { return OnBox(Host, PackBase + Index); }
	}
	if (Hero.FreeCells() >= KeepFree + 4) { return FPress{ B(), 0.08f, 0, true }; }
	const bool bPlain = Pack.ContainsByPredicate([](const FGloamItem& One) { return One.IsValid() && !One.bLocked && One.Rarity == EGloamRarity::Plain; });
	if (bPlain && !Tried.Contains(ClearPlain)) { return OnBox(Host, ClearPlain); }
	// Then the least of what is left, one by one.
	int32 Worst = INDEX_NONE;
	for (int32 Index = 0; Index < Pack.Num(); ++Index)
	{
		if (!Pack[Index].IsValid() || Pack[Index].bLocked || Tried.Contains(2000 + Index)) { continue; }
		if (Worst == INDEX_NONE || GloamRarityRank(Pack[Index].Rarity) < GloamRarityRank(Pack[Worst].Rarity)) { Worst = Index; }
	}
	if (Worst == INDEX_NONE) { return FPress{ B(), 0.08f, 0, true }; }
	if (Host.GetFocusId() == PackBase + Worst) { Tried.Add(2000 + Worst); }
	return { X(), FGloamPlayerEyes::HoldFor(Host, EGloamKey::Act) + 0.2f, PackBase + Worst };
}

FGloamPlayerPages::FPress FGloamPlayerPages::Spells(const UGloamHero& Hero, const UGloamHost& Host)
{
	using namespace GloamPlayerPagesLocal;
	// The cards of two paths are open: one of them.
	if (FGloamPlayerEyes::Boxes(Host).ContainsByPredicate([](const FGloamHot& One) { return One.Id == SkillCards + 1; }))
	{
		const FPress Card = OneOf(Host, SkillCards + 1, SkillCards + 2);
		return Card.Id != 0 ? Card : FPress{ B(), 0.08f, 0 };
	}
	// Off the list: the question for a button is left with B, and from the right side only Left leads back.
	if (!FGloamPlayerEyes::Boxes(Host).ContainsByPredicate([](const FGloamHot& One) { return One.Id == 1; })) { return { B(), 0.08f, 0 }; }
	if (Host.GetFocusId() >= SkillCards - 30 && Host.GetFocusId() < SkillCards) { return { EKeys::Gamepad_DPad_Left, 0.08f, 0 }; }
	if (const int32 Row = SkillRow(Hero); Row > 0) { return { X(), 0.08f, Row }; }
	if (const int32 Row = SkillWithoutPath(Hero, Tried); Row > 0)
	{
		if (Host.GetFocusId() == Row) { Tried.Add(1000 + Row - 1); Tried.Remove(SkillCards + 1); Tried.Remove(SkillCards + 2); }
		return { Y(), 0.08f, Row };
	}
	return { B(), 0.08f, 0, true };
}

// A question comes only after something this player has pressed itself. What it would never want is named here.
FGloamPlayerPages::FPress FGloamPlayerPages::Answer(EGloamScreen Screen, const FGloamQuestion& Question) const
{
	using namespace GloamPlayerPagesLocal;
	const bool bYes = Screen == EGloamScreen::Bell || Screen == EGloamScreen::Errand || Screen == EGloamScreen::Pause || Screen == EGloamScreen::Satchel || Screen == EGloamScreen::Camp
		|| Screen == EGloamScreen::Hatch || Screen == EGloamScreen::Chart || Screen == EGloamScreen::LifeCards || Screen == EGloamScreen::Talk || Screen == EGloamScreen::Death;
	if (!bYes || Question.Choices.Num() == 0) { return { B(), 0.08f, 0 }; }
	return { A(), 0.08f, GloamHotId::ChoiceBase };
}

FGloamPlayerPages::FPress FGloamPlayerPages::Decide(UWorld& World, UGloamUi& Ui, const UGloamHost& Host, FGloamPlayerWish& Wish)
{
	using namespace GloamPlayerPagesLocal;
	const FPress Leaves{ B(), 0.08f, 0, true };
	const AGloamGameMode* Mode = AGloamGameMode::Get(&World);
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&World);
	if (!Mode || !Hero) { return Leaves; }
	if (const FGloamQuestion* Question = FGloamPlayerEyes::Question(Host)) { return Answer(Now, *Question); }
	const FGloamHeroSave& Data = Hero->Data();
	const auto Has = [&Host](int32 Id) { return FGloamPlayerEyes::Boxes(Host).ContainsByPredicate([Id](const FGloamHot& One) { return One.Id == Id; }); };

	switch (Now)
	{
	case EGloamScreen::Death:
		if (Wish.bScar && Has(4)) { Wish.bScar = false; return OnBox(Host, 4); }
		return OnBox(Host, Data.Deaths % 3 == 0 && !Tried.Contains(2) ? 2 : 1);

	case EGloamScreen::LifeCards:
		if (const FPress Card = Tried.Num() < 2 ? OneOf(Host, 1, 9) : FPress(); Card.Id != 0) { return Card; }
		return Tried.Contains(-1) ? Leaves : FPress{ X(), 0.08f, -1 };

	case EGloamScreen::Talk:
		if (Has(10)) { return OnBox(Host, 10); }
		if (const FPress One = OneOf(Host, 20, 39); One.Id != 0) { return One; }
		return Leaves;

	case EGloamScreen::Hatch:
		if (const FPress Plate = OneOf(Host, 1, 9); Plate.Id != 0) { return Plate; }
		return Leaves;

	case EGloamScreen::Chart:
		if (const FPress Prize = OneOf(Host, 30, 39); Prize.Id != 0) { return Prize; }
		if (const FPress Road = OneOf(Host, 10, 19); Road.Id != 0) { return Road; }
		if (Has(40) && !Tried.Contains(40)) { return OnBox(Host, 40); }
		return Tried.Contains(-1) ? Leaves : FPress{ X(), 0.08f, -1 };

	case EGloamScreen::Satchel: return Satchel(*Hero, Host);
	case EGloamScreen::Spells:  return Spells(*Hero, Host);

	case EGloamScreen::Attributes:
		if (Data.AttributePoints > 0)
		{
			// Two for harm, one for health, and now and then the others.
			static const EGloamAttribute Turn[] = { EGloamAttribute::Insight, EGloamAttribute::Vigor, EGloamAttribute::Insight, EGloamAttribute::Clarity, EGloamAttribute::Vigor, EGloamAttribute::Reflex };
			int32 Spent = 0;
			for (const TPair<EGloamAttribute, int32>& One : Data.Attributes) { Spent += One.Value; }
			const int32 By = Data.AttributePoints >= 10 ? 10 : 1;
			return { By > 1 ? X() : A(), 0.08f, GloamIndex(Turn[(Spent / (By > 1 ? 10 : 3)) % UE_ARRAY_COUNT(Turn)]) + 1 };
		}
		if (Data.MasteryPoints > 0 && MasteryBox(*Hero) != 0 && GloamPages4::IsPeekTaken(Data)) { return { EKeys::Gamepad_RightShoulder, 0.08f, 0 }; }
		return Leaves;

	case EGloamScreen::Masteries:
		if (const int32 Id = Data.MasteryPoints > 0 ? MasteryBox(*Hero) : 0; Id != 0) { return { Data.MasteryPoints >= 5 ? X() : A(), 0.08f, Id }; }
		return Leaves;

	case EGloamScreen::Trader:
		for (int32 Index = 0; Hero->FreeCells() > 2 && Index < Mode->GetOffers().Num(); ++Index)
		{
			const FGloamTraderOffer& One = Mode->GetOffers()[Index];
			if (!One.bSold && One.Price <= Data.Filings && !Tried.Contains(100 + Index) && Has(100 + Index) && IsBetter(*Hero, One.Item)) { return OnBox(Host, 100 + Index); }
		}
		return Leaves;

	case EGloamScreen::Contracts:
		for (int32 Index = 0; Index < Data.Contracts.Num(); ++Index)
		{
			if (Data.Contracts[Index].IsDone() && Beats < 14) { return OnBox(Host, 1 + Index); }
		}
		return Leaves;

	case EGloamScreen::Bell:
		return Beats < 8 ? OnBox(Host, 1) : Leaves;

	case EGloamScreen::Errand:
		if (Beats > 14) { return Leaves; }
		for (const int32 Id : { 20, 21, 10 }) { if (Has(Id) && !Tried.Contains(Id)) { return OnBox(Host, Id); } }
		if (const FPress Pick = OneOf(Host, 200, 299); Pick.Id != 0) { return Pick; }
		if (!bOwnPage) { bOwnPage = true; return { EKeys::Gamepad_RightShoulder, 0.08f, 0 }; }
		return Leaves;

	case EGloamScreen::Harbour:
		return Tried.Contains(-1) ? Leaves : FPress{ X(), FGloamPlayerEyes::HoldFor(Host, EGloamKey::Act) + 0.2f, -1 };

	case EGloamScreen::Camp:
		if (const FPress Act = Beats < 6 ? OneOf(Host, 1, 9) : FPress(); Act.Id != 0) { return Act; }
		if (Has(10) && !Tried.Contains(10)) { return OnBox(Host, 10); }
		return Leaves;

	case EGloamScreen::Pause:
		if (Wish.bHome && Has(7) && !Tried.Contains(7)) { return OnBox(Host, 7); }
		Wish.bHome = false;
		return Leaves;

	case EGloamScreen::Title: case EGloamScreen::HeroSelect: case EGloamScreen::NewHero:
		return { FKey(), 0.f, 0, false, true };                 // those are of no use to a hero who is never saved: whoever runs this has to see to it

	default:
		// A look round, as anybody does on a new page, and nothing is changed there.
		if (Looks < 3 && FGloamPlayerEyes::Boxes(Host).Num() > 1)
		{
			++Looks;
			static const FKey Ways[] = { EKeys::Gamepad_DPad_Down, EKeys::Gamepad_DPad_Right, EKeys::Gamepad_DPad_Up, EKeys::Gamepad_DPad_Left };
			return { Ways[Dice.RandHelper(UE_ARRAY_COUNT(Ways))], 0.08f, 0 };
		}
		return Leaves;
	}
}

void FGloamPlayerPages::Close(UGloamUi& Ui, FGloamPlayerPad& Pad)
{
	using namespace GloamPlayerPagesLocal;
	if (++Closes <= MostCloses)
	{
		Pad.Tap(Closes == MostCloses ? EKeys::Gamepad_Special_Right : B());
		Wait = Between + 0.1f * Closes;
		return;
	}
	Tell(FString::Printf(TEXT("page %s does not close: %d presses of B and Start"), *UEnum::GetValueAsString(Now), MostCloses));
	if (Now == EGloamScreen::Death)
	{
		if (AGloamGameMode* Mode = AGloamGameMode::Get(&Ui)) { Mode->RetryFloor(); }
	}
	Ui.CloseScreen();
	Closes = 0;
	Wait = 1.f;
}

void FGloamPlayerPages::Step(UWorld& World, UGloamUi& Ui, FGloamPlayerPad& Pad, FGloamPlayerWish& Wish, float Real)
{
	using namespace GloamPlayerPagesLocal;
	const EGloamScreen Screen = Ui.GetScreen();
	if (Screen != Now)
	{
		Forget();
		Now = Screen;
		if (Screen == EGloamScreen::None) { return; }
		Pad.Calm();
		++Opened;
		Wait = LooksFirst;
		UE_LOG(LogGloam, Log, TEXT("PLAYER page %s"), *UEnum::GetValueAsString(Screen));
		return;
	}
	if (SimulatePad())
	{
		if (UGloamHost* Host = FGloamPlayerEyes::HostOf(&World)) { FGloamPlayerEyes::Advance(*Host, Real); }
	}
	Open += Real;
	Wait -= Real;
	if (Wait > 0.f || Pad.IsTapping() || Screen == EGloamScreen::None) { return; }
	Wait = Between;

	UGloamHost* Host = FGloamPlayerEyes::HostOf(&World);
	if (SimulatePad() && Host) { FGloamPlayerEyes::Lay(*Host); }
	if (!Host)
	{
		if (Open < 5.f) { return; }
		Tell(FString::Printf(TEXT("page %s is open and there is nothing to be seen of it"), *UEnum::GetValueAsString(Now)));
		Ui.CloseScreen();
		return;
	}
	if (Open > LongestOpen || Beats > MostBeats)
	{
		if (Closes == 0) { Tell(FString::Printf(TEXT("page %s: not done after %.0f s and %d presses, highlight on %d"), *UEnum::GetValueAsString(Now), Open, Beats, Host->GetFocusId())); }
		Refused.Add(Now);
		Close(Ui, Pad);
		return;
	}

	const FPress Do = Decide(World, Ui, *Host, Wish);
	if (Do.bWait) { return; }
	if (Do.bClose)
	{
		// What it came for has not worked: it does not come again for that before the next level.
		if (const UGloamHero* Hero = UGloamGameInstance::HeroOf(&World); Hero && Closes == 0 && NeedOf(*Hero).Screen == Now) { Refused.Add(Now); }
		Close(Ui, Pad);
		return;
	}
	Closes = 0;
	const int32 Focus = Host->GetFocusId();
	if (Do.Id <= 0 || Do.Id == Focus)
	{
		++Beats;
		if (Do.Id != 0) { Tried.Add(Do.Id); }
		// Points are spent on the same box again and again; one that takes none is not pressed for ever.
		if (Now == EGloamScreen::Attributes || Now == EGloamScreen::Masteries || (Now == EGloamScreen::Spells && Do.Key == X()))
		{
			const UGloamHero* Hero = UGloamGameInstance::HeroOf(&World);
			const int32 Points = Hero ? Hero->Data().AttributePoints + Hero->Data().SpellPoints + Hero->Data().MasteryPoints : 0;
			Still = Points == PointsThen ? Still + 1 : 0;
			PointsThen = Points;
			if (Still > 8)
			{
				Tell(FString::Printf(TEXT("page %s takes no point: box %d, %d points left"), *UEnum::GetValueAsString(Now), Do.Id, Points));
				Beats = MostBeats + 1;
				Closes = 1;
				return;
			}
		}
		Pad.Tap(Do.Key, Do.Seconds);
		Wait = Between + Do.Seconds;
		return;
	}

	// The highlight has to go there first, one press of the d-pad after the other.
	int32 Steps = 0;
	EGloamKey Way = GloamPlayerRules::WayTo(FGloamPlayerEyes::Boxes(*Host), FGloamPlayerEyes::Highlight(*Host), Focus, Do.Id, Steps);
	Looks = Focus == LastFocus ? Looks + 1 : 0;
	LastFocus = Focus;
	if (Way == EGloamKey::None || Looks > 2)
	{
		// The page steers by rules of its own: any way may be the right one.
		static const EGloamKey Ways[] = { EGloamKey::Right, EGloamKey::Down, EGloamKey::Left, EGloamKey::Up };
		Way = Ways[Dice.RandHelper(UE_ARRAY_COUNT(Ways))];
	}
	if (Looks > 14)
	{
		Tell(FString::Printf(TEXT("page %s: no way leads from box %d to box %d"), *UEnum::GetValueAsString(Now), Focus, Do.Id));
		Tried.Add(Do.Id);
		Refused.Add(Now);
		Beats = MostBeats + 1;
		Closes = 1;
		return;
	}
	++Beats;
	Pad.Tap(PadKey(Way), 0.05f);
	Wait = 0.12f;
}

#endif
