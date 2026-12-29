#include "GloamTrades.h"
#include "Rules/GloamAtlas.h"

#include "World/GloamLayout.h"
#include "Math/RandomStream.h"

#define LOCTEXT_NAMESPACE "GloamTrades"

namespace GloamTradesLocal
{
	constexpr int32 Quarter = 4;
	constexpr uint32 DealDice = 0x7ADEu;
	constexpr uint32 LayDice = 0x7AD5u;
	constexpr int32 FarSteps = 14;                      // cells between the two ends of a rope, at least
	constexpr int32 Apart = 5;                          // steps between two places

	constexpr FGloamBiomeMask In(EGloamBiome A) { return FGloamBiomeMask::Bit(A); }
	template <typename... T> constexpr FGloamBiomeMask In(EGloamBiome A, T... More) { return In(A) | In(More...); }

	FRandomStream Dice(uint32 A, uint32 B, uint32 C) { return FRandomStream(static_cast<int32>(HashCombine(HashCombine(A, B), C))); }

	// Never through GetTypeHash of a name: that one is another number in every run of the engine.
	uint32 WordOf(FName Id)
	{
		uint32 Out = 2166136261u;
		const FString Word = Id.ToString();
		for (int32 At = 0; At < Word.Len(); ++At)
		{
			// Without case: a name keeps the letters of whoever wrote it first.
			const TCHAR Letter = (*Word)[At];
			Out = (Out ^ static_cast<uint32>(Letter >= 'A' && Letter <= 'Z' ? Letter + 32 : Letter)) * 16777619u;
		}
		return Out;
	}

	const FIntPoint Four[4] = { FIntPoint(1, 0), FIntPoint(0, 1), FIntPoint(-1, 0), FIntPoint(0, -1) };

	TArray<int32> StepsFrom(const FGloamLayout& Layout, const FIntPoint& From, const TSet<FIntPoint>& Shut)
	{
		TArray<int32> Out;
		Out.Init(INDEX_NONE, Layout.Width * Layout.Height);
		if (!Layout.IsOpen(From)) { return Out; }
		TArray<FIntPoint> Line;
		Line.Add(From);
		Out[From.Y * Layout.Width + From.X] = 0;
		for (int32 At = 0; At < Line.Num(); ++At)
		{
			const FIntPoint Here = Line[At];
			const int32 Steps = Out[Here.Y * Layout.Width + Here.X];
			for (const FIntPoint& Way : Four)
			{
				const FIntPoint Next = Here + Way;
				if (!Layout.IsOpen(Next) || Shut.Contains(Next) || Out[Next.Y * Layout.Width + Next.X] != INDEX_NONE) { continue; }
				Out[Next.Y * Layout.Width + Next.X] = Steps + 1;
				Line.Add(Next);
			}
		}
		return Out;
	}

	int32 OpenRound(const FGloamLayout& Layout, const FIntPoint& Cell)
	{
		int32 Out = 0;
		for (int32 X = -1; X <= 1; ++X) { for (int32 Y = -1; Y <= 1; ++Y) { Out += (X != 0 || Y != 0) && Layout.IsOpen(Cell + FIntPoint(X, Y)) ? 1 : 0; } }
		return Out;
	}

	// Leaning on just one wall, with both neighbours along it leaning as well: then nobody has to squeeze past.
	bool Leans(const FGloamLayout& Layout, const FIntPoint& Cell, FIntPoint& OutWall)
	{
		int32 Shut = 0;
		for (const FIntPoint& Way : Four) { if (!Layout.IsOpen(Cell + Way)) { ++Shut; OutWall = Way; } }
		if (Shut != 1) { return false; }
		const FIntPoint Along(OutWall.Y, OutWall.X);
		return Layout.IsOpen(Cell + Along) && Layout.IsOpen(Cell - Along) && Layout.IsOpen(Cell - OutWall)
			&& Layout.IsOpen(Cell + Along - OutWall) && Layout.IsOpen(Cell - Along - OutWall);
	}
}

// ---------------------------------------------------------------- The six

