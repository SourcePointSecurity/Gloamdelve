#include "World/GloamPractice.h"
#include "Rules/GloamFirsts.h"

#include "Gloamdelve.h"
#include "Foes/GloamCompanionKeeper.h"
#include "Foes/GloamDummy.h"
#include "GloamAssets.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Hero/GloamGuard.h"
#include "Hero/GloamSpellCaster.h"
#include "World/GloamFloorBuilder.h"
#include "World/GloamPickup.h"
#include "World/GloamSetPieces.h"
#include "World/GloamUsable.h"

#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "HAL/IConsoleManager.h"

#define LOCTEXT_NAMESPACE "GloamPractice"

static_assert(static_cast<int32>(EGloamSpell::Count) <= GloamPracticeCore::MostSkills, "The raft must track every skill separately.");

namespace GloamPracticeLocal
{
	constexpr int32 Purse = 5000000;                // more than all that can be bought there; far below the end of the number
	constexpr float HulkHealth = 3.f;

	float LessonXp(const FGloamHeroSave& Data, int32 Goal)
	{
		// Accumulate in double. At high levels a single XP is smaller than one
		// float step. Keep the buffer tiny compared with the following level.
		double Need = -static_cast<double>(Data.Xp);
		for (int32 Level = Data.Level; Level < Goal; ++Level) { Need += GloamRules::XpToNext(Level); }
		return static_cast<float>(Need + 0.0005 * GloamRules::XpToNext(Goal));
	}

	constexpr float SignEvery = 0.2f;
	constexpr float OilAgain = 6.5f;                // the fire of a barrel is out by then
	const FLinearColor Colour(1.f, 0.72f, 0.34f);
	const TCHAR* const Letters[] = { TEXT("A"), TEXT("B"), TEXT("C") };

	FVector Of(const GloamPracticeCore::FSpot& Spot) { return FVector(Spot.X, Spot.Y, 0.0); }

	void Stand(FGloamSetPlan& Out, const TCHAR* Mesh, double X, double Y, float Yaw, const FVector& Size, bool bSolid, double Z = 0.0)
	{
		FGloamSetThing& One = Out.Things.AddDefaulted_GetRef();
		One.Mesh = FName(Mesh);
		One.At = FVector(X, Y, Z);
		One.Yaw = Yaw;
		One.Size = Size;
		One.bSolid = bSolid;
	}

	FString Words(double Value) { return GloamRules::ShortNumber(Value).ToString(); }
}

// ---------------------------------------------------------------- The raft itself

bool GloamPractice::IsGap(const FIntPoint& Cell, int32 Side) { return Cell == BoatCell && Side == BoatSide; }

FGloamLayout GloamPractice::MakeLayout()
{
	FGloamLayout Out;
	Out.Style = EGloamFloorStyle::Mooring;
	Out.Width = Out.Height = 13;
	Out.Cells.Init(EGloamCell::Void, Out.Width * Out.Height);
	FGloamRoom& Deck = Out.Rooms.AddDefaulted_GetRef();
	const FIntPoint Middle(6, 6);
	for (int32 Y = 1; Y < Out.Height - 1; ++Y)
	{
		for (int32 X = 1; X < Out.Width - 1; ++X)
		{
			const int32 Aside = FMath::Abs(X - Middle.X);
			const int32 Along = FMath::Abs(Y - Middle.Y);
			if (Aside > 4 || Along > 4 || Aside + Along > 7) { continue; }
			Out.Cells[Y * Out.Width + X] = EGloamCell::Room;
			Deck.Cells.Add(FIntPoint(X, Y));
		}
	}
	Deck.Centre = Middle;
	Out.Start = FIntPoint(4, 4);            // near the camera: all three lie ahead
	Out.StartRoom = Out.ExitRoom = 0;
	Out.Exit = FIntPoint(3, 3);
	return Out;
}

FVector GloamPractice::LandingAt() { return FVector(900.0, -1530.0, 0.0); }
FVector GloamPractice::BoatAt() { return FVector(-1590.0, -1200.0, 0.0); }
FVector GloamPractice::DeskAt() { return FVector(-1100.0, -300.0, 0.0); }
FVector GloamPractice::BenchAt() { return FVector(-1560.0, 420.0, 0.0); }
FVector GloamPractice::SignAt() { return FVector(1500.0, 1500.0, 0.0); }        // beyond the rail of the far corner

