// What a crossing has set going, on a floor that is kept: somebody who waits in another room, somebody who walks along, whoever sells,
// Madam Tally with her hat off, and what the map was told. The people of a talk that has not been answered need nothing: the save
// knows the crossing of this step, and the floor's number puts them where they stood.
#include "World/GloamCrossings.h"

#include "Gloamdelve.h"
#include "GloamFoe.h"
#include "GloamGameInstance.h"
#include "GloamGameMode.h"
#include "GloamHero.h"
#include "GloamWizard.h"
#include "Rules/GloamFloorCodec.h"
#include "Rules/GloamStories.h"
#include "World/GloamChoicesHand.h"
#include "World/GloamFloorParts.h"
#include "World/GloamGuest.h"
#include "World/GloamUsable.h"

#define LOCTEXT_NAMESPACE "GloamCrossingsKept"

namespace GloamCrossingsKept
{
	using GloamStoryCore::EDo;
	using GloamStoryCore::FDo;

	const char* const KeptList = "PartCrossings";       // in a kept floor: never rename
	constexpr float SoonAfter = 2.f;                    // whoever comes back is given the time to look about him

	bool VerbOf(const char* Word, EDo& Out)
	{
		for (int32 Index = 0; Index < static_cast<int32>(EDo::Count); ++Index)
		{
			if (FCStringAnsi::Strcmp(Word, GloamStoryCore::WordOf(static_cast<EDo>(Index))) == 0) { Out = static_cast<EDo>(Index); return true; }
		}
		return false;
	}

	void Put(GloamFloorCodec::FWriter& Out, const FDo& What)
	{
		Out.Word("Verb", GloamStoryCore::WordOf(What.Verb));
		Out.Word("Name", What.Name.c_str());
		Out.Int("Amount", What.Amount);
	}

	bool Get(const GloamFloorCodec::FRow& Row, FDo& Out)
	{
		if (!VerbOf(Row.Word("Verb"), Out.Verb)) { return false; }
		Out.Name = Row.Word("Name");
		Out.Amount = Row.Int32("Amount");
		return true;
	}

	void PutAt(GloamFloorCodec::FWriter& Out, const FVector& At) { Out.Place("At", static_cast<float>(At.X), static_cast<float>(At.Y), 0.f); }

	FVector GetAt(const GloamFloorCodec::FRow& Row)
	{
		float X = 0.f;
		float Y = 0.f;
		float Z = 0.f;
		return Row.Place("At", X, Y, Z) ? FVector(X, Y, 0.0) : FVector::ZeroVector;
	}

	bool Is(const GloamFloorCodec::FRow& Row, const char* Kind) { return FCStringAnsi::Strcmp(Row.Word("Kind"), Kind) == 0; }
}

void UGloamCrossings::Keep(GloamFloorCodec::FWriter& Out) const
{
	using namespace GloamCrossingsKept;
	Out.Row();
	Out.Word("Kind", "Floor");
	Out.Int("Carry", Carry);
	Out.Flag("Secrets", bSecrets);
	Out.Flag("Chests", bChests);
	Out.Flag("Hatch", bHatch);
	Out.Flag("Foes", bFoes);
	if (const AGloamGuest* Friend = Helper.Get(); Friend && Friend->GetManner() == EGloamGuestManner::Helps) { Out.Word("Helper", TCHAR_TO_UTF8(*HelperBody.ToString())); }
	for (const FVector& At : Marked) { Out.Row(); Out.Word("Kind", "Mark"); PutAt(Out, At); }
	if (const AGloamFoe* Foe = Collector.Get(); Foe && Foe->IsUp() && LateDebt != INDEX_NONE)
	{
		Out.Row();
		Out.Word("Kind", "Collector");
		Out.Int("Number", Foe->GetSpawn().Number);
		Out.Int("Debt", LateDebt + 1);
	}
	for (const FScene& One : Scenes)
	{
		if (One.What == EScene::Ambush && !One.bSpent)
		{
			Out.Row();
			Out.Word("Kind", "Ambush");
			PutAt(Out, One.At);
			Put(Out, One.Then);
			Out.Real("Reach", One.Reach);
			Out.Real("After", FMath::Max(One.After, 0.f));
			Out.Flag("Marked", One.bMarked);
		}
		else if (One.bShop && !One.bTrial)
		{
			Out.Row();
			Out.Word("Kind", "Shop");
			PutAt(Out, One.At);
			Out.Flag("Echo", One.What == EScene::Echo);
			Out.Word("Story", One.Story.c_str());
		}
	}
	// Answered, and the box had not even closed.
	for (const FDoing& One : Doings)
	{
		Out.Row();
		Out.Word("Kind", "Doing");
		PutAt(Out, One.At);
		Out.Int("Seed", One.Seed);
		Out.Word("Said", TCHAR_TO_UTF8(*One.Said));
		for (const FDo& Each : One.List) { Out.Row(); Out.Word("Kind", "Do"); Put(Out, Each); }
	}
}

