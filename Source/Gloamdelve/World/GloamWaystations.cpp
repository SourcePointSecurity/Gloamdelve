#include "World/GloamWaystations.h"

#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Rules/GloamAtlas.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamFloorMenu.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamSoundBank.h"
#include "World/GloamFloorExtras.h"
#include "World/GloamFloorParts.h"
#include "World/GloamHatches.h"
#include "World/GloamLayout.h"
#include "World/GloamPickup.h"
#include "World/GloamSoundscape.h"
#include "Engine/World.h"

#define LOCTEXT_NAMESPACE "GloamWaystations"

namespace GloamWaystations
{
	using U = EGloamUsable;
	using B = EGloamBiome;

	// Five distinct bearings by ear, quiet until the hero is in the room.
	// Avoid hatches, machines, weather and the low-health heartbeat.
	EGloamHum NearSound(U Kind)
	{
		if (Kind < U::Sextant || Kind > U::SignalFlare) { return EGloamHum::Count; }
		if (IsRisk(Kind)) { return EGloamHum::Crackle; }
		if (Kind <= U::SoundingLead) { return EGloamHum::Clockwork; }
		if (Kind <= U::WardBell) { return EGloamHum::Drips; }
		if (Kind <= U::SmokeBellows) { return EGloamHum::Hiss; }
		return EGloamHum::Glass;
	}

	const FTool* Find(U Kind)
	{
		if (Kind < U::Sextant || Kind > U::SignalFlare) { return nullptr; }
		static const FTool Tools[] = {
			{ U::Sextant, "Sextant", TEXT("SM_Station_Sextant"), LOCTEXT("UseSextant", "Sight the hatch"), LOCTEXT("DoneSextant", "The hatch is marked on your map") },
			{ U::TreasureChart, "TreasureChart", TEXT("SM_Station_TreasureChart"), LOCTEXT("UseTreasureChart", "Plot the chests"), LOCTEXT("DoneTreasureChart", "Chest sites are marked on your map") },
			{ U::SoundingLead, "SoundingLead", TEXT("SM_Station_SoundingLead"), LOCTEXT("UseSoundingLead", "Sound for hidden rooms"), LOCTEXT("DoneSoundingLead", "Secret entrances are marked on your map") },
			{ U::DressingCase, "DressingCase", TEXT("SM_Station_DressingCase"), LOCTEXT("UseDressingCase", "Bind wounds    +35% health"), LOCTEXT("DoneDressingCase", "Wounds bound") },
			{ U::Condenser, "Condenser", TEXT("SM_Station_Condenser"), LOCTEXT("UseCondenser", "Refill your resource"), LOCTEXT("DoneCondenser", "The reservoir runs dry") },
			{ U::TonicStill, "TonicStill", TEXT("SM_Station_TonicStill"), LOCTEXT("UseTonicStill", "Bottle a tonic"), LOCTEXT("DoneTonicStill", "One freshly brewed tonic") },
			{ U::WardBell, "WardBell", TEXT("SM_Station_WardBell"), LOCTEXT("UseWardBell", "Raise a ward"), LOCTEXT("DoneWardBell", "A ward takes the next blows") },
			{ U::FrostWheel, "FrostWheel", TEXT("SM_Station_FrostWheel"), LOCTEXT("UseFrostWheel", "Chill nearby foes for 9s"), LOCTEXT("DoneFrostWheel", "The frost wheel slows nearby foes") },
			{ U::NetDrum, "NetDrum", TEXT("SM_Station_NetDrum"), LOCTEXT("UseNetDrum", "Snare nearby foes for 5s"), LOCTEXT("DoneNetDrum", "The net catches nearby foes") },
			{ U::SignalMirror, "SignalMirror", TEXT("SM_Station_SignalMirror"), LOCTEXT("UseSignalMirror", "Expose nearby foes for 12s"), LOCTEXT("DoneSignalMirror", "The mirror exposes nearby foes") },
			{ U::SmokeBellows, "SmokeBellows", TEXT("SM_Station_SmokeBellows"), LOCTEXT("UseSmokeBellows", "Weaken nearby foes for 10s"), LOCTEXT("DoneSmokeBellows", "The smoke cuts enemy damage by 40%") },
			{ U::OrePress, "OrePress", TEXT("SM_Station_OrePress"), LOCTEXT("UseOrePress", "Press out filings"), LOCTEXT("DoneOrePress", "The ore gives up its metal") },
			{ U::PrismTray, "PrismTray", TEXT("SM_Station_PrismTray"), LOCTEXT("UsePrismTray", "Collect a mote"), LOCTEXT("DonePrismTray", "A mote of trapped light") },
			{ U::SpecimenCase, "SpecimenCase", TEXT("SM_Station_SpecimenCase"), LOCTEXT("UseSpecimenCase", "Take local material"), LOCTEXT("DoneSpecimenCase", "A specimen from these shores") },
			{ U::SalvageWinch, "SalvageWinch", TEXT("SM_Station_SalvageWinch"), LOCTEXT("UseSalvageWinch", "Haul up equipment"), LOCTEXT("DoneSalvageWinch", "Equipment from the wreck") },
			{ U::TradeCasket, "TradeCasket", TEXT("SM_Station_TradeCasket"), LOCTEXT("UseTradeCasket", "Unpack imported materials"), LOCTEXT("DoneTradeCasket", "Two materials from distant shores") },
			{ U::ReefGong, "ReefGong", TEXT("SM_Station_ReefGong"), LOCTEXT("UseReefGong", "Wake guards for loot"), LOCTEXT("DoneReefGong", "The gong awakens the watch") },
			{ U::SignalFlare, "SignalFlare", TEXT("SM_Station_SignalFlare"), LOCTEXT("UseSignalFlare", "Summon raiders for gilded gear"), LOCTEXT("DoneSignalFlare", "Raiders answer your signal") },
		};
		static_assert(UE_ARRAY_COUNT(Tools) == Total);
		return &Tools[GloamIndex(Kind) - First];
	}

