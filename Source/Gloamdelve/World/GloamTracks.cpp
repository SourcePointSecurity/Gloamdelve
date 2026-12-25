#include "GloamTracks.h"

#include "Foes/GloamCompanyKeeper.h"

#include "Gloamdelve.h"
#include "GloamDoors.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Hero/GloamTradeHands.h"
#include "Rules/GloamKitchen.h"
#include "Rules/GloamTrades.h"
#include "World/GloamDailyDive.h"
#include "World/GloamForgeFinds.h"
#include "World/GloamTradePlaces.h"
#include "World/GloamTradesHand.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

// With the floor menu of 5-A2 the menu says which floor has a trail: never more than three extras come together then.
#if __has_include("World/GloamHatches.h")
#include "World/GloamHatches.h"
#include "Rules/GloamFloorMenu.h"
#include "Rules/GloamWays.h"
#define GLOAM_TRACKS_MENU 1
#else
#define GLOAM_TRACKS_MENU 0
#endif

#define LOCTEXT_NAMESPACE "GloamTracks"

namespace GloamTracksLocal
{
	constexpr double SignSide = 105.0;                  // from the mark to each of its two signs
	constexpr float FrightAt = 0.7f;                    // seconds of haste near it
	constexpr double FrightReach = 620.0;
	constexpr double RaiseReach = 2300.0;               // it stands there before he can see the place

	struct FPlanned { TWeakObjectPtr<const UWorld> World; int32 Seed = 0; GloamTrails::FTrail Trail; };
	FPlanned Waiting;
	bool bWanted = false;
	FName WantedBeast;

	// Which of the four prints goes with the words of a sign, signs in the order of GloamTrails::Beasts(). Both ways of a fork show the same one.
	const TCHAR* PrintOf(FName Beast, int32 Sign)
	{
		static const TCHAR* const Prints[] = { TEXT("SM_Track_Print_Steps"), TEXT("SM_Track_Print_Scrape"), TEXT("SM_Track_Print_Shed"), TEXT("SM_Track_Print_Left") };
		struct FRow { const TCHAR* Beast; int32 Of[4]; };
		static const FRow Rows[] =
		{
			{ TEXT("TallowHart"), { 3, 1, 0, 3 } }, { TEXT("PaperAdder"), { 1, 1, 1, 2 } }, { TEXT("BellBackCrab"), { 1, 0, 0, 1 } }, { TEXT("ThreadOwl"), { 2, 3, 2, 2 } },
			{ TEXT("SaltHound"), { 0, 0, 0, 3 } }, { TEXT("CandleMoth"), { 2, 2, 2, 2 } }, { TEXT("FerryEel"), { 1, 3, 1, 3 } }, { TEXT("RimeHeron"), { 0, 0, 0, 3 } },
			{ TEXT("Rattlefoot"), { 0, 3, 0, 3 } }, { TEXT("MileRay"), { 3, 3, 3, 3 } }
		};
		for (const FRow& Row : Rows) { if (Beast == FName(Row.Beast)) { return Prints[Row.Of[FMath::Clamp(Sign, 0, 3)]]; } }
		return Prints[0];
	}

	GloamTrails::FFacts FactsOf(const FGloamFloorInfo& Info)
	{
		GloamTrails::FFacts Out;
		Out.Biome = GloamIndex(Info.Biome);
		Out.Floor = Info.Floor;
		Out.bDark = Info.HasOmen(EGloamOmen::LongNight);
		Out.bFlooded = Info.HasOmen(EGloamOmen::FloodedFloor);
		Out.bCrowded = Info.HasOmen(EGloamOmen::Swarming);
		return Out;
	}

	bool IsDue(const UGloamHero& Hero, const FGloamFloorInfo& Info)
	{
#if GLOAM_TRACKS_MENU
		return GloamHatches::MenuOf(Hero.Data(), Info.Floor, Info.Seed).Has(TEXT("Trail"));
#else
		return GloamTrails::IsDue(Hero.Data().HeroSeed, Info.Floor, Info.bBossFloor);
#endif
	}
}

