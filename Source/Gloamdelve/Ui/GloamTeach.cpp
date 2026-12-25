#include "Ui/GloamTeach.h"

#include "Gloamdelve.h"
#include "GloamController.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Hero/GloamSpellCaster.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamLessons.h"
#include "Ui/GloamWidgets.h"
#include "World/GloamPickup.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamTeach"

namespace GloamTeachLocal
{
	using GloamLessons::FNow;
	using GloamLessons::FState;

	constexpr double FightReach = 1100.0;
	constexpr double CloseReach = 380.0;
	constexpr double LootReach = 750.0;
	constexpr double HatchReach = 1000.0;
	constexpr float LookEvery = 0.2f;
	constexpr double WalkedEnough = 350.0;
	constexpr float HurtSeconds = 3.f;
	constexpr int32 TeachUpTo = 8;              // floors: whoever has been deeper needs none of this
	constexpr int32 HomeAfter = 2;              // the first way leads two floors down, and then home

	struct FWatch
	{
		TWeakObjectPtr<const UWorld> World;
		FState State;
		FNow Now;
		FDelegateHandle Ear;
		FGuid Hero;
		bool bForced = false;                   // the console: temporary heroes are taught too, and nothing is kept
		bool bLoaded = false;
		float LookRest = 0.f;
		float HurtLeft = 0.f;
		double Walked = 0.0;
		bool bWasReady = false;
		int32 Floor = 0;
		int32 PackItems = -1;
		int32 Points = -1;
		uint32 Worn = 0;
	};
	FWatch Watch;

	bool Teaches(const UObject* Context)
	{
		if (Watch.bForced) { return true; }
		const UGloamGameInstance* Game = UGloamGameInstance::Get(Context);
		return Game && Game->GetHero() && !Game->IsTemporary() && Game->GetHero()->Data().DeepestFloor <= TeachUpTo && GloamLessons::IsOn();
	}

	void Learned(EGloamLesson Which)
	{
		const uint32 Before = Watch.State.Done;
		GloamLessons::Did(Watch.State, Which);
		if (Watch.State.Done != Before && !Watch.bForced) { GloamLessons::Keep(Watch.State.Done); }
	}

	void Heard(const UWorld* World, const FGloamDeed& Deed)
	{
		if (World != Watch.World.Get() || !Teaches(World)) { return; }
		switch (Deed.What)
		{
		case EGloamDeed::Dodge:
		case EGloamDeed::LateDodge: Learned(EGloamLesson::Dodge); break;
		case EGloamDeed::HarmTaken: Watch.HurtLeft = HurtSeconds; break;
		case EGloamDeed::FloorEntered:
			if (Watch.Floor == 0) { break; }
			if (Watch.Now.bHome) { Learned(EGloamLesson::Harbor); }
			else if (Deed.Count > Watch.Floor) { Learned(EGloamLesson::Hatch); }
			break;
		case EGloamDeed::HarbourEntered: if (Watch.Floor > 0 && Watch.Now.bHatchNear) { Learned(EGloamLesson::Hatch); } break;        // the first hatch leads home
		default: break;
		}
	}

	uint32 WornNow(const FGloamHeroSave& Data)
	{
		uint32 Out = 0;
		for (const TPair<EGloamSlot, FGloamItem>& One : Data.Worn) { if (One.Value.IsValid()) { Out ^= HashCombine(GetTypeHash(One.Value.Id), static_cast<uint32>(One.Key)); } }
		return Out;
	}

	// Plain on purpose: an empty place, or something of more worth from at least as deep. The satchel compares properly.
	bool HasBetter(const UGloamHero& Hero)
	{
		for (const FGloamItem& Item : Hero.Data().Pack)
		{
			if (!Item.IsValid() || !Hero.CanWear(Item)) { continue; }
			const FGloamItemBase* Base = GloamRules::FindBase(Item.Base);
			if (!Base) { continue; }
			const FGloamItem& Now = Hero.Worn(Base->Slot);
			if (!Now.IsValid() || (GloamRarityRank(Item.Rarity) > GloamRarityRank(Now.Rarity) && Item.ItemLevel >= Now.ItemLevel)) { return true; }
		}
		return false;
	}

	EGloamSpell FirstSkill(const UGloamHero& Hero, int32* OutButton = nullptr)
	{
		for (int32 Button = 0; Button < GloamConst::SpellButtons; ++Button)
		{
			const EGloamSpell Skill = Hero.SpellOn(Button);
			if (Skill == EGloamSpell::None) { continue; }
			if (OutButton) { *OutButton = Button; }
			return Skill;
		}
		return EGloamSpell::None;
	}