	// Two customary pieces of equipment per port. One in four visits can
	// instead find something unloaded from another ship.
	struct FCargo { B Port; U FirstTool; U SecondTool; };
	constexpr FCargo Cargo[] = {
		{ B::DrownedHalls, U::Sextant, U::SalvageWinch },
		{ B::KelpGardens, U::DressingCase, U::NetDrum },
		{ B::BoilerDeeps, U::TonicStill, U::OrePress },
		{ B::GlassReef, U::PrismTray, U::SignalMirror },
		{ B::StarVault, U::WardBell, U::SignalFlare },
		{ B::InkArchive, U::TreasureChart, U::SmokeBellows },
		{ B::FrostedPumps, U::Condenser, U::FrostWheel },
		{ B::Town, U::TradeCasket, U::ReefGong },
		{ B::Maw, U::SpecimenCase, U::SoundingLead },
		{ B::Salt, U::SoundingLead, U::TradeCasket },
		{ B::Rootwell, U::DressingCase, U::SpecimenCase },
		{ B::AshQuay, U::OrePress, U::SmokeBellows },
		{ B::PearlCourt, U::SignalMirror, U::TradeCasket },
		{ B::BlackOrchard, U::TonicStill, U::NetDrum },
		{ B::WhiteFerry, U::Sextant, U::FrostWheel },
		{ B::BrassAbbey, U::WardBell, U::ReefGong },
		{ B::MoonMarket, U::TreasureChart, U::TradeCasket },
		{ B::CoralGrave, U::SoundingLead, U::SalvageWinch },
		{ B::StormLoom, U::Condenser, U::SignalFlare },
		{ B::PaleLibrary, U::TreasureChart, U::PrismTray },
		{ B::Hive, U::SpecimenCase, U::SmokeBellows },
		{ B::StarPrison, U::WardBell, U::SignalMirror },
		{ B::EmberMill, U::TonicStill, U::SignalFlare },
		{ B::LanternFen, U::DressingCase, U::SignalFlare },
		{ B::BoneFlats, U::SoundingLead, U::NetDrum },
		{ B::EchoWells, U::Condenser, U::ReefGong },
		{ B::NeedleSea, U::PrismTray, U::FrostWheel },
		{ B::TarWharf, U::TradeCasket, U::SalvageWinch },
		{ B::TideClock, U::Sextant, U::OrePress },
		{ B::LastLight, U::PrismTray, U::SignalFlare },
		{ B::SableDelta, U::DressingCase, U::SoundingLead },
		{ B::OpalMine, U::PrismTray, U::OrePress },
		{ B::CrowsNest, U::Sextant, U::ReefGong },
		{ B::VerdantEngine, U::SpecimenCase, U::NetDrum },
		{ B::RimeTemple, U::WardBell, U::FrostWheel },
		{ B::SunkenThrone, U::TreasureChart, U::SignalMirror },
		{ B::WhaleRoad, U::Sextant, U::NetDrum },
		{ B::CopperMarsh, U::Condenser, U::OrePress },
		{ B::MirrorDock, U::SignalMirror, U::SalvageWinch },
		{ B::KilnBay, U::DressingCase, U::OrePress },
		{ B::PoppyBanks, U::TonicStill, U::SmokeBellows },
		{ B::CompassCourt, U::Sextant, U::SignalMirror },
		{ B::MothBelfry, U::WardBell, U::SmokeBellows },
		{ B::CandleDrift, U::PrismTray, U::WardBell },
		{ B::JettyNine, U::SalvageWinch, U::ReefGong },
		{ B::EelRun, U::Condenser, U::NetDrum },
		{ B::LilySteps, U::DressingCase, U::TonicStill },
		{ B::Sundial, U::Sextant, U::PrismTray },
		{ B::MarbleBaths, U::TonicStill, U::Condenser },
		{ B::GullRookery, U::SpecimenCase, U::SignalFlare },
		{ B::Fumarole, U::FrostWheel, U::SmokeBellows },
		{ B::SpindleWood, U::DressingCase, U::TradeCasket },
		{ B::RubyFissure, U::SoundingLead, U::PrismTray },
		{ B::PaperFleet, U::TreasureChart, U::SalvageWinch },
		{ B::Cistern, U::Condenser, U::SoundingLead },
		{ B::CoralKilns, U::TonicStill, U::SignalMirror },
		{ B::ReefHunt, U::TreasureChart, U::NetDrum },
		{ B::WindFarm, U::Sextant, U::SmokeBellows },
		{ B::UrchinBed, U::SpecimenCase, U::FrostWheel },
		{ B::AmberWake, U::TradeCasket, U::SpecimenCase },
		{ B::ChalkMaze, U::TreasureChart, U::OrePress },
		{ B::MoonPool, U::WardBell, U::TonicStill },
		{ B::PumiceReach, U::OrePress, U::SalvageWinch },
		{ B::DyeWorks, U::TradeCasket, U::SmokeBellows },
		{ B::SwordGarden, U::DressingCase, U::SignalMirror },
		{ B::Icebreaker, U::SalvageWinch, U::FrostWheel },
		{ B::ConchHall, U::SoundingLead, U::ReefGong },
		{ B::SharkTeeth, U::NetDrum, U::ReefGong },
		{ B::OysterBanks, U::SpecimenCase, U::ReefGong },
		{ B::ThunderHead, U::FrostWheel, U::SignalFlare },
		{ B::GlassComet, U::TreasureChart, U::SignalFlare },
		{ B::WorldAnchor, U::WardBell, U::Condenser },
	};
	static_assert(UE_ARRAY_COUNT(Cargo) == GloamCount<B>());

