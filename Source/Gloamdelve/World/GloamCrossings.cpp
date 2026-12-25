#include "World/GloamCrossings.h"
#include "Rules/GloamNoticeTalk.h"

#include "Gloamdelve.h"
#include "GloamBody.h"
#include "GloamFoe.h"
#include "GloamFx.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamRules.h"
#include "GloamUi.h"
#include "GloamWizard.h"
#include "Hero/GloamVowHand.h"
#include "Foes/GloamCompanyKeeper.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Rules/GloamChart.h"
#include "Rules/GloamChoices.h"
#include "Rules/GloamDeeds.h"
#include "Rules/GloamHarbour.h"
#include "Rules/GloamStories.h"
#include "Ui/GloamTalkPage.h"
#include "Ui/GloamWords.h"
#include <algorithm>
#include "World/GloamChoicesHand.h"
#include "World/GloamErrandsBelow.h"
#include "World/GloamGroundTaken.h"
#include "World/GloamGuest.h"
#include "World/GloamKneel.h"

#if __has_include("World/GloamHatches.h")
#include "World/GloamHatches.h"
#endif

#define LOCTEXT_NAMESPACE "GloamCrossings"

namespace GloamCrossingsLocal
{
	using namespace GloamStoryCore;

	const FLinearColor Amber(1.f, 0.58f, 0.22f);
	const FLinearColor Teal(0.05f, 0.75f, 0.62f);
	const FLinearColor Coral(1.f, 0.25f, 0.20f);
	const FLinearColor Lamp(1.f, 0.76f, 0.42f);

	constexpr float SceneRoom = 230.f;              // free floor around the middle of a scene
	constexpr float AmbushReach = 620.f;
	constexpr float RoomReach = 460.f;
	constexpr float EliteReach = 780.f;
	constexpr float PriceAfter = 3.f;               // seconds of play: the floor has been looked at by then
	constexpr float BadHealth = 0.35f;
	constexpr float HelpAfter = 0.4f;               // so long it has to be bad
	constexpr int32 ManyFoes = 3;
	constexpr float CollectorHealth = 1.6f;
	const FName MenuRow(TEXT("Crossing"));

	// The daily floor is the same for everybody and its hero is only lent, so nobody has a past there.
	bool HasPast(const UObject* World)
	{
		const UGloamGameInstance* Game = UGloamGameInstance::Get(World);
		return Game && !Game->IsLent();
	}

	bool MenuHas(const FGloamHeroSave& Hero, const FGloamFloorInfo& Info) { return GloamHatches::MenuOf(Hero, Info.Floor, Info.Seed).Has(MenuRow); }

	FVector ToSide(const FVector& At, int32 Right, int32 Back)
	{
		// As the player sees it: right is right, and back is away from the camera.
		const FVector Away = FRotator(0.f, GloamConst::CameraYaw, 0.f).Vector();
		return At + FVector(-Away.Y, Away.X, 0.0) * Right + Away * Back;
	}

	FName PictureOf(const FStory& Story)
	{
		const std::string Body = !Story.Bodies.empty() ? Story.Bodies[0].Name : std::string();
		return Body.size() > 3 ? FName(*(TEXT("T_Talk_") + GloamStories::Text(Body.substr(3)))) : FName(TEXT("T_Talk_Letter"));
	}

	bool IsLetter(EForm Form) { return Form == EForm::Letter || Form == EForm::Gift; }
}

// ---------------------------------------------------------------- The subsystem

UGloamCrossings* UGloamCrossings::Get(const UObject* WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	return World ? World->GetSubsystem<UGloamCrossings>() : nullptr;
}

bool UGloamCrossings::DoesSupportWorldType(const EWorldType::Type WorldType) const { return WorldType == EWorldType::Game || WorldType == EWorldType::PIE; }

void UGloamCrossings::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	Ear = GloamDeeds::OnDeed().AddUObject(this, &UGloamCrossings::Heard);
	GloamStories::Book();                           // read now, and not while somebody plays
	GloamChoices::Introduce();
}

void UGloamCrossings::Deinitialize()
{
	GloamDeeds::OnDeed().Remove(Ear);
	Super::Deinitialize();
}

TStatId UGloamCrossings::GetStatId() const { RETURN_QUICK_DECLARE_CYCLE_STAT(UGloamCrossings, STATGROUP_Tickables); }

AGloamGameMode* UGloamCrossings::Delve() const { return AGloamGameMode::Get(this); }
UGloamHero* UGloamCrossings::Hero() const { return UGloamGameInstance::HeroOf(this); }

const GloamStoryCore::FStory* UGloamCrossings::StoryOf(const FScene& Scene) const
{
	using namespace GloamCrossingsLocal;
	if (Scene.Story.empty()) { return nullptr; }
	const EKind Kind = Scene.What == EScene::Crossing ? EKind::Crossing : Scene.What == EScene::Rumour ? EKind::Rumour : Scene.What == EScene::Collector ? EKind::Talk : EKind::Echo;
	return GloamStories::Book().Find(Kind, Scene.Story);
}

void UGloamCrossings::Tell(const FString& Line, const FLinearColor& Colour) const
{
	if (Line.IsEmpty()) { return; }
	if (UGloamUi* Screens = UGloamUi::Get(this)) { Screens->Toast(FText::FromString(Line), Colour); }
}

void UGloamCrossings::Forget()
{
	// Usable things go with the floor by themselves; people are ours.
	for (const FScene& One : Scenes) { for (const TWeakObjectPtr<AGloamGuest>& Each : One.Folk) { if (AGloamGuest* Guest = Each.Get()) { Guest->Destroy(); } } }
	Scenes.Reset();
	Doings.Reset();
	Taken.Reset();
	Marked.Reset();
	Offered.clear();
	if (AGloamGuest* Friend = Helper.Get()) { Friend->Destroy(); }
	Helper = nullptr;
	Collector = nullptr;
	Help = NAME_None;
	Carry = 0;
	LateDebt = INDEX_NONE;
	BadFor = 0.f;
	bSecrets = bChests = bHatch = bFoes = false;
}

void UGloamCrossings::Heard(const UWorld* World, const FGloamDeed& Deed)
{
	if (World != GetWorld()) { return; }
	const auto Count = [this](GloamStoryCore::EWork Work, int32 By)
	{
		UGloamHero* Who = Hero();
		if (!Who || Who->Data().Choices.Debts.Num() == 0) { return; }
		bool bFree = false;
		Who->Change([Work, By, &bFree](FGloamHeroSave& Data)
		{
			const TArray<FGloamDebt> Before = Data.Choices.Debts;
			bFree = GloamChoices::Worked(Data, Work, By);
			return bFree || Before.ContainsByPredicate([Work](const FGloamDebt& One) { return One.Need > 0 && One.Work == static_cast<int32>(Work); });
		});
		if (bFree)
		{
			if (UGloamUi* Screens = UGloamUi::Get(this)) { Screens->Banner(LOCTEXT("WorkedOff", "Worked off"), LOCTEXT("WorkedOffUnder", "You owe Madam Tally nothing. She has crossed you out, twice")); }
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::BountyDone); }
			if (const AGloamWizard* Wizard = AGloamWizard::Find(this)) { StoryPiece(false, Wizard->GetActorLocation()); }
		}
	};
	switch (Deed.What)
	{
	case EGloamDeed::FoeFell:
		Count(GloamStoryCore::EWork::Foes, 1);
		if (Deed.bElite) { Count(GloamStoryCore::EWork::Elites, 1); }
		break;
	case EGloamDeed::ChestOpened: Count(GloamStoryCore::EWork::Chests, 1); break;
	default: break;
	}
}