void GloamPractice::Plan(const FGloamFloorInfo& Facts, FGloamSetPlan& Out)
{
	using namespace GloamPracticeLocal;
	Stand(Out, TEXT("SM_Moor_Boat"), BoatAt().X - 335.0, BoatAt().Y, 90.f, FVector(460.0, 180.0, 130.0), true, -48.0);
	Stand(Out, TEXT("SM_Moor_Barrels"), -1080.0, -1080.0, 20.f, FVector(160.0, 160.0, 120.0), true);
	Stand(Out, TEXT("SM_Moor_Nets"), 260.0, -1660.0, 80.f, FVector(200.0, 200.0, 60.0), false);
	for (const double Along : { -900.0, 100.0, 900.0 })
	{
		Stand(Out, TEXT("SM_Moor_Post"), 1765.0, Along, 0.f, FVector(40.0, 40.0, 160.0), false);
		Stand(Out, TEXT("SM_Moor_Post"), Along, 1765.0, 90.f, FVector(40.0, 40.0, 160.0), false);
		Out.Glows.Add({ FVector(1690.0, Along, 210.0), 26.f, 950.f });
		Out.Glows.Add({ FVector(Along, 1690.0, 210.0), 26.f, 950.f });
	}
	Out.Glows.Add({ FVector(-1300.0, -1000.0, 210.0), 22.f, 900.f });
	Out.Glows.Add({ FVector(-1450.0, 400.0, 210.0), 22.f, 800.f });
	Out.Glows.Add({ SignAt() + FVector(-260.0, -260.0, 330.0), 40.f, 900.f });
	Out.Glows.Add({ FVector(200.0, 200.0, 380.0), 45.f, 1700.f });
}

// ---------------------------------------------------------------- The inside of others

bool FGloamPracticeHand::IsIdle(const AGloamGameMode& Mode) { return Mode.Phase == AGloamGameMode::ELoad::Idle; }

bool FGloamPracticeHand::Make(AGloamGameMode& Mode)
{
	const UGloamPractice* Practice = UGloamPractice::Get(&Mode);
	UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	if (!Practice || !Practice->IsOn() || !Hero) { return false; }
	Hero->ClearBoons();
	Mode.BuildBegan = FPlatformTime::Seconds();
	Mode.bFirstVisit = false;
	Mode.EventRng.Initialize(1);
	Mode.LootRng.Initialize(1);
	Mode.Layout = GloamPractice::MakeLayout();
	FGloamFloorInfo& Info = Mode.Info;
	Info = FGloamFloorInfo();
	Info.bPractice = true;
	Info.Floor = FMath::Max(1, Hero->Data().CurrentFloor);
	Info.Seed = 1;
	Info.Style = Mode.Layout.Style;
	Info.Tide = Hero->Tide();                               // foes are as hard here as this hero finds them below
	Info.Width = Mode.Layout.Width;
	Info.Height = Mode.Layout.Height;
	Info.Cells = Mode.Layout.Cells;
	Info.Seen.Init(true, Info.Cells.Num());
	Info.Start = Mode.Layout.Start;
	Info.Exit = Mode.Layout.Exit;
	Mode.Flow.Load(Info);
	if (Mode.Builder) { Mode.Builder->Begin(Mode.Layout, Info, false); }
	return true;
}

bool FGloamPracticeHand::Open(AGloamGameMode& Mode)
{
	if (!Mode.Info.bPractice || !Mode.GetWorld()) { return false; }
	if (AGloamPracticeRaft* Raft = Mode.GetWorld()->SpawnActor<AGloamPracticeRaft>()) { Raft->Fill(&Mode); }
	return true;
}

void FGloamPracticeHand::SetOut(AGloamGameMode& Mode, bool bHome)
{
	if (bHome)
	{
		// What was dropped here is as lent as the hero: nothing of it may turn up at the harbour.
		TArray<AGloamPickup*> Loose;
		for (TActorIterator<AGloamPickup> It(Mode.GetWorld()); It; ++It) { Loose.Add(*It); }
		for (AGloamPickup* Each : Loose) { if (IsValid(Each)) { Each->Destroy(); } }
	}
	Mode.KillsTowardTonic = 0;
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(&Mode);
	Mode.StartLoad(Hero ? Hero->Data().CurrentFloor : 1, true);
	if (UGloamUi* Ui = UGloamUi::Get(&Mode)) { Ui->SetLoading(true, bHome ? LOCTEXT("RowHome", "Rowing back to the Mooring") : LOCTEXT("RowOut", "Rowing out to the practice raft")); }
}

void FGloamPracticeHand::KeepShelf(const AGloamGameMode& Mode, TArray<FGloamTraderOffer>& Out) { Out = Mode.Offers; }
void FGloamPracticeHand::FillShelf(AGloamGameMode& Mode, const TArray<FGloamTraderOffer>& Goods) { Mode.Offers = Goods; }

AGloamDummy* FGloamPracticeHand::Put(AGloamGameMode& Mode, GloamPracticeCore::EDummy Which, const FVector& At, int32 Floor)
{
	FGloamFoeSpawn Spawn;
	Spawn.Kind = AGloamDummy::KindFor(Which);
	Spawn.Floor = Floor;
	Spawn.Location = At;
	Spawn.HealthScale = Which == GloamPracticeCore::EDummy::Large ? GloamPracticeLocal::HulkHealth : 1.f;
	Spawn.bAwake = true;
	Spawn.bNoRewards = true;
	TSubclassOf<AGloamFoe> Type = AGloamDummySack::StaticClass();
	if (Which == GloamPracticeCore::EDummy::Large) { Type = AGloamDummyHulk::StaticClass(); }
	if (Which == GloamPracticeCore::EDummy::Striker) { Type = AGloamDummySwinger::StaticClass(); }
	return Cast<AGloamDummy>(Mode.SpawnAs(Spawn, Type));
}