AGloamTracks* AGloamTracks::Find(const UObject* WorldContext) { return GloamFindOne<AGloamTracks>(WorldContext); }
void AGloamTracks::Want(FName InBeast) { GloamTracksLocal::bWanted = true; GloamTracksLocal::WantedBeast = InBeast; }

// The menu brings a trail only when somebody asks, and it has to be asked before the wing, the side delve and the machine read it: then
// all of them together are never more than three.
void AGloamTracks::Ask(const AGloamGameMode& InMode, UGloamHero& Hero, int32 Floor)
{
#if GLOAM_TRACKS_MENU
	static const bool bOpen = []() { GloamFloorMenu::Open(TEXT("Trail")); return true; }();
	// Whoever asks before the row begins only waits in the list, and then nearly every hero would meet one on the same floor.
	const GloamFloorMenu::FRow* Row = GloamFloorMenu::Find(TEXT("Trail"));
	if (!Row || Floor < Row->FromFloor) { return; }
	const UGloamGameInstance* Game = UGloamGameInstance::Get(&InMode);
	const UGloamDailyDive* Daily = UGloamDailyDive::Get(&InMode);
	if (!bOpen || !Game || Game->IsLent() || (Daily && Daily->IsOn()) || !GloamTrails::IsDue(Hero.Data().HeroSeed, Floor, Floor % 5 == 0)) { return; }
	Hero.Change([](FGloamHeroSave& Data) { return GloamWays::Ask(Data.Ways, TEXT("Trail")); });
#endif
}

void AGloamTracks::Plan(AGloamGameMode& InMode)
{
	using namespace GloamTracksLocal;
	Waiting = FPlanned();
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&InMode);
	const FGloamFloorInfo& Info = InMode.GetFloorInfo();
	if (!Hero || Info.bBossFloor || !FGloamTradesHand::HasPlace(InMode)) { return; }
	const bool bAsked = bWanted;
	const FName Asked = WantedBeast;
	bWanted = false;
	// A floor on which a trail was begun keeps it, whatever is due today.
	const bool bBegun = FGloamTradesHand::Of(*Hero).TrailSeed == Info.Seed;
	if (!IsDue(*Hero, Info) && !bAsked && !bBegun) { return; }
	const int32 Seed = static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x7AC5u));
	const FName Kind = bAsked && GloamTrails::Find(Asked) ? Asked : GloamTrails::Pick(FactsOf(Info), Seed, FGloamTradesHand::Of(*Hero));
	TSet<FIntPoint> Avoid;
	const FGloamLayout& Floor = FGloamExtrasHand::Layout(InMode);
	if (const AGloamDoors* Doors = AGloamDoors::Find(&InMode))
	{
		const FGloamExtras& Extras = Doors->GetPlan();
		for (const FIntPoint& Cell : Extras.Keep) { Avoid.Add(Cell); }
		if (Extras.Wing.IsValid()) { for (const int32 Room : Extras.Wing.Rooms) { if (Floor.Rooms.IsValidIndex(Room)) { Avoid.Append(Floor.Rooms[Room].Cells); } } }
	}
	for (const FIntPoint& Cell : AGloamTradePlaces::Planned(InMode)) { Avoid.Add(Cell); }
	if (Info.EventCell.X >= 0) { Avoid.Add(Info.EventCell); }
	FGloamTradesHand::Barred(InMode, Avoid);
	Waiting.Trail = GloamTrails::Lay(Floor, Kind, Seed, Avoid);
	if (!Waiting.Trail.IsValid()) { UE_LOG(LogGloam, Log, TEXT("Tracks: no room for a trail on floor %d"), Info.Floor); return; }
	Waiting.World = InMode.GetWorld();
	Waiting.Seed = Info.Seed;
	TArray<FIntPoint> Cells;
	for (const GloamTrails::FFork& One : Waiting.Trail.Marks) { Cells.Add(One.Mark); }
	Cells.Add(Waiting.Trail.Den);
	FGloamTradesHand::KeepFree(InMode, Cells);
	const int32 FloorSeed = Info.Seed;
	Hero->Change([FloorSeed](FGloamHeroSave& Data) { GloamTrails::Begin(Data.Trades, FloorSeed); return true; });
}