// ---------------------------------------------------------------- Arriving

void UGloamCrossings::Enter(const AGloamGameMode& Mode, UGloamHero& Who, int32 Floor)
{
	if (UGloamCrossings* Before = Get(&Mode)) { Before->Forget(); }        // nobody of the last floor stands in the new one
	if (!GloamCrossingsLocal::HasPast(&Mode)) { return; }
	Who.Change([Floor](FGloamHeroSave& Data) { return GloamChoices::Enter(Data, Floor); });
}

void UGloamCrossings::Arrived(AGloamGameMode& Mode)
{
	using namespace GloamCrossingsLocal;
	Forget();
	if (UGloamKneel* Mercy = UGloamKneel::Get(this)) { Mercy->Arrived(); }
	UGloamHero* Who = Hero();
	if (!Who || !HasPast(this)) { return; }
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	if (Info.IsMooring()) { ArriveHome(Mode); return; }
	if (Info.Floor < 1) { return; }

	const bool bPlace = MenuHas(Who->Data(), Info);
	if (GloamGroundTaken::IsJourney(Info))
	{
		// A barge, or a floor that falls: nobody stands about there, and nobody has time to read.
		Who->Change([bPlace](FGloamHeroSave& Data) { GloamChoices::Postpone(Data, bPlace); return true; });
		return;
	}
	const UGloamHarbour* Harbour = UGloamHarbour::Get(this);
	const TArray<FName> Pile = Harbour ? Harbour->Data().Crossings : TArray<FName>();
	FName Crossing;
	Who->Change([&](FGloamHeroSave& Data)
	{
		const FName Before = Data.Choices.Here.Crossing;
		Crossing = GloamChoices::CrossingHere(Data, Pile, Info.Biome, Info.Floor, bPlace);
		return Data.Choices.Here.Crossing != Before;
	});
	if (!Crossing.IsNone()) { PlaceCrossing(Mode, Crossing); }
	const FGloamChoiceHere& Here = Who->Data().Choices.Here;
	if (!Here.Echo.IsNone() && !Here.bEchoOver) { PlaceEcho(Mode, Here.Echo); }
	PlaceCollector(Mode);
	PlaceRumour(Mode);
}

int32 UGloamCrossings::Build(AGloamGameMode& Mode, EScene What, const GloamStoryCore::FStory& Story, const FVector& At)
{
	using namespace GloamCrossingsLocal;
	const int32 Index = Scenes.AddDefaulted();
	FScene& Scene = Scenes[Index];
	Scene.What = What;
	Scene.Story = Story.Id;
	Scene.At = At;
	for (const FLook& One : Story.Things)
	{
		FVector There = ToSide(At, One.Right, One.Back);
		if (!FGloamChoicesHand::Free(Mode, There, 40.f, There)) { continue; }
		if (AGloamErrandThing* Thing = FGloamChoicesHand::Lay(Mode, GloamStories::Name(One.Name), static_cast<float>(One.Largest), There)) { Scene.Things.Add(Thing); }
	}
	for (const FLook& One : Story.Bodies)
	{
		FVector There = ToSide(At, One.Right, One.Back);
		if (!FGloamChoicesHand::Free(Mode, There, AGloamGuest::Trunk0 + 8.f, There)) { continue; }
		if (AGloamGuest* Guest = FGloamChoicesHand::Stand(Mode, GloamStories::Name(One.Name), One.Act, There, true)) { Scene.Folk.Add(Guest); }
	}
	return Index;
}

void UGloamCrossings::PlaceCrossing(AGloamGameMode& Mode, FName Id)
{
	using namespace GloamCrossingsLocal;
	const FStory* Story = GloamStories::Book().Find(EKind::Crossing, GloamStories::Std(Id));
	FRandomStream Rng(static_cast<int32>(Mix(static_cast<uint32>(Mode.GetFloorInfo().Seed), 0xC1u)));
	FVector At;
	if (!Story || !FGloamChoicesHand::FindPlace(Mode, Rng, SceneRoom, Taken, At)) { return; }        // it stays the crossing of this step: a fall brings another floor
	FScene& Scene = Scenes[Build(Mode, EScene::Crossing, *Story, At)];
	if (AGloamUsable* Use = FGloamChoicesHand::Listener(Mode, At))
	{
		Use->SetVerb(Story->Bodies.empty() ? LOCTEXT("VerbLook", "Look closer") : FText::Format(LOCTEXT("VerbTalk", "Speak with {0}"), FText::FromString(GloamStories::Text(Story->Speaker))));
		Use->SetLight(Lamp, 26.f, 850.f);
		Use->OnUsed.BindUObject(this, &UGloamCrossings::Used, Scenes.Num() - 1);
		Scene.Use = Use;
	}
}

void UGloamCrossings::PlaceEcho(AGloamGameMode& Mode, FName Id)
{
	using namespace GloamCrossingsLocal;
	const FStory* Story = GloamStories::Book().Find(EKind::Echo, GloamStories::Std(Id));
	if (!Story) { return; }
	if (Story->Form == EForm::Help) { Help = Id; return; }

	FRandomStream Rng(static_cast<int32>(Mix(static_cast<uint32>(Mode.GetFloorInfo().Seed), 0xC2u)));
	FVector At = AGloamWizard::Find(this) ? AGloamWizard::Find(this)->GetActorLocation() : FVector::ZeroVector;
	const bool bByHand = IsLetter(Story->Form) || Story->Form == EForm::Visitor || Story->Form == EForm::Trader || !Story->Answers.empty();
	if (IsLetter(Story->Form)) { if (!FGloamChoicesHand::NearStart(Mode, 45.f, At) && !FGloamChoicesHand::FindPlace(Mode, Rng, 60.f, Taken, At)) { return; } }
	else if (Story->Form != EForm::Price && !FGloamChoicesHand::FindPlace(Mode, Rng, bByHand ? SceneRoom : 120.f, Taken, At)) { return; }

	const int32 Index = Build(Mode, EScene::Echo, *Story, At);
	FScene& Scene = Scenes[Index];
	if (!bByHand)
	{
		if (Story->Form == EForm::Price) { Scene.After = PriceAfter; }
		else { Scene.Reach = Story->Form == EForm::Elite ? EliteReach : Story->Form == EForm::Room ? RoomReach : AmbushReach; }
		return;
	}
	if (IsLetter(Story->Form))
	{
		// It lies where he comes in, so that it is found before the floor begins.
		if (AGloamErrandThing* Paper = FGloamChoicesHand::Lay(Mode, Story->Form == EForm::Letter ? FName(TEXT("SM_Story_Letter")) : FName(TEXT("SM_Story_Parcel")), Story->Form == EForm::Letter ? 46.f : 74.f, At)) { Scene.Things.Add(Paper); }
	}
	if (AGloamUsable* Use = FGloamChoicesHand::Listener(Mode, At))
	{
		Use->SetVerb(Story->Form == EForm::Letter ? LOCTEXT("VerbLetter", "Read the letter") : Story->Form == EForm::Gift ? LOCTEXT("VerbGift", "Open what was left for you")
			: Story->Bodies.empty() ? LOCTEXT("VerbLook", "Look closer") : FText::Format(LOCTEXT("VerbTalk", "Speak with {0}"), FText::FromString(GloamStories::Text(Story->Speaker))));
		Use->SetLight(Lamp, 26.f, 850.f);
		Use->OnUsed.BindUObject(this, &UGloamCrossings::Used, Index);
		Scene.Use = Use;
		Scene.bMarked = true;                       // something of his own: he may go straight to it
	}
	if (!IsLetter(Story->Form)) { Tell(GloamStories::Text(Story->Why), Story->Mood == EMood::Bad ? Coral : Amber); }
}