AGloamUsable* FGloamPracticeHand::PutThing(AGloamGameMode& Mode, bool bBench, const FVector& At)
{
	return Mode.PlaceUsable(bBench ? EGloamUsable::TinkersBench : EGloamUsable::Folk, At);
}

void FGloamPracticeHand::SetWorks(AGloamGameMode& Mode, AGloamSetPieces* Works) { Mode.SetPieces = Works; }

EGloamSpell FGloamPracticeHand::SkillOf(const UGloamSpellCaster* Caster, const AGloamCreature& Victim)
{
	return Caster && Caster->Felling.Get() == &Victim ? Caster->FellingBy.Spell : EGloamSpell::None;
}

// ---------------------------------------------------------------- Going and coming

int32 UGloamPractice::NextLevel() const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(GetGameInstance());
	return Hero ? GloamPracticeCore::NextLesson(Hero->Data().Level) : 0;
}

UGloamPractice* UGloamPractice::Get(const UObject* WorldContext)
{
	const UGloamGameInstance* Game = UGloamGameInstance::Get(WorldContext);
	return Game ? Game->GetSubsystem<UGloamPractice>() : nullptr;
}

bool UGloamPractice::IsOn() const
{
	const UGloamGameInstance* Game = Cast<UGloamGameInstance>(GetGameInstance());
	return bOn && Game && Game->IsLent();
}

bool UGloamPractice::Begin(FString& OutWhyNot)
{
	UGloamGameInstance* Game = Cast<UGloamGameInstance>(GetGameInstance());
	AGloamGameMode* Mode = AGloamGameMode::Get(Game);
	const UGloamHero* Own = Game ? Game->GetHero() : nullptr;
	if (!Game || !Mode || !Own) { OutWhyNot = TEXT("Nobody is here to practice."); return false; }
	if (Game->IsLent()) { OutWhyNot = TEXT("This hero is lent already."); return false; }
	if (!FGloamPracticeHand::IsIdle(*Mode) || !Mode->IsFloorReady() || !Mode->IsAtMooring()) { OutWhyNot = TEXT("The boat leaves from the harbor."); return false; }

	FGloamHeroSave Lent = Own->Data();
	Lent.Filings = FMath::Max(Lent.Filings, GloamPracticeLocal::Purse);
	Friend = Lent.With;
	Lent.With = EGloamCompanion::None;                      // it comes along once the raft stands: UGloamCompanionKeeper::Come
	if (!Game->LendHero(Lent)) { OutWhyNot = TEXT("Your hero could not be written down first, so the boat stays. Is the disk full?"); return false; }
	FGloamPracticeHand::KeepShelf(*Mode, Shelf);
	Floor = FMath::Clamp(Lent.CurrentFloor, GloamPracticeCore::LeastFloor, GloamPracticeCore::MostFloor);
	for (TSharedPtr<FGloamHeroSave>& Each : Builds) { Each.Reset(); }
	Meter.Clear();
	SyncTargets();
	Clock = 0.0;
	bOn = true;
	bBack = false;
	FGloamPracticeHand::SetOut(*Mode, false);
	return true;
}

void UGloamPractice::End()
{
	UGloamGameInstance* Game = Cast<UGloamGameInstance>(GetGameInstance());
	AGloamGameMode* Mode = AGloamGameMode::Get(Game);
	const bool bWas = IsOn();
	if (bWas && Mode && !FGloamPracticeHand::IsIdle(*Mode)) { return; }     // one boat at a time
	bOn = false;
	for (TSharedPtr<FGloamHeroSave>& Each : Builds) { Each.Reset(); }
	if (!bWas || !Mode || !Game->ReturnHero()) { Shelf.Empty(); return; }
	bBack = true;
	FGloamPracticeHand::SetOut(*Mode, true);
}

bool UGloamPractice::Leaving(const UObject* WorldContext)
{
	UGloamPractice* Practice = Get(WorldContext);
	if (!Practice || !Practice->bOn) { return false; }
	const bool bWas = Practice->IsOn();                     // else the title or another hero came between, and there is nothing to give back
	Practice->End();
	return bWas;
}

bool UGloamPractice::ComesBack(const UObject* WorldContext)
{
	const UGloamPractice* Practice = Get(WorldContext);
	return Practice && Practice->bBack;
}