void AGloamTracks::Arrive(AGloamGameMode& InMode)
{
	using namespace GloamTracksLocal;
	const UWorld* Now = InMode.GetWorld();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&InMode);
	if (Waiting.World.Get() != Now || Waiting.Seed != InMode.GetFloorInfo().Seed || !Waiting.Trail.IsValid() || !Hero || FGloamTradesHand::Of(*Hero).bTrailDone) { return; }
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamTracks* Me = InMode.GetWorld()->SpawnActor<AGloamTracks>(AGloamTracks::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return; }
	Me->Mode = &InMode;
	Me->Trail = Waiting.Trail;
	Me->Beast = GloamTrails::Find(Waiting.Trail.Beast);
	Waiting = FPlanned();
	Me->bOver = !Me->Beast;
}

FVector AGloamTracks::MarkAt(int32 Index) const { return Mode->GetFloorInfo().CellToWorld(Trail.Marks[Index].Mark); }

FVector AGloamTracks::Here() const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Mode) { return FVector::ZeroVector; }
	const int32 Step = FGloamTradesHand::Of(*Hero).TrailStep;
	return Trail.Marks.IsValidIndex(Step) ? MarkAt(Step) : Mode->GetFloorInfo().CellToWorld(Trail.Den);
}

// ---------------------------------------------------------------- The marks

void AGloamTracks::Clear()
{
	for (const TWeakObjectPtr<AGloamUsable>& One : Signs) { if (AGloamUsable* Thing = One.Get()) { Thing->SetReady(false); Thing->Destroy(); } }
	Signs.Reset();
	for (USceneComponent* One : Shown) { if (One) { One->SetVisibility(false, true); } }
	Shown.Reset();
}

void AGloamTracks::ShowStep()
{
	using namespace GloamTracksLocal;
	Clear();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Beast || bOver) { return; }
	const int32 Step = FGloamTradesHand::Of(*Hero).TrailStep;
	if (!Trail.Marks.IsValidIndex(Step)) { return; }     // the den: the beast itself is the sign
	const GloamTrails::FFork& Fork = Trail.Marks[Step];
	const GloamTrails::FSign& Sign = Beast->Signs[FMath::Clamp(Fork.Sign, 0, 3)];
	const FVector Middle = MarkAt(Step);
	// Left and right as the camera sees them, so that the two are always easy to tell apart.
	const double Yaw = FMath::DegreesToRadians(double(GloamConst::CameraYaw));
	const FVector Side(-FMath::Sin(Yaw), FMath::Cos(Yaw), 0.0);
	const FVector Onward = Trail.Marks.IsValidIndex(Step + 1) ? MarkAt(Step + 1) : Mode->GetFloorInfo().CellToWorld(Trail.Den);
	for (int32 Which = 0; Which < 2; ++Which)
	{
		const bool bRight = (Which == 0) == Fork.bRightFirst;
		const FVector At = Mode->ClampToFloor(Middle, Middle + Side * (Which == 0 ? -SignSide : SignSide));
		const FVector Leads = bRight ? Onward : Mode->GetFloorInfo().CellToWorld(Fork.Wrong);      // each points where its own way goes
		Shown.Add(Put(PrintOf(Beast->Id, Fork.Sign), At + FVector(0.0, 0.0, 0.6), static_cast<float>((Leads - At).Rotation().Yaw)));
		AGloamUsable* Thing = MakeHandle(At, bRight ? Sign.Right : Sign.Wrong, 118.f);
		Signs.Add(Thing);
		if (!Thing) { continue; }
		Thing->SetLight(Beast->Colour, 8.f, 260.f);
		Thing->OnUsed.BindUObject(this, &AGloamTracks::OnSign, bRight);
	}
}

void AGloamTracks::OnSign(AGloamUsable* Thing, AGloamWizard* Wizard, bool bRight) { Choose(bRight); }