void UGloamCrossings::PlaceRumour(AGloamGameMode& Mode)
{
	using namespace GloamCrossingsLocal;
	const UGloamHero* Who = Hero();
	const FGloamFloorInfo& Info = Mode.GetFloorInfo();
	if (!Who || Info.bBossFloor || Who->Data().Choices.Here.bRumour) { return; }
	const FGloamRumour* Told = GloamChoices::RumourOf(Who->Data(), Info.Floor, Info.Road);
	const FStory* Story = Told && !Told->bFound ? GloamStories::Book().Find(EKind::Rumour, GloamStories::Std(Told->Id)) : nullptr;
	FRandomStream Rng(static_cast<int32>(Mix(static_cast<uint32>(Info.Seed), 0xC6u)));
	FVector At;
	if (!Story || !FGloamChoicesHand::FindPlace(Mode, Rng, 150.f, Taken, At)) { return; }
	FScene& Scene = Scenes[Build(Mode, EScene::Rumour, *Story, At)];
	Scene.Reach = EliteReach;
	Scene.bMarked = true;                           // they said where it is; whether it is there, he will see
	Tell(TEXT("They spoke of this floor at the harbor. The place is on your map"), Amber);
}

// ---------------------------------------------------------------- Speaking

void UGloamCrossings::Used(AGloamUsable* Thing, AGloamWizard* Wizard, int32 Index)
{
	if (!Scenes.IsValidIndex(Index)) { return; }
	if (Scenes[Index].bShop)
	{
		UGloamUi* Screens = UGloamUi::Get(this);
		if (Screens && GloamTalk::IsCalm(this) && !GloamVowWorld::Stops(this, EGloamVowAct::Deal)) { Screens->OpenScreen(EGloamScreen::Trader); }
		return;
	}
	if (Scenes[Index].bSpent) { return; }
	switch (Scenes[Index].What)
	{
	case EScene::Collector: SpeakCollector(Index); break;
	case EScene::Village:   SpeakVillage(); break;
	default:                Speak(Index); break;
	}
}

void UGloamCrossings::Speak(int32 Index)
{
	using namespace GloamCrossingsLocal;
	const FScene& Scene = Scenes[Index];
	const FStory* Story = StoryOf(Scene);
	const UGloamHero* Who = Hero();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const AGloamGameMode* Mode = Delve();
	if (!Story || !Who || !Wizard || !Mode) { return; }
	if (!GloamTalk::IsCalm(this)) { Tell(TEXT("Not while somebody is after you"), Coral); return; }

	FGloamTalk Talk;
	Talk.Title = GloamStories::Text(Scene.What == EScene::Echo ? Story->Why : Story->Name);
	Talk.Speaker = GloamStories::Text(Story->Speaker);
	Talk.Picture = PictureOf(*Story);
	for (const std::string& Line : Story->Says) { Talk.Lines.Add(GloamStories::Text(Line)); }

	const int32 Floor = Mode->GetFloorInfo().Floor;
	Offered.clear();
	for (const FOffer& One : Offers(*Story, GloamStories::WhoIs(Who->Data(), Floor, Wizard->HealthFraction(), Wizard->GetTonics())))
	{
		if (One.State == EOpen::Hidden) { continue; }
		const FAnswer& Answer = Story->Answers[One.Answer];
		FGloamTalkAnswer& Line = Talk.Answers.AddDefaulted_GetRef();
		Line.Text = GloamStories::Text(Answer.Text);
		Line.Hint = GloamStories::Text(Answer.Hint);
		Line.Price = GloamStories::Text(One.Price);
		if (One.State == EOpen::Grey) { Line.Why = GloamStories::Text(One.Why); }
		Offered.push_back(One);
	}
	Talk.Chosen = [this, Index](int32 Which) { return Scenes.IsValidIndex(Index) && Which >= 0 && Which < static_cast<int32>(Offered.size()) ? Answered(Index, Offered[Which]) : FString(); };
	Talk.After = [this, Index](int32 Which) { Spoken(Index, Which); };
	if (GloamTalk::Open(this, MoveTemp(Talk)))
	{
		for (const TWeakObjectPtr<AGloamGuest>& One : Scene.Folk) { if (AGloamGuest* Guest = One.Get()) { Guest->Speak(2.4f); break; } }
	}
}

FString UGloamCrossings::Answered(int32 Index, const GloamStoryCore::FOffer& Offer)
{
	using namespace GloamCrossingsLocal;
	FScene& Scene = Scenes[Index];
	const FStory* Story = StoryOf(Scene);
	UGloamHero* Who = Hero();
	AGloamGameMode* Mode = Delve();
	if (Scene.bSpent || !Story || !Who || !Mode) { return FString(); }
	const int32 Floor = Mode->GetFloorInfo().Floor;
	const FStory Copy = *Story;                     // the book may be read again while the box is open
	const FAnswer& Answer = Copy.Answers[Offer.Answer];
	const bool bTrial = Scene.bTrial;
	const bool bDone = Who->Change([&](FGloamHeroSave& Data)
	{
		if (!GloamChoices::Answer(Data, Copy, Offer, Floor)) { return false; }
		if (Scene.What == EScene::Echo && !bTrial) { GloamChoices::EchoIsOver(Data); }
		// Whoever uses a trade gets better at it.
		for (const FNeed& Need : Answer.Needs) { if (Need.Kind == ENeed::Trade) { GloamStories::Teach(Data, *GloamStories::Text(Need.Name), 1); } }
		return true;
	});
	if (!bDone) { return FString(); }
	Scene.bSpent = true;
	FGloamChoicesHand::PayBody(*Mode, Offer.Tonics, Offer.Health);
	if (Scene.What == EScene::Crossing && !bTrial)
	{
		const FName Id = GloamStories::Name(Copy.Id);
		if (UGloamHarbour* Harbour = UGloamHarbour::Get(this)) { Harbour->Change([Id](FGloamHarbourSave& Data) { GloamChoices::MovePile(Data, Id); return true; }); }
	}
	if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }

	std::vector<FDo> List = Copy.Does;
	if (Scene.bDid) { List.clear(); }
	List.insert(List.end(), Answer.Does.begin(), Answer.Does.end());
	Scene.bDid = true;
	DoSoon(std::move(List), Scene.At, GloamChoices::SeedOf(Who->Data(), Hash(Copy.Id + Answer.Id)));
	const FString Reply = GloamStories::Text(Answer.Reply);
	return Reply.IsEmpty() ? FString(TEXT(" ")) : Reply;
}