const TArray<GloamTrades::FTrade>& GloamTrades::All()
{
	static const TArray<FTrade> Table =
	{
		{ Locks,      LOCTEXT("Locks", "Locks"),           LOCTEXT("LocksLine", "Cabinets, gates and cages"),
			LOCTEXT("Locks1", "Simple locks"), LOCTEXT("Locks3", "Alarms, and cages with people in them"), LOCTEXT("Locks5", "A gun turns against its own") },
		{ Salvaging,  LOCTEXT("Salvaging", "Salvaging"),   LOCTEXT("SalvagingLine", "Wrecks, engines and fallen machines"),
			LOCTEXT("Salvaging1", "Better pieces for the forge"), LOCTEXT("Salvaging3", "You choose which piece you take"), LOCTEXT("Salvaging5", "A broken machine walks again, beside you") },
		{ Fieldcraft, LOCTEXT("Fieldcraft", "Fieldcraft"), LOCTEXT("FieldcraftLine", "Herbs, nests and tracks"),
			LOCTEXT("Fieldcraft1", "One herb more from every bed"), LOCTEXT("Fieldcraft3", "Calm a beast. The first wrong turn on a trail is forgiven"), LOCTEXT("Fieldcraft5", "Rare beasts let you come near") },
		{ Listening,  LOCTEXT("Listening", "Listening"),   LOCTEXT("ListeningLine", "Doorways, sleepers and talk"),
			LOCTEXT("Listening1", "How many wait in the next room"), LOCTEXT("Listening3", "What they guard, and one more answer in talks"), LOCTEXT("Listening5", "Whoever you have heard wakes without orders") },
		{ Bargaining, LOCTEXT("Bargaining", "Bargaining"), LOCTEXT("BargainingLine", "Traders, tolls and talk"),
			LOCTEXT("Bargaining1", "Prices 5% better"), LOCTEXT("Bargaining3", "Pay with a favor in place of filings"), LOCTEXT("Bargaining5", "Ask a foe who kneels for one thing more. Prices 15% better") },
		{ Wayfinding, LOCTEXT("Wayfinding", "Wayfinding"), LOCTEXT("WayfindingLine", "Cracks, ropes and old signs"),
			LOCTEXT("Wayfinding1", "Cracked walls show on the map"), LOCTEXT("Wayfinding3", "Short ways between rooms"), LOCTEXT("Wayfinding5", "One hatch more to choose from") },
	};
	return Table;
}

const GloamTrades::FTrade* GloamTrades::Find(FName Id) { return All().FindByPredicate([Id](const FTrade& One) { return One.Id == Id; }); }

bool GloamTrades::IsOwn(const FGloamTradesSave& Save, FName Trade) { return Save.Own.Contains(Trade); }

int32 GloamTrades::PointsOf(const FGloamTradesSave& Save, FName Trade)
{
	const int32* Quarters = Save.Learned.Find(Trade);
	return Quarters ? FMath::Max(0, *Quarters) / GloamTradesLocal::Quarter : 0;
}

int32 GloamTrades::CapOf(const FGloamTradesSave& Save, FName Trade) { return IsOwn(Save, Trade) ? TopGrade : TopOfOthers; }

int32 GloamTrades::GradeOf(const FGloamTradesSave& Save, FName Trade)
{
	const int32 Points = PointsOf(Save, Trade);
	int32 Grade = 0;
	while (Grade < CapOf(Save, Trade) && Points >= GradePoints[Grade + 1]) { ++Grade; }
	return Grade;
}

int32 GloamTrades::NextAt(const FGloamTradesSave& Save, FName Trade)
{
	const int32 Grade = GradeOf(Save, Trade);
	return Grade < CapOf(Save, Trade) ? GradePoints[Grade + 1] : 0;
}

int32 GloamTrades::Learn(FGloamTradesSave& Save, FName Trade, int32 Points)
{
	if (!Find(Trade) || Points <= 0) { return 0; }
	const int32 Before = GradeOf(Save, Trade);
	const int32 Pace = IsOwn(Save, Trade) ? 8 : Save.bQuick ? 5 : 4;
	int32& Quarters = Save.Learned.FindOrAdd(Trade);
	Quarters = FMath::Clamp(FMath::Max(0, Quarters) + Points * Pace, 0, GradePoints[TopGrade] * GloamTradesLocal::Quarter);
	if (!IsOwn(Save, Trade))
	{
		if (Save.Own.Num() < FGloamTradesSave::MostOwn && PointsOf(Save, Trade) >= GradePoints[TopOfOthers]) { Save.Own.Add(Trade); }
		// What is beyond his grade is not saved up for a day that never comes.
		else { Quarters = FMath::Min(Quarters, GradePoints[TopOfOthers] * GloamTradesLocal::Quarter); }
	}
	const int32 Now = GradeOf(Save, Trade);
	return Now > Before ? Now : 0;
}

int32 GloamTrades::LearnAside(FGloamTradesSave& Save, FName Trade, int32 FloorSeed)
{
	if (Save.AsideSeed != FloorSeed) { Save.AsideSeed = FloorSeed; Save.Aside.Empty(); }
	int32& Had = Save.Aside.FindOrAdd(Trade);
	if (Had >= MostAside) { return 0; }
	++Had;
	return Learn(Save, Trade, 1);
}

void GloamTrades::SetOwn(FGloamTradesSave& Save, FName First, FName Second, bool bQuick)
{
	Save.Own.Empty();
	Save.bQuick = bQuick;
	for (const FName One : { First, Second })
	{
		if (!Find(One) || Save.Own.Contains(One)) { continue; }
		Save.Own.Add(One);
		int32& Quarters = Save.Learned.FindOrAdd(One);
		Quarters = FMath::Max(Quarters, StartOfOwn * GloamTradesLocal::Quarter);
	}
}