void AGloamTracks::Choose(bool bRight)
{
	using GloamTrails::EStep;
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Beast || bOver) { return; }
	if (!Trail.Marks.IsValidIndex(FGloamTradesHand::Of(*Hero).TrailStep)) { return; }
	const bool bForgiven = GloamTrades::GradeOf(FGloamTradesHand::Of(*Hero), GloamTrades::Fieldcraft) >= 3;
	const FVector At = Here();
	EStep Said = EStep::Lost;
	Hero->Change([&](FGloamHeroSave& Data) { Said = GloamTrails::Choose(Data.Trades, Trail, bRight, bForgiven); return true; });
	UGloamFx* Fx = GetFx();
	const int32 Left = GloamTrails::MarksLeft(FGloamTradesHand::Of(*Hero), Trail);
	UGloamCompanyKeeper::Notice(this, TEXT("Floor.Trail"));
	switch (Said)
	{
	case EStep::On:
		Tell(FText::Format(LOCTEXT("On", "It goes on. {0} {0}|plural(one=mark,other=marks) left; the next is on your map"), Left), Beast->Colour);
		if (Fx) { Fx->Cue(EGloamCue::PageRustle, At); Fx->Motes(EGloamMote::Glint, At, (Here() - At).GetSafeNormal2D(), 24, 420.f, 0.25f, 1.f, Beast->Colour); }
		break;
	case EStep::Wrong:
		Tell(LOCTEXT("Wrong", "Nothing, after a few steps. You have to take the trail up one mark further back"));
		if (Fx) { Fx->Cue(EGloamCue::Denied, At); }
		break;
	case EStep::Forgiven:
		Tell(LOCTEXT("Forgiven", "Three steps, and you know that it is wrong. You look again"));
		break;
	case EStep::Lost:
		bOver = true;
		Tell(LOCTEXT("Lost", "The trail is cold. It has heard you"));
		if (Fx) { Fx->Cue(EGloamCue::Denied, At); }
		break;
	case EStep::Den:
		Tell(FText::Format(LOCTEXT("Den", "{0} is close. Come slowly and stand beside it, or strike"), Beast->Name), Beast->Colour);
		if (Fx) { Fx->Cue(EGloamCue::MarkSet, At); }
		break;
	}
	ShowStep();
}

// ---------------------------------------------------------------- The beast

void AGloamTracks::RaiseBeast()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	FVector Spot;
	if (!Hero || !FGloamExtrasHand::Flow(*Mode).FindFreeNear(Mode->GetFloorInfo().CellToWorld(Trail.Den), 60.f, Spot)) { bOver = true; return; }
	// A kept floor brings it back with the others: then it is there already, and there is only one of it.
	const float Full = GloamRules::Foe(Beast->Body).Health * GloamRules::FoeHealthScale(Mode->GetFloorInfo().Floor) * Beast->Health;
	AGloamFoe* Foe = nullptr;
	for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode->GetFoes())
	{
		AGloamFoe* One = Entry.Get();
		if (One && One->IsUp() && !One->IsElite() && !One->IsBoss() && One->GetKind() == Beast->Body && One->GetMaxHealth() > Full * 0.8f) { Foe = One; break; }
	}
	if (!Foe)
	{
		FGloamFoeSpawn Spawn;
		Spawn.Kind = Beast->Body;
		Spawn.Floor = Mode->GetFloorInfo().Floor;
		Spawn.Location = Spot;
		Spawn.HealthScale = Beast->Health;
		Spawn.DamageScale = 1.15f;
		Foe = FGloamTradesHand::Beast(*Mode, Spawn);
	}
	if (!Foe) { bOver = true; return; }
	Body = Foe;
	Foe->OnFallen.AddUObject(this, &AGloamTracks::OnBeastFell);
	UGloamTradeHands* Hands = UGloamTradeHands::Get(this);
	if (Hands && !Foe->IsAwake()) { Hands->Calm(*Foe, 0.f); }        // it does not mind him until he hurts or frightens it
	Foe->ShowGlow(Beast->Colour, 0.5f);
	const FName Id = Beast->Id;
	Hero->Change([Id](FGloamHeroSave& Data) { GloamTrails::Met(Data.Trades, Id, GloamTrails::Seen); return true; });
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Banner(Beast->Name, Beast->Habit); }
}