void UGloamCrossings::Spoken(int32 Index, int32 Which)
{
	if (!Scenes.IsValidIndex(Index)) { return; }
	FScene& Scene = Scenes[Index];
	const GloamStoryCore::FStory* Story = StoryOf(Scene);
	if (Which == INDEX_NONE)
	{
		// Without answers the reading was all: it brings what it brings. With answers he may come back.
		if (!Story || !Story->Answers.empty() || Scene.bSpent) { return; }
		Scene.bSpent = true;
		// Who was let go and thinks of it kindly may send more than words.
		if (!Scene.bTrial && Story->Id.starts_with("Spared") && Story->Mood == GloamStoryCore::EMood::Good) { StoryPiece(true, Scene.At); }
		if (!Scene.bDid) { DoSoon(Story->Does, Scene.At, Hero() ? GloamChoices::SeedOf(Hero()->Data(), GloamStoryCore::Hash(Story->Id)) : 1u); }
		Scene.bDid = true;
		EchoOver(Scene);
	}
	if (Which != INDEX_NONE) { UGloamCompanyKeeper::Notice(this, GloamNotice::OfStory(Story, Which >= 0 && Which < static_cast<int32>(Offered.size()) ? &Offered[Which] : nullptr)); }           // whoever is along may have something to say about it
	using GloamStoryCore::EDo;
	const auto Has = [Story, Which, this](std::initializer_list<EDo> Verbs)
	{
		const auto In = [Verbs](const std::vector<GloamStoryCore::FDo>& List)
			{ return std::any_of(List.begin(), List.end(), [Verbs](const GloamStoryCore::FDo& One) { return std::find(Verbs.begin(), Verbs.end(), One.Verb) != Verbs.end(); }); };
		const bool bAnswer = Which >= 0 && Which < static_cast<int32>(Offered.size()) && Offered[Which].Answer < static_cast<int32>(Story->Answers.size());
		return In(Story->Does) || (bAnswer && In(Story->Answers[Offered[Which].Answer].Does));
	};
	if (Story && Has({ EDo::Shop }))
	{
		Scene.bShop = true;                         // he may be asked again as long as this floor lasts
		if (AGloamUsable* Use = Scene.Use.Get()) { Use->SetVerb(LOCTEXT("VerbTrade", "Trade")); return; }
	}
	// Whoever fights or walks along now does not run away as well.
	Ends(Scene, !Scene.bShop, Story && Has({ EDo::Fight, EDo::Elite, EDo::Helper }));
}

void UGloamCrossings::Ends(FScene& Scene, bool bGo, bool bAtOnce)
{
	AGloamGameMode* Mode = Delve();
	if (AGloamUsable* Use = Scene.Use.Get()) { Use->SetReady(false); Use->SetLight(FLinearColor::White, 0.f); }
	Scene.Use = nullptr;
	if (!bGo) { return; }
	for (const TWeakObjectPtr<AGloamGuest>& One : Scene.Folk)
	{
		AGloamGuest* Guest = One.Get();
		if (!Guest) { continue; }
		if (Mode) { FGloamChoicesHand::Unblock(*Mode, Guest->GetActorLocation()); }
		if (!bAtOnce) { Guest->Leave(); continue; }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Smoke, Guest->GetActorLocation(), FVector::UpVector, 22, 120.f, 0.8f); }
		Guest->Destroy();
	}
	Scene.Folk.Reset();
}

void UGloamCrossings::EchoOver(const FScene& Scene)
{
	UGloamHero* Who = Hero();
	if (Who && Scene.What == EScene::Echo && !Scene.bTrial) { Who->Change([](FGloamHeroSave& Data) { GloamChoices::EchoIsOver(Data); return true; }); }
}

// ---------------------------------------------------------------- What begins by itself

void UGloamCrossings::Begins(int32 Index)
{
	using namespace GloamCrossingsLocal;
	FScene& Scene = Scenes[Index];
	UGloamHero* Who = Hero();
	if (Scene.bSpent || !Who) { return; }
	Scene.bSpent = true;
	UGloamUi* Screens = UGloamUi::Get(this);
	if (Scene.What == EScene::Ambush)
	{
		FDo Now = Scene.Then;
		Now.Verb = EDo::Fight;
		if (Screens) { Screens->Caption(FText::GetEmpty(), LOCTEXT("AmbushLine", "Somebody has been waiting for you"), true); }
		if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::BossWake, Scene.At, 1.35f); }
		DoSoon({ Now }, Scene.At, GloamChoices::SeedOf(Who->Data(), 0xA3u + Index));
		return;
	}
	const FStory* Story = StoryOf(Scene);
	if (!Story) { return; }
	if (Scene.What == EScene::Rumour)
	{
		const FName Told = GloamStories::Name(Story->Id);
		bool bTrue = Scene.bTrial;
		const bool bTrial = Scene.bTrial;
		Who->Change([Told, bTrial, &bTrue](FGloamHeroSave& Data)
		{
			if (bTrial) { return false; }
			Data.Choices.Here.bRumour = true;
			for (FGloamRumour& One : Data.Choices.Rumours) { if (One.Id == Told) { One.bFound = true; bTrue |= One.bTrue; } }
			return true;
		});
		if (!bTrue)
		{
			if (Screens) { Screens->Caption(LOCTEXT("Nobody", "Nobody"), LOCTEXT("FalseRumour", "There is nothing here. Somebody at the harbor is laughing.")); }
			return;
		}
		if (Screens) { Screens->Caption(LOCTEXT("ItIsTrue", "So it is true"), FText::FromString(GloamStories::Text(Story->Found))); }
		DoSoon(Story->Does, Scene.At, GloamChoices::SeedOf(Who->Data(), Hash(Story->Id)));
		return;
	}
	Tell(GloamStories::Text(Story->Why), Story->Mood == EMood::Good ? Teal : Story->Mood == EMood::Bad ? Coral : Amber);
	std::vector<FDo> List = Story->Does;
	// What is said right before blows belongs to them; after the fight it would come from somebody who has fallen.
	const bool bFight = std::any_of(List.begin(), List.end(), [](const FDo& One) { return One.Verb == EDo::Fight || One.Verb == EDo::Ambush || One.Verb == EDo::Elite; });
	if (Screens && !Story->Says.empty()) { Screens->Caption(FText::FromString(GloamStories::Text(Story->Speaker)), FText::FromString(GloamStories::Text(Story->Says[0])), bFight); }
	for (FDo& One : List) { if (One.Verb == EDo::Ambush) { One.Verb = EDo::Fight; } }        // this is the room it was meant for
	const FVector At = Story->Form == EForm::Price && AGloamWizard::Find(this) ? AGloamWizard::Find(this)->GetActorLocation() : Scene.At;
	DoSoon(std::move(List), At, GloamChoices::SeedOf(Who->Data(), Hash(Story->Id)));
	EchoOver(Scene);
	Ends(Scene, true);
}

