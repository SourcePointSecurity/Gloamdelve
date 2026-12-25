#include "Ui/GloamFloorMapWords.h"

#include "GloamGameMode.h"
#include "GloamRules.h"
#include "Rules/GloamBelow.h"
#include "Rules/GloamConditions.h"
#include "Ui/GloamStyle.h"
#include "World/GloamDoors.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamGreatSights.h"
#include "World/GloamHatches.h"
#include "World/GloamHatchesBelow.h"
#include "World/GloamLayout.h"
#include "World/GloamLevels.h"
#include "World/GloamPasts.h"
#include "World/GloamSideDelves.h"
#include "World/GloamUsable.h"

namespace GloamFloorMapWordsLocal
{
	// "The Hanging Ship" out of "the Hanging Ship".
	FString Tall(const FString& Words) { return Words.IsEmpty() ? Words : Words.Left(1).ToUpper() + Words.Mid(1); }

	void OfHatch(AGloamGameMode& Mode, const FGloamMapSpot& Spot, FGloamMapCard& Card)
	{
		const FGloamFloorInfo& Info = Mode.GetFloorInfo();
		if (Info.IsMooring())
		{
			Card.Title = TEXT("The way down");
			Card.Lines.Add(FString::Printf(TEXT("It leads to floor %d."), Info.Floor));
			return;
		}
		Card.Title = FString::Printf(TEXT("Hatch to floor %d"), Info.Floor + 1);
		const AGloamHatchesBelow* Below = AGloamHatchesBelow::Find(&Mode);
		if (!Below || Spot.Which < 0 || Spot.Which >= Below->Num())
		{
			Card.Lines.Add(Info.bBossFloor ? TEXT("It opens when the master of this floor has fallen.") : TEXT("The way on."));
			return;
		}
		if (!Below->IsRead(Spot.Which))
		{
			Card.Under = TEXT("Its plate has not been read yet");
			Card.Lines.Add(TEXT("The plate hangs at the hatch itself. Read it, and it stands here."));
			return;
		}
		const GloamHatches::FPlate& Plate = Below->PlateOf(Spot.Which);
		const GloamHatches::FDanger& Danger = GloamHatches::DangerOf(Plate.Way.Danger);
		Card.Under = GloamConditions::Place(Plate.Biome, Plate.Way.Condition).ToString();
		Card.Lines.Add(GloamHatches::ShapeLine(Plate.Way.Shape).ToString());
		Card.Lines.Add(FString::Printf(TEXT("Danger: %s (%d of 3)"), *Danger.Name.ToString(), Danger.Marks));
		Card.Lines.Add(FString(TEXT("Gain: ")) + GloamHatches::GainLine(Plate.Way.Gain, Plate.Biome).ToString());
	}

	void OfWay(AGloamGameMode& Mode, const FGloamMapSpot& Spot, FGloamMapCard& Card)
	{
		const FGloamLevelPlan& Plan = FGloamExtrasHand::Layout(Mode).Levels;
		const FIntPoint Cell = GloamFloorMap::CellOf(Spot.At);
		for (const FGloamLevelLink& Link : Plan.Links)
		{
			for (const bool bTop : { true, false })
			{
				if (Link.Mouth(bTop) != Cell) { continue; }
				Card.Title = GloamLevels::LinkName(Link.Kind);
				Card.Under = FString(bTop ? TEXT("Down to: ") : TEXT("Up to: ")) + AGloamLevelsKeeper::LevelName(Link.LevelAt(!bTop), Plan.Num()).ToString();
				switch (Link.Kind)
				{
				case EGloamLink::Ladder: Card.Lines.Add(TEXT("Nothing large climbs after you.")); break;
				case EGloamLink::Hole:   Card.Lines.Add(TEXT("A leap, and no way back up. Nothing large fits through.")); break;
				case EGloamLink::Lift:   Card.Lines.Add(Spot.bPale ? TEXT("It is at its other end now. It changes ends by itself.") : TEXT("It stands here now. It changes ends by itself.")); break;
				default:                 Card.Lines.Add(TEXT("Open to everybody, large foes too.")); break;
				}
				return;
			}
		}
	}

