// Console commands that show the foes, traits and groups of round four without a hand on the pad. Tools/tours/v4b_foes.txt uses them.
//   Gloam.Foes.Show <kind> [traits]   one of the six as it is met: the warden on his round, the house shut, the calf asleep, two dancers
//   Gloam.Foes.Trait <trait>          an usher with that trait, and whoever it needs to show it
//   Gloam.Foes.Pack <group> [asleep]  any of the ten groups
//   Gloam.Foes.Word <word>            the leader says it now
//   Gloam.Foes.Rouse                  wardens see the hero, houses open, calves wake up
//   Gloam.Foes.Behind                 the hero stands behind the nearest foe
//   Gloam.Foes.Fell                   ends the nearest leader
//   Gloam.Foes.Plan [floor]           which groups may live there, into the log
#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING

#include "Gloamdelve.h"
#include "GloamGameMode.h"
#include "GloamRules.h"
#include "GloamWizard.h"
#include "Engine/World.h"
#include "Foes/GloamMawFolk.h"
#include "Foes/GloamPack.h"
#include "Foes/GloamTownFolk.h"
#include "HAL/IConsoleManager.h"

namespace GloamFoesShow
{
	const TCHAR* const GroupWords[] = { TEXT("KelpHunt"), TEXT("SerjeantsWatch"), TEXT("BoarDrive"), TEXT("SunkenChoir"), TEXT("SalvageCrew"), TEXT("WickVigil"),
		TEXT("ReefNursery"), TEXT("SilentCourt"), TEXT("TinBeat"), TEXT("PearlDiggers") };
	static_assert(static_cast<int32>(UE_ARRAY_COUNT(GroupWords)) == static_cast<int32>(EGloamGroup::Count), "one name for each group");
	const TCHAR* const WordWords[] = { TEXT("None"), TEXT("Now"), TEXT("Back"), TEXT("CloseUp"), TEXT("Help"), TEXT("There") };
	static_assert(static_cast<int32>(UE_ARRAY_COUNT(WordWords)) == static_cast<int32>(EGloamPackWord::Count), "one name for each word");

	template <typename TEnum>
	bool Read(const FString& Word, TEnum& Out)
	{
		const UEnum* Names = StaticEnum<TEnum>();
		for (int32 i = 0; i < GloamCount<TEnum>(); ++i)
		{
			if (!Names->GetNameStringByValue(i).Equals(Word, ESearchCase::IgnoreCase)) { continue; }
			Out = static_cast<TEnum>(i);
			return true;
		}
		return false;
	}

	int32 ReadWord(TConstArrayView<const TCHAR*> Words, const FString& Word)
	{
		for (int32 i = 0; i < Words.Num(); ++i)
		{
			if (Word.Equals(Words[i], ESearchCase::IgnoreCase)) { return i; }
		}
		return INDEX_NONE;
	}

	struct FStage
	{
		AGloamGameMode* Mode = nullptr;
		AGloamWizard* Hero = nullptr;
		FVector Here = FVector::ZeroVector;
		FVector Ahead = FVector::ForwardVector;
		FVector Aside = FVector::RightVector;

		explicit FStage(UWorld* World)
		{
			Mode = AGloamGameMode::Get(World);
			Hero = AGloamWizard::Find(World);
			if (Mode && !Mode->IsFloorReady()) { Mode = nullptr; }
			if (!Hero) { return; }
			Here = FVector(Hero->GetActorLocation().X, Hero->GetActorLocation().Y, 0.0);
			Ahead = Hero->GetAim().GetSafeNormal2D(UE_SMALL_NUMBER, FVector::ForwardVector);
			Aside = FVector(-Ahead.Y, Ahead.X, 0.0);
		}
		bool IsReady() const { return Mode && Hero; }

		AGloamFoe* Put(EGloamFoeKind Kind, double Far, double Side, bool bAwake, const TArray<EGloamTrait>& Traits = {}) const
		{
			FGloamFoeSpawn Order;
			Order.Kind = Kind;
			Order.Floor = FMath::Max(Mode->GetFloorInfo().Floor, 1);
			Order.Location = Mode->ClampToFloor(Here, Here + Ahead * Far + Aside * Side);
			Order.Traits = Traits;
			Order.bAwake = bAwake;
			Order.bNoRewards = true;                    // a show, not a purse
			return Mode->SpawnFoe(Order);
		}
	};