void AGloamTracks::OnBeastFell(AGloamCreature* Who, AActor* Causer)
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (bOver || !Hero || !Who) { return; }
	bOver = true;
	const FName Id = Beast->Id;
	const int32 Seed = static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0xB0E5u));
	const TArray<FName> Food = GloamKitchen::Found(GloamKitchen::ESort::Beast, GloamIndex(Mode->GetFloorInfo().Biome), Seed, 2);
	Hero->Change([Id, &Food](FGloamHeroSave& Data)
	{
		GloamTrails::Met(Data.Trades, Id, GloamTrails::Hunted);
		for (const FName One : Food) { GloamKitchen::Put(Data.Trades, One, 1); }
		Data.Trades.bTrailDone = true;
		return true;
	});
	FGloamTradesHand::Learn(*Mode, GloamTrades::Fieldcraft, GloamTrails::Learns, false);
	Tell(FText::Format(LOCTEXT("Hunted", "Two pieces of {0}, and meat for the pot"), Beast->Hide), Beast->Colour);
	const FVector At = Who->GetActorLocation();
	FGloamExtrasHand::DropLoot(*Mode, FVector(At.X, At.Y, 0.0), 1, 0.2f, EGloamRarity::Gilded);
	GloamForgeFinds::WayDone(this, EGloamStoryWay::Den, Seed, FVector(At.X, At.Y, 0.0));
}

void AGloamTracks::Calmed()
{
	UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	AGloamFoe* Foe = Body.Get();
	if (bOver || !Hero || !Foe) { return; }
	bOver = true;
	GoneIn = 2.6f;
	Foe->OnFallen.RemoveAll(this);
	const FName Id = Beast->Id;
	Hero->Change([Id](FGloamHeroSave& Data) { GloamTrails::Met(Data.Trades, Id, GloamTrails::Calmed); Data.Trades.bTrailDone = true; return true; });
	FGloamTradesHand::Learn(*Mode, GloamTrades::Fieldcraft, GloamTrails::Learns * 2, false);
	// It leaves what it sheds, and a lens it had among its bedding: the hide is thinner, the bed is richer.
	const FVector At(Foe->GetActorLocation().X, Foe->GetActorLocation().Y, 0.0);
	FGloamTradesHand::Lens(*Mode, At, 0.2f);
	GloamForgeFinds::WayDone(this, EGloamStoryWay::Den, static_cast<int32>(HashCombine(static_cast<uint32>(Mode->GetFloorInfo().Seed), 0xB0E5u)), At);
	Tell(FText::Format(LOCTEXT("Calmed", "It leans on you for a moment. One piece of {0} stays in your hand"), Beast->Hide), Beast->Colour);
	UGloamCompanyKeeper::LeaveYoung(this, Beast->Id, Beast->Body, At);       // or take a young one: 6-B3
	if (UGloamFx* Fx = GetFx()) { Fx->CueUi(EGloamCue::MasteryGained); Fx->Ring(At, 300.f, 0.6f, EGloamElement::Force); Fx->Motes(EGloamMote::Star, At, FVector::UpVector, 40, 260.f, 0.8f, 1.8f, Beast->Colour); }
}

float AGloamTracks::CalmShare() const { return bOver ? 0.f : FMath::Clamp(StoodFor / GloamTrails::CalmSeconds, 0.f, 1.f); }