	void OfLock(const AGloamDoors* Doors, bool bKey, bool bCanOpen, FGloamMapCard& Card)
	{
		const EGloamWingKey Key = Doors ? Doors->GetPlan().Wing.Key : EGloamWingKey::Count;
		if (bKey)
		{
			switch (Key)
			{
			case EGloamWingKey::Lever:          Card.Title = TEXT("A lever"); break;
			case EGloamWingKey::Bell:           Card.Title = TEXT("A bell"); Card.Lines.Add(TEXT("Whoever rings it wakes the neighbors.")); break;
			case EGloamWingKey::CarriedByElite: Card.Title = TEXT("Who has the key"); Card.Lines.Add(TEXT("Strong, and it does not give the key away.")); break;
			default:                            Card.Title = TEXT("A key"); break;
			}
			Card.Under = TEXT("It opens the locked wing");
			return;
		}
		Card.Under = TEXT("The way into a locked wing");
		if (bCanOpen) { Card.Lines.Add(TEXT("You have the key to it.")); return; }
		switch (Key)
		{
		case EGloamWingKey::Lever:          Card.Lines.Add(TEXT("A lever on this floor opens it.")); break;
		case EGloamWingKey::Bell:           Card.Lines.Add(TEXT("A bell on this floor opens it.")); break;
		case EGloamWingKey::CarriedByElite: Card.Lines.Add(TEXT("Somebody on this floor carries the key.")); break;
		case EGloamWingKey::Carried:        Card.Lines.Add(TEXT("The key lies on this floor.")); break;
		default: break;
		}
		Card.Lines.Add(TEXT("Once you have tried the door, the map shows where."));
	}
}

FGloamMapCard GloamFloorMapWords::OfSpot(AGloamGameMode& Mode, const FGloamMapSpot& Spot)
{
	using namespace GloamFloorMapWordsLocal;
	using S = EGloamMapSign;
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	const bool bInside = FGloamExtrasHand::IsInside(&Mode);
	FGloamMapCard Card;
	Card.Sign = Spot.Sign;
	Card.Title = GloamFloorMap::Words(Spot.Sign, 1, Info.Event);
	Card.Colour = GloamFloorMap::Row(Spot.Sign).Colour;
	switch (Spot.Sign)
	{
	case S::Hatch:
	case S::HatchRead: OfHatch(Mode, Spot, Card); break;
	case S::WayDown:
	case S::WayUp:     OfWay(Mode, Spot, Card); break;
	case S::Lock:      OfLock(AGloamDoors::Find(&Mode), false, Spot.bHunted, Card); break;
	case S::Key:       OfLock(AGloamDoors::Find(&Mode), true, false, Card); break;
	case S::Bolt:      Card.Lines.Add(TEXT("The bolt is on one side only. Drawn once, it is a short cut both ways.")); break;
	case S::Shut:      Card.Lines.Add(TEXT("No way through as long as it is shut.")); break;
	case S::Silt:      Card.Lines.Add(TEXT("A few blows clear it.")); break;
	case S::Landmark:
		if (const AGloamGreatSight* Sight = AGloamGreatSight::Find(&Mode))
		{
			const FString Name = AGloamGreatSight::NameOf(Sight->GetWork().Id).ToString();
			if (!Name.IsEmpty()) { Card.Title = Tall(Name); }
		}
		Card.Under = TEXT("The landmark of this floor");
		break;
	case S::SideDoor:
		if (bInside) { Card.Title = TEXT("The way back"); Card.Under = TEXT("To the floor above"); break; }
		if (const UGloamSideDelves* Sides = UGloamSideDelves::Get(&Mode))
		{
			const FGloamSideRow& Kind = GloamSidePlans::Row(Sides->KindFor(Mode));
			Card.Title = Kind.Name;
			Card.Under = Sides->IsSpent() ? TEXT("A side delve. It has fallen shut") : TEXT("A side delve");
			if (!Sides->IsSpent()) { Card.Lines.Add(Kind.Rule); }
		}
		break;
	case S::Rest:      Card.Lines.Add(TEXT("Nobody hunts in here.")); break;
	case S::Machine:
		Card.Title = Info.Below.Machine == EGloamMachineKind::Sluice ? TEXT("The great sluice") : Info.Below.Machine == EGloamMachineKind::Furnace ? TEXT("The great furnace") : TEXT("The great fan");
		Card.Under = TEXT("Its lever changes the whole floor");
		if (Info.Below.Machine == EGloamMachineKind::Sluice) { Card.Lines.Add(TEXT("The map shows the water as it stands now.")); }
		break;
	case S::Pool:      Card.Lines.Add(TEXT("Something moves in it. A line would tell.")); break;
	case S::Event:     Card.Under = TEXT("Something is going on here"); break;
	case S::Chest:
	case S::Shrine:
	case S::Bell:
	case S::Folk:
		if (const AGloamUsable* Thing = Spot.Thing.Get())
		{
			const FString Verb = Thing->GetVerb().ToString();
			if (!Verb.IsEmpty()) { Card.Lines.Add(Verb + TEXT(".")); }
		}
		break;
	case S::Place:
		Card.Lines.Add(Mode.GetObjective().IsEmpty() ? FString(TEXT("Something down here waits for you.")) : Mode.GetObjective().ToString());
		break;
	case S::Own:       Card.Lines.Add(TEXT("It stays until you take it away or leave this floor.")); break;
	default: break;
	}
	if (Spot.bAway) { Card.Lines.Insert(FString(TEXT("It is on another level. This is the way to it.")), 0); }
	return Card;
}