	const FTool* Usual(B Region, int32 Step)
	{
		if (Region >= B::Count || (Step != 2 && Step != 4)) { return nullptr; }
		const FCargo& Home = Cargo[GloamIndex(Region)];
		check(Home.Port == Region);
		return Find(Step == 2 ? Home.FirstTool : Home.SecondTool);
	}

	bool Eligible(int32 Floor)
	{
		if (Floor <= 1) { return false; }
		const int32 Step = GloamChart::StepOf(Floor);
		return Step == 2 || Step == 4;
	}

	bool Allowed(U Kind, bool bPlain, int32 Scheduled)
	{
		// Only the gong and flare start a fight. A single-use pickup can
		// remain in a vacant wall recess even with three events elsewhere.
		return !bPlain && Find(Kind) && (!IsRisk(Kind) || Scheduled < GloamFloorMenu::MostExtras);
	}

	U Pick(B Region, int32 Floor, int32 Seed, bool bSecrets)
	{
		if (Region >= B::Count || !Eligible(Floor)) { return U::Count; }
		const FTool* Home = Usual(Region, GloamChart::StepOf(Floor));
		if (!Home) { return U::Count; }
		U Kind = Home->Kind;
		const uint32 Roll = HashCombine(static_cast<uint32>(Seed), 0x53484950u ^ (static_cast<uint32>(Floor) * 2654435761u));
		if (Roll % 4u == 0u)
		{
			const U Guest = static_cast<U>(First + (Roll >> 2u) % Total);
			// Never introduce a risk encounter on the first two floors.
			if (Floor > 2 || !IsRisk(Guest)) { Kind = Guest; }
		}
		if (Floor == 2 && IsRisk(Kind)) { Kind = U::WardBell; }
		return Kind == U::SoundingLead && !bSecrets ? U::TreasureChart : Kind;
	}

