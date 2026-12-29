#include "GloamCamp.h"

#include "Gloamdelve.h"
#include "GloamAssets.h"
#include "GloamBody.h"
#include "GloamDoors.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamPickup.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamUsable.h"
#include "GloamWizard.h"
#include "Foes/GloamCompanion.h"
#include "Foes/GloamCompanionKeeper.h"
#include "Foes/GloamCompanyKeeper.h"
#include "Hero/GloamTradeHands.h"
#include "Hero/GloamVowHand.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamKitchen.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamTrades.h"
#include "World/GloamOmens.h"
#include "World/GloamTradesHand.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

// Watch reads what the parts of round five know of the next floor. Without them it still tells region and boss.
#if __has_include("World/GloamForecast.h")
#include "World/GloamForecast.h"
#include "World/GloamRoadPick.h"
#define GLOAM_CAMP_FORECAST 1
#else
#define GLOAM_CAMP_FORECAST 0
#endif
#if __has_include("World/GloamHatches.h")
#include "World/GloamHatches.h"
#include "Rules/GloamConditions.h"
#define GLOAM_CAMP_HATCHES 1
#else
#define GLOAM_CAMP_HATCHES 0
#endif

#define LOCTEXT_NAMESPACE "GloamCampHere"

namespace GloamCampLocal
{
	const FLinearColor Warm(1.f, 0.52f, 0.2f);
	const FLinearColor Alarm(1.f, 0.4f, 0.3f);
	constexpr float FireCandela = 60.f;
	constexpr float DarkSeconds = 2.f;
	constexpr double Unseen = 2600.0;                   // only foes further away than this change their rooms
	constexpr float TalkTrust = 8.f;                    // of a hundred
	constexpr int32 TalkPoints = 6;                     // for one trade, when nobody walks with him

	int32 StretchHere(const AGloamGameMode& Mode) { return GloamChart::StretchOf(Mode.GetFloorInfo().Floor); }
	int32 MoreActs(const UGloamHero& Hero) { return FGloamTradesHand::Gift(Hero, TEXT("CampAct")) ? 1 : 0; }

	struct FLook { const TCHAR* Who; const TCHAR* Body; EGloamAct Act; };
	// Nobody from the harbour: those are at the harbour.
	const FLook Looks[] =
	{
		{ TEXT("LampWoman"), TEXT("SK_Lampwright"), EGloamAct::Use }, { TEXT("OldCook"), TEXT("SK_Usher"), EGloamAct::Talk },
		{ TEXT("FreedMan"), TEXT("SK_Runner"), EGloamAct::Kneel }, { TEXT("GreyCat"), TEXT("SM_CritterCatSit"), EGloamAct::None },
		{ TEXT("BellGirl"), TEXT("SK_Chime"), EGloamAct::Fidget }, { TEXT("Pedlar"), TEXT("SK_Priest"), EGloamAct::Talk },
		{ TEXT("HurtBailiff"), TEXT("SK_Bailiff"), EGloamAct::Kneel }, { TEXT("MapChild"), TEXT("SK_Chime"), EGloamAct::Sit },
		{ TEXT("ScrapPair"), TEXT("SK_Diver"), EGloamAct::Fidget }
	};
}

AGloamCamp* AGloamCamp::Find(const UObject* WorldContext) { return GloamFindOne<AGloamCamp>(WorldContext); }
UGloamHero* AGloamCamp::Hero() const { return UGloamGameInstance::HeroOf(this); }

void AGloamCamp::Arrive(AGloamGameMode& InMode, const FGloamExtras& Extras)
{
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AGloamCamp* Me = InMode.GetWorld()->SpawnActor<AGloamCamp>(AGloamCamp::StaticClass(), FTransform::Identity, Params);
	if (!Me) { return; }
	Me->Mode = &InMode;
	Me->Place = InMode.GetFloorInfo().CellToWorld(Extras.RestCell);
	Me->RoomNumber = Extras.RestRoom;
	Me->Build();
}

void AGloamCamp::Build()
{
	using namespace GloamCampLocal;
	Hearth = Put(TEXT("SM_Camp_Fire_Cold"), Place, 0.f);
	MakeBlock(Place + FVector(0.0, 0.0, 30.0), FVector(130.0, 130.0, 60.0), 45.f, true);
	Fire = MakeLight(nullptr, Place + FVector(0.0, 0.0, 130.0), Warm, 0.f, 1200.f);
	for (const double Side : { -1.0, 1.0 }) { Put(TEXT("SM_SpecimenCrate"), Place + FVector(170.0, Side * 120.0, 0.0), static_cast<float>(Side) * 24.f, FVector(0.7, 1.1, 0.5)); }
	Handle = MakeHandle(Place, LOCTEXT("Light", "Light a fire"), 240.f);
	if (AGloamUsable* Thing = Handle.Get()) { Thing->OnUsed.BindUObject(this, &AGloamCamp::OnFire); }

	// What somebody has hung up to dry: one thing for the pot, on every floor.
	FVector At = Place + FVector(-60.0, 250.0, 0.0);
	FVector Spot;
	if (FGloamExtrasHand::Flow(*Mode).FindFreeNear(At, 92.f, Spot)) { At = FVector(Spot.X, Spot.Y, 0.0); }      // half of its width
	Put(TEXT("SM_Camp_Shelf"), At, GloamConst::CameraYaw + 180.f);
	Dried = Put(TEXT("SM_Camp_ShelfFood"), At, GloamConst::CameraYaw + 180.f);       // has the pivot of the shelf
	Shelf = MakeHandle(At, LOCTEXT("Shelf", "Take what hangs here to dry"), 150.f);
	if (AGloamUsable* Thing = Shelf.Get()) { Thing->SetLight(Warm, 6.f, 240.f); Thing->OnUsed.BindUObject(this, &AGloamCamp::OnShelf); }
}