bool GloamTrades::Born(FGloamTradesSave& Save, FName Origin, const TArray<FName>& Trades, bool bQuick)
{
	if (Origin.IsNone() || Save.Birth == Origin) { return false; }
	Save.Birth = Origin;
	const FName First = Trades.IsValidIndex(0) ? Trades[0] : NAME_None;
	const FName Second = Trades.IsValidIndex(1) ? Trades[1] : NAME_None;
	if (!Find(First) && !Find(Second)) { Save.bQuick = bQuick; return true; }        // from nowhere: what he has made his own stays
	const TArray<FName> Before = Save.Own;
	SetOwn(Save, First, Second, bQuick);
	constexpr int32 Third = GradePoints[TopOfOthers] * GloamTradesLocal::Quarter;
	int32 Over = 0;
	for (const FName One : Before)
	{
		int32* Quarters = Save.Own.Contains(One) ? nullptr : Save.Learned.Find(One);
		if (Quarters && *Quarters > Third) { Over += *Quarters - Third; *Quarters = Third; }
	}
	if (Over > 0)
	{
		int32& Quarters = Save.Learned.FindOrAdd(Save.Own[0]);
		Quarters = FMath::Min(Quarters + Over, GradePoints[TopGrade] * GloamTradesLocal::Quarter);
	}
	return true;
}

// ---------------------------------------------------------------- The thirty kinds