	FIntPoint Fit(const FGloamLayout& Layout, int32 RoomIndex, const TSet<FIntPoint>& Taken, int32 Seed, FIntPoint Wanted, TArray<FIntPoint>* ClearCells)
	{
		if (ClearCells) { ClearCells->Reset(); }
		const FIntPoint Missing(-1,-1);
		if (!Layout.Rooms.IsValidIndex(RoomIndex) || RoomIndex == Layout.StartRoom || RoomIndex == Layout.ExitRoom) { return Missing; }
		const FGloamRoom& Room = Layout.Rooms[RoomIndex];
		if (Room.bHub || Room.Set >= EGloamRoomSet::Whale || Room.Cells.Num() < 8 || Room.Cells.Contains(Layout.EventCell)) { return Missing; }
		const auto Clear = [&](FIntPoint Cell)
		{
			if (Layout.At(Cell) != EGloamCell::Room || Taken.Contains(Cell) || Layout.Levels.IsMouth(Cell, 1) ||
				Cell == Layout.ShrineCell || Cell == Layout.Vault.Door || Layout.ChestCells.Contains(Cell) || Layout.LampCells.Contains(Cell) ||
				Layout.Ways.Kept.Contains(Cell) || Layout.Ways.Hatches.Contains(Cell)) { return false; }
			for (const FIntPoint& Hazard : Layout.HazardCells)
			{
				if (FMath::Abs(Cell.X - Hazard.X) <= 1 && FMath::Abs(Cell.Y - Hazard.Y) <= 1) { return false; }
			}
			for (const FGloamNook& Secret : Layout.Secrets) { if (Cell == Secret.Door) { return false; } }
			return true;
		};
		const int32 Start = static_cast<int32>(static_cast<uint32>(Seed) % static_cast<uint32>(Room.Cells.Num()));
		const FIntPoint Neighbours[] = { {1,0}, {0,1}, {-1,0}, {0,-1} };
		for (int32 I = 0; I < Room.Cells.Num(); ++I)
		{
			const FIntPoint Cell = Room.Cells[(Start + I) % Room.Cells.Num()];
			if ((Wanted.X >= 0 && Cell != Wanted) || Cell == Room.Centre || !Clear(Cell)) { continue; }
			// One side against a wall. Keep the prop out of passages, never on
			// a stair or in front of a narrow door, with two ways to approach.
			TArray<FIntPoint, TInlineAllocator<4>> Approaches;
			bool bWall = false;
			bool bDoor = false;
			for (const FIntPoint& Side : Neighbours)
			{
				const FIntPoint Next = Cell + Side;
				bWall |= Layout.At(Next) == EGloamCell::Void;
				bDoor |= Layout.At(Next) == EGloamCell::Passage;
				if (Clear(Next) && Layout.Levels.IsSame(Cell, Next)) { Approaches.Add(Next); }
			}
			if (bWall && !bDoor && Approaches.Num() >= 2)
			{
				if (ClearCells) { ClearCells->Add(Cell); ClearCells->Append(Approaches); }
				return Cell;
			}
		}
		return Missing;
	}

	TArray<FIntPoint> Reveal(const FGloamLayout& Layout, U Kind)
	{
		TArray<FIntPoint> Out;
		const auto Spot = [&](FIntPoint At)
		{
			if (!Layout.InGrid(At)) { return; }
			for (int32 I = 0; I < 9; ++I)
			{
				const FIntPoint Cell = At + FIntPoint(I % 3 - 1, I / 3 - 1);
				if (Layout.InGrid(Cell) && (Cell == At || Layout.IsOpen(Cell))) { Out.AddUnique(Cell); }
			}
		};
		if (Kind == U::Sextant) { Spot(Layout.Exit); }
		if (Kind == U::TreasureChart) { for (const FIntPoint& Chest : Layout.ChestCells) { Spot(Chest); } }
		if (Kind == U::SoundingLead) { for (const FGloamNook& Nook : Layout.Secrets) { Spot(Nook.Door); } }
		return Out;
	}

	float Reach(U Kind)
	{
		switch (Kind)
		{
		case U::NetDrum: return 970.f;
		case U::FrostWheel: return 1380.f;
		case U::SignalMirror: return 1650.f;
		case U::SmokeBellows: return 1200.f;
		case U::ReefGong: return 2850.f;
		default: return 0.f;
		}
	}

	int32 Filings(int32 Floor) { return 7 + FMath::Clamp(Floor, 0, 360) / 6; }

	void FStation::Write(GloamFloorCodec::FWriter& Out) const
	{
		const FTool* Tool = Find(Kind);
		if (!Tool || Cell.X < 0 || Cell.Y < 0) { return; }
		Out.Row();
		Out.Int("Present", 1);
		Out.Int("X", Cell.X);
		Out.Int("Y", Cell.Y);
		Out.Word("Tool", Tool->Id);
		Out.Flag("Spent", bSpent);
	}

	FStation FStation::Read(const GloamFloorCodec::FRow& Row)
	{
		if (!Row.Flag("Present")) { return {}; }
		const FIntPoint At(Row.Int32("X"), Row.Int32("Y"));
		if (At.X < 0 || At.Y < 0) { return {}; }
		for (int32 I = 0; I < Total; ++I)
		{
			const FTool* Tool = Find(static_cast<U>(First + I));
			if (Tool && FCStringAnsi::Strcmp(Tool->Id, Row.Word("Tool")) == 0) { return { Tool->Kind, At, Row.Flag("Spent") }; }
		}
		return {};
	}
}

namespace GloamStationPartLocal
{
	using namespace GloamWaystations;
	using Hand = FGloamExtrasHand;

	// Give every instrument its own sound and a short visual response. A
	// faint glint identifies an unspent tool without competing with warnings.
	struct FResponse
	{
		EGloamCue Sound;
		EGloamMote Particle;
		EGloamElement Ring;
		float Pitch;
	};