void AGloamCamp::SetFire(bool bOn) { bBurns = bOn; if (Fire && !bOn) { Fire->SetIntensity(0.f); } }

AGloamCamp::EState AGloamCamp::State() const
{
	const UGloamHero* Who = Hero();
	if (!Who || !Mode) { return EState::Ashes; }
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Who);
	const int32 Stretch = GloamCampLocal::StretchHere(*Mode);
	if (GloamCampRules::IsHere(Save, Stretch, Mode->GetFloorInfo().Seed)) { return Save.bNightDone ? EState::Slept : Save.Night.IsNone() ? EState::Burning : EState::Visited; }
	return GloamCampRules::MayLight(Save, Stretch) ? EState::Cold : EState::Ashes;
}

void AGloamCamp::Refresh()
{
	const EState Now = State();
	SetFire(Now != EState::Cold && Now != EState::Ashes);
	if (UGloamAssets* Assets = UGloamAssets::Get(this))
	{
		Assets->Dress(Hearth, Now == EState::Cold ? FName(TEXT("SM_Camp_Fire_Cold")) : Now == EState::Ashes ? FName(TEXT("SM_Camp_Fire_Ash")) : FName(TEXT("SM_Camp_Fire_Burning")));
	}
	AGloamUsable* Thing = Handle.Get();
	if (!Thing) { return; }
	const GloamCampRules::FVisitor* Who = Now == EState::Visited ? Guest() : nullptr;
	Thing->SetReady(Now == EState::Cold || Now == EState::Burning || Who != nullptr);
	FString Called = Who ? Who->Name.ToString() : FString();
	if (!Called.IsEmpty()) { Called[0] = FChar::ToLower(Called[0]); }          // "Hear the lamp woman"
	Thing->SetVerb(Now == EState::Cold ? LOCTEXT("Light", "Light a fire") : Who ? FText::Format(LOCTEXT("Hear", "Hear {0}"), FText::FromString(Called)) : LOCTEXT("Sit", "Sit by the fire"));
	Thing->SetLight(GloamCampLocal::Warm, Now == EState::Cold ? 10.f : 0.f, 360.f);
}

// ---------------------------------------------------------------- Hands on

void AGloamCamp::OnFire(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	UGloamTradeHands* Hands = UGloamTradeHands::Get(this);
	if (!Wizard || !Hands || Hands->IsWorking()) { return; }
	const EState Now = State();
	if (Now == EState::Cold)
	{
		if (GloamVowWorld::Stops(this, EGloamVowAct::Camp)) { return; }
		UGloamTradeHands::FWork Work;
		Work.Name = LOCTEXT("Fire", "The fire of this descent");
		Work.At = Place;
		Work.Seconds = 1.2f;
		TWeakObjectPtr<AGloamCamp> Me(this);
		Work.Then = [Me](UGloamTradeHands::EEnd How)
		{
			if (!Me.IsValid() || How != UGloamTradeHands::EEnd::Done) { return; }
			Me->Light();
			if (UGloamUi* Ui = UGloamUi::Get(Me.Get())) { Ui->OpenScreen(EGloamScreen::Camp); }
		};
		Hands->Begin(*Wizard, MoveTemp(Work));
		return;
	}
	if (!Wizard->MayCallHome()) { Tell(LOCTEXT("NotNow", "Not with somebody awake near by")); return; }
	if (Now != EState::Burning && !Guest()) { return; }
	if (GloamVowWorld::Stops(this, EGloamVowAct::Camp)) { return; }
	if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->OpenScreen(EGloamScreen::Camp); }
}

void AGloamCamp::Light()
{
	UGloamHero* Who = Hero();
	if (!Who || State() != EState::Cold) { return; }
	const int32 Stretch = GloamCampLocal::StretchHere(*Mode);
	const int32 Seed = Mode->GetFloorInfo().Seed;
	Who->Change([Stretch, Seed](FGloamHeroSave& Data) { GloamCampRules::Light(Data.Trades, Stretch, Seed); return true; });
	Refresh();
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Cue(EGloamCue::LampLit, Place, 0.8f);
		Fx->Motes(EGloamMote::Ember, Place + FVector(0.0, 0.0, 60.0), FVector::UpVector, 40, 240.f, 0.6f, 1.2f);
	}
	if (AGloamWizard* Wizard = GetHero()) { Wizard->Perform(EGloamAct::Sit, 1.6f); }
}

void AGloamCamp::OnShelf(AGloamUsable* Thing, AGloamWizard* Wizard)
{
	UGloamHero* Who = Hero();
	if (!Who || !Thing) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const GloamKitchen::ESort Sort = static_cast<GloamKitchen::ESort>(static_cast<uint32>(Info.Seed) % 3u);
	const TArray<FName> Got = GloamKitchen::Found(Sort, GloamIndex(Info.Biome), Info.Seed, 1);
	const int32 Seed = Info.Seed;
	Who->Change([&Got, Seed](FGloamHeroSave& Data)
	{
		Data.Trades.ShelfSeed = Seed;
		for (const FName Food : Got) { GloamKitchen::Put(Data.Trades, Food, 1); }
		return true;
	});
	Thing->SetReady(false);
	Thing->SetLight(FLinearColor::White, 0.f);
	if (Dried) { Dried->SetVisibility(false, true); }
	const GloamKitchen::FFood* Food = Got.Num() > 0 ? GloamKitchen::FindFood(Got[0]) : nullptr;
	if (Food) { Tell(FText::Format(LOCTEXT("Got", "Into the bag: {0}"), Food->Name), Food->Colour); }
	if (UGloamFx* Fx = GetFx()) { Fx->Cue(EGloamCue::Pickup, Thing->GetActorLocation()); }
}