// ---------------------------------------------------------------- The collector

void UGloamCrossings::PlaceCollector(AGloamGameMode& Mode)
{
	using namespace GloamCrossingsLocal;
	UGloamHero* Who = Hero();
	LateDebt = Who ? GloamChoices::LateOne(Who->Data()) : INDEX_NONE;
	if (LateDebt == INDEX_NONE) { return; }
	const bool bBefore = Who->Data().Choices.Here.bCalled;
	const int32 Calls = Who->Data().Choices.Debts[LateDebt].Calls - (bBefore ? 1 : 0);
	const FStory* Story = GloamStories::Book().Find(EKind::Talk, Calls == 0 ? "CollectorLate" : "CollectorAgain");
	FRandomStream Rng(static_cast<int32>(Mix(static_cast<uint32>(Mode.GetFloorInfo().Seed), 0xC5u)));
	FVector At;
	if (!Story || !FGloamChoicesHand::FindPlace(Mode, Rng, 150.f, Taken, At)) { return; }
	const int32 Index = Build(Mode, EScene::Collector, *Story, At);
	FScene& Scene = Scenes[Index];
	Scene.bMarked = true;
	const int32 Debt = LateDebt;
	if (!bBefore) { Who->Change([Debt](FGloamHeroSave& Data) { GloamChoices::Called(Data, Debt); Data.Choices.Here.bCalled = true; return true; }); }
	Tell(FString::Printf(TEXT("Madam Tally is on this floor. She wants %s"), *GloamWords::Filings(Who->Data().Choices.Debts[LateDebt].Owing)), Coral);
	if (Calls + 1 >= GloamChoices::AngryFrom) { Scene.Reach = EliteReach; return; }          // she has asked twice
	if (AGloamUsable* Use = FGloamChoicesHand::Listener(Mode, At))
	{
		Use->SetVerb(LOCTEXT("VerbCollector", "Speak with Madam Tally"));
		Use->SetLight(Coral, 24.f, 800.f);
		Use->OnUsed.BindUObject(this, &UGloamCrossings::Used, Index);
		Scene.Use = Use;
	}
}

void UGloamCrossings::SpeakCollector(int32 Index)
{
	using namespace GloamCrossingsLocal;
	const FStory* Story = StoryOf(Scenes[Index]);
	const UGloamHero* Who = Hero();
	if (!Story || !Who) { return; }
	LateDebt = GloamChoices::LateOne(Who->Data());
	if (LateDebt == INDEX_NONE)
	{
		// He has paid at a trader's in the meantime. News travels fast below.
		Scenes[Index].bSpent = true;
		Tell(TEXT("\"Already paid? Then I was never here,\" says Madam Tally"), Teal);
		Ends(Scenes[Index], true);
		return;
	}
	if (!GloamTalk::IsCalm(this)) { Tell(TEXT("Not while somebody is after you"), Coral); return; }
	const FGloamDebt Debt = Who->Data().Choices.Debts[LateDebt];
	const EWork Work = WorkFor(GloamChoices::SeedOf(Who->Data(), 0xDEB7));

	FGloamTalk Talk;
	Talk.Speaker = GloamStories::Text(Story->Speaker);
	Talk.Picture = PictureOf(*Story);
	Talk.Title = TEXT("A debt is late");
	for (const std::string& Line : Story->Says) { Talk.Lines.Add(GloamStories::Text(Line)); }
	const bool bShort = Who->Data().Filings < Debt.Owing;
	Talk.Answers.Add({ TEXT("Pay all of it"), FString::Printf(TEXT("%s"), *GloamWords::Filings(Debt.Owing)), TEXT("She writes you a receipt"),
		bShort ? FString::Printf(TEXT("You have %s"), *GloamWords::Filings(Who->Data().Filings)) : FString() });
	Talk.Answers.Add({ TEXT("Not today, and not tomorrow"), FString(), TEXT("She fights. If she falls, so does the debt"), FString() });
	// One task for each debt. A grey answer is enough for one box.
	if (Debt.Need == 0)
	{
		Talk.Answers.Add({ TEXT("Work it off"), FString::Printf(TEXT("%d %s"), WorkCount(Work, Debt.Owing), *GloamStories::Text(WordOf(Work))),
			FString::Printf(TEXT("Within %d floors, or she comes again"), GloamChoices::WorkSteps), FString() });
	}
	Talk.Chosen = [this, Index](int32 Which) -> FString
	{
		UGloamHero* Payer = Hero();
		if (!Payer || !Scenes.IsValidIndex(Index) || Scenes[Index].bSpent) { return FString(); }
		const int32 Which1 = LateDebt;
		const bool bDone = Payer->Change([Which, Which1](FGloamHeroSave& Data)
		{
			if (Which == 0 && !GloamChoices::Repay(Data, Which1)) { return false; }
			if (Which == 2 && !GloamChoices::TakeWork(Data, Which1)) { return false; }
			Data.Choices.Here.bCollector = true;
			return true;
		});
		if (!bDone) { return FString(); }
		Scenes[Index].bSpent = true;
		if (Which == 0) { if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::Filings); } }
		if (UGloamGameInstance* Game = UGloamGameInstance::Get(this)) { Game->SaveHero(false); }
		return Which == 0 ? TEXT("\"Lovely,\" she says, and counts it twice. \"Do borrow again.\"")
			: Which == 1 ? TEXT("\"Oh good,\" says Madam Tally, and takes off her hat.")
			: TEXT("She draws a small box for each of them, to be ticked.");
	};
	Talk.After = [this, Index](int32 Which)
	{
		if (!Scenes.IsValidIndex(Index) || Which == INDEX_NONE) { return; }
		if (Which == 1) { CollectorFights(Index); return; }
		if (Which == 0) { StoryPiece(false, Scenes[Index].At); }
		Ends(Scenes[Index], true);
	};
	GloamTalk::Open(this, MoveTemp(Talk));
}