void UGloamCrossings::Raise(AGloamGameMode& Mode, const TArray<FKept>& Kept)
{
	using namespace GloamCrossingsKept;
	for (const FKept& One : Kept)
	{
		switch (One.What)
		{
		case FKept::EWhat::Floor:
			Carry = FMath::Clamp(One.Number, 0, 12);
			bSecrets = One.bFlags[0];
			bChests = One.bFlags[1];
			bHatch = One.bFlags[2];
			bFoes = One.bFlags[3];
			if (const AGloamWizard* Wizard = One.Body.IsNone() ? nullptr : AGloamWizard::Find(this)) { HelperComes(One.Body, Wizard->GetActorLocation() - Wizard->GetActorForwardVector() * 190.0); }
			break;
		case FKept::EWhat::Mark:
			MarkForGood(One.At);
			break;
		case FKept::EWhat::Ambush:
		{
			FScene& Scene = Scenes.AddDefaulted_GetRef();
			Scene.What = EScene::Ambush;
			Scene.At = One.At;
			Scene.Then = One.Then;
			Scene.Reach = One.Reach;
			Scene.After = One.After > 0.f ? One.After : -1.f;
			Scene.bMarked = One.bFlags[0];
			Taken.Add(One.At);
			break;
		}
		case FKept::EWhat::Collector:
			for (const TWeakObjectPtr<AGloamFoe>& Entry : Mode.GetFoes())
			{
				AGloamFoe* Foe = Entry.Get();
				if (!Foe || !Foe->IsUp() || Foe->GetSpawn().Number != One.Number || Foe->GetKind() != EGloamFoeKind::ShieldBailiff) { continue; }
				Collector = Foe;
				LateDebt = One.Debt;
				Foe->OnFallen.AddUObject(this, &UGloamCrossings::CollectorFell);
				// She is fighting already: nobody of that name stands somewhere else and asks.
				for (FScene& Scene : Scenes) { if (Scene.What == EScene::Collector && !Scene.bSpent) { Scene.bSpent = true; Ends(Scene, true, true); } }
				break;
			}
			break;
		case FKept::EWhat::Shop:
		{
			const GloamStoryCore::FStory* Story = GloamStories::Book().Find(One.bFlags[0] ? GloamStoryCore::EKind::Echo : GloamStoryCore::EKind::Crossing, One.Then.Name);
			if (!Story) { break; }
			const int32 Index = Build(Mode, One.bFlags[0] ? EScene::Echo : EScene::Crossing, *Story, One.At);
			Scenes[Index].bSpent = Scenes[Index].bDid = Scenes[Index].bShop = true;
			if (AGloamUsable* Use = FGloamChoicesHand::Listener(Mode, One.At))
			{
				Use->SetVerb(LOCTEXT("VerbTrade", "Trade"));
				Use->SetLight(FLinearColor(1.f, 0.72f, 0.4f), 26.f, 850.f);
				Use->OnUsed.BindUObject(this, &UGloamCrossings::Used, Index);
				Scenes[Index].Use = Use;
			}
			break;
		}
		case FKept::EWhat::Doing:
			DoSoon(One.List, One.At, static_cast<uint32>(One.Number), One.Said);
			Doings.Last().Wait = SoonAfter;
			break;
		}
	}
}