// ---------------------------------------------------------------- What he does there

int32 AGloamCamp::Left() const { const UGloamHero* Who = Hero(); return Who && State() == EState::Burning ? GloamCampRules::LeftToDo(FGloamTradesHand::Of(*Who), GloamCampLocal::MoreActs(*Who)) : 0; }
bool AGloamCamp::May(FName Act) const { const UGloamHero* Who = Hero(); return Who && State() == EState::Burning && GloamCampRules::MayDo(FGloamTradesHand::Of(*Who), Act, GloamCampLocal::MoreActs(*Who)); }

bool AGloamCamp::Spend(FName Act)
{
	UGloamHero* Who = Hero();
	if (!Who || State() != EState::Burning) { return false; }
	if (FGloamTradesHand::Of(*Who).CampActs.Contains(Act)) { return true; }
	const int32 More = GloamCampLocal::MoreActs(*Who);
	return Who->Change([Act, More](FGloamHeroSave& Data) { return GloamCampRules::Do(Data.Trades, Act, More); });
}

bool AGloamCamp::DoMend()
{
	AGloamWizard* Wizard = GetHero();
	if (!Wizard || !May(GloamCampRules::Mend) || !Spend(GloamCampRules::Mend)) { return false; }
	Wizard->Heal(Wizard->GetMaxHealth());
	FGloamTradesHand::Gauge(*Wizard, Wizard->GetMaxMana());
	const int32 Short = UGloamHarbour::MostTonics(this) - Wizard->GetTonics();
	if (Short > 0) { Wizard->AddTonic(Short); }
	if (UGloamFx* Fx = GetFx()) { Fx->CueUi(EGloamCue::Tonic); Fx->Motes(EGloamMote::Leaf, Wizard->GetActorLocation(), FVector::UpVector, 30, 200.f, 0.7f, 1.2f, FLinearColor(0.5f, 1.f, 0.55f)); }
	return true;
}

bool AGloamCamp::DoTalk(FText& OutSaid)
{
	using namespace GloamCampLocal;
	UGloamHero* Who = Hero();
	if (!Who || !May(GloamCampRules::Talk) || !Spend(GloamCampRules::Talk)) { return false; }
	const EGloamCompanion With = Who->Data().With;
	if (GloamCompanions::IsReal(With))
	{
		float Moved = 0.f;
		Who->Change([With, &Moved](FGloamHeroSave& Data) { Moved = GloamCompanions::Like(Data, With, TalkTrust); return true; });
		// Their secret when it is time for it, else a word about something, else the quiet one.
		UGloamCompanyKeeper* Company = UGloamCompanyKeeper::Get(this);
		UGloamCompanionKeeper* Keeper = UGloamCompanionKeeper::Get(this);
		if (!(Company && Company->TalkAtCamp()) && Keeper) { Keeper->SpeakNow(EGloamCompanionTalk::Quiet); }
		const FGloamCompanionRow& Row = GloamCompanions::Row(With);
		OutSaid = Moved > 0.f ? FText::Format(LOCTEXT("Closer", "{0} talks until the fire is low. The trust grows by {1}."), Row.Short, FMath::RoundToInt32(Moved))
			: FText::Format(LOCTEXT("Friends", "{0} says nothing for a long time, and it is a good silence."), Row.Short);
		return true;
	}
	// Alone: he goes over the day. The own trade that lags behind most gets the points, else the best of the others.
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Who);
	FName Best;
	for (const FName One : Save.Own) { if (GloamTrades::GradeOf(Save, One) < GloamTrades::TopGrade && (Best.IsNone() || GloamTrades::PointsOf(Save, One) < GloamTrades::PointsOf(Save, Best))) { Best = One; } }
	if (Best.IsNone())
	{
		for (const TPair<FName, int32>& Each : Save.Learned)
		{
			if (!Save.Own.Contains(Each.Key) && GloamTrades::Find(Each.Key) && (Best.IsNone() || GloamTrades::PointsOf(Save, Each.Key) > GloamTrades::PointsOf(Save, Best))) { Best = Each.Key; }
		}
	}
	if (Best.IsNone()) { Best = GloamTrades::Listening; }
	const GloamTrades::FTrade* Trade = GloamTrades::Find(Best);
	FGloamTradesHand::Learn(*Mode, Best, TalkPoints, false);
	OutSaid = FText::Format(LOCTEXT("Alone", "Nobody is here, so you go over the day aloud. {0}: {1} points learned."), Trade ? Trade->Name : FText::GetEmpty(), TalkPoints);
	return true;
}

bool AGloamCamp::DoWatch()
{
	UGloamHero* Who = Hero();
	if (!Who || !May(GloamCampRules::Watch) || !Spend(GloamCampRules::Watch)) { return false; }
	const int32 Next = Mode->GetFloorInfo().Floor + 1;
	Who->Change([Next](FGloamHeroSave& Data) { Data.Trades.WatchedFloor = Next; return true; });
	return true;
}

bool AGloamCamp::OpenPlan()
{
	UGloamUi* Ui = UGloamUi::Get(this);
	if (!Ui || !Spend(GloamCampRules::Plan)) { return false; }
	Ui->OpenScreen(EGloamScreen::Bench);
	return true;
}