	const FResponse& Response(U Kind)
	{
		using C = EGloamCue;
		using M = EGloamMote;
		using E = EGloamElement;
		static constexpr FResponse Rows[] = {
			{ C::LensSet,      M::Star,     E::Radiance, 1.08f }, // Sextant
			{ C::MapTurn,      M::Page,     E::Wind,      .96f }, // Treasure chart
			{ C::LineCast,     M::Bubble,   E::Brine,     .86f }, // Sounding lead
			{ C::BudOpen,      M::Leaf,     E::Radiance, 1.05f }, // Dressing case
			{ C::CoilHum,      M::Bubble,   E::Volt,     1.08f }, // Condenser
			{ C::TonicFound,   M::Steam,    E::Brine,     .94f }, // Tonic still
			{ C::Bell,         M::Glint,    E::Radiance, 1.17f }, // Ward bell
			{ C::GroundFreeze, M::Frost,    E::Frost,     .95f }, // Frost wheel
			{ C::SnareSnap,    M::Splinter, E::Earth,     .83f }, // Net drum
			{ C::LensJoin,     M::Star,     E::Radiance, 1.12f }, // Signal mirror
			{ C::SmokePuff,    M::Smoke,    E::Shade,     .88f }, // Smoke bellows
			{ C::WorkHammer,   M::Chip,     E::Earth,     .92f }, // Ore press
			{ C::WispChime,    M::Glint,    E::Radiance, 1.18f }, // Prism tray
			{ C::StashOpen,    M::Spore,    E::Brine,    1.11f }, // Specimen case
			{ C::Overwind,     M::Splash,   E::Brine,     .84f }, // Salvage winch
			{ C::TraderBell,   M::Glint,    E::Radiance,  .98f }, // Trade casket
			{ C::DeepToll,     M::Spark,    E::Force,     .81f }, // Reef gong
			{ C::FurnaceLight, M::Ember,    E::Ember,    1.10f }, // Signal flare
		};
		static_assert(UE_ARRAY_COUNT(Rows) == Total);
		check(Find(Kind));
		return Rows[GloamIndex(Kind) - First];
	}

	// This actor is already tracked by the floor's ordinary one-press system.
	// The part only keeps the location, what was offered, and the spent flag.
	struct FPart final : FGloamFloorPart
	{
		FStation Plan;
		int32 Room = INDEX_NONE;
		TWeakObjectPtr<AGloamUsable> Object;
		FLinearColor Tint = FLinearColor::White;
		float NextGlint = 0.f;
		int32 NearLoop = 0;

		virtual const char* Id() const override { return Section; }
		virtual int32 Order() const override { return 181; }

		virtual void Keep(AGloamGameMode& Mode) override
		{
			Plan = FStation();
			Room = INDEX_NONE;
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			const UGloamGameInstance* Game = UGloamGameInstance::Get(&Mode);
			const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
			if (!Game || !Hero || Game->IsLent() || Info.IsMooring() || Info.bBossFloor || Info.Below.HasOwnPlan() || !Eligible(Info.Floor)) { return; }
			const FGloamLayout& Layout = Hand::Layout(Mode);
			U Kind = Pick(Info.Biome, Info.Floor, Info.Seed, !Layout.Secrets.IsEmpty());
			if (Kind == U::TreasureChart && Layout.ChestCells.IsEmpty()) { Kind = U::Sextant; }
			FIntPoint Wanted(-1,-1);
			if (Hand::IsReopening(Mode))
			{
				if (Hand::KeptInt(Mode, Id(), "Present") != 1) { return; }
				Wanted = FIntPoint(Hand::KeptInt(Mode, Id(), "X"), Hand::KeptInt(Mode, Id(), "Y"));
				if (!Info.InGrid(Wanted)) { return; }
			}
			else
			{
				const auto Menu = GloamHatches::MenuOf(Hero->Data(), Info.Floor, Info.Seed);
				if (!Allowed(Kind, Menu.bPlain, Menu.Extras.Num() + (Info.Below.bFishing ? 1 : 0))) { return; }
			}
			const TSet<FIntPoint>* Taken = Hand::Taken(Mode);
			if (!Taken || Layout.Rooms.IsEmpty()) { return; }
			const TArray<int32> Busy = Hand::BusyRooms(Mode);
			const int32 Start = static_cast<int32>(static_cast<uint32>(Info.Seed) % static_cast<uint32>(Layout.Rooms.Num()));
			for (int32 I = 0; I < Layout.Rooms.Num(); ++I)
			{
				const int32 Index = (Start + I) % Layout.Rooms.Num();
				if (Busy.Contains(Index) || Hand::IsQuiet(Mode, Index)) { continue; }
				TArray<FIntPoint> Open;
				const FIntPoint Cell = Fit(Layout, Index, *Taken, Info.Seed, Wanted, &Open);
				if (!Info.InGrid(Cell) || Info.Below.WaterAt(Info.ToIndex(Cell)) == EGloamWater::Deep) { continue; }
				Open.RemoveAll([&](FIntPoint C) { return Info.Below.WaterAt(Info.ToIndex(C)) == EGloamWater::Deep; });
				if (Open.Num() < 3) { continue; }
				if (Kind == U::SignalFlare)
				{
					// The far corner must remain beyond the landing distance even
					// when the hero stands on the inside edge of the prompt.
					const bool bRoom = Layout.Rooms[Index].Cells.ContainsByPredicate([&](FIntPoint Other)
					{
						return !Taken->Contains(Other) && Layout.Levels.IsSame(Cell, Other) && !Layout.HazardCells.Contains(Other) &&
							Info.Below.WaterAt(Info.ToIndex(Other)) != EGloamWater::Deep &&
							FVector::DistSquared2D(Info.CellToWorld(Cell), Info.CellToWorld(Other)) > FMath::Square(1060.0);
					});
					if (!bRoom) { continue; }
				}
				if (!Find(Kind)) { return; }
				Plan = { Kind, Cell, false };
				Room = Index;
				Hand::TakeCells(Mode, Open);
				Hand::LeaveOpen(Mode, Open);
				return;
			}
		}