void UGloamCrossings::CollectorFights(int32 Index)
{
	using namespace GloamCrossingsLocal;
	AGloamGameMode* Mode = Delve();
	const UGloamHero* Who = Hero();
	if (!Mode || !Who) { return; }
	FScene& Scene = Scenes[Index];
	const bool bAsked = Scene.bSpent;               // he has said so to her face
	Scene.bSpent = true;
	if (!bAsked)
	{
		LateDebt = GloamChoices::LateOne(Who->Data());                      // he may have paid at a trader's since
		if (LateDebt == INDEX_NONE) { Ends(Scene, true); return; }
	}
	const FVector At = Scene.At;
	for (const TWeakObjectPtr<AGloamGuest>& One : Scene.Folk)
	{
		if (AGloamGuest* Guest = One.Get()) { FGloamChoicesHand::Unblock(*Mode, Guest->GetActorLocation()); Guest->Destroy(); }
	}
	Scene.Folk.Reset();
	Ends(Scene, false);
	FRandomStream Rng(static_cast<int32>(GloamChoices::SeedOf(Who->Data(), 0xC5Fu)));
	// Widow Sark's name at the harbour makes them gentler.
	const float Health = GloamStories::DebtsAllowed(Who->Data()) > 1 ? CollectorHealth * 0.75f : CollectorHealth;
	AGloamFoe* Foe = FGloamChoicesHand::Elite(*Mode, TEXT("Madam Tally"), At, Rng, Health, EGloamFoeKind::ShieldBailiff);
	if (!Foe) { return; }
	Collector = Foe;
	Foe->OnFallen.AddUObject(this, &UGloamCrossings::CollectorFell);
	if (UGloamUi* Screens = UGloamUi::Get(this)) { Screens->Caption(LOCTEXT("Tally", "Madam Tally"), LOCTEXT("TallyFights", "I shall take it out of your lantern."), true); }
}

void UGloamCrossings::CollectorFell(AGloamCreature* Who, AActor* Causer)
{
	UGloamHero* Payer = Hero();
	if (!Payer || Who != Collector.Get() || !Payer->Data().Choices.Debts.IsValidIndex(LateDebt)) { return; }
	const int32 Debt = LateDebt;
	LateDebt = INDEX_NONE;
	Payer->Change([Debt](FGloamHeroSave& Data) { GloamChoices::Forgive(Data, Debt); Data.Choices.Here.bCollector = true; return true; });
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->CueUi(EGloamCue::ContractDone); }
	if (UGloamUi* Screens = UGloamUi::Get(this)) { Screens->Banner(LOCTEXT("Quits", "Quits"), LOCTEXT("QuitsUnder", "Madam Tally sits down, laughs, and tears up your page")); }
}

// ---------------------------------------------------------------- The harbour

void UGloamCrossings::ArriveHome(AGloamGameMode& Mode)
{
	UGloamHero* Who = Hero();
	if (!Who) { return; }
	const bool bNew = Who->Change([](FGloamHeroSave& Data) { return GloamChoices::Listen(Data); });
	if (Who->Data().Choices.Rumours.Num() == 0 || !GloamChart::IsOpen(Who->Data())) { return; }
	FVector At;
	if (!FGloamChoicesHand::NearStart(Mode, 60.f, At)) { return; }
	const int32 Index = Scenes.AddDefaulted();
	FScene& Scene = Scenes[Index];
	Scene.What = EScene::Village;
	Scene.At = At;
	if (AGloamErrandThing* Barrel = FGloamChoicesHand::Lay(Mode, TEXT("SM_Story_RumourBarrel"), 115.f, At)) { Scene.Things.Add(Barrel); }
	if (AGloamUsable* Use = FGloamChoicesHand::Listener(Mode, At))
	{
		Use->SetVerb(LOCTEXT("VerbVillage", "Listen to what they say"));
		Use->SetLight(GloamCrossingsLocal::Lamp, 22.f, 650.f);
		Use->OnUsed.BindUObject(this, &UGloamCrossings::Used, Index);
		Scene.Use = Use;
	}
	if (bNew) { Tell(TEXT("They talk about the roads below. Two of the three stories are true"), GloamCrossingsLocal::Amber); }
}

void UGloamCrossings::SpeakVillage()
{
	const UGloamHero* Who = Hero();
	if (!Who) { return; }
	FGloamTalk Talk;
	Talk.Speaker = TEXT("Over The Barrel");
	Talk.Title = TEXT("Two are true, and one is not");
	Talk.Picture = TEXT("T_Talk_Village");
	Talk.Leave = TEXT("Get up");
	FString False;
	for (const FGloamRumour& One : Who->Data().Choices.Rumours)
	{
		const FString Line = GloamChoices::RumourLine(One).ToString();
		if (Line.IsEmpty()) { continue; }
		Talk.Lines.Add(Line);
		if (!One.bTrue) { False = Talk.Lines.Num() == 1 ? TEXT("first") : Talk.Lines.Num() == 2 ? TEXT("second") : TEXT("third"); }
	}
	if (!False.IsEmpty() && GloamChoices::KnowsFalse(Who->Data())) { Talk.Lines.Add(FString::Printf(TEXT("Whoever told the %s one looks at the water, and not at you."), *False)); }
	GloamTalk::Open(this, MoveTemp(Talk));
}

// ---------------------------------------------------------------- Doing

void UGloamCrossings::DoSoon(std::vector<GloamStoryCore::FDo> List, const FVector& At, uint32 Seed, const FString& Said)
{
	FDoing& One = Doings.AddDefaulted_GetRef();
	One.List = std::move(List);
	One.At = At;
	One.Seed = Seed;
	One.Said = Said;
	One.Wait = 0.25f;                               // the eye is back in the room first
}

void UGloamCrossings::ShowNearestSecret(const FVector& At)
{
	const AGloamGameMode* Mode = Delve();
	TArray<FVector> All;
	if (Mode) { FGloamChoicesHand::Secrets(*Mode, All); }
	if (All.Num() == 0) { bChests = true; Tell(TEXT("They know of no secret, but of every chest. They are on your map"), GloamCrossingsLocal::Amber); return; }
	All.Sort([At](const FVector& A, const FVector& B) { return FVector::DistSquared2D(A, At) < FVector::DistSquared2D(B, At); });
	MarkForGood(All[0]);
	Tell(TEXT("A wall that is none. It is on your map"), GloamCrossingsLocal::Amber);
}

void UGloamCrossings::AmbushLater(const GloamStoryCore::FDo& What, bool bOnMap)
{
	AGloamGameMode* Mode = Delve();
	const UGloamHero* Who = Hero();
	if (!Mode || !Who) { return; }
	FRandomStream Rng(static_cast<int32>(GloamChoices::SeedOf(Who->Data(), 0xA1u + Scenes.Num())));
	const int32 Index = Scenes.AddDefaulted();
	FScene& Scene = Scenes[Index];
	Scene.What = EScene::Ambush;
	Scene.Then = What;
	Scene.bMarked = bOnMap;
	Scene.Reach = GloamCrossingsLocal::AmbushReach;
	if (!FGloamChoicesHand::FindPlace(*Mode, Rng, 120.f, Taken, Scene.At))
	{
		Scene.At = AGloamWizard::Find(this) ? AGloamWizard::Find(this)->GetActorLocation() : FVector::ZeroVector;     // a floor without room: then here, in a while
		Scene.Reach = 0.f;
		Scene.After = 9.f;
	}
}

