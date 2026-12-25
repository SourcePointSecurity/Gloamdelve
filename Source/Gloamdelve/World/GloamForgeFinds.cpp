#include "World/GloamForgeFinds.h"

#include "Rules/GloamFindSounds.h"
#include "Rules/GloamCraft.h"
#include "Rules/GloamErrands.h"
#include "Rules/GloamFieldBook.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"

#define LOCTEXT_NAMESPACE "GloamForgeFinds"

FName GloamForgeFinds::CoreOf(EGloamEvent Kind, int32 Seed)
{
	// From the floor, not from its dice: the event gives the same after loading, and nothing else on the floor rolls differently.
	FRandomStream Rng(static_cast<int32>(HashCombine(GetTypeHash(Seed), GetTypeHash(GloamIndex(Kind) + 77))));
	const auto One = [&Rng](std::initializer_list<const TCHAR*> List) { return FName(*(List.begin() + Rng.RandHelper(static_cast<int32>(List.size())))); };
	switch (Kind)
	{
	case EGloamEvent::BeastNest:     return One({ TEXT("WhaleAmber"), TEXT("MoonScale"), TEXT("OldKingAntler") });
	case EGloamEvent::SunkenVault:   return One({ TEXT("KeelIron"), TEXT("DrownedGlass") });
	case EGloamEvent::DrownedChoir:  return One({ TEXT("BellBronze") });
	case EGloamEvent::SealedCabinet: return One({ TEXT("TollCoin") });
	default:                         return NAME_None;
	}
}

void GloamForgeFinds::CoreFound(const UObject* World, FName Core, int32 Count)
{
	const FGloamCoreRow* Row = GloamForge::Core(Core);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
	if (!Row || !Hero || Count <= 0)
	{
		return;
	}
	Hero->Change([Core, Count](FGloamHeroSave& Data) { GloamForge::AddCore(Data, Core, Count); return true; });
	if (UGloamUi* Ui = UGloamUi::Get(World)) { Ui->Toast(FText::Format(LOCTEXT("Core", "{0}: a core for Bram's forge"), Row->Name), FLinearColor(1.f, 0.74f, 0.34f)); }
	if (UGloamFx* Fx = UGloamFx::Get(World)) { Fx->CueUi(EGloamCue::PickupStoried); }
}

void GloamForgeFinds::WayDone(const UObject* World, EGloamStoryWay Way, int32 Roll, const FVector& At)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
	AGloamGameMode* Mode = AGloamGameMode::Get(World);
	if (!Hero || !GloamForge::IsOpen(Hero->Data(), Way))
	{
		return;
	}
	const int32 Floor = Mode ? Mode->GetFloorInfo().Floor : 0;
	const int32 Level = FMath::Max(GloamCraft::MadeLevel(Hero->Data()), Floor);
	FGloamItem Piece;
	Hero->Change([Way, Level, Roll, &Piece](FGloamHeroSave& Data)
	{
		Piece = GloamForge::Offer(Data, Way, Level, Roll);
		return Piece.IsValid();
	});
	if (!Piece.IsValid())
	{
		return;
	}
	// Straight into the satchel: a thing that comes once must not be left lying behind a door. Only without room is it laid down.
	const bool bHas = Hero->AddItem(Piece);
	if (!bHas && Mode) { Mode->DropItem(Piece, At); }
	if (UGloamUi* Ui = UGloamUi::Get(World))
	{
		const FGloamStoryRow* Row = GloamForge::StoryOf(Piece);
		Ui->Banner(FText::FromString(Piece.Name), Row ? Row->Tale : FText::GetEmpty());
		if (!bHas) { Ui->Toast(LOCTEXT("Full", "Your satchel is full. It lies on the floor"), FLinearColor(1.f, 0.25f, 0.20f)); }
	}
	if (UGloamFx* Fx = bHas ? UGloamFx::Get(World) : nullptr) { Fx->CueUi(GloamFindSounds::LandCue(Piece.Rarity)); }
}

void GloamForgeFinds::EventWon(AGloamGameMode& Mode, EGloamEvent Kind, const FVector& At)
{
	const int32 Seed = Mode.GetFloorInfo().Seed;
	CoreFound(&Mode, CoreOf(Kind, Seed));
	EGloamStoryWay Way = EGloamStoryWay::Count;
	switch (Kind)
	{
	case EGloamEvent::BeastNest:    Way = EGloamStoryWay::Nest; break;
	case EGloamEvent::MirrorDuel:   Way = EGloamStoryWay::Mirror; break;
	case EGloamEvent::Cartographer: Way = EGloamStoryWay::Mapmaker; break;
	case EGloamEvent::Smuggler:     Way = EGloamStoryWay::Smuggler; break;
	case EGloamEvent::DrownedChoir: Way = EGloamStoryWay::Choir; break;
	default: return;
	}
	WayDone(&Mode, Way, Seed, At);
}

void GloamForgeFinds::BossDown(AGloamGameMode& Mode, UGloamHero& Hero, EGloamFoeKind Which, const FVector& At)
{
	const FName Page = GloamFieldBook::IdOf(Which);
	if (Page.IsNone())
	{
		return;
	}
	if (Hero.Data().Forge.Beaten.Contains(Page))
	{
		WayDone(&Mode, EGloamStoryWay::OldBoss, Mode.GetFloorInfo().Seed, At);
		return;
	}
	Hero.Change([Page](FGloamHeroSave& Data) { Data.Forge.Beaten.AddUnique(Page); return true; });
}

void GloamForgeFinds::ErrandEnded(const UObject* World, FName Id)
{
	const GloamErrands::FErrand* Row = GloamErrands::Find(Id);
	if (Row && Row->Number == GloamErrands::PerPerson)
	{
		WayDone(World, EGloamStoryWay::Errand, GloamIndex(Row->Who), FVector::ZeroVector);
	}
}

#undef LOCTEXT_NAMESPACE