void UGloamPractice::AtHarbour(AGloamGameMode& Mode)
{
	UGloamPractice* Practice = Get(&Mode);
	if (!Practice) { return; }
	// The same visit has the same shelf, with what was sold still sold.
	if (Practice->bBack && Practice->Shelf.Num() > 0) { FGloamPracticeHand::FillShelf(Mode, Practice->Shelf); }
	Practice->bOn = Practice->bBack = false;
	Practice->Shelf.Empty();
	if (AGloamUsable* Boat = FGloamPracticeHand::PutThing(Mode, false, GloamPractice::LandingAt()))
	{
		Boat->SetVerb(LOCTEXT("VerbOut", "Row to the practice raft"));
		if (!GloamFirsts::IsHere(&Mode, EGloamFirst::Practice)) { Boat->SetReady(false); }
		Boat->OnUsed.BindLambda([](AGloamUsable* Thing, AGloamWizard*)
		{
			FString Why;
			UGloamPractice* Out = Get(Thing);
			UGloamUi* Ui = UGloamUi::Get(Thing);
			if (Out && !Out->Begin(Why) && Ui) { Ui->Toast(FText::FromString(Why), FLinearColor(1.f, 0.35f, 0.25f)); }
		});
	}
	// The boat lies on the water side of the rail and takes no room on the deck.
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FVector At = GloamPractice::LandingAt() + FVector(0.0, -560.0, -48.0);
	AGloamPracticeRaft* Pier = Mode.GetWorld()->SpawnActor<AGloamPracticeRaft>(AGloamPracticeRaft::StaticClass(), FTransform(At), Params);
	if (Pier) { Pier->Piece(TEXT("SM_Moor_Boat"), FVector::ZeroVector, 0.f); }      // it never ticks into anything: Mode stays empty
}

// ---------------------------------------------------------------- What may be chosen

void UGloamPractice::SetState(GloamPracticeCore::EState Wanted)
{
	if (Condition == Wanted) { return; }
	Condition = Wanted;
	SyncTargets();
	++Changes;
}

void UGloamPractice::TurnCrowd(int32 By)
{
	const int32 Count = UE_ARRAY_COUNT(GloamPracticeCore::CrowdSizes);
	CrowdAt = ((CrowdAt + By) % Count + Count) % Count;
	SyncTargets();
	++Changes;
}

void UGloamPractice::SetDummyFloor(int32 Wanted)
{
	const int32 Next = FMath::Clamp(Wanted, GloamPracticeCore::LeastFloor, GloamPracticeCore::MostFloor);
	if (Next == Floor) { return; }
	Floor = Next;
	SyncTargets();
	++Changes;
}

void UGloamPractice::Put(int32 Which)
{
	const UGloamGameInstance* Game = Cast<UGloamGameInstance>(GetGameInstance());
	UGloamHero* Hero = Game ? Game->GetHero() : nullptr;
	if (!Hero || !Builds[Which].IsValid()) { return; }
	const TSharedPtr<FGloamHeroSave> Next = Builds[Which];
	Builds[Which].Reset();
	Hero->Change([&Next](FGloamHeroSave& Data) { Data = *Next; return true; });
}

void UGloamPractice::SetBuild(int32 Which)
{
	const UGloamGameInstance* Game = Cast<UGloamGameInstance>(GetGameInstance());
	const UGloamHero* Hero = Game ? Game->GetHero() : nullptr;
	const int32 Before = Meter.Build();
	if (!IsOn() || !Hero || Which == Before || Which < 0 || Which >= GloamPracticeCore::Builds) { return; }
	Builds[Before] = MakeShared<FGloamHeroSave>(Hero->Data());
	Meter.SetBuild(Which);
	Put(Which);                                             // nothing there yet: the present one goes on under the new letter
}

bool UGloamPractice::MayGrow() const
{
	const UGloamHero* Hero = UGloamGameInstance::HeroOf(GetGameInstance());
	return IsOn() && Hero && Hero->Data().Level < GloamPracticeCore::GrownLevel;
}

void UGloamPractice::Grow()
{
	UGloamHero* Hero = MayGrow() ? UGloamGameInstance::HeroOf(GetGameInstance()) : nullptr;
	if (!Hero) { return; }
	const int32 Goal = NextLevel();
	Meter.SetBuild(Meter.Build());
	Hero->AddXp(GloamPracticeLocal::LessonXp(Hero->Data(), Goal));
}

bool UGloamPractice::TakeBack()
{
	UGloamHero* Hero = IsOn() ? UGloamGameInstance::HeroOf(GetGameInstance()) : nullptr;
	if (!Hero || !Hero->RefundAll()) { return false; }
	Meter.SetBuild(Meter.Build());
	return true;
}

// ---------------------------------------------------------------- Counting

void UGloamPractice::DummyHurt(AGloamDummy& Who, float Amount, float Wasted, const FGloamHit& Hit, bool bEnds)
{
	UGloamPractice* Practice = Get(&Who);
	if (!Practice || !Practice->IsOn()) { return; }
	const AGloamWizard* Wizard = AGloamWizard::Find(&Who);
	const EGloamSpell Skill = FGloamPracticeHand::SkillOf(Wizard ? Wizard->GetCaster() : nullptr, Who);
	Practice->Meter.Struck(Practice->Clock, static_cast<int32>(Skill), Amount, Wasted, Hit.bCrit, Hit.bStatus);
	if (bEnds) { Practice->Meter.Fell(Practice->Clock); }
}