bool AGloamCamp::TakePointsBack()
{
	UGloamHero* Who = Hero();
	if (!Who || !FGloamTradesHand::Of(*Who).CampActs.Contains(GloamCampRules::Plan) || State() != EState::Burning) { return false; }
	// RefundAll asks for its price, so it is lent and taken back: whatever that price is.
	const int32 Before = Who->Data().Filings;
	Who->Change([](FGloamHeroSave& Data) { Data.Filings = TNumericLimits<int32>::Max() / 2; return true; });
	const bool bDone = Who->RefundAll();
	Who->Change([Before](FGloamHeroSave& Data) { Data.Filings = Before; return true; });
	return bDone;
}

void AGloamCamp::SetDish(FName Meal)
{
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	Who->Change([Meal](FGloamHeroSave& Data) { Data.Trades.Dish = Meal; Data.Trades.DishSpent = 0; return true; });
	if (UGloamTradeHands* Hands = UGloamTradeHands::Get(this)) { Hands->Eaten(); }
}

bool AGloamCamp::Eat(FName Meal)
{
	UGloamHero* Who = Hero();
	const GloamKitchen::FMeal* Row = GloamKitchen::FindMeal(Meal);
	if (!Who || !Row || Row->bBrew || !GloamKitchen::CanCook(FGloamTradesHand::Of(*Who), Who->Data().HeroSeed, Meal) || !Spend(GloamCampRules::Eat)) { return false; }
	if (!Row->First.IsNone())
	{
		const FName First = Row->First;
		const FName Second = GloamKitchen::SecondOf(Who->Data().HeroSeed, Meal);
		Who->Change([First, Second](FGloamHeroSave& Data) { GloamKitchen::Put(Data.Trades, First, -1); GloamKitchen::Put(Data.Trades, Second, -1); return true; });
	}
	SetDish(Meal);
	FGloamTradesHand::Learn(*Mode, GloamTrades::Fieldcraft, 1, true);
	return true;
}

bool AGloamCamp::Fill(FName Brew)
{
	UGloamHero* Who = Hero();
	AGloamWizard* Wizard = GetHero();
	const GloamKitchen::FMeal* Row = GloamKitchen::FindMeal(Brew);
	if (!Who || !Wizard || !Row || !Row->bBrew || FGloamTradesHand::Of(*Who).Flasks.Num() >= FGloamTradesSave::MostFlasks
		|| !GloamKitchen::CanCook(FGloamTradesHand::Of(*Who), Who->Data().HeroSeed, Brew) || !Spend(GloamCampRules::Eat)) { return false; }
	const FName First = Row->First;
	const FName Second = GloamKitchen::SecondOf(Who->Data().HeroSeed, Brew);
	Who->Change([First, Second, Brew](FGloamHeroSave& Data)
	{
		GloamKitchen::Put(Data.Trades, First, -1);
		GloamKitchen::Put(Data.Trades, Second, -1);
		return GloamKitchen::FillFlask(Data.Trades, Brew);
	});
	if (Wizard->GetTonics() < FGloamTradesHand::Of(*Who).Flasks.Num()) { Wizard->AddTonic(); }      // an empty flask is full again
	return true;
}

bool AGloamCamp::Cook(FName A, FName B, FName& OutMeal, bool& bOutHalf)
{
	using GloamKitchen::ETry;
	UGloamHero* Who = Hero();
	OutMeal = FName();
	bOutHalf = false;
	if (!Who || A == B || GloamKitchen::Have(FGloamTradesHand::Of(*Who), A) <= 0 || GloamKitchen::Have(FGloamTradesHand::Of(*Who), B) <= 0) { return false; }
	const int32 HeroSeed = Who->Data().HeroSeed;
	// One that he has found before is cooked as such: a full belt then says no before anything is lost.
	const FName Known = GloamKitchen::MealOf(HeroSeed, A, B);
	if (!Known.IsNone() && GloamKitchen::Knows(FGloamTradesHand::Of(*Who), Known))
	{
		OutMeal = Known;
		const GloamKitchen::FMeal* Row = GloamKitchen::FindMeal(Known);
		return Row && (Row->bBrew ? Fill(Known) : Eat(Known));
	}
	if (!Spend(GloamCampRules::Eat)) { return false; }
	ETry What = ETry::NotThere;
	Who->Change([&](FGloamHeroSave& Data) { What = GloamKitchen::Try(Data.Trades, HeroSeed, A, B, OutMeal); return What != ETry::NotThere; });
	if (What == ETry::NotThere) { return false; }
	bOutHalf = What == ETry::Half;
	if (What == ETry::Brew)
	{
		const FName Brew = OutMeal;
		Who->Change([Brew](FGloamHeroSave& Data) { return GloamKitchen::FillFlask(Data.Trades, Brew); });
		if (AGloamWizard* Wizard = GetHero(); Wizard && Wizard->GetTonics() < FGloamTradesHand::Of(*Who).Flasks.Num()) { Wizard->AddTonic(); }
	}
	// A failed try never drives out a real dish.
	else if (What == ETry::Dish || FGloamTradesHand::Of(*Who).Dish.IsNone()) { SetDish(OutMeal); }
	FGloamTradesHand::Learn(*Mode, GloamTrades::Fieldcraft, 1, true);
	return true;
}