		virtual void Dress(AGloamGameMode& Mode) override
		{
			if (!Plan.Active()) { return; }
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			const FVector At = Info.CellToWorld(Plan.Cell);
			AGloamUsable* Tool = Hand::Place(Mode, Plan.Kind, At);
			if (!Tool) { return; }
			// Place faces +X on the instrument toward the isometric camera.
			Object = Tool;
			NextGlint = .45f;
			const auto* Region = GloamAtlas::Find(Info.Biome);
			const FLinearColor SeaGreen(.15f, .92f, .80f);
			Tint = Region ? FMath::Lerp(SeaGreen, Region->Glow, .28f) : SeaGreen;
			Tool->OnUsed.BindRaw(this, &FPart::Use);
			Refresh();
		}

		// The two instruments that put foes into play are marked by both
		// firelight and a rising trail of embers, including after a reload.
		FLinearColor Light() const
		{
			return IsRisk(Plan.Kind) ? FLinearColor(1.f, .31f, .065f) : Tint;
		}

		void Refresh()
		{
			if (AGloamUsable* Tool = Object.Get())
			{
				Tool->SetReach(233.f);
				Tool->SetReady(Plan.Active());
				Tool->SetLight(Light(), Plan.Active() ? 12.f : 0.f, 425.f);
				// Floor restore may replace a rolled tool with the original. Release
				// its old voice even if the saved instrument is already spent.
				GloamSound::End(Tool, NearLoop);
				NearLoop = 0;
				if (Plan.Active())
				{
					// Start preparing the loop while dressing the room. Soundscape
					// still waits for the listener to approach before it plays.
					const EGloamHum Voice = NearSound(Plan.Kind);
					if (UGloamSoundBank* Bank = UGloamSoundBank::Get(Tool)) { Bank->PickHum(Voice); }
					NearLoop = GloamSound::Hum(Tool, Voice, Tool->GetActorLocation(), IsRisk(Plan.Kind) ? .61f : .43f, 1450.f);
				}
			}
		}

		virtual void Tick(AGloamGameMode& Mode, float DeltaTime) override
		{
			if (!Plan.Active() || !Object.IsValid()) { return; }
			NextGlint -= DeltaTime;
			if (NextGlint > 0.f) { return; }
			NextGlint = 1.65f;
			const auto* Hero = AGloamWizard::Find(&Mode);
			const FVector Top = Object->GetActorLocation() + FVector(0,0,125);
			if (!Hero || FVector::DistSquared(Hero->GetActorLocation(), Top) > FMath::Square(1150.0)) { return; }
			if (auto* Fx = UGloamFx::Get(&Mode))
			{
				if (IsRisk(Plan.Kind)) { Fx->Motes(EGloamMote::Ember, Top, FVector::UpVector, 3, 88.f, .72f, .83f, Light()); }
				else { Fx->Motes(EGloamMote::Glint, Top, FVector::UpVector, 2, 42.f, .35f, .60f, Tint); }
			}
		}

		virtual void Leave(AGloamGameMode& Mode) override
		{
			GloamSound::End(&Mode, NearLoop);
			NearLoop = 0;
			if (AGloamUsable* Tool = Object.Get()) { Tool->OnUsed.Unbind(); }
			Object.Reset();
			Room = INDEX_NONE;
			Plan = FStation();
		}