void UGloamCrossings::ShowOnMap(const std::string& What)
{
	if (What == "secrets") { bSecrets = true; }
	else if (What == "chests") { bChests = true; }
	else if (What == "hatch") { bHatch = true; }
	else if (What == "foes") { bFoes = true; }
}

bool UGloamCrossings::StoryPiece(bool bSpared, const FVector& At)
{
	UGloamHero* Who = Hero();
	AGloamGameMode* Mode = Delve();
	if (!Who || !Mode) { return false; }
	FGloamItem Piece;
	const int32 Level = FMath::Max(1, Mode->GetFloorInfo().Floor);
	if (!Who->Change([&Piece, bSpared, Level](FGloamHeroSave& Data) { return GloamStories::StoryPiece(Data, bSpared, Level, GloamChoices::SeedOf(Data, bSpared ? 0x59A7u : 0xDEB8u), Piece); })) { return false; }
	if (Mode->IsAtMooring() && Who->AddItem(Piece)) { Tell(TEXT("A receipt, and something with it. It is in your satchel"), GloamCrossingsLocal::Amber); return true; }
	Mode->DropItem(Piece, At);
	return true;
}

void UGloamCrossings::HelperComes(FName Body, const FVector& At)
{
	AGloamGameMode* Mode = Delve();
	if (!Mode) { return; }
	if (AGloamGuest* Before = Helper.Get()) { Before->Leave(); }                           // one at a time
	FVector There = At;
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	if (Wizard && FVector::DistSquared2D(Wizard->GetActorLocation(), At) > FMath::Square(900.0)) { There = Wizard->GetActorLocation() - Wizard->GetActorForwardVector() * 190.0; }
	FGloamChoicesHand::Free(*Mode, There, 45.f, There);
	AGloamGuest* Guest = FGloamChoicesHand::Stand(*Mode, Body, std::string(), There, false);
	if (!Guest) { return; }
	Guest->Help(0.f);
	Helper = Guest;
	HelperBody = Body;
	Tell(TEXT("Somebody walks with you on this floor"), GloamCrossingsLocal::Teal);
}

void UGloamCrossings::OpenShop(int32 PricePercent)
{
	AGloamGameMode* Mode = Delve();
	UGloamUi* Screens = UGloamUi::Get(this);
	if (!Mode || !Screens || Screens->IsPlayBlocked()) { return; }
	FGloamChoicesHand::Stock(*Mode, PricePercent);
	if (GloamVowWorld::Stops(this, EGloamVowAct::Deal)) { return; }       // he stays: whoever means it asks him again
	Screens->OpenScreen(EGloamScreen::Trader);
}

void UGloamCrossings::AddMarks(TArray<FVector>& OutAt) const
{
	const AGloamGameMode* Mode = Delve();
	if (!Mode || !Mode->IsFloorReady()) { return; }
	for (const FScene& One : Scenes)
	{
		if (One.bSpent || One.What == EScene::Village) { continue; }
		if (One.bMarked || (One.Use.IsValid() && FGloamChoicesHand::WasSeen(*Mode, One.At))) { OutAt.Add(One.At); }
	}
	OutAt.Append(Marked);
	if (bSecrets) { FGloamChoicesHand::Secrets(*Mode, OutAt); }
	if (bChests) { FGloamChoicesHand::Chests(*Mode, OutAt); }
	if (bHatch) { OutAt.Add(FGloamChoicesHand::Hatch(*Mode)); }
	if (bFoes) { for (const TWeakObjectPtr<AGloamFoe>& One : Mode->GetFoes()) { if (const AGloamFoe* Foe = One.Get(); Foe && Foe->IsUp()) { OutAt.Add(Foe->GetActorLocation()); } } }
}

// ---------------------------------------------------------------- Every beat

void UGloamCrossings::TickBadMoment(float Seconds)
{
	using namespace GloamCrossingsLocal;
	AGloamGameMode* Mode = Delve();
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	UGloamHero* Who = Hero();
	if (!Mode || !Wizard || !Who || !Wizard->IsUp() || (Help.IsNone() && Carry <= 0)) { return; }
	const int32 Awake = FGloamChoicesHand::AwakeNear(*Mode, 1100.f);
	const bool bBad = Awake > 0 && Wizard->HealthFraction() < BadHealth;
	BadFor = bBad ? BadFor + Seconds : 0.f;

	if (Carry > 0 && (Awake >= ManyFoes || BadFor > HelpAfter))
	{
		// Whoever has come for them takes the common ones that stand nearest.
		TArray<AGloamFoe*> Near;
		for (const TWeakObjectPtr<AGloamFoe>& One : Mode->GetFoes())
		{
			AGloamFoe* Foe = One.Get();
			if (Foe && Foe->IsUp() && Foe->IsAwake() && !Foe->IsElite() && !Foe->IsBoss() && !Foe->IsBuried() && FVector::DistSquared2D(Foe->GetActorLocation(), Wizard->GetActorLocation()) < FMath::Square(1100.0)) { Near.Add(Foe); }
		}
		const FVector Here = Wizard->GetActorLocation();
		Near.Sort([Here](const AGloamFoe& A, const AGloamFoe& B) { return FVector::DistSquared2D(A.GetActorLocation(), Here) < FVector::DistSquared2D(B.GetActorLocation(), Here); });
		if (Near.Num() > 0)
		{
			for (int32 Index = 0; Index < FMath::Min(Carry, Near.Num()); ++Index)
			{
				AGloamFoe* Foe = Near[Index];
				if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Motes(EGloamMote::Feather, Foe->GetActorLocation(), FVector::UpVector, 26, 420.f, 0.5f); }
				FGloamHit Hit;
				Hit.Amount = Foe->GetMaxHealth() * 20.f;
				Hit.Origin = Here;
				Hit.bStatus = false;
				Foe->TakeHit(Hit, Wizard);          // they fall like any others, so nothing they carry is lost
			}
			if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Cue(EGloamCue::GullCry, Here); }
			Tell(TEXT("Old friends have come down for some of them"), Teal);
			Carry = 0;
		}
	}

	if (Help.IsNone() || BadFor < HelpAfter) { return; }
	const FStory* Story = GloamStories::Book().Find(EKind::Echo, GloamStories::Std(Help));
	Help = NAME_None;
	Who->Change([](FGloamHeroSave& Data) { GloamChoices::EchoIsOver(Data); return true; });
	if (!Story) { return; }
	Tell(GloamStories::Text(Story->Why), Teal);
	if (UGloamUi* Screens = UGloamUi::Get(this); Screens && !Story->Says.empty()) { Screens->Caption(FText::FromString(GloamStories::Text(Story->Speaker)), FText::FromString(GloamStories::Text(Story->Says[0])), true); }     // help arrives in the middle of it
	if (UGloamFx* Fx = UGloamFx::Get(this)) { Fx->Ring(Wizard->GetActorLocation(), 520.f, 0.6f, EGloamElement::Brine); }
	DoSoon(Story->Does, Wizard->GetActorLocation(), GloamChoices::SeedOf(Who->Data(), Hash(Story->Id)));
}