void UGloamPractice::Step(float DeltaTime)
{
	Clock += DeltaTime;
	Meter.Step(Clock);
}

FString UGloamPractice::Report() const
{
	using namespace GloamPracticeLocal;
	const GloamPracticeCore::FRun& Run = Meter.Run();
	if (Run.Number == 0) { return TEXT("No run yet"); }
	FString Out = FString::Printf(TEXT("run %d, build %s, floor %d, %hs: %.1f s, %.1f a second (best five seconds %.1f), %d hits, %.0f%% crits, %d falls, %d openings, %d blows taken for %.0f, %d deaths that did not happen"),
		Run.Number, Letters[Run.Build], Run.Targets.Floor, GloamPracticeCore::StateName(Run.Targets.State), Run.Seconds(), Run.PerSecond(), Run.BestPerSecond(), Run.Hits, Run.CritShare() * 100.f,
		Run.Falls, Run.Openings, Run.BlowsTaken, Run.Taken, Run.Deaths);
	int Top[8];
	const int32 Found = Run.Top(Top, UE_ARRAY_COUNT(Top));
	for (int32 Index = 0; Index < Found; ++Index)
	{
		const FString Name = Top[Index] == 0 ? FString(TEXT("fire and others")) : GloamRules::Spell(static_cast<EGloamSpell>(Top[Index])).Name.ToString();
		Out += FString::Printf(TEXT("; %s %.0f%%"), *Name, Run.ShareOf(Top[Index]) * 100.f);
	}
	return Out;
}

// ---------------------------------------------------------------- What stands there

AGloamPracticeRaft::AGloamPracticeRaft()
{
	PrimaryActorTick.bCanEverTick = true;
	Base = CreateDefaultSubobject<USceneComponent>(TEXT("Base"));
	SetRootComponent(Base);
}

UTextRenderComponent* AGloamPracticeRaft::Line(const FVector& At, float Size, const FColor& Colour)
{
	UTextRenderComponent* Label = NewObject<UTextRenderComponent>(this);
	Label->SetupAttachment(Base);
	Label->SetMobility(EComponentMobility::Movable);
	Label->SetRelativeLocationAndRotation(At, FRotator(0.0, GloamConst::CameraYaw + 180.0, 0.0));       // it looks at the camera
	Label->SetHorizontalAlignment(EHTA_Center);
	Label->SetVerticalAlignment(EVRTA_TextCenter);
	Label->SetWorldSize(Size);
	Label->SetTextRenderColor(Colour);
	Label->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Label->SetCastShadow(false);
	Label->SetText(FText::GetEmpty());
	Label->RegisterComponent();
	Lines.Add(Label);
	return Label;
}

// Dress writes the place of a part relative to its joint, so each has one of its own.
void AGloamPracticeRaft::Piece(FName Mesh, const FVector& At, float Yaw)
{
	USceneComponent* Joint = NewObject<USceneComponent>(this);
	Joint->SetupAttachment(Base);
	Joint->SetRelativeLocationAndRotation(At, FRotator(0.0, Yaw, 0.0));
	Joint->RegisterComponent();
	UStaticMeshComponent* Body = NewObject<UStaticMeshComponent>(this);
	Body->SetupAttachment(Joint);
	Body->RegisterComponent();
	if (UGloamAssets* Assets = UGloamAssets::Get(this)) { Assets->Dress(Body, Mesh); }
}

void AGloamPracticeRaft::Fill(AGloamGameMode* InMode)
{
	using namespace GloamPractice;
	Mode = InMode;
	if (!Mode) { return; }
	if (AGloamUsable* Boat = FGloamPracticeHand::PutThing(*Mode, false, BoatAt()))
	{
		Boat->SetVerb(LOCTEXT("VerbHome", "Row home, all as it was"));
		Boat->OnUsed.BindUObject(this, &AGloamPracticeRaft::OnBoat);
	}
	// The bench opens what every bench opens; paths and points are free by the purse.
	if (AGloamUsable* Bench = FGloamPracticeHand::PutThing(*Mode, true, BenchAt()))
	{
		Bench->OnUsed.BindLambda([](AGloamUsable* Thing, AGloamWizard*) { if (UGloamUi* Ui = UGloamUi::Get(Thing)) { Ui->OpenScreen(EGloamScreen::Bench); } });
	}
	if (AGloamUsable* Sign = FGloamPracticeHand::PutThing(*Mode, false, DeskAt()))
	{
		Sign->SetVerb(LOCTEXT("VerbSign", "Set up the raft"));
		Sign->SetReach(260.f);
		Sign->OnUsed.BindUObject(this, &AGloamPracticeRaft::OnSign);
	}
	Piece(TEXT("SM_Practice_Desk"), DeskAt());
	Piece(TEXT("SM_Practice_Sign"), SignAt());
	// In front of the board, towards the camera.
	const FVector Face = SignAt() + FVector(-16.0, -16.0, 0.0);
	Line(Face + FVector(0.0, 0.0, 365.0), 92.f, FColor(255, 190, 96));      // a second
	Line(Face + FVector(0.0, 0.0, 290.0), 40.f, FColor(226, 214, 190));     // hits, crits
	Line(Face + FVector(0.0, 0.0, 240.0), 40.f, FColor(226, 214, 190));     // stagger, blows taken
	Line(Face + FVector(0.0, 0.0, 190.0), 34.f, FColor(150, 226, 206));     // the best skill, or which build is better
}