namespace GloamCrossingsKept
{
	struct FCrossingsPart : FGloamFloorPart
	{
		using FKept = UGloamCrossings::FKept;
		TArray<FKept> Kept;                              // read, and waiting for the floor to be ready

		virtual const char* Id() const override { return KeptList; }
		virtual uint32 Mark(const AGloamGameMode& Mode) const override
		{
			const UGloamCrossings* Choices = UGloamCrossings::Get(&Mode);
			return Choices ? Choices->MarkKept() : 0u;
		}
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			if (const UGloamCrossings* Choices = UGloamCrossings::Get(&Mode)) { Choices->Keep(Out); }
		}
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override
		{
			Kept.Reset();
			const uint32 Rows = In.NumRows(KeptList);
			for (uint32 Index = 0; Index < Rows; ++Index)
			{
				const GloamFloorCodec::FRow Row = In.Row(KeptList, Index);
				if (Is(Row, "Do"))
				{
					FDo What;
					if (Kept.Num() > 0 && Kept.Last().What == FKept::EWhat::Doing && Get(Row, What)) { Kept.Last().List.push_back(What); }
					continue;
				}
				FKept One;
				One.At = GetAt(Row);
				if (Is(Row, "Floor"))
				{
					One.What = FKept::EWhat::Floor;
					One.Number = Row.Int32("Carry");
					One.bFlags[0] = Row.Flag("Secrets");
					One.bFlags[1] = Row.Flag("Chests");
					One.bFlags[2] = Row.Flag("Hatch");
					One.bFlags[3] = Row.Flag("Foes");
					if (const char* Body = Row.Word("Helper"); *Body) { One.Body = FName(UTF8_TO_TCHAR(Body)); }
				}
				else if (Is(Row, "Mark")) { One.What = FKept::EWhat::Mark; }
				else if (Is(Row, "Collector")) { One.What = FKept::EWhat::Collector; One.Number = Row.Int32("Number"); One.Debt = Row.Int32("Debt") - 1; }
				else if (Is(Row, "Ambush"))
				{
					if (!Get(Row, One.Then)) { continue; }
					One.What = FKept::EWhat::Ambush;
					One.Reach = FMath::Max(Row.Real("Reach"), 0.f);
					One.After = FMath::Max(Row.Real("After"), 0.f);
					if (One.Reach <= 0.f && One.After <= 0.f) { One.After = 9.f; }
					One.bFlags[0] = Row.Flag("Marked");
				}
				else if (Is(Row, "Shop"))
				{
					One.What = FKept::EWhat::Shop;
					One.bFlags[0] = Row.Flag("Echo");
					One.Then.Name = Row.Word("Story");
					// The goods are rolled again now; right after this the floor puts back what they cost and which of them are sold.
					FGloamChoicesHand::Stock(Mode, 100);
				}
				else if (Is(Row, "Doing"))
				{
					One.What = FKept::EWhat::Doing;
					One.Number = static_cast<int32>(static_cast<uint32>(Row.Int("Seed")));
					One.Said = UTF8_TO_TCHAR(Row.Word("Said"));
				}
				else { continue; }                       // of a later game
				Kept.Add(MoveTemp(One));
			}
		}
		virtual void Ready(AGloamGameMode& Mode) override
		{
			UGloamCrossings* Choices = UGloamCrossings::Get(&Mode);
			if (Choices && Kept.Num() > 0) { Choices->Raise(Mode, Kept); }
			Kept.Reset();
		}
		virtual void Leave(AGloamGameMode& Mode) override { Kept.Reset(); }
	};
	FCrossingsPart CrossingsPart;
}

#undef LOCTEXT_NAMESPACE