const TArray<GloamTrades::FKind>& GloamTrades::Kinds()
{
	using namespace GloamTradesLocal;
	using B = EGloamBiome;
	static const TArray<FKind> Table = []()
	{
		TArray<FKind> Out;
		auto Put = [&Out](const TCHAR* Id, FName Trade, int32 Grade, int32 Points, float Seconds, EStand Stand, const FText& Name, const FText& Verb, const FText& Gives,
			const TCHAR* Mesh, const FVector& Scale, FGloamBiomeMask Likes) -> FKind&
		{
			FKind& One = Out.AddDefaulted_GetRef();
			One.Id = FName(Id);
			One.Trade = Trade;
			One.Grade = Grade;
			One.Points = Points;
			One.Seconds = Seconds;
			One.Stand = Stand;
			One.Name = Name;
			One.Verb = Verb;
			One.Gives = Gives;
			One.Mesh = FName(Mesh);
			One.Scale = Scale;
			One.Likes = Likes;
			return One;
		};
		auto Bolt = [](FKind& One, bool bAlarm) { One.bLock = true; One.bAlarm = bAlarm; };
		const FVector Full(1.f, 1.f, 1.f);

		// Locks. All six are opened by feel.
		Bolt(Put(TEXT("TinCabinet"), Locks, 0, 1, 1.f, EStand::Wall, LOCTEXT("TinCabinet", "A tin cabinet"), LOCTEXT("TinCabinetV", "Feel for the lock"),
			LOCTEXT("TinCabinetG", "One thing in it, Etched at least"), TEXT("SM_SealedCabinet"), FVector(0.8f, 0.8f, 0.8f), In(B::DrownedHalls, B::InkArchive)), false);
		Bolt(Put(TEXT("WallSafe"), Locks, 1, 2, 1.f, EStand::Wall, LOCTEXT("WallSafe", "A safe in the wall"), LOCTEXT("WallSafeV", "Feel for the lock"),
			LOCTEXT("WallSafeG", "A lens"), TEXT("SM_SpecimenCrate"), FVector(0.6f, 0.9f, 1.1f), In(B::BoilerDeeps, B::Town, B::StarVault)), false);
		Bolt(Put(TEXT("SleepingAlarm"), Locks, 2, 2, 1.f, EStand::Wall, LOCTEXT("SleepingAlarm", "The bell of the night watch"), LOCTEXT("SleepingAlarmV", "Take its tongue out"),
			LOCTEXT("SleepingAlarmG", "Sleepers here hear half as well. A miss too many rings it"), TEXT("SM_ChoirBell"), FVector(0.45f, 0.45f, 0.45f), In(B::Town, B::FrostedPumps)), true);
		Bolt(Put(TEXT("OfficeChest"), Locks, 3, 3, 1.f, EStand::Wall, LOCTEXT("OfficeChest", "A chest of the Brass Office"), LOCTEXT("OfficeChestV", "Feel past the alarm"),
			LOCTEXT("OfficeChestG", "Two things, one Gilded at least. A miss too many wakes a group"), TEXT("SM_SeaChest"), Full, In(B::InkArchive, B::StarVault, B::BoilerDeeps)), true);
		Bolt(Put(TEXT("LockedCage"), Locks, 3, 3, 1.f, EStand::Wall, LOCTEXT("LockedCage", "A cage with somebody in it"), LOCTEXT("LockedCageV", "Open the cage"),
			LOCTEXT("LockedCageG", "He knows a hidden thing here, and pays a visit to your next camp"), TEXT("SM_Harbour_Kennel1_Gate"), Full, In(B::DrownedHalls, B::Maw)), true);
		Bolt(Put(TEXT("SentryGun"), Locks, 5, 3, 1.f, EStand::Wall, LOCTEXT("SentryGun", "A gun on a bolted foot"), LOCTEXT("SentryGunV", "Turn it round"),
			LOCTEXT("SentryGunG", "It shoots at foes, as long as you stay on this floor"), TEXT("SM_MachTurretBase"), FVector(1.3f, 1.3f, 1.3f), In(B::BoilerDeeps, B::Town)), true);

		// Salvaging.
		Put(TEXT("SplitCrate"), Salvaging, 0, 1, 1.f, EStand::Wall, LOCTEXT("SplitCrate", "A split crate"), LOCTEXT("SplitCrateV", "Look through it"),
			LOCTEXT("SplitCrateG", "Two parts of this region"), TEXT("SM_SpecimenCrate"), FVector(1.f, 1.f, 0.6f), In(B::KelpGardens, B::Maw));
		Put(TEXT("FallenPump"), Salvaging, 0, 1, 1.2f, EStand::Wall, LOCTEXT("FallenPump", "A fallen pump"), LOCTEXT("FallenPumpV", "Take it apart"),
			LOCTEXT("FallenPumpG", "Three parts of this region, or five from grade 1 on"), TEXT("SM_EngineStump"), Full, In(B::FrostedPumps, B::DrownedHalls, B::KelpGardens));
		Put(TEXT("HummingCoil"), Salvaging, 1, 2, 1.2f, EStand::Wall, LOCTEXT("HummingCoil", "A coil that still hums"), LOCTEXT("HummingCoilV", "Unwind it"),
			LOCTEXT("HummingCoilG", "Your gauge fills a quarter faster until the next hatch"), TEXT("SM_HazardCoil"), Full, In(B::BoilerDeeps, B::StarVault, B::Town));
		Put(TEXT("StoppedLoom"), Salvaging, 3, 3, 1.5f, EStand::Wall, LOCTEXT("StoppedLoom", "A loom that has stopped"), LOCTEXT("StoppedLoomV", "Open it up"),
			LOCTEXT("StoppedLoomG", "One of three pieces, and you choose"), TEXT("SM_Gears"), FVector(0.7f, 0.7f, 0.7f), In(B::Town, B::InkArchive));
		Put(TEXT("BrokenWalker"), Salvaging, 5, 3, 2.f, EStand::Wall, LOCTEXT("BrokenWalker", "A walker with a broken heart"), LOCTEXT("BrokenWalkerV", "Start it"),
			LOCTEXT("BrokenWalkerG", "It fights for you on this floor"), TEXT("SM_EngineBoiler"), FVector(0.6f, 0.6f, 0.6f), In(B::FrostedPumps, B::BoilerDeeps));

		// Fieldcraft.
		Put(TEXT("HerbBed"), Fieldcraft, 0, 1, 0.8f, EStand::Wall, LOCTEXT("HerbBed", "Herbs in the damp"), LOCTEXT("HerbBedV", "Pick them"),
			LOCTEXT("HerbBedG", "Two herbs for the kitchen"), TEXT("SM_Harbour_Plant_Fern"), FVector(1.3f, 1.3f, 1.3f), In(B::KelpGardens, B::GlassReef, B::Maw));
		Put(TEXT("FishTrap"), Fieldcraft, 0, 1, 1.f, EStand::Wall, LOCTEXT("FishTrap", "Somebody's fish trap"), LOCTEXT("FishTrapV", "Lift it"),
			LOCTEXT("FishTrapG", "Two fish for the kitchen"), TEXT("SM_Moor_Nets"), FVector(0.6f, 0.6f, 0.6f), In(B::DrownedHalls, B::KelpGardens, B::FrostedPumps));
		Put(TEXT("LeftNest"), Fieldcraft, 1, 2, 1.f, EStand::Wall, LOCTEXT("LeftNest", "A nest that was left"), LOCTEXT("LeftNestV", "Look, and leave the eggs"),
			LOCTEXT("LeftNestG", "Down and wax for the kitchen, and a tonic hidden there"), TEXT("SM_BeastNest"), FVector(0.5f, 0.5f, 0.5f), In(B::GlassReef, B::StarVault, B::Town));
		Put(TEXT("LightComb"), Fieldcraft, 2, 2, 1.2f, EStand::Wall, LOCTEXT("LightComb", "A comb that glows"), LOCTEXT("LightCombV", "Take a third of it"),
			LOCTEXT("LightCombG", "A flask that calms beasts"), TEXT("SM_GrowthCluster"), Full, In(B::Maw, B::KelpGardens));
		Put(TEXT("SnaredBeast"), Fieldcraft, 3, 3, 2.f, EStand::Free, LOCTEXT("SnaredBeast", "A beast in a snare"), LOCTEXT("SnaredBeastV", "Calm it, and cut the wire"),
			LOCTEXT("SnaredBeastG", "The sleeping beasts of this floor leave you in peace"), TEXT("SM_HazardSnare"), Full, In(B::FrostedPumps, B::DrownedHalls));

		// Listening.
		Put(TEXT("SpeakingTube"), Listening, 0, 1, 1.f, EStand::Wall, LOCTEXT("SpeakingTube", "A speaking tube"), LOCTEXT("SpeakingTubeV", "Listen"),
			LOCTEXT("SpeakingTubeG", "Shows the three fullest rooms on the map"), TEXT("SM_PostTube"), FVector(0.4f, 0.4f, 0.6f), In(B::BoilerDeeps, B::Town, B::FrostedPumps));
		Put(TEXT("HollowWall"), Listening, 0, 1, 1.f, EStand::Wall, LOCTEXT("HollowWall", "A wall that sounds hollow"), LOCTEXT("HollowWallV", "Knock and listen"),
			LOCTEXT("HollowWallG", "Marks a hidden room, or the nearest chest"), TEXT("SM_Lever"), Full, In(B::DrownedHalls, B::InkArchive));
		Put(TEXT("SleepTalker"), Listening, 1, 2, 1.5f, EStand::Wall, LOCTEXT("SleepTalker", "Somebody talks in his sleep"), LOCTEXT("SleepTalkerV", "Sit down beside him"),
			LOCTEXT("SleepTalkerG", "Marks every chest of this floor"), TEXT("SM_DivingSuit"), Full, In(B::Maw, B::DrownedHalls));
		Put(TEXT("VoiceShell"), Listening, 2, 2, 1.5f, EStand::Free, LOCTEXT("VoiceShell", "A shell that kept a voice"), LOCTEXT("VoiceShellV", "Hold it to your ear"),
			LOCTEXT("VoiceShellG", "A recipe you do not know yet"), TEXT("SM_CrabShell"), FVector(1.2f, 1.2f, 1.2f), In(B::GlassReef, B::KelpGardens));
		Put(TEXT("OrdersPipe"), Listening, 3, 3, 1.5f, EStand::Wall, LOCTEXT("OrdersPipe", "The pipe the orders come through"), LOCTEXT("OrdersPipeV", "Answer as their sergeant"),
			LOCTEXT("OrdersPipeG", "The largest sleeping group moves to a far room"), TEXT("SM_OrganPipes"), FVector(0.45f, 0.45f, 0.5f), In(B::Town, B::StarVault));

		// Bargaining.
		Put(TEXT("TollBox"), Bargaining, 0, 1, 0.8f, EStand::Wall, LOCTEXT("TollBox", "A toll box"), LOCTEXT("TollBoxV", "Pay the toll"),
			LOCTEXT("TollBoxG", "Costs filings. A fifth more luck until the next hatch"), TEXT("SM_Moor_StashChest"), FVector(0.5f, 0.5f, 0.7f), In(B::Town, B::InkArchive));
		Put(TEXT("SwapStone"), Bargaining, 0, 1, 1.f, EStand::Free, LOCTEXT("SwapStone", "The stone where things are swapped"), LOCTEXT("SwapStoneV", "Leave your plainest thing"),
			LOCTEXT("SwapStoneG", "Something else of the same grade comes for it"), TEXT("SM_Halls_Table"), FVector(0.7f, 0.7f, 0.6f), In(B::GlassReef, B::KelpGardens, B::Maw));
		Put(TEXT("LostParcel"), Bargaining, 1, 2, 0.8f, EStand::Wall, LOCTEXT("LostParcel", "A parcel with an address on it"), LOCTEXT("LostParcelV", "Pick it up"),
			LOCTEXT("LostParcelG", "Open it now, or have its owner in your debt"), TEXT("SM_SpecimenCrate"), FVector(0.4f, 0.4f, 0.4f), In(B::Town, B::FrostedPumps));
		Put(TEXT("DebtLedger"), Bargaining, 2, 2, 1.2f, EStand::Wall, LOCTEXT("DebtLedger", "A ledger nobody watches"), LOCTEXT("DebtLedgerV", "Correct an entry"),
			LOCTEXT("DebtLedgerG", "Filings, by the depth of the floor"), TEXT("SM_BookPile"), Full, In(B::InkArchive, B::Town));
		Put(TEXT("TiredGuard"), Bargaining, 3, 3, 1.5f, EStand::Wall, LOCTEXT("TiredGuard", "A guard who would rather go home"), LOCTEXT("TiredGuardV", "Offer him a favor"),
			LOCTEXT("TiredGuardG", "Costs one part of this region. A sleeping elite goes home and leaves his things"), TEXT("SM_BailiffDoor"), Full, In(B::BoilerDeeps, B::StarVault));

		// Wayfinding.
		Put(TEXT("ChalkSign"), Wayfinding, 0, 1, 0.8f, EStand::Wall, LOCTEXT("ChalkSign", "A chalk sign"), LOCTEXT("ChalkSignV", "Read it"),
			LOCTEXT("ChalkSignG", "The way to the hatch shows on the map"), TEXT("SM_ChartMark"), FVector(0.6f, 0.6f, 0.6f), In(B::DrownedHalls, B::InkArchive, B::Maw));
		Put(TEXT("SurveyStone"), Wayfinding, 0, 1, 1.2f, EStand::Free, LOCTEXT("SurveyStone", "A surveyor's stone"), LOCTEXT("SurveyStoneV", "Take a bearing"),
			LOCTEXT("SurveyStoneG", "The map for twelve cells round about"), TEXT("SM_GlobeStand"), FVector(0.6f, 0.6f, 0.6f), In(B::StarVault, B::GlassReef));
		Put(TEXT("CrackedWall"), Wayfinding, 1, 2, 1.5f, EStand::Crack, LOCTEXT("CrackedWall", "A crack with a draft in it"), LOCTEXT("CrackedWallV", "Find the loose stone"),
			LOCTEXT("CrackedWallG", "Opens the hidden room behind it"), TEXT("SM_Harbour_Plant_Cushion"), FVector(0.6f, 0.6f, 0.6f), In(B::DrownedHalls, B::FrostedPumps));
		Put(TEXT("OldRope"), Wayfinding, 3, 3, 1.5f, EStand::Rope, LOCTEXT("OldRope", "An old rope into the dark"), LOCTEXT("OldRopeV", "Make it fast"),
			LOCTEXT("OldRopeG", "A short way between two rooms, there and back"), TEXT("SM_DiverRope"), FVector(1.5f, 1.5f, 1.5f), In(B::KelpGardens, B::StarVault, B::Maw));
		return Out;
	}();
	return Table;
}