void UGloamCrossings::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	Beat += DeltaTime;
	if (Beat < 0.1f) { return; }
	const float Seconds = FMath::Min(Beat, 0.5f);
	Beat = 0.f;
	AGloamGameMode* Mode = Delve();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const UGloamUi* Screens = UGloamUi::Get(this);
	if (!Mode || !Mode->IsFloorReady() || !Wizard || (Screens && Screens->IsPlayBlocked())) { return; }

	for (int32 Index = 0; Index < Doings.Num(); ++Index)
	{
		Doings[Index].Wait -= Seconds;
		if (Doings[Index].Wait > 0.f) { continue; }
		const FDoing Now = Doings[Index];           // doing it may add another one
		Doings.RemoveAt(Index);
		FRandomStream Rng(static_cast<int32>(Now.Seed));
		TArray<FString> Words;
		if (!Now.Said.IsEmpty()) { Words.Add(Now.Said); }
		for (const GloamStoryCore::FDo& One : Now.List)
		{
			const FString Word = FGloamChoicesHand::Do(*Mode, *this, One, Now.At, Rng);
			if (!Word.IsEmpty()) { Words.AddUnique(Word); }
		}
		for (int32 Each = 0; Each < FMath::Min(Words.Num(), 4); ++Each) { Tell(Words[Each], GloamCrossingsLocal::Amber); }
		return;                                     // the others on the next beat
	}
	if (Mode->IsAtMooring() || !Wizard->IsUp()) { return; }

	for (int32 Index = 0; Index < Scenes.Num(); ++Index)
	{
		FScene& One = Scenes[Index];
		if (One.bSpent) { continue; }
		bool bNow = false;
		if (One.After > 0.f) { One.After -= Seconds; bNow = One.After <= 0.f; }
		else if (One.Reach > 0.f)
		{
			// Seen or in the same room: nothing jumps through a wall.
			bNow = FVector::DistSquared2D(Wizard->GetActorLocation(), One.At) < FMath::Square(static_cast<double>(One.Reach))
				&& (Mode->ClampToFloor(Wizard->GetActorLocation(), One.At) - One.At).Size2D() < 160.0;
		}
		if (!bNow) { continue; }
		if (One.What == EScene::Collector) { CollectorFights(Index); }
		else { Begins(Index); }
		return;
	}
	TickBadMoment(Seconds);
}

// ---------------------------------------------------------------- For the console

bool UGloamCrossings::Force(GloamStoryCore::EKind Kind, FName Id)
{
	using namespace GloamCrossingsLocal;
	AGloamGameMode* Mode = Delve();
	const AGloamWizard* Wizard = AGloamWizard::Find(this);
	const FStory* Story = GloamStories::Book().Find(Kind, GloamStories::Std(Id));
	if (!Mode || !Mode->IsFloorReady() || Mode->IsAtMooring() || !Wizard || !Story || Kind == EKind::Talk) { return false; }
	FVector At;
	if (!FGloamChoicesHand::Free(*Mode, Wizard->GetActorLocation() + FRotator(0.f, GloamConst::CameraYaw, 0.f).Vector() * 330.0, 150.f, At)) { return false; }
	const EScene What = Kind == EKind::Crossing ? EScene::Crossing : Kind == EKind::Rumour ? EScene::Rumour : EScene::Echo;
	const int32 Index = Build(*Mode, What, *Story, At);
	FScene& Scene = Scenes[Index];
	Scene.bTrial = true;
	if (Kind == EKind::Rumour || (Kind == EKind::Echo && Story->Answers.empty() && !IsLetter(Story->Form) && Story->Form != EForm::Visitor && Story->Form != EForm::Trader)) { Begins(Index); return true; }
	if (AGloamUsable* Use = FGloamChoicesHand::Listener(*Mode, At))
	{
		Use->SetVerb(LOCTEXT("VerbLook", "Look closer"));
		Use->SetLight(Lamp, 26.f, 850.f);
		Use->OnUsed.BindUObject(this, &UGloamCrossings::Used, Index);
		Scene.Use = Use;
	}
	return true;
}

bool UGloamCrossings::ForceCollector()
{
	AGloamGameMode* Mode = Delve();
	UGloamHero* Who = Hero();
	if (!Mode || !Mode->IsFloorReady() || Mode->IsAtMooring() || !Who) { return false; }
	Who->Change([](FGloamHeroSave& Data)
	{
		if (GloamChoices::NextToPay(Data) == INDEX_NONE) { GloamChoices::Borrow(Data, 400, true); }
		if (Data.Choices.Debts.Num() > 0) { Data.Choices.Debts[0].Due = Data.Choices.Step - 1; Data.Choices.Debts[0].WorkUntil = 0; }
		Data.Choices.Here.bCollector = false;
		Data.Choices.Here.bCalled = false;
		return true;
	});
	PlaceCollector(*Mode);
	return LateDebt != INDEX_NONE;
}

bool UGloamCrossings::WalkToNext()
{
	AGloamWizard* Wizard = AGloamWizard::Find(this);
	AGloamGameMode* Mode = Delve();
	for (const FScene& One : Scenes)
	{
		if (One.bSpent || !Wizard || !Mode) { continue; }
		FVector Beside;
		if (!FGloamChoicesHand::Free(*Mode, One.At - FRotator(0.f, GloamConst::CameraYaw, 0.f).Vector() * 170.0, 50.f, Beside)) { continue; }
		Wizard->SetActorLocation(FVector(Beside.X, Beside.Y, Wizard->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
		return true;
	}
	return false;
}

FString UGloamCrossings::Report() const
{
	static const TCHAR* const Words[] = { TEXT("crossing"), TEXT("echo"), TEXT("collector"), TEXT("ambush"), TEXT("rumour"), TEXT("barrel") };
	FString Out;
	for (const FScene& One : Scenes) { Out += FString::Printf(TEXT("%s %s at %.0f %.0f%s\n"), Words[static_cast<int32>(One.What)], *GloamStories::Text(One.Story), One.At.X, One.At.Y, One.bSpent ? TEXT(", over") : TEXT("")); }
	if (!Help.IsNone()) { Out += FString::Printf(TEXT("help waits: %s\n"), *Help.ToString()); }
	if (Carry > 0) { Out += FString::Printf(TEXT("%d foes will be carried off\n"), Carry); }
	return Out;
}

#undef LOCTEXT_NAMESPACE