	void Look(const AGloamGameMode& Mode, const AGloamWizard& Wizard, const UGloamHero& Hero)
	{
		FNow& Now = Watch.Now;
		const FVector At = Wizard.GetActorLocation();
		Now.bHome = Mode.IsAtMooring();
		double Nearest = 1.0e9;
		for (const TWeakObjectPtr<AGloamFoe>& Weak : Mode.GetFoes())
		{
			const AGloamFoe* Foe = Weak.Get();
			if (Foe && Foe->IsUp() && Foe->IsAwake()) { Nearest = FMath::Min(Nearest, FVector::Dist2D(Foe->GetActorLocation(), At)); }
		}
		Now.bFight = Nearest < FightReach;
		Now.bClose = Nearest < CloseReach;
		const EGloamSpell Skill = FirstSkill(Hero);
		Now.bSkillReady = Skill != EGloamSpell::None && Wizard.CanAfford(Skill) && Wizard.CooldownLeft(Skill) <= 0.f;
		Now.bBetterInPack = !Watch.State.Has(EGloamLesson::Wear) && HasBetter(Hero);
		Now.bPoints = Hero.Data().SpellPoints > 0;
		const FGloamFloorInfo& Info = Mode.GetFloorInfo();
		Now.bHatchNear = !Now.bHome && !Info.bBossFloor && FVector::Dist2D(Info.CellToWorld(Info.Exit), At) < HatchReach;
		Now.bLootNear = false;
		if (!Watch.State.Has(EGloamLesson::Loot))
		{
			for (TActorIterator<AGloamPickup> It(Mode.GetWorld()); It && !Now.bLootNear; ++It) { Now.bLootNear = It->GetItem().IsValid() && FVector::Dist2D(It->GetRest(), At) < LootReach; }
		}
	}

	// What can be read from the hero himself.
	void Compare(const UGloamHero& Hero)
	{
		const FGloamHeroSave& Data = Hero.Data();
		int32 Items = 0;
		for (const FGloamItem& Item : Data.Pack) { Items += Item.IsValid() ? 1 : 0; }
		const uint32 Worn = WornNow(Data);
		const bool bFirst = Watch.PackItems < 0;
		if (!bFirst && Items > Watch.PackItems) { Learned(EGloamLesson::Loot); }
		if (!bFirst && Worn != Watch.Worn) { Learned(EGloamLesson::Wear); }
		if (!bFirst && Data.SpellPoints < Watch.Points) { Learned(EGloamLesson::Level); }
		Watch.PackItems = Items;
		Watch.Worn = Worn;
		Watch.Points = Data.SpellPoints;
	}

	struct FLine
	{
		FString Button;                         // empty: none
		FString Words;
	};

	FLine LineOf(EGloamLesson Which, const UGloamHero* Hero, bool bPad, int32 Floor)
	{
		const auto Key = [bPad](EGloamInput Input) { return AGloamController::ButtonLabel(Input, bPad).ToString(); };
		switch (Which)
		{
		case EGloamLesson::Move:  return { bPad ? FString(TEXT("Left stick")) : FString(TEXT("W A S D")), LOCTEXT("Move", "Walk").ToString() };
		case EGloamLesson::Hit:   return { Key(EGloamInput::Basic), LOCTEXT("Hit", "Strike. Hold it down to go on").ToString() };
		case EGloamLesson::Dodge: return { Key(EGloamInput::Dodge), LOCTEXT("Dodge", "Dodge. For a moment nothing can hurt you").ToString() };
		case EGloamLesson::Skill:
			{
				int32 Button = 0;
				const EGloamSpell Skill = Hero ? FirstSkill(*Hero, &Button) : EGloamSpell::None;
				const EGloamInput Input = static_cast<EGloamInput>(static_cast<int32>(EGloamInput::Spell1) + Button);
				return { Key(Input), Skill == EGloamSpell::None ? FString(TEXT("Use a skill")) : FText::Format(LOCTEXT("Skill", "{0}, your first skill"), GloamRules::Spell(Skill).Name).ToString() };
			}
		case EGloamLesson::Loot:  return { Key(EGloamInput::Interact), LOCTEXT("Loot", "Walk up to it and take it").ToString() };
		case EGloamLesson::Wear:  return { Key(EGloamInput::Satchel), LOCTEXT("Wear", "Open your satchel. Something in it wants to be worn").ToString() };
		case EGloamLesson::Level: return { Key(EGloamInput::Spells), LOCTEXT("Level", "You have grown. Spend the point on a skill").ToString() };
		case EGloamLesson::Hatch: return { Key(EGloamInput::Interact), FText::Format(LOCTEXT("Hatch", "The hatch there leads on from floor {0}. You need not have seen everything"), Floor).ToString() };
		case EGloamLesson::Harbor: return { Key(EGloamInput::Map), LOCTEXT("Harbor", "Your harbor. The map names everybody, and the bell takes you down again").ToString() };
		default: return {};
		}
	}
}