const GloamTrades::FKind* GloamTrades::FindKind(FName Id) { return Kinds().FindByPredicate([Id](const FKind& One) { return One.Id == Id; }); }
bool GloamTrades::MayWork(const FGloamTradesSave& Save, const FKind& Kind) { return GradeOf(Save, Kind.Trade) >= Kind.Grade; }

// ---------------------------------------------------------------- Which ones

int32 GloamTrades::HowMany(const FGround& Ground)
{
	if (Ground.bBoss) { return 1; }
	const float Roll = GloamTradesLocal::Dice(static_cast<uint32>(Ground.Seed), GloamTradesLocal::DealDice, 1u).FRand();
	return Roll < 0.1f ? 2 : Roll < 0.35f ? 3 : 4;
}

TArray<FName> GloamTrades::Deal(const FGround& Ground, const FGloamTradesSave& Save)
{
	using namespace GloamTradesLocal;
	struct FCard { const FKind* Kind = nullptr; float Weight = 0.f; bool bNow = false; };
	TArray<FCard> Cards;
	for (const FKind& Kind : Kinds())
	{
		if ((Kind.Stand == EStand::Crack && !Ground.bSecret) || (Kind.Stand == EStand::Rope && !Ground.bWide)) { continue; }
		const int32 Grade = GradeOf(Save, Kind.Trade);
		// What he can never do is not shown, and what lies more than two grades ahead would only be noise.
		if (Kind.Grade > CapOf(Save, Kind.Trade) || Kind.Grade > Grade + 2) { continue; }
		FCard Card;
		Card.Kind = &Kind;
		Card.bNow = Kind.Grade <= Grade;
		const float Roll = Dice(static_cast<uint32>(Ground.Seed), DealDice, WordOf(Kind.Id)).FRand();
		Card.Weight = Roll * ((Kind.Likes & GloamAtlas::Mask(static_cast<EGloamBiome>(FMath::Clamp(Ground.Biome, 0, GloamCount<EGloamBiome>() - 1)))) != 0 ? 1.4f : 1.f);
		if (IsOwn(Save, Kind.Trade)) { Card.Weight += 0.12f; }
		// The newer, the further back. Sixteen kinds ago weighs nothing any more.
		int32 Ago = INDEX_NONE;
		for (int32 Back = 0; Back < Save.Lately.Num(); ++Back) { if (Save.Lately.Last(Back) == Kind.Id) { Ago = Back; break; } }
		if (Ago != INDEX_NONE && Ago < 16) { Card.Weight -= 2.f * (1.f - Ago / 16.f); }
		Cards.Add(Card);
	}
	Cards.StableSort([](const FCard& A, const FCard& B) { return A.Weight > B.Weight; });

	const int32 Wanted = HowMany(Ground);
	TArray<FName> Out;
	TMap<FName, int32> OfTrade;
	int32 Later = 0;
	// Twice: first by the rules, then whatever is left, so that a floor is never short.
	for (int32 Round = 0; Round < 2 && Out.Num() < Wanted; ++Round)
	{
		for (const FCard& Card : Cards)
		{
			if (Out.Num() >= Wanted) { break; }
			if (Out.Contains(Card.Kind->Id)) { continue; }
			const int32 Same = OfTrade.FindRef(Card.Kind->Trade);
			// One thing a floor may be a promise. Ground.bBoss has a single place, and that one works.
			if (!Card.bNow && (Later > 0 || Ground.bBoss)) { continue; }
			if (Round == 0 && Same >= (Wanted > 2 ? 2 : 1)) { continue; }
			Out.Add(Card.Kind->Id);
			OfTrade.FindOrAdd(Card.Kind->Trade) = Same + 1;
			Later += Card.bNow ? 0 : 1;
		}
	}
	return Out;
}