		virtual uint32 Mark(const AGloamGameMode& Mode) const override
		{
			return Object.IsValid() ? 1u + static_cast<uint32>(Plan.bSpent) : 0u;
		}

		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			if (Object.IsValid()) { Plan.Write(Out); }
		}

		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override
		{
			AGloamUsable* Tool = Object.Get();
			if (!Tool) { return; }
			const FStation Stored = FStation::Read(In.Row(Id(), 0));
			if (Stored.Cell != Plan.Cell || !Find(Stored.Kind)) { Plan.bSpent = true; Refresh(); return; }
			Plan = Stored;
			if (Tool->GetKind() != Plan.Kind) { Tool->Configure(Plan.Kind); }
			Refresh();
			// Restore map ink only. No material, ward, loot or enemy is granted twice.
			if (Plan.bSpent) { Hand::ShowCells(Mode, Reveal(Hand::Layout(Mode), Plan.Kind)); }
		}

		virtual void AddMarks(const AGloamGameMode& Mode, TArray<FVector>& Out) const override
		{
			if (!Object.IsValid() || !Plan.Active()) { return; }
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			const int32 Cell = Info.ToIndex(Plan.Cell);
			if (Info.Seen.IsValidIndex(Cell) && Info.Seen[Cell]) { Out.Add(Object->GetActorLocation()); }
		}

		bool TakeSamples(AGloamGameMode& Mode, bool bImported) const
		{
			UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
			if (!Hero) { return false; }
			const FGloamFloorInfo& Info = Mode.GetFloorInfo();
			B FirstPort = Info.Biome;
			B SecondPort = B::Count;
			if (bImported)
			{
				const auto* Region = GloamAtlas::Find(Info.Biome);
				const int32 Index = GloamIndex(Info.Biome);
				FirstPort = Region ? Region->Stone : static_cast<B>((Index + 1) % GloamAtlas::OldRegions);
				SecondPort = Region ? Region->Guest : static_cast<B>((Index + 4) % GloamAtlas::OldRegions);
			}
			bool bGiven = false;
			Hero->Change([&](FGloamHeroSave& Save)
			{
				// A trading chest stays intact until both stacks fit.
				const EGloamPart Local = GloamParts::OfRegion(FirstPort);
				const EGloamPart Other = bImported ? GloamParts::OfRegion(SecondPort) : Local;
				const int32 LocalCount = bImported && Local == Other ? 2 : 1;
				if (GloamParts::Have(Save, Local) > GloamParts::Most - LocalCount ||
					(bImported && GloamParts::Have(Save, Other) >= GloamParts::Most)) { return false; }
				GloamParts::Add(Save, Local, LocalCount);
				if (bImported && Local != Other) { GloamParts::Add(Save, Other, 1); }
				bGiven = true;
				return true;
			});
			return bGiven;
		}

		bool Strike(AGloamGameMode& Mode, FVector At) const
		{
			int32 Hits = 0;
			const double Limit = FMath::Square(static_cast<double>(Reach(Plan.Kind)));
			for (const TWeakObjectPtr<AGloamFoe>& Weak : Mode.GetFoes())
			{
				AGloamFoe* Foe = Weak.Get();
				if (!Foe || !Foe->IsUp() || Foe->IsBoss() || Foe->IsBuried() || Foe->GetTeam() != EGloamTeam::Foe ||
					FVector::DistSquared2D(At, Foe->GetActorLocation()) > Limit) { continue; }
				if (Plan.Kind == U::ReefGong && Foe->IsAwake()) { continue; }
				switch (Plan.Kind)
				{
				case U::FrostWheel: Foe->ChillFor(9.f); break;
				case U::NetDrum: Foe->Root(5.f); break;
				case U::SignalMirror: Foe->ExposeFor(12.f); break;
				case U::SmokeBellows: Foe->Weaken(0.40f, 10.f); break;
				case U::ReefGong: Foe->Wake(); break;
				default: return false;
				}
				++Hits;
			}
			if (Hits > 0 && Plan.Kind == U::ReefGong) { Hand::DropLoot(Mode, At, 1, .16f, EGloamRarity::Etched); }
			return Hits > 0;
		}

		bool Signal(AGloamGameMode& Mode, FVector At, FVector HeroAt) const
		{
			const FGloamLayout& Layout = Hand::Layout(Mode);
			if (!Layout.Rooms.IsValidIndex(Room)) { return false; }
			TArray<FVector> Spots;
			for (const FIntPoint& Cell : Layout.Rooms[Room].Cells)
			{
				const FVector There = Mode.GetFloorInfo().CellToWorld(Cell);
				if (!Layout.Levels.IsSame(Cell, Plan.Cell) || Layout.HazardCells.Contains(Cell) ||
					Mode.GetFloorInfo().Below.WaterAt(Mode.GetFloorInfo().ToIndex(Cell)) == EGloamWater::Deep ||
					FVector::DistSquared2D(HeroAt, There) < FMath::Square(820.0) || !Mode.IsWalkable(There)) { continue; }
				Spots.Add(There);
				if (Spots.Num() >= 3) { break; }
			}
			if (Spots.IsEmpty() || Hand::Rise(Mode, Spots, 3.4f, true, Spots.Num(), 1.f, true) <= 0) { return false; }
			Hand::DropLoot(Mode, At, 1, .10f, EGloamRarity::Gilded);
			return true;
		}