TArray<FText> AGloamCamp::Ahead() const
{
	TArray<FText> Out;
	const UGloamHero* Who = Hero();
	if (!Who || !Mode) { return Out; }
	const FGloamHeroSave& Data = Who->Data();
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const int32 Next = Info.Floor + 1;
	const bool bBoss = Next % 5 == 0;
	Out.Add(FText::Format(LOCTEXT("Region", "Floor {0}: {1}"), Next, GloamRules::BiomeName(GloamChart::BiomeAt(Data, Next))));
	if (bBoss) { Out.Add(FText::Format(LOCTEXT("BossNext", "There waits {0}"), GloamRules::Foe(GloamOmens::BossOf(Data, Next)).Name)); }
	else { Out.Add(FText::Format(LOCTEXT("BossLater", "At the end of this descent waits {0}"), GloamRules::Foe(GloamOmens::BossOf(Data, GloamChart::LastFloorOf(GloamChart::StretchOf(Next)))).Name)); }
#if GLOAM_CAMP_FORECAST
	auto Say = [&Out, &Data, Next](const FText& Where, int32 Seed)
	{
		if (Seed == 0) { return; }
		const EGloamRoad Road = GloamChart::RoadAt(Data, Next);
		const GloamForecast::FAsk Ask = GloamForecast::Of(Data, Next, Road);
		TArray<FText> Words;
		const EGloamEvent Event = GloamForecast::EventOf(Seed, Ask);
		if (Event != EGloamEvent::None) { Words.Add(GloamRules::EventName(Event)); }
		for (const EGloamOmen Omen : GloamForecast::OmensOf(Seed, Ask)) { Words.Add(GloamRules::OmenName(Omen)); }
		const EGloamFoeKind Leader = GloamForecast::LeaderOf(Seed, Next, Ask.Biome);
		if (Leader < EGloamFoeKind::Count) { Words.Add(FText::Format(LOCTEXT("Tracks", "signs of {0}"), GloamRules::Foe(Leader).Name)); }
		Out.Add(FText::Format(LOCTEXT("Behind", "{0}: {1}"), Where, Words.Num() > 0 ? FText::Join(LOCTEXT("Comma", ", "), Words) : LOCTEXT("Quiet", "nothing stirs")));
	};
	bool bPlates = false;
#if GLOAM_CAMP_HATCHES
	const TArray<GloamHatches::FPlate> Plates = GloamHatches::Offer(Data, Info.Floor, Info.Seed);
	for (int32 Index = 0; Index < Plates.Num(); ++Index)
	{
		bPlates = true;
		const GloamConditions::FRow* Law = GloamConditions::Find(Plates[Index].Way.Condition);
		const FText Danger = GloamHatches::DangerOf(Plates[Index].Way.Danger).Name;
		Say(Law ? FText::Format(LOCTEXT("PlateState", "Hatch {0}, {1}, {2}"), Index + 1, Danger, Law->Name) : FText::Format(LOCTEXT("Plate", "Hatch {0}, {1}"), Index + 1, Danger), Plates[Index].Way.Seed);
	}
#endif
	if (!bPlates) { Say(LOCTEXT("Down", "Down there"), GloamRoadPick::PlannedFloor(Data, Next, GloamChart::RoadAt(Data, Next))); }
#endif
	return Out;
}

// ---------------------------------------------------------------- The night

void AGloamCamp::LieDown()
{
	if (State() != EState::Burning || DawnIn > 0.f) { return; }
	DawnIn = GloamCampLocal::DarkSeconds;
	Mode->DimLights(0.1f, GloamCampLocal::DarkSeconds);
	if (AGloamWizard* Wizard = GetHero()) { Wizard->Perform(EGloamAct::Sit, GloamCampLocal::DarkSeconds); }
	if (Handle.IsValid()) { Handle->SetReady(false); }
}

void AGloamCamp::Dawn()
{
	using namespace GloamCampLocal;
	UGloamHero* Who = Hero();
	const AGloamWizard* Wizard = GetHero();
	if (!Who || State() != EState::Burning) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();

	// While he slept, others got up: whole rooms change places, far from him, so every pack stays together.
	if (Wizard && !Info.bBossFloor)
	{
		const FGloamLayout& Floor = FGloamExtrasHand::Layout(*Mode);
		const AGloamDoors* Doors = AGloamDoors::Find(this);
		TArray<int32> Rooms;
		for (int32 Index = 0; Index < Floor.Rooms.Num(); ++Index)
		{
			if (Index == Floor.StartRoom || Index == RoomNumber || (Doors && Doors->GetPlan().Wing.Rooms.Contains(Index)) || Floor.Rooms[Index].Cells.Num() < 4) { continue; }
			if (FVector::Dist2D(Info.CellToWorld(Floor.Rooms[Index].Centre), Wizard->GetActorLocation()) > Unseen) { Rooms.Add(Index); }
		}
		if (Rooms.Num() > 1)
		{
			FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x3EEDu)));
			const int32 By = Rng.RandRange(1, Rooms.Num() - 1);
			TArray<TArray<AGloamFoe*>> Sleepers;            // all are counted before the first one moves
			for (const int32 Room : Rooms) { Sleepers.Add(FGloamTradesHand::SleepersIn(*Mode, TSet<FIntPoint>(Floor.Rooms[Room].Cells))); }
			for (int32 At = 0; At < Rooms.Num(); ++At) { FGloamTradesHand::Shift(*Mode, Sleepers[At], Rooms[(At + By) % Rooms.Num()], Rng.RandRange(1, 1 << 20)); }
		}
	}

	const int32 Seed = Who->Data().HeroSeed;
	const int32 Stretch = StretchHere(*Mode);
	const int32 Depth = Info.Floor;
	Who->Change([Seed, Stretch, Depth](FGloamHeroSave& Data) { GloamCampRules::Settle(Data.Trades, Seed, Stretch, Depth); return true; });
	const GloamCampRules::FVisitor* Came = GloamCampRules::FindVisitor(FGloamTradesHand::Of(*Who).Night);
	Visit(Came ? Came->Id : FName());
	if (!Came) { Tell(LOCTEXT("Rested", "You slept. Nobody came"), Warm); }
}