bool GloamTrades::Arrive(FGloamTradesSave& Save, const FGround& Ground)
{
	if (Save.PlaceSeed == Ground.Seed && Save.Places.Num() > 0) { return false; }
	const TArray<FName> Now = Deal(Ground, Save);
	Save.PlaceSeed = Ground.Seed;
	Save.Places = Now;
	Save.Worked = 0;
	for (const FName One : Now) { Save.Lately.Add(One); }
	while (Save.Lately.Num() > FGloamTradesSave::MostLately) { Save.Lately.RemoveAt(0); }
	return true;
}

// ---------------------------------------------------------------- Where they stand

bool GloamTrades::HasFarRooms(const FGloamLayout& Layout, const TSet<FIntPoint>& Locked)
{
	const TArray<int32> Steps = GloamTradesLocal::StepsFrom(Layout, Layout.Start, Locked);
	for (const FGloamRoom& Room : Layout.Rooms)
	{
		if (Layout.InGrid(Room.Centre) && Steps[Room.Centre.Y * Layout.Width + Room.Centre.X] >= GloamTradesLocal::FarSteps + 6) { return true; }
	}
	return false;
}

TArray<GloamTrades::FSpot> GloamTrades::Lay(const FGloamLayout& Layout, const TArray<FName>& Which, int32 Seed, const TSet<FIntPoint>& Avoid, const TSet<FIntPoint>& Locked)
{
	using namespace GloamTradesLocal;
	TArray<FSpot> Out;
	// Everything a floor has already, with the cells round it: nobody should press for one thing and get another.
	TSet<FIntPoint> Taken = Avoid;
	auto Ring = [&Taken](const FIntPoint& Cell, int32 By) { for (int32 X = -By; X <= By; ++X) { for (int32 Y = -By; Y <= By; ++Y) { Taken.Add(Cell + FIntPoint(X, Y)); } } };
	Ring(Layout.Start, 2);
	Ring(Layout.Exit, 2);
	if (Layout.EventCell.X >= 0) { Ring(Layout.EventCell, 2); }
	if (Layout.ShrineCell.X >= 0) { Ring(Layout.ShrineCell, 1); }
	for (const FIntPoint& Cell : Layout.LampCells) { Ring(Cell, 1); }
	for (const FIntPoint& Cell : Layout.ChestCells) { Ring(Cell, 1); }
	for (const FIntPoint& Cell : Layout.HazardCells) { Ring(Cell, 1); }

	struct FPlace { FIntPoint Cell; FIntPoint Wall; int32 Room = 0; float Roll = 0.f; bool bFree = false; };
	TArray<FPlace> Places;
	FRandomStream Rng = Dice(static_cast<uint32>(Seed), LayDice, 0u);
	for (int32 Index = 0; Index < Layout.Rooms.Num(); ++Index)
	{
		const FGloamRoom& Room = Layout.Rooms[Index];
		const bool bArena = Layout.BossCell.X >= 0 && Room.Cells.Contains(Layout.BossCell);
		for (const FIntPoint& Cell : Room.Cells)
		{
			const float Roll = Rng.FRand();             // always drawn: what others take away does not move the rest
			if (Taken.Contains(Cell) || bArena || Layout.At(Cell) != EGloamCell::Room) { continue; }
			FPlace One;
			One.Cell = Cell;
			One.Room = Index;
			One.Roll = Roll;
			One.bFree = OpenRound(Layout, Cell) == 8 && Cell != Room.Centre;
			if (!One.bFree && !Leans(Layout, Cell, One.Wall)) { continue; }
			Places.Add(One);
		}
	}
	Places.StableSort([](const FPlace& A, const FPlace& B) { return A.Roll > B.Roll; });

	TArray<FIntPoint> Used;
	TArray<int32> Rooms;
	auto IsNear = [&Used](const FIntPoint& Cell) { return Used.ContainsByPredicate([&Cell](const FIntPoint& One) { return FMath::Abs(One.X - Cell.X) + FMath::Abs(One.Y - Cell.Y) < Apart; }); };
	auto Pick = [&](bool bFree, bool bNewRoom, const TArray<int32>* Steps, bool bOpenOnly) -> const FPlace*
	{
		for (const FPlace& One : Places)
		{
			if (One.bFree != bFree || IsNear(One.Cell) || (bNewRoom && Rooms.Contains(One.Room)) || (bOpenOnly && Locked.Contains(One.Cell))) { continue; }
			if (Steps && (*Steps)[One.Cell.Y * Layout.Width + One.Cell.X] < FarSteps) { continue; }
			return &One;
		}
		return nullptr;
	};
	auto Take = [&](const FPlace& One) { Used.Add(One.Cell); Rooms.Add(One.Room); };

	for (int32 Index = 0; Index < Which.Num(); ++Index)
	{
		FSpot Spot;
		Spot.Kind = Which[Index];
		const FKind* Kind = FindKind(Which[Index]);
		if (Kind && Kind->Stand == EStand::Crack)
		{
			for (int32 Nook = 0; Nook < Layout.Secrets.Num(); ++Nook)
			{
				const FIntPoint Door = Layout.Secrets[Nook].Door;
				if (!Layout.Secrets[Nook].IsValid() || !Layout.IsOpen(Door) || Avoid.Contains(Door) || IsNear(Door)) { continue; }
				Spot.Cell = Door;
				Spot.Wall = Layout.Secrets[Nook].Throat - Door;
				Spot.Secret = Nook;
				Used.Add(Door);
				break;
			}
		}
		else if (Kind)
		{
			const bool bFree = Kind->Stand == EStand::Free;
			const bool bRope = Kind->Stand == EStand::Rope;
			const FPlace* First = Pick(bFree, true, nullptr, bRope);
			if (!First) { First = Pick(bFree, false, nullptr, bRope); }
			if (!First && bFree) { First = Pick(false, false, nullptr, false); }        // narrow floors have no open middle
			if (First && bRope)
			{
				const TArray<int32> Steps = StepsFrom(Layout, First->Cell, Locked);
				const FPlace* Far = Pick(false, true, &Steps, true);
				if (Far) { Spot.Other = Far->Cell; Spot.OtherWall = Far->Wall; Take(*Far); }
				else { First = nullptr; }
			}
			if (First) { Spot.Cell = First->Cell; Spot.Wall = First->Wall; Take(*First); }
		}
		Out.Add(Spot);
	}
	return Out;
}