	AGloamFoe* Nearest(const FStage& Stage, bool bOnlyLeaders)
	{
		AGloamFoe* Best = nullptr;
		double BestFar = UE_DOUBLE_BIG_NUMBER;
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Stage.Mode->GetFoes())
		{
			AGloamFoe* Foe = Entry.Get();
			if (!Foe || !Foe->IsUp() || (bOnlyLeaders && !UGloamPacks::IsLeader(*Foe))) { continue; }
			const double Far = FVector::DistSquared2D(Foe->GetActorLocation(), Stage.Here);
			if (Far < BestFar) { Best = Foe; BestFar = Far; }
		}
		return Best;
	}

	void Show(const TArray<FString>& Args, UWorld* World)
	{
		const FStage Stage(World);
		EGloamFoeKind Kind = EGloamFoeKind::Siltling;
		if (!Stage.IsReady() || Args.IsEmpty() || !Read(Args[0], Kind))
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Foes.Show <kind> [traits]: TinWarden Shutterback WaxDancer ClingLamprey PearlDigger Dreamcalf, or any other foe"));
			return;
		}
		TArray<EGloamTrait> Traits;
		for (int32 i = 1; i < Args.Num(); ++i)
		{
			EGloamTrait Trait = EGloamTrait::Kindled;
			if (Read(Args[i], Trait)) { Traits.AddUnique(Trait); }
		}
		switch (Kind)
		{
		case EGloamFoeKind::WaxDancer:                  // one alone is no dance
			Stage.Put(Kind, 430.0, -160.0, true, Traits);
			Stage.Put(Kind, 430.0, 160.0, true);
			break;
		case EGloamFoeKind::ClingLamprey:
			for (int32 i = -1; i <= 1; ++i) { Stage.Put(Kind, 460.0, 150.0 * i, true, i == 0 ? Traits : TArray<EGloamTrait>()); }
			break;
		case EGloamFoeKind::PearlDigger:                // and somebody who can be given a shell
			Stage.Put(Kind, 560.0, 90.0, true, Traits);
			Stage.Put(EGloamFoeKind::LanternCrab, 420.0, -150.0, true);
			break;
		case EGloamFoeKind::Shutterback:                // far enough to stay a house
			Stage.Put(Kind, 460.0, 0.0, false, Traits);
			break;
		default:
			Stage.Put(Kind, 480.0, 0.0, true, Traits);
			break;
		}
	}

	void ShowTrait(const TArray<FString>& Args, UWorld* World)
	{
		const FStage Stage(World);
		EGloamTrait Trait = EGloamTrait::Kindled;
		if (!Stage.IsReady() || Args.IsEmpty() || !Read(Args[0], Trait))
		{
			UE_LOG(LogGloam, Display, TEXT("Gloam.Foes.Trait <trait>: Homebound Hollowbacked Moonlit Snaring Resounding Mourning Changeling Ringed, or an older one"));
			return;
		}
		Stage.Put(EGloamFoeKind::BrassUsher, 420.0, 0.0, true, { Trait });
		if (Trait != EGloamTrait::Mourning) { return; }
		for (int32 i = -1; i <= 1; ++i)                 // somebody has to fall for it
		{
			AGloamFoe* Small = Stage.Put(EGloamFoeKind::Siltling, 330.0, 140.0 * i, true);
			if (!Small || i == 0) { continue; }
			FGloamHit Blow;
			Blow.Amount = Small->GetMaxHealth() * 20.f;
			Blow.bStatus = false;
			Blow.Origin = Stage.Here;
			Small->TakeHit(Blow, nullptr);
		}
	}

	void ShowPack(const TArray<FString>& Args, UWorld* World)
	{
		const FStage Stage(World);
		const int32 Which = Args.IsEmpty() ? INDEX_NONE : ReadWord(GroupWords, Args[0]);
		if (!Stage.IsReady() || Which == INDEX_NONE)
		{
			FString All;
			for (const TCHAR* Each : GroupWords) { All += FString(TEXT(" ")) + Each; }
			UE_LOG(LogGloam, Display, TEXT("Gloam.Foes.Pack <group> [asleep]:%s"), *All);
			return;
		}
		const EGloamGroup Group = static_cast<EGloamGroup>(Which);
		const bool bAsleep = Args.Num() > 1 && Args[1].Equals(TEXT("asleep"), ESearchCase::IgnoreCase);
		// Ahead first, else wherever there is room.
		FVector Middle = Stage.Here;
		double Best = 0.0;
		for (const float Turn : { 0.f, 30.f, -30.f, 60.f, -60.f, 90.f, -90.f, 130.f, -130.f, 180.f })
		{
			const FVector End = Stage.Mode->ClampToFloor(Stage.Here, Stage.Here + GloamPackRules::Turned(Stage.Ahead, Turn) * 800.0);
			const double Far = FVector::Dist2D(End, Stage.Here);
			if (Far <= Best + 40.0) { continue; }
			Best = Far;
			Middle = End;
			if (Far > 730.0) { break; }
		}
		const int32 Floor = FMath::Max(Stage.Mode->GetFloorInfo().Floor, 1);
		FRandomStream Rng(static_cast<int32>(HashCombine(static_cast<uint32>(Stage.Mode->GetFloorInfo().Seed), static_cast<uint32>(Which))));
		int32 Many = 0;
		for (FGloamFoeSpawn& Each : GloamPackRules::Muster(Group, Floor, Middle, Stage.Here - Middle, UGloamPacks::NextId(Group), Rng))
		{
			Each.Location = Stage.Mode->ClampToFloor(Middle, Each.Location);
			Each.bAwake = !bAsleep;
			Each.bNoRewards = true;
			Many += Stage.Mode->SpawnFoe(Each) ? 1 : 0;
		}
		UE_LOG(LogGloam, Display, TEXT("%s: %d foes, %.0f away"), *GloamPackRules::GroupName(Group).ToString(), Many, Best);
	}

	void SayWord(const TArray<FString>& Args, UWorld* World)
	{
		UGloamPacks* Packs = UGloamPacks::Get(World);
		const int32 Which = Args.IsEmpty() ? INDEX_NONE : ReadWord(WordWords, Args[0]);
		if (!Packs || Which <= 0) { UE_LOG(LogGloam, Display, TEXT("Gloam.Foes.Word Now | Back | CloseUp | Help | There")); return; }
		// There wants an oil barrel beside the hero, Help somebody who sleeps not too far off, CloseUp a mender or shields.
		const bool bSaid = Packs->Prompt(static_cast<EGloamPackWord>(Which));
		UE_LOG(LogGloam, Display, TEXT("Gloam.Foes.Word %s: %s"), WordWords[Which], bSaid ? TEXT("said") : TEXT("no awake leader here, or nothing it could mean"));
	}

	void Rouse(const TArray<FString>& Args, UWorld* World)
	{
		const FStage Stage(World);
		if (!Stage.IsReady()) { return; }
		const TArray<TWeakObjectPtr<AGloamFoe>> Everyone = Stage.Mode->GetFoes();       // a copy: a calf wakes up as three
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Everyone)
		{
			AGloamFoe* Foe = Entry.Get();
			if (!Foe || !Foe->IsUp()) { continue; }
			if (AGloamTinWarden* Warden = Cast<AGloamTinWarden>(Foe)) { Warden->Wake(); Warden->Alarm(); }
			else if (AGloamDreamcalf* Calf = Cast<AGloamDreamcalf>(Foe)) { Calf->Wake(); Calf->Startle(); }
			else if (AGloamShutterback* House = Cast<AGloamShutterback>(Foe))
			{
				FGloamHit Knock;                        // it opens for whoever knocks
				Knock.Amount = 1.f;
				Knock.Origin = Stage.Here;
				House->Wake();
				House->TakeHit(Knock, Stage.Hero);
			}
		}
	}

	void Behind(const TArray<FString>& Args, UWorld* World)
	{
		const FStage Stage(World);
		const AGloamFoe* Foe = Stage.IsReady() ? Nearest(Stage, false) : nullptr;
		if (!Foe) { return; }
		const FVector Wanted = Stage.Mode->ClampToFloor(Foe->GetActorLocation(), Foe->GetActorLocation() - Foe->GetActorForwardVector() * 260.0);
		Stage.Hero->SetActorLocation(FVector(Wanted.X, Wanted.Y, Stage.Hero->GetActorLocation().Z), false, nullptr, ETeleportType::TeleportPhysics);
	}

	void Fell(const TArray<FString>& Args, UWorld* World)
	{
		const FStage Stage(World);
		AGloamFoe* Leader = Stage.IsReady() ? Nearest(Stage, true) : nullptr;
		if (!Leader) { return; }
		FGloamHit Blow;
		Blow.Amount = Leader->GetMaxHealth() * 40.f;
		Blow.bStatus = false;                           // else his door would take it
		Blow.Origin = Stage.Here;
		Leader->TakeHit(Blow, nullptr);
	}

	void Plan(const TArray<FString>& Args, UWorld* World)
	{
		const FStage Stage(World);
		const int32 Floor = !Args.IsEmpty() ? FMath::Max(FCString::Atoi(*Args[0]), 1) : (Stage.IsReady() ? Stage.Mode->GetFloorInfo().Floor : 1);
		UE_LOG(LogGloam, Display, TEXT("floor %d: %d groups in a floor of eight rooms"), Floor, GloamPackRules::HowMany(Floor, 8));
		for (int32 i = 0; i < static_cast<int32>(EGloamGroup::Count); ++i)
		{
			const FGloamGroupRow& Row = GloamPackRules::Row(static_cast<EGloamGroup>(i));
			UE_LOG(LogGloam, Display, TEXT("  %s from floor %d%s, led by %s"), GroupWords[i], Row.FromFloor, Row.bOnlyHome ? TEXT(", only at home") : TEXT(""), *Row.LeaderName.ToString());
		}
		if (!Stage.IsReady()) { return; }
		for (const TWeakObjectPtr<AGloamFoe>& Entry : Stage.Mode->GetFoes())
		{
			const AGloamFoe* Foe = Entry.Get();
			if (!Foe || !Foe->IsUp() || !UGloamPacks::IsLeader(*Foe)) { continue; }
			UE_LOG(LogGloam, Display, TEXT("  here now: %s, %s, %.0f away"), *GloamPackRules::GroupName(UGloamPacks::GroupOf(Foe->GetSpawn().Pack)).ToString(),
				*Foe->GetFoeName().ToString(), FVector::Dist2D(Foe->GetActorLocation(), Stage.Here));
		}
	}

	FAutoConsoleCommandWithWorldAndArgs ShowConsole(TEXT("Gloam.Foes.Show"), TEXT("A foe of round four as it is met: Gloam.Foes.Show <kind> [traits]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Show));
	FAutoConsoleCommandWithWorldAndArgs TraitConsole(TEXT("Gloam.Foes.Trait"), TEXT("An usher with this elite trait: Gloam.Foes.Trait <trait>"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowTrait));
	FAutoConsoleCommandWithWorldAndArgs PackConsole(TEXT("Gloam.Foes.Pack"), TEXT("A group with its leader: Gloam.Foes.Pack <group> [asleep]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&ShowPack));
	FAutoConsoleCommandWithWorldAndArgs WordConsole(TEXT("Gloam.Foes.Word"), TEXT("The nearest leader says it now: Gloam.Foes.Word Now | Back | CloseUp | Help | There"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&SayWord));
	FAutoConsoleCommandWithWorldAndArgs RouseConsole(TEXT("Gloam.Foes.Rouse"), TEXT("Wardens see the hero, houses open, calves wake up"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Rouse));
	FAutoConsoleCommandWithWorldAndArgs BehindConsole(TEXT("Gloam.Foes.Behind"), TEXT("The hero stands behind the nearest foe"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Behind));
	FAutoConsoleCommandWithWorldAndArgs FellConsole(TEXT("Gloam.Foes.Fell"), TEXT("Ends the nearest leader of a group"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Fell));
	FAutoConsoleCommandWithWorldAndArgs PlanConsole(TEXT("Gloam.Foes.Plan"), TEXT("Which groups may live on a floor, and which are here: Gloam.Foes.Plan [floor]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&Plan));
}

#endif