void AGloamCamp::Visit(FName WhoComes)
{
	using namespace GloamCampRules;
	const FVisitor* Came = FindVisitor(WhoComes);
	UGloamHero* Who = Hero();
	if (!Came || !Who || !Mode)
	{
		Refresh();
		return;
	}
	if (FGloamTradesHand::Of(*Who).Night != Came->Id) { Who->Change([Came](FGloamHeroSave& Data) { Data.Trades.Night = Came->Id; Data.Trades.bNightDone = false; return true; }); }
	if (Came->Sort == ESort::Bad)
	{
		Trouble = Came->Id == TEXT("Footpads") ? EGives::Footpads : Came->Id == TEXT("NightWarden") ? EGives::Warden : EGives::Pack;
		TroubleIn = BadSeconds;
		if (UGloamUi* Ui = UGloamUi::Get(this)) { Ui->Caption(Came->Name, Came->Says, true); }          // the warning of what comes in a moment
		if (UGloamFx* Fx = GetFx()) { Fx->Cue(Trouble == EGives::Pack ? EGloamCue::HoundBark : Trouble == EGives::Warden ? EGloamCue::Bell : EGloamCue::DoorGrind, Far(700.0, 0), 1.2f); }
	}
	else { ShowGuest(true); }
	Refresh();
}

const GloamCampRules::FVisitor* AGloamCamp::Guest() const
{
	const UGloamHero* Who = Hero();
	if (!Who || State() != EState::Visited) { return nullptr; }
	const GloamCampRules::FVisitor* Came = GloamCampRules::FindVisitor(FGloamTradesHand::Of(*Who).Night);
	return Came && Came->Sort != GloamCampRules::ESort::Bad ? Came : nullptr;
}

void AGloamCamp::ShowGuest(bool bOn)
{
	using namespace GloamCampLocal;
	const GloamCampRules::FVisitor* Came = Guest();
	if (Figure) { Figure->Dissolve(1.6f); Figure = nullptr; }
	if (FigureStand) { FigureStand->SetVisibility(false, true); FigureStand = nullptr; }
	if (!bOn || !Came) { return; }
	const FLook* Look = nullptr;
	for (const FLook& One : Looks) { if (Came->Id == One.Who) { Look = &One; } }
	const FVector At = Place + FVector(150.0, 150.0, 0.0);
	const float Yaw = static_cast<float>((Place - At).Rotation().Yaw);
	const FString Body = Look ? FString(Look->Body) : FString(TEXT("SM_TraderFolk"));
	if (Body.StartsWith(TEXT("SK_")))
	{
		USceneComponent* Seat = MakeSeat(nullptr, At, Yaw);
		Figure = NewObject<UGloamBody>(this);
		Figure->SetupAttachment(Seat);
		Figure->RegisterComponent();
		const float Tall = Came->Id == TEXT("MapChild") ? 0.72f : Came->Id == TEXT("BellGirl") ? 0.86f : 1.f;
		if (Figure->Dress(FName(*Body), EGloamStance::Unarmed, Tall))
		{
			if (Look->Act != EGloamAct::None) { Figure->Act(Look->Act, 3.f, 0.5f); }
			if (const AGloamWizard* Wizard = GetHero()) { Figure->LookAt(Wizard); }
		}
		else { Figure->DestroyComponent(); Figure = nullptr; }
	}
	if (!Figure) { FigureStand = Put(Body.StartsWith(TEXT("SM_")) ? FName(*Body) : FName(TEXT("SM_TraderFolk")), At, Yaw); }
	if (UGloamFx* Fx = GetFx()) { Fx->Motes(EGloamMote::Dust, At, FVector::UpVector, 14, 120.f, 0.8f, 1.4f); if (Came->Id != TEXT("GreyCat")) { Fx->Murmur(EGloamFolk::Marrow, At + FVector(0.0, 0.0, 150.0)); } }
}

bool AGloamCamp::MayAnswer(int32 Index, FText* OutPrice) const
{
	using GloamKitchen::ESort;
	const GloamCampRules::FVisitor* Came = Guest();
	const UGloamHero* Who = Hero();
	const AGloamWizard* Wizard = GetHero();
	if (!Came || !Who || !Wizard || !Came->Answers.IsValidIndex(Index)) { return false; }
	const GloamCampRules::FPrice& Price = Came->Answers[Index].Price;
	const FGloamTradesSave& Save = FGloamTradesHand::Of(*Who);
	const EGloamPart Part = GloamParts::OfRegion(Mode->GetFloorInfo().Biome);
	const int32 Filings = GloamCampRules::PriceOf(Price, Mode->GetFloorInfo().Floor, GloamTrades::PriceShare(Save));
	if (OutPrice)
	{
		*OutPrice = Filings > 0 ? FText::Format(LOCTEXT("PFilings", "{0} filings"), GloamRules::ShortNumber(Filings))
			: Price.Tonics > 0 ? FText::Format(LOCTEXT("PTonics", "{0} {0}|plural(one=tonic,other=tonics)"), Price.Tonics)
			: Price.Herbs > 0 ? FText::Format(LOCTEXT("PHerbs", "{0} herbs, you have {1}"), Price.Herbs, GloamKitchen::HaveAny(Save, ESort::Herb))
			: Price.Parts > 0 ? FText::Format(LOCTEXT("PParts", "{0} x {1}"), Price.Parts, GloamParts::Name(Part)) : LOCTEXT("PNone", "Costs nothing");
	}
	return Who->Data().Filings >= Filings && Wizard->GetTonics() >= Price.Tonics && GloamKitchen::HaveAny(Save, ESort::Herb) >= Price.Herbs
		&& (Price.Parts <= 0 || GloamParts::Have(Who->Data(), Part) >= Price.Parts);
}