void AGloamPracticeRaft::OnBoat(AGloamUsable* Thing, AGloamWizard* Wizard) { UGloamPractice::Leaving(this); }

void AGloamPracticeRaft::OnSign(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->OpenScreen(EGloamScreen::Practice); }
}

// Before the hero's body asks whether that was the end: here it never is.
void AGloamPracticeRaft::WizardHurt(AGloamCreature* Who, float Amount, const FGloamHit& Hit)
{
	UGloamPractice* Practice = UGloamPractice::Get(this);
	if (!Practice || !Who) { return; }
	const bool bDeadly = Who->GetHealth() <= 0.f;
	Practice->HeroHurt(Amount, bDeadly);
	if (!bDeadly) { return; }
	Who->Heal(Who->GetMaxHealth());
	if (SavedRest > 0.f) { return; }
	SavedRest = 4.f;
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::HeartBeat); }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Toast(LOCTEXT("WouldFall", "That would have been the end. Not here"), GloamPracticeLocal::Colour); }
}

void AGloamPracticeRaft::PutUp()
{
	using namespace GloamPracticeCore;
	const UGloamPractice* Practice = UGloamPractice::Get(this);
	if (!Practice) { return; }
	Seen = Practice->Changed();
	for (FPlace& Each : Places) { if (AGloamDummy* Old = Each.Who.Get()) { Old->Destroy(); } }
	Places.Reset();
	const int32 Size = Practice->CrowdSize();
	for (int32 Index = 0; Index < Size; ++Index) { Places.Add({ EDummy::Crowd, GloamPracticeLocal::Of(CrowdSpot(Index, Size)) }); }
	Places.Add({ EDummy::Large, GloamPracticeLocal::Of(MiddleOf(EDummy::Large)) });
	Places.Add({ EDummy::Striker, GloamPracticeLocal::Of(MiddleOf(EDummy::Striker)) });
}

void AGloamPracticeRaft::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	UGloamPractice* Practice = UGloamPractice::Get(this);
	if (!Mode || !Mode->IsFloorReady() || !Practice || !Practice->IsOn()) { return; }
	Practice->Step(DeltaTime);
	SavedRest -= DeltaTime;

	AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (Wizard && Bound.Get() != Wizard)
	{
		Bound = Wizard;
		Wizard->OnHurt.AddUObject(this, &AGloamPracticeRaft::WizardHurt);
	}
	if (!bWelcomed)
	{
		bWelcomed = true;
		if (Practice->Friend != EGloamCompanion::None)
		{
			if (UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this)) { Keeper->Come(Practice->Friend); }
		}
	}
	if (Seen != Practice->Changed()) { PutUp(); }

	const UGloamGuard* Guard = UGloamGuard::Get(this);
	for (FPlace& Each : Places)
	{
		AGloamDummy* Who = Each.Who.Get();
		if (!Who || !Who->IsUp())
		{
			Each.bOpen = false;
			Each.Rest -= DeltaTime;
			if (Each.Rest > 0.f) { continue; }
			Who = FGloamPracticeHand::Put(*Mode, Each.Which, Each.At, Practice->DummyFloor());
			Each.Who = Who;
			Each.Rest = GloamPracticeCore::StandsUp;            // of the next fall; also the pause when there was no room
			if (!Who) { continue; }
		}
		Who->SetState(Practice->State());
		Who->SetIdle(!Practice->Strikes());
		const FGloamStaggerBar* Bar = Guard ? Guard->BarOf(*Who) : nullptr;
		const bool bOpenNow = Bar && Bar->IsOpen();
		if (bOpenNow && !Each.bOpen) { Practice->BarFull(); }
		Each.bOpen = bOpenNow;
	}
	TickOil(DeltaTime);
	TickSign(DeltaTime);
}

// Real barrels of the delve, put up again when their fire is out. They hurt the hero as well, who cannot fall here.
void AGloamPracticeRaft::TickOil(float DeltaTime)
{
	const UGloamPractice* Practice = UGloamPractice::Get(this);
	const bool bWanted = Practice && Practice->State() == GloamPracticeCore::EState::Oiled;
	if (!bWanted)
	{
		if (Oil) { Oil->Destroy(); Oil = nullptr; FGloamPracticeHand::SetWorks(*Mode, nullptr); }
		return;
	}
	FVector Found = FVector::ZeroVector;
	const bool bStands = Oil && Oil->FindFire(FVector::ZeroVector, 10000.f, Found);
	OilAge = bStands ? 0.f : OilAge + DeltaTime;
	if (Oil && OilAge < GloamPracticeLocal::OilAgain) { return; }
	OilAge = 0.f;
	if (Oil) { Oil->Destroy(); }
	Oil = GetWorld()->SpawnActor<AGloamSetPieces>();
	FGloamPracticeHand::SetWorks(*Mode, Oil);               // blows of the hero reach only the works the mode knows
	if (!Oil) { return; }
	TArray<FGloamWork> Barrels;
	for (const GloamPracticeCore::FSpot& Spot : GloamPracticeCore::OilSpots)
	{
		FGloamWork& One = Barrels.AddDefaulted_GetRef();
		One.Kind = EGloamWork::OilBarrel;
		One.At = GloamPracticeLocal::Of(Spot);
	}
	Oil->Fill(Mode, Barrels);
}