		bool Activate(AGloamGameMode& Mode, AGloamWizard& Hero, FVector At) const
		{
			switch (Plan.Kind)
			{
			case U::Sextant:
			case U::TreasureChart:
			case U::SoundingLead:
			{
				const TArray<FIntPoint> Cells = Reveal(Hand::Layout(Mode), Plan.Kind);
				if (Cells.IsEmpty()) { return false; }
				Hand::ShowCells(Mode, Cells);
				return true;
			}
			case U::DressingCase:
				if (Hero.HealthFraction() >= 1.f) { return false; }
				Hero.Heal(.35f * Hero.GetMaxHealth());
				return true;
			case U::Condenser:
				if (Hero.GetMaxMana() <= 0.f || Hero.GetMana() >= Hero.GetMaxMana()) { return false; }
				Hand::SetTank(Hero, 1.f, Hero.GetTonics());
				return true;
			case U::TonicStill:
				Hand::DropLoose(Mode, EGloamPickup::Tonic, 1, At);
				return true;
			case U::WardBell:
				if (Hero.GetWard() >= Hero.GetMaxHealth() * .33f) { return false; }
				Hero.Shield(Hero.GetMaxHealth() * .33f);
				return true;
			case U::FrostWheel:
			case U::NetDrum:
			case U::SignalMirror:
			case U::SmokeBellows:
			case U::ReefGong: return Strike(Mode, At);
			case U::OrePress:
				Hand::DropLoose(Mode, EGloamPickup::Filings, Filings(Mode.GetFloorInfo().Floor), At);
				return true;
			case U::PrismTray:
				Hand::DropLoose(Mode, EGloamPickup::Mote, 1, At);
				return true;
			case U::SpecimenCase: return TakeSamples(Mode, false);
			case U::TradeCasket: return TakeSamples(Mode, true);
			case U::SalvageWinch:
				Hand::DropLoot(Mode, At, 1, .03f, EGloamRarity::Etched);
				return true;
			case U::SignalFlare: return Signal(Mode, At, Hero.GetActorLocation());
			default: return false;
			}
		}

		void Use(AGloamUsable* Tool, AGloamWizard* Wizard)
		{
			if (!Tool || Object.Get() != Tool || !Plan.Active() || !Wizard || !Wizard->IsUp() || !Tool->GetWorld()) { return; }
			AGloamGameMode* Mode = Tool->GetWorld()->GetAuthGameMode<AGloamGameMode>();
			const auto* Design = Find(Plan.Kind);
			if (!Mode || !Mode->IsFloorReady() || !Design) { return; }
			const FVector At = Tool->GetActorLocation();
			// No charge for an empty trap, a full meter or a full material pouch.
			bool bDone = false;
			// Prize callbacks can save the floor before the UI is refreshed.
			Plan.bSpent = true;
			Hand::InTurn(*Mode, 0x53540 + GloamIndex(Plan.Kind), [&]() { bDone = Activate(*Mode, *Wizard, At); });
			UGloamUi* Ui = UGloamUi::Get(Tool);
			UGloamFx* Fx = UGloamFx::Get(Tool);
			if (!bDone)
			{
				Plan.bSpent = false;
				const FText Reason = Plan.Kind == U::ReefGong ? LOCTEXT("NoWatch", "No sleeping guards nearby") :
					Reach(Plan.Kind) > 0.f ? LOCTEXT("NoFoes", "Lure foes closer first") :
					Plan.Kind == U::SignalFlare ? LOCTEXT("NoRoom", "No clear landing for raiders") :
					LOCTEXT("NoSpace", "Already full. You can return later.");
				if (Ui) { Ui->Toast(Reason); }
				if (Fx) { Fx->CueUi(EGloamCue::Denied); }
				return;
			}
			Refresh();
			Tool->Shudder(.24f);
			if (Ui) { Ui->Toast(Design->Result, Light()); }
			if (Fx)
			{
				const float Pulse = Reach(Plan.Kind);
				const FResponse& Show = Response(Plan.Kind);
				Fx->Cue(Show.Sound, At, Show.Pitch);
				Fx->Ring(At, Pulse > 0.f ? Pulse : 220.f, .48f, Show.Ring);
				const bool bLarge = Show.Particle == EGloamMote::Page || Show.Particle == EGloamMote::Smoke;
				const FLinearColor Color = FMath::Lerp(Light(), GloamElementColour(Show.Ring), .74f);
				Fx->Motes(Show.Particle, At + FVector(0,0,98), FVector::UpVector, bLarge ? 6 : 18,
					Plan.Kind == U::SignalFlare ? 410.f : 210.f, .72f, .84f, Color);
			}
		}
	};
	static FPart Station;
}

#undef LOCTEXT_NAMESPACE