void AGloamCamp::Answer(int32 Index)
{
	const GloamCampRules::FVisitor* Came = Guest();
	UGloamHero* Who = Hero();
	AGloamWizard* Wizard = GetHero();
	if (!Came || !Who || !Wizard || !MayAnswer(Index)) { return; }
	const GloamCampRules::FAnswer Said = Came->Answers[Index];
	const int32 Filings = GloamCampRules::PriceOf(Said.Price, Mode->GetFloorInfo().Floor, GloamTrades::PriceShare(FGloamTradesHand::Of(*Who)));
	if (Filings > 0 && !Who->SpendFilings(Filings)) { return; }
	if (Said.Price.Tonics > 0) { FGloamTradesHand::TakeTonic(*Wizard, Said.Price.Tonics); }
	if (Said.Price.Parts > 0) { FGloamTradesHand::PayParts(*Who, Mode->GetFloorInfo().Biome, Said.Price.Parts); }
	const int32 Herbs = Said.Price.Herbs;
	Who->Change([Herbs](FGloamHeroSave& Data)
	{
		if (Herbs > 0) { GloamKitchen::TakeAny(Data.Trades, GloamKitchen::ESort::Herb, Herbs); }
		Data.Trades.bNightDone = true;                  // before the gifts: loading again brings none a second time
		return true;
	});
	if (Filings > 0) { FGloamTradesHand::Learn(*Mode, GloamTrades::Bargaining, 1, true); }
	ShowGuest(false);
	Give(Said.Gives);
	Give(Said.Also);
	Refresh();
}

void AGloamCamp::Give(GloamCampRules::EGives What)
{
	using GloamCampRules::EGives;
	UGloamHero* Who = Hero();
	AGloamWizard* Wizard = GetHero();
	if (!Who || !Wizard) { return; }
	const FGloamFloorInfo& Info = Mode->GetFloorInfo();
	const FVector At = Place + FVector(210.0, 0.0, 0.0);
	const int32 Seed = static_cast<int32>(HashCombine(static_cast<uint32>(Info.Seed), 0x9167u));
	switch (What)
	{
	case EGives::Tonic: Wizard->AddTonic(); break;
	case EGives::Gift: FGloamExtrasHand::DropLoot(*Mode, At, 1, 0.15f, EGloamRarity::Gilded); break;
	case EGives::Lens: FGloamTradesHand::Lens(*Mode, At, 0.15f); break;
	case EGives::Mended: Wizard->Heal(Wizard->GetMaxHealth()); break;
	case EGives::Map:
	{
		TArray<FIntPoint> Cells;
		for (int32 X = 0; X < Info.Width; ++X) { for (int32 Y = 0; Y < Info.Height; ++Y) { if (Info.IsOpen(FIntPoint(X, Y))) { Cells.Add(FIntPoint(X, Y)); } } }
		FGloamExtrasHand::ShowCells(*Mode, Cells);
		Tell(LOCTEXT("Map", "The whole floor is on your map"));
		break;
	}
	case EGives::Secret:
	{
		const FGloamLayout& Floor = FGloamExtrasHand::Layout(*Mode);
		for (int32 Index = 0; Index < Floor.Secrets.Num(); ++Index)
		{
			if (FGloamTradesHand::IsSecretOpen(*Mode, Index)) { continue; }
			Marks.Add(Info.CellToWorld(Floor.Secrets[Index].Throat));
			Tell(LOCTEXT("Secret", "The way to a hidden room is on your map"));
			return;
		}
		// None here, or all found: a chest nobody has opened will do, else a little for the purse.
		const FIntPoint Chest = FGloamExtrasHand::LeftChest(*Mode);
		if (Chest.X >= 0) { Marks.Add(Info.CellToWorld(Chest)); Tell(LOCTEXT("Chest", "A chest that nobody has opened is on your map")); }
		else { Who->AddFilings(10 * (10 + Info.Floor)); }
		break;
	}
	case EGives::Recipe:
	{
		FName Learned;
		Who->Change([&Learned, Seed](FGloamHeroSave& Data) { Learned = GloamKitchen::Teach(Data.Trades, Seed); return !Learned.IsNone(); });
		if (const GloamKitchen::FMeal* Row = GloamKitchen::FindMeal(Learned)) { Tell(FText::Format(LOCTEXT("Taught", "You know {0} now"), Row->Name)); }
		break;
	}
	case EGives::Luck: { FGloamAffix Line; Line.Stat = EGloamStat::Luck; Line.Value = 0.2f; Who->AddBoon(Line); Tell(LOCTEXT("Luck", "A fifth more luck until the next hatch")); break; }
	case EGives::Herbs:
	{
		const TArray<FName> Got = GloamKitchen::Found(GloamKitchen::ESort::Herb, GloamIndex(Info.Biome), Seed, 3);
		Who->Change([&Got](FGloamHeroSave& Data) { for (const FName Food : Got) { GloamKitchen::Put(Data.Trades, Food, 1); } return true; });
		Tell(LOCTEXT("Herbs", "Three herbs for the bag"));
		break;
	}
	case EGives::Parts:
		FGloamTradesHand::GiveParts(*Who, Info.Biome, 5);
		Tell(FText::Format(LOCTEXT("Parts", "5 x {0}"), GloamParts::Name(GloamParts::OfRegion(Info.Biome))));
		break;
	case EGives::Friend:
		Who->Change([](FGloamHeroSave& Data) { Data.Trades.Friends = FMath::Min(9, Data.Trades.Friends + 1); return true; });
		Tell(LOCTEXT("Friend", "Somebody knows now where your fires burn, and will come back"));
		break;
	case EGives::Footpads: case EGives::Warden: case EGives::Pack:
		Trouble = What;
		TroubleIn = GloamCampRules::BadSeconds;
		Tell(LOCTEXT("Followed", "He was followed. Get up"), GloamCampLocal::Alarm);
		break;
	default: break;
	}
}