bool AGloamTracks::Describe(const AGloamWizard& Wizard, FText& OutName, FText& OutGives, FText& OutNeeds, FLinearColor& OutColour) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Beast || bOver) { return false; }
	const int32 Step = FGloamTradesHand::Of(*Hero).TrailStep;
	if (!Trail.Marks.IsValidIndex(Step) || FVector::DistSquared2D(Wizard.GetActorLocation(), MarkAt(Step)) > FMath::Square(300.0)) { return false; }
	OutName = Step == 0 ? FText::Format(LOCTEXT("Tracks", "Tracks of {0}"), Beast->Name) : Beast->Name;
	OutGives = Beast->Habit;
	OutNeeds = FText::Format(LOCTEXT("Left", "Which way? {0} {0}|plural(one=mark,other=marks) left"), GloamTrails::MarksLeft(FGloamTradesHand::Of(*Hero), Trail));
	OutColour = Beast->Colour;
	return true;
}

void AGloamTracks::AddMarks(TArray<FVector>& Out) const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Hero || !Beast || bOver || !Mode) { return; }
	// The first mark has to be found; with Fieldcraft he knows where to look.
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Hero);
	if (Save.TrailStep > 0 || Save.TrailWrong > 0 || GloamTrades::GradeOf(Save, GloamTrades::Fieldcraft) >= 1) { Out.Add(Here()); }
}

void AGloamTracks::Tick(float DeltaTime)
{
	using namespace GloamTracksLocal;
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady() || FGloamExtrasHand::IsReopening(*Mode)) { return; }
	if (GoneIn > 0.f && (GoneIn -= DeltaTime) <= 0.f)
	{
		if (AGloamFoe* Foe = Body.Get(); Foe && Foe->IsUp())
		{
			if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Dust, Foe->GetActorLocation(), FVector::UpVector, 26, 220.f, 1.f, 2.f, Beast->Colour); }
			Foe->Destroy();
		}
	}
	if (bOver) { if (Signs.Num() > 0) { Clear(); } return; }
	if (!bStarted) { bStarted = true; ShowStep(); }
	const AGloamWizard* Wizard = GetHero();
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(this);
	if (!Wizard || !Hero) { return; }
	const FVector Me = Wizard->GetActorLocation();
	const bool bDen = !Trail.Marks.IsValidIndex(FGloamTradesHand::Of(*Hero).TrailStep);

	MoteClock -= DeltaTime;
	if (!bDen && MoteClock <= 0.f)
	{
		MoteClock = 0.5f;
		if (FVector::DistSquared2D(Me, Here()) < FMath::Square(1800.0)) { if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Glint, Here(), FVector::UpVector, 2, 60.f, 0.6f, 0.8f, Beast->Colour); } }
	}
	if (!bDen) { return; }
	AGloamFoe* Foe = Body.Get();
	if (!Foe)
	{
		if (FVector::DistSquared2D(Me, Here()) < FMath::Square(RaiseReach)) { RaiseBeast(); }
		return;
	}
	if (!Foe->IsUp() || Foe->IsAwake()) { StoodFor = 0.f; return; }
	const double Far = FVector::Dist2D(Me, Foe->GetActorLocation()) - Foe->GetSimpleCollisionRadius();
	const double Speed = Wizard->GetVelocity().Size2D();
	const bool bTrusts = GloamTrades::GradeOf(FGloamTradesHand::Of(*Hero), GloamTrades::Fieldcraft) >= 5;
	// A little stick is slow enough; with keys he comes a few steps at a time.
	Fright = Far < FrightReach && Speed > GloamTrails::Startles && !bTrusts ? Fright + DeltaTime : FMath::Max(0.f, Fright - DeltaTime * 1.5f);
	if (Fright > FrightAt)
	{
		Fright = StoodFor = 0.f;
		if (UGloamTradeHands* Hands = UGloamTradeHands::Get(this)) { Hands->Rouse(*Foe); }
		Tell(LOCTEXT("Startled", "Too fast. It has seen you, and it does not run"), FLinearColor(1.f, 0.4f, 0.3f));
		return;
	}
	const bool bStands = Far < GloamTrails::CalmReach && Speed < 40.0;
	StoodFor = bStands ? StoodFor + DeltaTime : FMath::Max(0.f, StoodFor - DeltaTime * 2.f);
	if (StoodFor >= GloamTrails::CalmSeconds) { Calmed(); }
}

#undef LOCTEXT_NAMESPACE