FGloamMapCard GloamFloorMapWords::OfCell(const FGloamMapSheet& Sheet, const FIntPoint& Cell)
{
	FGloamMapCard Card;
	Card.Colour = GloamStyle::InkDim;
	if (!Sheet.IsSeen(Cell))
	{
		Card.Title = TEXT("Nothing drawn here");
		Card.Lines.Add(TEXT("You have not been there."));
		return Card;
	}
	Card.Colour = GloamStyle::Ink;
	Card.Title = Sheet.LookAt(Cell.X, Cell.Y) == FGloamMapSheet::Room ? TEXT("A room") : TEXT("A passage");
	const EGloamWater Depth = Sheet.WaterAt(Cell.X, Cell.Y);
	if (Depth != EGloamWater::Dry) { Card.Lines.Add(FString(GloamFloorMap::WaterWords(Depth)) + TEXT(".")); }
	return Card;
}

// ---------------------------------------------------------------- The head

FString GloamFloorMapWords::FloorLine(const FGloamFloorInfo& Info)
{
	if (Info.IsMooring()) { return TEXT("Home, between two dives"); }
	const FString Place = GloamConditions::Place(Info.Biome, Info.Way.Condition).ToString();
	const FString Past = GloamPasts::FloorName(Info.Way.Past, Info.Seed).ToString();
	return Past.IsEmpty() ? Place : Place + TEXT(": ") + Past;
}

FString GloamFloorMapWords::SkyLine(const FGloamFloorInfo& Info)
{
	const FGloamBelowFacts& Below = Info.Below;
	if (!Below.IsOpenSky() && !(Info.IsMooring() && Below.Weather != EGloamWeather::None)) { return FString(); }
	FString Out = Below.IsOpenSky() ? GloamBelow::Name(Below.Light).ToString() + TEXT(", ") + GloamBelow::Name(Below.Weather).ToString().ToLower() : GloamBelow::Name(Below.Weather).ToString();
	if (Below.TurnsIn > 0.f && Below.NextWeather != Below.Weather)
	{
		Out += FString::Printf(TEXT(". In %s: %s"), *GloamFloorMap::Clock(Below.TurnsIn), *GloamBelow::Name(Below.NextWeather).ToString().ToLower());
	}
	return Out;
}

FString GloamFloorMapWords::WatchLine(const FGloamFloorInfo& Info, float Clock)
{
	if (!GloamBelow::IsOpen(GloamBelow::EPart::Watches)) { return FString(); }
	const EGloamWatch Now = GloamBelow::WatchAt(Clock);
	return FString::Printf(TEXT("%s. In %s: %s"), *GloamBelow::Name(Now).ToString(), *GloamFloorMap::Clock(GloamBelow::WatchLeft(Clock)), *GloamBelow::Name(GloamBelow::NextWatch(Now)).ToString());
}

FString GloamFloorMapWords::Walk(int32 Cells)
{
	if (Cells == INDEX_NONE || Cells <= 0) { return FString(); }
	return FString::Printf(TEXT("About %d m to walk"), FMath::Max(1, FMath::RoundToInt32(Cells * GloamConst::CellSize / 1000.f)) * 10);
}