FVector AGloamCamp::Far(double Reach, int32 Turn) const
{
	// The furthest open spot in this direction, so that nobody comes out of a wall.
	const double Angle = Clock + Turn * 2.1;
	return Mode->ClampToFloor(Place, Place + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Reach);
}

void AGloamCamp::BadOnes()
{
	using GloamCampRules::EGives;
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	const EGives What = Trouble;
	Trouble = EGives::Nothing;
	Who->Change([](FGloamHeroSave& Data) { Data.Trades.bNightDone = true; return true; });
	const float Budget = FMath::Clamp(GloamRules::FoeBudget(Mode->GetFloorInfo().Floor) * 0.13f, 3.f, 7.f);
	if (What == EGives::Warden)
	{
		FVector Spot;
		double Best = 0.0;
		FVector From = Place;
		for (int32 Turn = 0; Turn < 6; ++Turn) { const FVector Try = Far(900.0, Turn); const double Way = FVector::Dist2D(Try, Place); if (Way > Best) { Best = Way; From = Try; } }
		if (FGloamExtrasHand::Flow(*Mode).FindFreeNear(From, 60.f, Spot)) { FGloamExtrasHand::Elite(*Mode, Spot, true); }
	}
	else { FGloamTradesHand::Pack(*Mode, Place, 650.f, 1200.f, Budget, What == EGives::Pack); }
	// Every one of them leaves something behind: it lies by the fire, for whoever is still standing there.
	FGloamExtrasHand::DropLoot(*Mode, Place + FVector(-190.0, 0.0, 0.0), 1, 0.1f, EGloamRarity::Etched);
	Refresh();
}

// ---------------------------------------------------------------- Every frame

void AGloamCamp::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Mode || !Mode->IsFloorReady() || FGloamExtrasHand::IsReopening(*Mode)) { return; }
	const AGloamWizard* Wizard = GetHero();
	const bool bNear = Wizard && FVector::DistSquared2D(Wizard->GetActorLocation(), Place) < FMath::Square(700.0);
	if (!bStarted)
	{
		bStarted = true;
		const UGloamHero* Who = Hero();
		if (Who && FGloamTradesHand::Of(*Who).ShelfSeed == Mode->GetFloorInfo().Seed && Shelf.IsValid()) { Shelf->SetReady(false); Shelf->SetLight(FLinearColor::White, 0.f); if (Dried) { Dried->SetVisibility(false, true); } }
		Refresh();
		if (Guest()) { ShowGuest(true); }
	}
	Clock += DeltaTime;
	if (DawnIn > 0.f && (DawnIn -= DeltaTime) <= 0.f) { Dawn(); }
	if (TroubleIn > 0.f && (TroubleIn -= DeltaTime) <= 0.f) { BadOnes(); }
	// He left the game while bad ones were on their way: they come when he is back at the fire, again with time to stand up.
	else if (TroubleIn <= 0.f && bNear && Trouble == GloamCampRules::EGives::Nothing && State() == EState::Visited && !Guest())
	{
		const UGloamHero* Who = Hero();
		Visit(Who ? FGloamTradesHand::Of(*Who).Night : FName());
	}
	if (Fire && bBurns) { Fire->SetIntensity(GloamCampLocal::FireCandela * (0.86f + 0.1f * FMath::Sin(Clock * 9.1f) + 0.06f * FMath::Sin(Clock * 23.7f))); }
	if (Wizard) { const FVector Here = Wizard->GetActorLocation(); Marks.RemoveAll([&Here](const FVector& At) { return FVector::DistSquared2D(At, Here) < FMath::Square(420.0); }); }
	if (!bBurns || !Wizard || FVector::DistSquared2D(Wizard->GetActorLocation(), Place) > FMath::Square(2200.0)) { return; }
	MoteClock -= DeltaTime;
	if (MoteClock > 0.f) { return; }
	MoteClock = 0.12f;
	if (UGloamFx* Fx = GetFx())
	{
		Fx->Motes(EGloamMote::Ember, Place + FVector(0.0, 0.0, 45.0), FVector::UpVector, 2, 130.f, 0.35f, 1.f);
		if (FMath::FRand() < 0.3f) { Fx->Motes(EGloamMote::Smoke, Place + FVector(0.0, 0.0, 90.0), FVector::UpVector, 1, 90.f, 0.3f, 1.2f); }
	}
}

void AGloamCamp::AddMarks(TArray<FVector>& Out) const { Out.Append(Marks); }

#undef LOCTEXT_NAMESPACE