// ---------------------------------------------------------------- Elsewhere

float GloamTrades::PriceShare(const FGloamTradesSave& Save)
{
	static constexpr float Share[TopGrade + 1] = { 1.f, 0.95f, 0.93f, 0.90f, 0.88f, 0.85f };
	return Share[GradeOf(Save, Bargaining)];
}

int32 GloamTrades::MoreHatches(const FGloamTradesSave& Save) { return GradeOf(Save, Wayfinding) >= 5 ? 1 : 0; }
int32 GloamTrades::MoreAnswers(const FGloamTradesSave& Save) { return GradeOf(Save, Listening) >= 3 ? 1 : 0; }
bool GloamTrades::SeesCracks(const FGloamTradesSave& Save) { return GradeOf(Save, Wayfinding) >= 1; }

// ---------------------------------------------------------------- Repair

void FGloamTradesSave::Repair()
{
	auto Bound = [](TMap<FName, int32>& Map, int32 Most)
	{
		TArray<FName> Bad;
		for (auto& Each : Map)
		{
			Each.Value = FMath::Clamp(Each.Value, 0, Most);
			if (Each.Key.IsNone()) { Bad.Add(Each.Key); }
		}
		for (const FName One : Bad) { Map.Remove(One); }
	};
	auto Newest = [](TArray<FName>& List, int32 Most)
	{
		List.RemoveAll([](const FName& One) { return One.IsNone(); });
		while (List.Num() > Most) { List.RemoveAt(0); }
	};
	auto Once = [](TArray<FName>& List)
	{
		TArray<FName> Clean;
		for (const FName One : List) { if (!One.IsNone()) { Clean.AddUnique(One); } }
		List = Clean;
	};
	Bound(Learned, GloamTrades::GradePoints[GloamTrades::TopGrade] * GloamTradesLocal::Quarter);
	Once(Own);
	while (Own.Num() > MostOwn) { Own.RemoveAt(Own.Num() - 1); }
	Newest(Places, MostPlaces);
	if (Places.Num() == 0) { PlaceSeed = 0; Worked = 0; }
	Worked &= (1 << MostPlaces) - 1;
	Newest(Lately, MostLately);
	Bound(Aside, GloamTrades::MostAside);
	CampStretch = FMath::Max(0, CampStretch);
	Once(CampActs);
	Newest(Nights, MostNights);
	WatchedFloor = FMath::Max(0, WatchedFloor);
	Friends = FMath::Clamp(Friends, 0, 9);
	Bound(Larder, MostOfAKind);
	Once(Dishes);
	Once(Failed);
	Newest(Failed, MostFailed);
	DishSpent = Dish.IsNone() ? 0 : FMath::Clamp(DishSpent, 0, 99);
	while (Flasks.Num() > MostFlasks) { Flasks.RemoveAt(Flasks.Num() - 1); }
	Flasks.RemoveAll([](const FName& One) { return One.IsNone(); });
	TrailStep = FMath::Clamp(TrailStep, 0, 16);
	TrailWrong = FMath::Clamp(TrailWrong, 0, 9);
	for (auto& Each : Beasts) { Each.Value &= 15; }
	Bound(Beasts, 15);
	Bound(Hides, 999);
	Newest(LastBeasts, 6);
}

#undef LOCTEXT_NAMESPACE