void AGloamPracticeRaft::TickSign(float DeltaTime)
{
	using namespace GloamPracticeLocal;
	SignRest -= DeltaTime;
	const UGloamPractice* Practice = UGloamPractice::Get(this);
	if (SignRest > 0.f || Lines.Num() < 4 || !Practice) { return; }
	SignRest = SignEvery;
	const GloamPracticeCore::FMeter& Meter = Practice->Counts();
	const GloamPracticeCore::FRun& Run = Meter.Run();
	if (Run.Number == 0)
	{
		Lines[0]->SetText(LOCTEXT("SignFirst", "Strike"));
		Lines[1]->SetText(LOCTEXT("SignFirstUnder", "The sign counts what you do"));
		Lines[2]->SetText(FText::GetEmpty());
		Lines[3]->SetText(FText::GetEmpty());
		return;
	}
	Lines[0]->SetText(FText::FromString(FString::Printf(TEXT("%s a second"), *Words(Run.PerSecond()))));
	Lines[1]->SetText(FText::FromString(FString::Printf(TEXT("Build %s   %d hits   %.0f%% crits"), Letters[Run.Build], Run.Hits, Run.CritShare() * 100.f)));
	float Fill = 0.f;
	if (const UGloamGuard* Guard = UGloamGuard::Get(this))
	{
		for (const FPlace& Each : Places)
		{
			const FGloamStaggerBar* Bar = Each.Which == GloamPracticeCore::EDummy::Large && Each.Who.IsValid() ? Guard->BarOf(*Each.Who) : nullptr;
			if (Bar) { Fill = Bar->IsOpen() ? 1.f : Bar->Fill; }
		}
	}
	Lines[2]->SetText(FText::FromString(FString::Printf(TEXT("Stagger %.0f%%   opened %d   fell %d"), Fill * 100.f, Run.Openings, Run.Falls)));
	int Better = 0;
	int Other = 0;
	float More = 0.f;
	int Top[1];
	if (!Meter.IsRunning() && Meter.Compare(Better, Other, More))
	{
		Lines[3]->SetText(FText::FromString(FString::Printf(TEXT("Build %s does %.0f%% more than %s"), Letters[Better], More * 100.f, Letters[Other])));
	}
	else if (Run.Top(Top, 1) > 0)
	{
		const FString Name = Top[0] == 0 ? FString(TEXT("Fire and others")) : GloamRules::Spell(static_cast<EGloamSpell>(Top[0])).Name.ToString();
		Lines[3]->SetText(FText::FromString(FString::Printf(TEXT("%s %.0f%%"), *Name, Run.ShareOf(Top[0]) * 100.f)));
	}
}

// ---------------------------------------------------------------- Console

#if !UE_BUILD_SHIPPING
namespace GloamPracticeLocal
{
	void Run(const TArray<FString>& Args, UWorld* World)
	{
		UGloamPractice* Practice = UGloamPractice::Get(World);
		if (!Practice) { return; }
		const FString Word = Args.Num() > 0 ? Args[0].ToLower() : FString(TEXT("go"));
		if (Word == TEXT("check"))
		{
			const UGloamHero* Hero = UGloamGameInstance::HeroOf(World);
			UE_LOG(LogGloam, Display, TEXT("RAFT live %d level %d points %d build %d floor %d"), Practice->IsOn()?1:0,
				Hero ? Hero->Data().Level : 0, Hero ? Hero->Data().SpellPoints : 0, Practice->Build(), Practice->DummyFloor());
			return;
		}
		const int32 Number = Args.Num() > 1 ? FCString::Atoi(*Args[1]) : 0;
		if (Word == TEXT("go"))
		{
			FString Why;
			if (!Practice->Begin(Why)) { UE_LOG(LogGloam, Display, TEXT("Gloam.Practice: %s"), *Why); }
			return;
		}
		if (!Practice->IsOn()) { UE_LOG(LogGloam, Display, TEXT("Gloam.Practice: not on the raft. Gloam.Practice go")); return; }
		if (Word == TEXT("leave")) { Practice->End(); return; }
		if (Word == TEXT("floor")) { Practice->SetDummyFloor(Number); }
		else if (Word == TEXT("crowd")) { Practice->TurnCrowd(1); }
		else if (Word == TEXT("strikes")) { Practice->SetStrikes(Number != 0); }
		else if (Word == TEXT("build")) { Practice->SetBuild(Number); }
		else if (Word == TEXT("grow")) { Practice->Grow(); }
		else if (Word == TEXT("back")) { Practice->TakeBack(); }
		else if (Word == TEXT("clear")) { Practice->Clear(); }
		else if (Word == TEXT("state")) { Practice->SetState(static_cast<GloamPracticeCore::EState>(FMath::Clamp(Number, 0, static_cast<int32>(GloamPracticeCore::EState::Count) - 1))); }
		UE_LOG(LogGloam, Display, TEXT("Gloam.Practice: %s"), *Practice->Report());
	}