void GloamTeach::Tick(AGloamGameMode& Mode, float DeltaTime)
{
	using namespace GloamTeachLocal;
	// Switched off and on again in the options, where the game stands still and nothing here runs: read again what has been learned.
	static int32 Round = 0;
	if (Round != GloamLessons::Round())
	{
		Round = GloamLessons::Round();
		Watch.bLoaded = false;
	}
	if (Watch.State.HasAll() && Watch.State.PraiseLeft <= 0.f && Watch.bLoaded && !Watch.bForced && Watch.World.Get() == Mode.GetWorld()) { return; }
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	const AGloamWizard* Wizard = AGloamWizard::Find(&Mode);
	if (!Hero || !Wizard || !Teaches(&Mode))
	{
		Watch.State.Shown = EGloamLesson::Count;
		Watch.bLoaded = false;
		// Hints or not: whoever has been here once knows the harbor, and the next hero begins at home.
		static bool bNoted = false;
		const UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode);
		if (!bNoted && Hero && Game && !Game->IsTemporary() && Mode.IsAtMooring())
		{
			bNoted = true;
			GloamLessons::Keep(GloamLessons::Kept() | (1u << static_cast<uint32>(EGloamLesson::Harbor)));
		}
		return;
	}
	if (!Watch.Ear.IsValid()) { Watch.Ear = GloamDeeds::OnDeed().AddStatic(&Heard); }
	if (!Watch.bLoaded || Watch.World.Get() != Mode.GetWorld() || Watch.Hero != Hero->Data().Id)
	{
		const FDelegateHandle Ear = Watch.Ear;
		const bool bForced = Watch.bForced;
		const uint32 Done = bForced ? Watch.State.Done : GloamLessons::Kept();
		Watch = FWatch();
		Watch.Ear = Ear;
		Watch.bForced = bForced;
		Watch.State.Done = Done;
		Watch.World = Mode.GetWorld();
		Watch.Hero = Hero->Data().Id;
		Watch.bLoaded = true;
	}
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const int32 Floor = Mode.IsAtMooring() ? -1 : Info.Floor;
	if (Floor != Watch.Floor) { Watch.Floor = Floor; Watch.Now.SinceArrived = 0.f; Watch.LookRest = 0.f; }

	const UGloamUi* Ui = UGloamUi::Get(&Mode);
	Watch.Now.bPlay = Wizard->IsUp() && !(Ui && Ui->IsPlayBlocked()) && !Info.bPractice;
	Watch.Now.SinceArrived += DeltaTime;
	Watch.HurtLeft = FMath::Max(0.f, Watch.HurtLeft - DeltaTime);
	Watch.Now.bHurt = Watch.HurtLeft > 0.f;
	if (!Watch.State.Has(EGloamLesson::Move))
	{
		Watch.Walked += Wizard->GetVelocity().Size2D() * DeltaTime;
		if (Watch.Walked > WalkedEnough) { Learned(EGloamLesson::Move); }
	}
	if (const UGloamSpellCaster* Caster = Wizard->GetCaster())
	{
		const EGloamSpell Casting = Caster->CastingNow();
		const bool bBasic = Casting == GloamRules::Class(Hero->HeroClass()).Spells[0];
		if (Casting != EGloamSpell::None && !bBasic) { Learned(EGloamLesson::Skill); }
		if (Watch.Now.bFight && (bBasic || Caster->SinceLanded() < 0.2f)) { Learned(EGloamLesson::Hit); }
	}
	Watch.LookRest -= DeltaTime;
	if (Watch.LookRest <= 0.f)
	{
		Watch.LookRest = LookEvery;
		Look(Mode, *Wizard, *Hero);
		Compare(*Hero);
	}
	if (GloamLessons::Step(Watch.State, Watch.Now, DeltaTime) && !Watch.bForced) { GloamLessons::Keep(Watch.State.Done); }
}

bool GloamTeach::IsTelling(const UObject* WorldContext)
{
	using namespace GloamTeachLocal;
	return WorldContext && Watch.World.Get() == WorldContext->GetWorld() && (Watch.State.Shown < EGloamLesson::Count || Watch.State.PraiseLeft > 0.f);
}

bool GloamTeach::GoesHomeFirst(const AGloamGameMode& Mode)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode);
	const UGloamHero* Hero = Game ? Game->GetHero() : nullptr;
	return Hero && !Game->IsTemporary() && Hero->Data().MooringVisits == 0 && Mode.GetFloorInfo().Floor >= GloamTeachLocal::HomeAfter && GloamLessons::IsNewPlayer();
}