	FAutoConsoleCommandWithWorldAndArgs PracticeCommand(TEXT("Gloam.Practice"),
		TEXT("The practice raft: go, leave, report, clear, state <0 plain, 1 wet, 2 oil, 3 cold>, crowd, floor <n>, strikes <0|1>, build <0..2>, grow, back"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Run));
}
#endif

#undef LOCTEXT_NAMESPACE

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRaftLessonsTest, "Gloamdelve.Vigil.Practice.Lessons",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamRaftLessonsTest::RunTest(const FString& Parameters)
{
	UGloamHero* Hero = NewObject<UGloamHero>(GetTransientPackage());
	for (int32 Level = 1; Level < 150; ++Level)
	{
		const int32 Goal = GloamPracticeCore::NextLesson(Level);
		TestEqual(TEXT("Next milestone"), Goal, Level < 40 ? 40 : Level < 80 ? 80 : Level < 120 ? 120 : 150);
		for (const float Portion : {0.f, 0.4f, 0.998f})
		{
			FGloamHeroSave Data;
			Data.Id = FGuid::NewGuid();
			Data.HeroName = TEXT("Raft");
			Data.Level = Level;
			Data.Xp = Portion * GloamRules::XpToNext(Level);
			Data.HeroClass = EGloamHeroClass::Wizard;
			Hero->LoadFrom(Data);
			const int32 Before = Hero->Data().AttributePoints;
			Hero->AddXp(GloamPracticeLocal::LessonXp(Hero->Data(), Goal));
			if (!TestEqual(TEXT("No rounded level lost"), Hero->Data().Level, Goal) ||
				!TestEqual(TEXT("All points lent"), Hero->Data().AttributePoints, Before + 3 * (Goal - Level))) { return false; }
		}
	}
	TestEqual(TEXT("Keep a higher level"), GloamPracticeCore::NextLesson(191), 191);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamRaftMeterTest, "Gloamdelve.Vigil.Practice.Report",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)
bool FGloamRaftMeterTest::RunTest(const FString& Parameters)
{
	using namespace GloamPracticeCore;
	FMeter Meter;
	const int32 Total = static_cast<int32>(EGloamSpell::Count) - 1;
	for (int32 Skill = 1; Skill <= Total; ++Skill)
	{
		Meter.Struck(0.25 * Skill, Skill, Skill * 1.f, 0.f, false, true);
	}
	Meter.SetBuild(2);
	int Best[6] = {};
	const FRun& Run = Meter.Kept(0);
	TestEqual(TEXT("All entries distinct"), Run.Hits, Total);
	TestEqual(TEXT("No skill counted as ambient"), Run.BySkill[0], 0.f);
	for (int32 Skill = 1; Skill <= Total; ++Skill)
	{
		if (Run.BySkill[Skill] != Skill || Run.HitsBySkill[Skill] != 1) { AddError(TEXT("Wrong damage attribution")); return false; }
	}
	TestEqual(TEXT("Six best skills"), Run.Top(Best, 6), 6);
	TestEqual(TEXT("Highest spell index"), Best[0], Total);
	TestEqual(TEXT("Sixth spell"), Best[5], Total - 5);
	for (int32 I = 0; I < 12; ++I) { Meter.Struck(200 + I * 0.5, 1, 1.f, 0.f, false, true); }
	int First = 0, Second = 0;
	float Lead = 0.f;
	Meter.SetTargets({1, 8, EState::Plain, true});
	Meter.Step(211.0);
	TestTrue(TEXT("Same setup compares"), Meter.Compare(First, Second, Lead));
	Meter.SetTargets({360, 12, EState::Wet, false});
	TestFalse(TEXT("Different setups never compared"), Meter.Compare(First, Second, Lead));
	TestEqual(TEXT("History survives changes"), Meter.NumKept(), 2);
	TestEqual(TEXT("Retain previous target floor"), Meter.Kept(0).Targets.Floor, 1);
	Meter.Struck(220.0, Total, 35.f, 0.f, false, true);
	Meter.SetTargets({360, 12, EState::Cold, false});
	TestFalse(TEXT("Changing state closes an attack series"), Meter.IsRunning());
	TestEqual(TEXT("Last run keeps old floor"), Meter.Kept(0).Targets.Floor, 360);
	TestTrue(TEXT("Recorded conditions"), Meter.Kept(0).Targets.State == EState::Wet);
	return true;
}
#endif