void GloamTeach::Draw(FGloamGui& G, const UObject* WorldContext)
{
	using namespace GloamTeachLocal;
	using namespace GloamStyle;
	if (!IsTelling(WorldContext)) { return; }
	const bool bPraise = Watch.State.Shown >= EGloamLesson::Count;
	const EGloamLesson Which = bPraise ? Watch.State.Praised : Watch.State.Shown;
	if (Which >= EGloamLesson::Count) { return; }
	const FLine Line = LineOf(Which, UGloamGameInstance::HeroOf(WorldContext), G.bPad, FMath::Max(1, Watch.Floor));
	const float Alpha = bPraise ? FMath::Clamp(Watch.State.PraiseLeft / GloamLessons::PraiseSeconds, 0.f, 1.f) : FMath::Clamp(Watch.State.Age / 0.3f, 0.f, 1.f);
	const FLinearColor Tone = bPraise ? Teal : Amber;

	constexpr float Size = 24.f;
	constexpr float Most = 980.f;
	const float Words = FMath::Min(Most, G.Measure(Line.Words, Size).X + 2.f);
	const float Badge = Line.Button.IsEmpty() ? 0.f : G.BadgeWidth(Line.Button, 19.f) + 16.f;
	const float X = (G.Wide - Words - Badge) * 0.5f;
	const float Y = G.High - 392.f;             // above what people say, below the hero
	const float Before = G.Alpha;
	G.Alpha = Before * Alpha;
	G.Plate(FSlateRect(X - 26.f, Y - 34.f, X + Badge + Words + 28.f, Y + 34.f), FLinearColor(0.006f, 0.008f, 0.010f, 0.86f), Tone, 14.f, CutTL | CutBR);
	if (Badge > 0.f) { G.Badge(X, Y, Line.Button, 19.f, true); }
	G.Fit(FSlateRect(X + Badge, Y - 26.f, X + Badge + Words + 2.f, Y + 26.f), Line.Words, Size, bPraise ? Teal : Ink);
	G.Alpha = Before;
}

namespace GloamTeachLocal
{
	const TCHAR* const Names[] = { TEXT("move"), TEXT("hit"), TEXT("dodge"), TEXT("skill"), TEXT("loot"), TEXT("wear"), TEXT("level"), TEXT("hatch"), TEXT("harbor") };
	static_assert(UE_ARRAY_COUNT(Names) == static_cast<int32>(EGloamLesson::Count), "Every lesson has a name");

	void Command(const TArray<FString>& Args, UWorld*)
	{
		const FString Word = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("report"));
		if (Word == TEXT("on") || Word == TEXT("off")) { GloamLessons::SetOn(Word == TEXT("on")); Watch.bLoaded = false; }
		else if (Word == TEXT("forget"))
		{
			// For tours and for looking: this session teaches whatever hero there is, from the start, and writes nothing down.
			Watch.bForced = true;
			Watch.State = FState();
			Watch.PackItems = -1;
			Watch.Walked = 0.0;
		}
		else if (Word == TEXT("show") && Args.Num() > 1)
		{
			for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index)
			{
				if (!Args[1].Equals(Names[Index], ESearchCase::IgnoreCase)) { continue; }
				Watch.bForced = true;
				Watch.State.Done &= ~(1u << Index);
				Watch.State.Shown = static_cast<EGloamLesson>(Index);
				Watch.State.Age = 0.f;
				Watch.State.Lost = -4.f;                // stays for a while, whether it is the moment or not
			}
		}
		FString Done;
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Names); ++Index) { if (Watch.State.Has(static_cast<EGloamLesson>(Index))) { Done += FString(TEXT(" ")) + Names[Index]; } }
		UE_LOG(LogGloam, Display, TEXT("Hints %s%s. Now: %s. Learned:%s"), GloamLessons::IsOn() ? TEXT("on") : TEXT("off"), Watch.bForced ? TEXT(", forced by the console") : TEXT(""),
			Watch.State.Shown < EGloamLesson::Count ? Names[static_cast<int32>(Watch.State.Shown)] : TEXT("none"), Done.IsEmpty() ? TEXT(" nothing yet") : *Done);
	}

	FAutoConsoleCommandWithWorldAndArgs LessonsCommand(TEXT("Gloam.Lessons"), TEXT("Gloam.Lessons forget | on | off | show <move, hit, dodge, skill, loot, wear, level, hatch, harbor> | report: the hints of the first half hour"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Command));
}

#undef LOCTEXT_NAMESPACE
