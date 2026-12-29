// The rules of round six for the companions: trust, manners, young ones, jobs, remarks. They need no world and no content:
//   -ExecCmds="Automation RunTests StartsWith:Gloamdelve.Company; Quit" -nullrhi
// The console program in Ahead/Core/Company runs them too.
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Rules/GloamDice.h"
#include "Rules/GloamJobs.h"
#include "Rules/GloamManner.h"
#include "Rules/GloamNotice.h"
#include "Rules/GloamParts.h"
#include "Rules/GloamTrust.h"
#include "Rules/GloamYoung.h"

#include <limits>

namespace GloamCompanyTestsLocal
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter;
	using EWho = EGloamCompanion;

	FGloamHeroSave Hero(int32 Seed = 5)
	{
		FGloamHeroSave Out;
		Out.HeroSeed = Seed;
		Out.Level = 20;
		Out.DeepestFloor = 20;
		for (int32 Index = 1; Index <= GloamIndex(EWho::OldNan); ++Index) { Out.Companions.FindOrAdd(static_cast<EWho>(Index)).bKnown = true; }
		return Out;
	}

	int32 Words(const FText& Text)
	{
		const FString All = Text.ToString();
		int32 Count = 0;
		bool bIn = false;
		for (int32 Index = 0; Index < All.Len(); ++Index)
		{
			const bool bLetter = All[Index] != TEXT(' ');
			Count += bLetter && !bIn ? 1 : 0;
			bIn = bLetter;
		}
		return Count;
	}

	float Give(FGloamHeroSave& Save, EWho Who, float By) { float Free = 0.f; return GloamTrust::Move(Save, Who, By, Free, 1000.f).By; }

	FGloamYoungOne Grown(FName Kind, FName A, FName B)
	{
		FGloamYoungOne Out;
		Out.Kind = Kind;
		Out.Name = TEXT("Test");
		Out.TraitA = A;
		Out.TraitB = B;
		Out.Colour = TEXT("Kelp");
		Out.Floors = GloamYoung::GrownAt;
		return Out;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanyWordsTest, "Gloamdelve.Company.Words", GloamCompanyTestsLocal::Flags)
bool FGloamCompanyWordsTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanyTestsLocal;
	TestEqual(TEXT("Twelve deeds"), GloamTrust::Deeds().Num(), 12);
	for (const GloamTrust::FDeed& Each : GloamTrust::Deeds())
	{
		TestTrue(TEXT("One to eight"), Each.By >= 1.f && Each.By <= 8.f);
		TestFalse(TEXT("A deed has words both ways"), Each.Good.IsEmpty() || Each.Bad.IsEmpty());
	}
	TSet<FName> Ids;
	for (int32 Index = 1; Index <= GloamIndex(EWho::OldNan); ++Index)
	{
		const EWho Who = static_cast<EWho>(Index);
		TestEqual(TEXT("Three secrets"), GloamTrust::Secrets(Who).Num(), 3);
		const GloamTrust::FEnding* Two = GloamTrust::Endings(Who);
		for (const GloamTrust::FSecret& Each : GloamTrust::Secrets(Who))
		{
			TestFalse(TEXT("A name once"), Ids.Contains(Each.Id));
			Ids.Add(Each.Id);
			TestTrue(TEXT("Two to four lines"), Each.Lines.Num() >= 2 && Each.Lines.Num() <= 4);
			for (const FText& Line : Each.Lines) { TestTrue(*Line.ToString(), Words(Line) <= 14 && Words(Line) > 0); }
			TestTrue(*Each.Close.ToString(), Words(Each.Close) <= 14 && Words(Each.WishWords) <= 14);
			TestTrue(TEXT("The wish is a deed"), GloamTrust::Deed(Each.Wish) != nullptr && Each.Need > 0);
			TestTrue(TEXT("It speaks for one of two"), Each.Lean == 0 || Each.Lean == 1);
		}
		for (int32 Which = 0; Which < 2; ++Which)
		{
			TestFalse(TEXT("An ending once"), Ids.Contains(Two[Which].Id));
			Ids.Add(Two[Which].Id);
			TestEqual(TEXT("Four deeds speak for it"), Two[Which].For.Num(), 4);
			for (const FName Each : Two[Which].For) { TestTrue(TEXT("Real ones, and not for both"), GloamTrust::Deed(Each) && !Two[1 - Which].For.Contains(Each)); }
			for (const FText& Line : Two[Which].Lines) { TestTrue(*Line.ToString(), Words(Line) <= 14); }
			const float Points = GloamTrust::PointsOf(Who, Two[Which].Id);
			TestTrue(*FString::Printf(TEXT("%s is worth %.2f points: 1 to 4"), *Two[Which].Id.ToString(), Points), Points >= 1.f && Points <= GloamTrust::MostPoints);
		}
		TestTrue(TEXT("Neither ending is the only good one"), FMath::Abs(GloamTrust::PointsOf(Who, Two[0].Id) - GloamTrust::PointsOf(Who, Two[1].Id)) <= 1.5f);
	}
	for (const GloamJobs::FRow& Each : GloamJobs::Rows())
	{
		TestTrue(TEXT("Two to five floors"), Each.Floors >= 2 && Each.Floors <= 5);
		TestEqual(TEXT("Two things it takes"), static_cast<int32>(FMath::CountBits64(static_cast<uint64>(Each.Tags))), 2);
		TestTrue(*Each.Asks.ToString(), Words(Each.Asks) <= 60);
		for (const FText* Line : { &Each.Good, &Each.More, &Each.Trouble }) { TestTrue(*Line->ToString(), Words(*Line) <= 14 && Words(*Line) > 0); }
	}
	for (int32 Index = 1; Index < GloamCount<EWho>(); ++Index)
	{
		const TArray<FText>& Lines = GloamNotice::Lines(static_cast<EWho>(Index));
		TestEqual(TEXT("Thirty remarks"), Lines.Num(), GloamNotice::Subjects().Num());
		for (const FText& Line : Lines) { TestTrue(*Line.ToString(), Words(Line) <= 14 && Words(Line) > 0); }
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanyTrustTest, "Gloamdelve.Company.Trust", GloamCompanyTestsLocal::Flags)
bool FGloamCompanyTrustTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanyTestsLocal;
	using namespace GloamTrust;
	for (int32 Seed = 1; Seed <= 300; ++Seed)
	{
		const FGloamHeroSave Save = Hero(Seed * 7919);
		for (int32 Index = 1; Index < GloamCount<EWho>(); ++Index)
		{
			FName Likes[2];
			FName Dislike;
			Temper(Save, static_cast<EWho>(Index), Likes, Dislike);
			TestTrue(TEXT("Three different deeds"), Deed(Likes[0]) && Deed(Likes[1]) && Deed(Dislike) && Likes[0] != Likes[1] && Dislike != Likes[0] && Dislike != Likes[1]);
		}
	}

	FGloamHeroSave Save = Hero();
	const EWho Who = EWho::Wenna;
	Give(Save, Who, 35.f);
	TestTrue(TEXT("Not yet"), !MayTell(Save, Who) && !Tell(Save, Who));
	Give(Save, Who, 5.f);
	TestTrue(TEXT("At forty they tell"), Tell(Save, Who));
	TestFalse(TEXT("Once"), Tell(Save, Who));
	const FSecret* Told = SecretOf(Save, Who);
	float Spent = 0.f;
	bool bDone = false;
	for (int32 Count = 0; Count < Told->Need; ++Count)
	{
		TestFalse(TEXT("Not before the last one"), bDone);
		Spent = 0.f;
		const FMoved Out = Did(Save, Who, Told->Wish, Spent);
		TestTrue(TEXT("Each counts"), Out.bWishStep && Out.By > 0.f);
		bDone = Out.bWishDone;
	}
	TestTrue(TEXT("Done"), bDone && Bond(Save, Who).bWishDone);
	Spent = 0.f;
	TestFalse(TEXT("Only once"), Did(Save, Who, Told->Wish, Spent).bWishStep);

	// What was open stays open, the way down has no other end than minus twenty.
	Give(Save, Who, 500.f);
	TestEqual(TEXT("Never above 100"), Now(Save, Who), Most);
	TestTrue(TEXT("The keepsake"), Save.Companions.FindChecked(Who).bKeepsake);
	Give(Save, Who, -500.f);
	TestEqual(TEXT("Never below -20"), Now(Save, Who), Least);
	TestEqual(TEXT("What is open stays open"), Best(Save, Who), Most);

	// They go, and come back.
	Save.With = Who;
	TestTrue(TEXT("Goes"), WantsAway(Save, Who) && GoAway(Save, Who));
	TestTrue(TEXT("Nobody is along, and nobody can be asked"), Save.With == EWho::None && !IsHere(Save, Who) && !AwayWords(Save, Who).IsEmpty());
	FName Likes[2];
	FName Dislike;
	Temper(Save, Who, Likes, Dislike);
	TArray<EWho> Back;
	for (int32 Count = 0; Count < 2; ++Count) { for (int32 Time = 0; Time < 6; ++Time) { Amend(Save, Who, Likes[0]); } FloorDone(Save, Back); }
	TestTrue(TEXT("Not after two floors"), Back.Num() == 0);
	FloorDone(Save, Back);
	TestTrue(TEXT("After three, won back"), Back.Num() == 1 && IsHere(Save, Who) && Now(Save, Who) == BackAt);
	Give(Save, Who, -500.f);
	GoAway(Save, Who);
	Back.Reset();
	int32 Floors = 0;
	while (Back.Num() == 0 && Floors < 50) { FloorDone(Save, Back); ++Floors; }
	TestEqual(TEXT("After ten anyway"), Floors, AwayMost);
	TestTrue(TEXT("Not on the way out again at once"), Now(Save, Who) > WarnAt && !WantsAway(Save, Who));

	// An animal of one's own does not leave.
	TestTrue(TEXT("A place"), GloamYoung::Take(Save, Grown(TEXT("Owl"), TEXT("Shy"), TEXT("Quick")), 1) > 0);
	TestTrue(TEXT("Along"), GloamYoung::Choose(Save, 1));
	Give(Save, EWho::Young, -500.f);
	TestTrue(TEXT("Never below zero"), Now(Save, EWho::Young) == 0.f && !WantsAway(Save, EWho::Young) && !MayTell(Save, EWho::Young));

	// The limit of one floor, both ways.
	FGloamHeroSave Other = Hero(11);
	Temper(Other, EWho::Isolt, Likes, Dislike);
	Spent = 0.f;
	for (int32 Count = 0; Count < 40; ++Count) { Did(Other, EWho::Isolt, Likes[0], Spent); }
	TestEqual(TEXT("Twelve a floor"), Now(Other, EWho::Isolt), 12.f);
	Spent = 0.f;
	for (int32 Count = 0; Count < 40; ++Count) { Did(Other, EWho::Isolt, Dislike, Spent); }
	TestEqual(TEXT("Nor lost faster"), Now(Other, EWho::Isolt), 0.f);
	TestEqual(TEXT("Nonsense changes nothing"), Give(Other, EWho::Isolt, std::numeric_limits<float>::quiet_NaN()), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanyEndingTest, "Gloamdelve.Company.Endings", GloamCompanyTestsLocal::Flags)
bool FGloamCompanyEndingTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanyTestsLocal;
	using namespace GloamTrust;
	for (int32 Index = 1; Index <= GloamIndex(EWho::OldNan); ++Index)
	{
		const EWho Who = static_cast<EWho>(Index);
		for (int32 Which = 0; Which < 2; ++Which)
		{
			FGloamHeroSave Save = Hero(Index * 31 + Which);
			const FEnding& One = Endings(Who)[Which];
			for (int32 Count = 0; Count < 30; ++Count) { float Spent = 0.f; Did(Save, Who, One.For[Count % 4], Spent); }
			TestFalse(TEXT("Not before 100"), Now(Save, Who) < Most && End(Save, Who, Which));
			Give(Save, Who, 500.f);
			TestEqual(TEXT("They become what they saw"), OwnWish(Save, Who), Which);
			TestFalse(TEXT("Not to be talked out of it"), MayTurn(Save, Who) || End(Save, Who, 1 - Which));
			TestTrue(TEXT("Chosen"), End(Save, Who, Which) && EndingOf(Save, Who) == &One);
			TestFalse(TEXT("For good"), End(Save, Who, Which));
			Give(Save, Who, -500.f);
			TestTrue(TEXT("And they stay"), Now(Save, Who) == AfterEnding && !WantsAway(Save, Who));
		}
		FGloamHeroSave Even = Hero(Index);
		Give(Even, Who, 500.f);
		TestTrue(TEXT("Close: the hero may ask for the other"), MayTurn(Even, Who) && End(Even, Who, 1 - OwnWish(Even, Who)));
	}
	const FTuned Plain;
	const FTuned None = Tuned(FName());
	const FTuned Later = Tuned(FName(TEXT("SomethingOfRoundTwelve")));
	TestTrue(TEXT("Nobody's ending changes nothing"), None.HoldSeconds == Plain.HoldSeconds && Later.TideShots == Plain.TideShots && Later.SnipHarm == Plain.SnipHarm);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanyMannerTest, "Gloamdelve.Company.Manners", GloamCompanyTestsLocal::Flags)
bool FGloamCompanyMannerTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanyTestsLocal;
	using namespace GloamManner;
	for (int32 Index = 0; Index < static_cast<int32>(EGloamManner::Count); ++Index)
	{
		const EGloamManner Each = static_cast<EGloamManner>(Index);
		TestTrue(TEXT("By name and back"), FromId(IdOf(Each)) == Each);
		for (int32 Who = 0; Who < 6; ++Who) { TestTrue(*Answer(Each, Who).ToString(), Words(Answer(Each, Who)) <= 14 && !Answer(Each, Who).IsEmpty()); }
	}
	TestTrue(TEXT("Nothing chosen, or nonsense: near"), FromId(FName()) == EGloamManner::Near && FromId(TEXT("Sideways")) == EGloamManner::Near);

	const auto Free = [](const FVector&) { return true; };
	const auto Open = [](const FVector&, const FVector&) { return true; };
	const FVector Way(1.0, 0.0, 0.0);
	TestTrue(TEXT("Ahead is ahead"), Place(EGloamManner::Ahead, FVector::ZeroVector, Way, FVector::ZeroVector, 1.f, Free, Open).X > 200.0);
	TestTrue(TEXT("Near is behind"), FMath::IsNearlyEqual(Place(EGloamManner::Near, FVector::ZeroVector, Way, FVector::ZeroVector, 1.f, Free, Open).X, -175.0, 1.0));
	TestTrue(TEXT("Away is further behind"), Place(EGloamManner::Away, FVector::ZeroVector, Way, FVector::ZeroVector, 1.f, Free, Open).X < -300.0);

	// A mark: out in time at an ordinary run, and not before it can be seen.
	FMark Circle;
	Circle.Half = 220.f;
	Circle.Left = 0.65f;
	FVector Goal;
	TestFalse(TEXT("Not seen yet"), LeaveMarks({ Circle }, FVector(20.0, 0.0, 0.0), BodyRoom, Free, Open, Goal));
	Circle.Age = NoticeSeconds;
	TestTrue(TEXT("Leaves"), LeaveMarks({ Circle }, FVector(20.0, 0.0, 0.0), BodyRoom, Free, Open, Goal));
	TestTrue(TEXT("To a safe place"), !IsWarned({ Circle }, Goal, BodyRoom));
	TestFalse(TEXT("Whoever stands well stays"), LeaveMarks({ Circle }, FVector(400.0, 0.0, 0.0), BodyRoom, Free, Open, Goal));
	FMark Lane;
	Lane.bLane = true;
	Lane.To = FVector(900.0, 0.0, 0.0);
	Lane.Half = 80.f;
	Lane.Age = 1.f;
	TestTrue(TEXT("A lane is left sideways"), LeaveMarks({ Lane }, FVector(450.0, 10.0, 0.0), BodyRoom, Free, Open, Goal) && FMath::Abs(Goal.Y) > 120.0 && FMath::Abs(Goal.Y) < 260.0);

	// A passage of one cell: the walls at 200 on both sides.
	const auto Hall = [](const FVector& At) { return FMath::Abs(At.Y) < 156.0; };
	const auto Along = [Hall](const FVector& From, const FVector& To) { return Hall(From) && Hall(To); };
	TestTrue(TEXT("A passage is a doorway"), IsDoorway(FVector::ZeroVector, Hall));
	TestFalse(TEXT("A room is not"), IsDoorway(FVector::ZeroVector, Free));
	TestTrue(TEXT("Lets the hero by"), ClearDoor(FVector(200.0, 0.0, 0.0), FVector::ZeroVector, FVector::ZeroVector, FVector(500.0, 0.0, 0.0), Hall, Along, Goal) && FMath::Abs(Goal.Y) >= OffLine);
	TestFalse(TEXT("Whoever runs on before him runs on"), ClearDoor(FVector(200.0, 0.0, 0.0), FVector(600.0, 0.0, 0.0), FVector::ZeroVector, FVector(500.0, 0.0, 0.0), Hall, Along, Goal));
	TestFalse(TEXT("Not when the hero goes away"), ClearDoor(FVector(200.0, 0.0, 0.0), FVector::ZeroVector, FVector::ZeroVector, FVector(-500.0, 0.0, 0.0), Hall, Along, Goal));
	const auto Past = [&](const FVector& Here) { return PlaceFrom(EGloamManner::Ahead, Here, FVector::ZeroVector, Way, FVector::ZeroVector, 1.f, Hall, Along); };
	TestTrue(TEXT("Behind his back: to the side first"), Past(FVector(-175.0, 0.0, 0.0)).X < 0.0 && FMath::Abs(Past(FVector(-175.0, 0.0, 0.0)).Y) >= OffLine);
	TestTrue(TEXT("Beside him: past him, on that side"), Past(FVector(-40.0, -90.0, 0.0)).X > 90.0 && Past(FVector(-40.0, -90.0, 0.0)).Y < -PassAside);
	TestTrue(TEXT("Before him: where it belongs"), Past(FVector(250.0, 0.0, 0.0)).X > 90.0);
	TestTrue(TEXT("In a passage it walks beside the line"), FMath::Abs(Place(EGloamManner::Ahead, FVector::ZeroVector, Way, FVector::ZeroVector, 1.f, Hall, Along).Y) >= OffLine);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanyYoungTest, "Gloamdelve.Company.Young", GloamCompanyTestsLocal::Flags)
bool FGloamCompanyYoungTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanyTestsLocal;
	using namespace GloamYoung;
	TestTrue(TEXT("Eight kinds, sixteen traits, twelve colors"), Kinds().Num() == 8 && Traits().Num() == 16 && Colours().Num() == 12);
	for (const FKind& Each : Kinds())
	{
		TestTrue(*(Each.Id.ToString() + TEXT(": harm a second")), Each.Blow / Each.Every >= 0.2f && Each.Blow / Each.Every <= 0.5f);
		TestTrue(TEXT("Lives somewhere"), Each.Homes != 0);
		for (const FSkill& Skill : Each.Skills) { TestTrue(TEXT("Skills have words"), !Skill.Name.IsEmpty() && !Skill.Blurb.IsEmpty() && (Skill.Every > 0.f || Skill.Do == EDo::Lamp)); }
	}

	// The same floor, the same find.
	for (int32 Seed = 1; Seed < 200; ++Seed)
	{
		const FGloamYoungOne A = OfFloor(Seed, EGloamBiome::GlassReef);
		const FGloamYoungOne B = OfFloor(Seed, EGloamBiome::GlassReef);
		TestTrue(TEXT("Same"), A.Kind == B.Kind && A.TraitA == B.TraitA && A.TraitB == B.TraitB && A.Colour == B.Colour && A.Name == B.Name && FloorHasOne(Seed, 9, false) == FloorHasOne(Seed, 9, false));
		TestTrue(TEXT("Whole"), Kind(A.Kind) && Trait(A.TraitA) && Trait(A.TraitB) && Colour(A.Colour) && GoTogether(A.TraitA, A.TraitB));
	}
	TestFalse(TEXT("Not in an arena"), FloorHasOne(3, 10, true));

	FGloamHeroSave Save = Hero();
	TestEqual(TEXT("No kennel, no place"), Take(Save, OfFloor(1, EGloamBiome::GlassReef), 0), 0);
	const int32 First = Take(Save, Grown(TEXT("Crab"), TEXT("ThickHide"), TEXT("Sparky")), 1);
	const int32 Second = Take(Save, Grown(TEXT("Crab"), TEXT("Quick"), TEXT("Dripping")), 1);
	FGloamYoungOne Small = OfFloor(8, EGloamBiome::GlassReef);
	Small.EggFloors = EggFloors;
	const int32 Egg = Take(Save, Small, 1);
	const int32 Boar = Take(Save, Grown(TEXT("Boar"), TEXT("Shy"), TEXT("Loud")), 1);
	TestTrue(TEXT("Four places"), First == 1 && Second == 2 && Egg == 3 && Boar == 4 && Take(Save, Small, 1) == 0);
	TestTrue(TEXT("Two names for two animals"), Find(Save, First)->Name != Find(Save, Second)->Name);
	TestFalse(TEXT("An egg stays at home"), Choose(Save, Egg));
	FText Why;
	TestTrue(TEXT("Crab and boar"), !MayPair(Save, First, Boar, 2, &Why) && !Why.IsEmpty());
	TestFalse(TEXT("A full kennel"), MayPair(Save, First, Second, 1, &Why));
	const int32 Young = Pair(Save, First, Second, 2);
	TestTrue(TEXT("An egg"), Young == 5 && Find(Save, Young)->EggFloors == BroodFloors && Find(Save, Young)->Kind == FName(TEXT("Crab")));
	TestFalse(TEXT("They rest"), MayPair(Save, First, Second, 3));

	// Growing goes by floors with the hero, hatching by any.
	TestTrue(TEXT("Comes along"), Choose(Save, First));
	Save.With = EWho::Young;
	TArray<FGrown> Out;
	for (int32 Floor = 0; Floor < BroodFloors; ++Floor) { FloorDone(Save, Out); }
	TestTrue(TEXT("Two eggs have hatched"), Out.Num() == 2 && StageOf(*Find(Save, Egg)) == 1 && StageOf(*Find(Save, Young)) == 1);
	TestTrue(TEXT("Trust is the animal's own"), Give(Save, EWho::Young, 25.f) == 25.f && Choose(Save, Young) && TrustOf(Save, *Find(Save, First)) == 25.f && GloamTrust::Now(Save, EWho::Young) == 0.f);
	Out.Reset();
	for (int32 Floor = 0; Floor < GrownAt; ++Floor) { FloorDone(Save, Out); }
	TestTrue(TEXT("Grows twice"), Out.Num() == 2 && Out[0].Stage == 2 && Out[1].Stage == 3 && StageOf(*Find(Save, Egg)) == 1);
	TestFalse(TEXT("Nobody lets go of the one beside him"), LetGo(Save, Young));
	TestTrue(TEXT("Let go"), LetGo(Save, Boar) && !Find(Save, Boar));

	// A child has one trait of each, or something new.
	FRandomStream Rng(9);
	int32 New = 0;
	const FGloamYoungOne A = Grown(TEXT("Eel"), TEXT("ThickHide"), TEXT("Sparky"));
	const FGloamYoungOne B = Grown(TEXT("Eel"), TEXT("Quick"), TEXT("Dripping"));
	for (int32 Count = 0; Count < 4000; ++Count)
	{
		const FGloamYoungOne C = Child(Rng, A, B, NewTrait);
		const bool bNew = !(Has(A, C.TraitA) || Has(B, C.TraitA)) || !(Has(A, C.TraitB) || Has(B, C.TraitB));
		New += bNew ? 1 : 0;
		TestTrue(TEXT("Goes together"), GoTogether(C.TraitA, C.TraitB) && Trait(C.TraitA) && Trait(C.TraitB));
		if (!bNew) { TestTrue(TEXT("One of each"), (Has(A, C.TraitA) && Has(B, C.TraitB)) || (Has(B, C.TraitA) && Has(A, C.TraitB))); }
	}
	TestTrue(TEXT("One in ten is new"), New > 320 && New < 480);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanyJobsTest, "Gloamdelve.Company.Jobs", GloamCompanyTestsLocal::Flags)
bool FGloamCompanyJobsTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanyTestsLocal;
	using namespace GloamJobs;
	FGloamHeroSave Save = Hero();
	TestTrue(TEXT("Three offers"), Refresh(Save) && Save.Company.Offers.Num() == Offered);
	TestFalse(TEXT("Not every time one looks"), Refresh(Save));
	FGloamHeroSave Same = Hero();
	Refresh(Same);
	for (int32 Index = 0; Index < Offered; ++Index) { TestTrue(TEXT("Loading again changes nothing"), Same.Company.Offers[Index].Row == Save.Company.Offers[Index].Row && Same.Company.Offers[Index].Seed == Save.Company.Offers[Index].Seed); }
	const auto Who = [](EWho One) { FWho Out; Out.Who = One; return Out; };
	Save.With = EWho::Wenna;
	TestFalse(TEXT("Not the one who is along"), Send(Save, 0, Who(EWho::Wenna)));
	TestTrue(TEXT("Isolt goes"), Send(Save, 0, Who(EWho::Isolt)));
	TestFalse(TEXT("Nobody is at two places"), Send(Save, 0, Who(EWho::Isolt)) || GloamTrust::IsHere(Save, EWho::Isolt));
	TestTrue(TEXT("Nan goes"), Send(Save, 0, Who(EWho::OldNan)));
	TestFalse(TEXT("Two are away"), Send(Save, 0, Who(EWho::Corvin)));
	FPay Pay;
	TestFalse(TEXT("Nothing before they are back"), Collect(Save, 0, Pay));
	TArray<int32> Back;
	for (int32 Floor = 0; Floor < 5; ++Floor)
	{
		TArray<EWho> Won;
		GloamTrust::FloorDone(Save, Won);                     // counts the floors, as the keeper does it
		FloorDone(Save, Back);
	}
	TestTrue(TEXT("Both are back"), Back.Num() == 2 && AwayNow(Save) == 0 && GloamTrust::IsHere(Save, EWho::Isolt));
	TestTrue(TEXT("New offers"), Save.Company.Offers.Num() == Offered);
	const float Before = GloamTrust::Now(Save, EWho::Isolt);
	const FPay First = PayOf(Save, Save.Company.Jobs[0]);
	TestTrue(TEXT("Pays, and what it said"), Collect(Save, 0, Pay) && Pay.Filings == First.Filings && Pay.Seed == First.Seed && Save.Company.Jobs.Num() == 1);
	TestTrue(TEXT("They liked to be asked"), GloamTrust::Now(Save, EWho::Isolt) > Before);

	// Trouble: half now, all when the guards are felled. Each row, each end.
	for (const FRow& Each : Rows())
	{
		FGloamJobRun Run;
		Run.Row = Each.Id;
		Run.Who = TEXT("Corvin");
		Run.Floors = 0;
		Run.Seed = 77;
		Run.Level = 20;
		const auto Worth = [](const FPay& P)
		{
			int32 Sum = P.Filings + (P.bItem || P.bLens || P.bEgg ? 200 : 0);
			for (const TPair<EGloamPart, int32>& Pair : P.Parts) { Sum += Pair.Value * 10; }
			return Sum;
		};
		Run.End = TEXT("Good");
		const int32 Good = Worth(PayOf(Save, Run));
		Run.End = TEXT("More");
		TestTrue(TEXT("More is more"), Worth(PayOf(Save, Run)) > Good);
		Run.End = TEXT("Trouble");
		TestTrue(TEXT("Trouble is less"), Worth(PayOf(Save, Run)) < Good && HasTrouble(Run) && !Tale(Run).IsEmpty());
		Run.bTroubleMet = true;
		TestTrue(TEXT("And then all of it"), Worth(PayOf(Save, Run)) == Good && !HasTrouble(Run));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanyNoticeTest, "Gloamdelve.Company.Remarks", GloamCompanyTestsLocal::Flags)
bool FGloamCompanyNoticeTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanyTestsLocal;
	using namespace GloamNotice;
	FGloamHeroSave Save = Hero();
	FRandomStream Rng(4);
	FNow Here;
	Here.Add(OfPlace(EGloamBiome::GlassReef), true);
	Here.Add(TEXT("Chest"));
	const int32 First = Pick(Save, EWho::Corvin, Here, Rng);
	const int32 Second = Pick(Save, EWho::Corvin, Here, Rng);
	TestTrue(TEXT("What is here goes first"), (Subjects()[First] == FName(TEXT("Chest")) && Subjects()[Second] == FName(TEXT("GlassReef"))) || (Subjects()[Second] == FName(TEXT("Chest")) && Subjects()[First] == FName(TEXT("GlassReef"))));
	TSet<int32> Seen;
	Seen.Add(First);
	Seen.Add(Second);
	for (int32 Count = 0; Count < Always; ++Count)
	{
		const int32 Now = Pick(Save, EWho::Corvin, Here, Rng);
		TestFalse(TEXT("None twice before all others"), Seen.Contains(Now));
		Seen.Add(Now);
	}
	const int32 Again = Pick(Save, EWho::Corvin, Here, Rng);
	TestTrue(TEXT("Then from the beginning"), Seen.Contains(Again));
	Here.Step(FreshFor + 1.f);
	TestTrue(TEXT("A place lasts, a deed does not"), Here.Fresh.Contains(TEXT("GlassReef")) && !Here.Fresh.Contains(TEXT("Chest")));
	TestEqual(TEXT("A stranger says nothing"), Pick(Save, EWho::Young, Here, Rng), static_cast<int32>(INDEX_NONE));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FGloamCompanyRepairTest, "Gloamdelve.Company.Repair", GloamCompanyTestsLocal::Flags)
bool FGloamCompanyRepairTest::RunTest(const FString& Parameters)
{
	using namespace GloamCompanyTestsLocal;
	const auto Repair = [](FGloamHeroSave& Save) { GloamYoung::Repair(Save); GloamJobs::Repair(Save); GloamNotice::Repair(Save); GloamTrust::Repair(Save); };

	// A hero of round four: what was open stays open, nobody has left, everybody walks as before.
	FGloamHeroSave Old = Hero();
	Old.Companions.FindChecked(EWho::Wenna).Liking = 72.f;
	Old.With = EWho::Wenna;
	Repair(Old);
	TestTrue(TEXT("Open"), GloamTrust::Best(Old, EWho::Wenna) == 72.f && Old.With == EWho::Wenna && GloamTrust::IsHere(Old, EWho::Wenna));
	TestTrue(TEXT("Near"), GloamManner::FromId(GloamTrust::Bond(Old, EWho::Wenna).Manner) == EGloamManner::Near);
	Give(Old, EWho::Wenna, -60.f);
	TestEqual(TEXT("Still open"), GloamTrust::Best(Old, EWho::Wenna), 72.f);

	FGloamHeroSave Bad = Hero();
	FGloamBond Twice;
	Twice.Who = TEXT("Isolt");
	Twice.Best = std::numeric_limits<float>::infinity();
	Twice.Wish = -5;
	Twice.AwayFloors = 5000;
	Twice.bAway = true;
	Bad.Company.Bonds.Add(Twice);
	Bad.Company.Bonds.Add(Twice);
	Twice.Who = TEXT("SomebodyOfRoundNine");
	Bad.Company.Bonds.Add(Twice);
	Bad.Company.Bonds.Add(FGloamBond());
	FGloamYoungOne Beast = Grown(TEXT("Dragonet"), TEXT("Fiery"), TEXT("Fiery"));
	Beast.Id = 7;
	Beast.Trust = -40.f;
	Bad.Company.Young = { Beast, Beast, FGloamYoungOne() };
	Bad.Company.YoungAlong = 7;
	Bad.With = EWho::Young;
	Bad.Companions.FindOrAdd(EWho::Young).bKnown = true;
	FGloamJobRun Run;
	Run.Row = TEXT("Sluice");
	Run.Who = TEXT("Corvin");
	Run.Floors = 900;
	Bad.Company.Jobs = { Run, Run, Run, Run, FGloamJobRun() };
	Bad.Company.Offers.SetNum(9);
	Repair(Bad);
	TestEqual(TEXT("One bond each, and the unknown one is kept"), Bad.Company.Bonds.FindByPredicate([](const FGloamBond& Each) { return Each.Who == FName(TEXT("SomebodyOfRoundNine")); }) ? 1 : 0, 1);
	TestTrue(TEXT("Numbers"), FMath::IsFinite(GloamTrust::Bond(Bad, EWho::Isolt).Best) && GloamTrust::Bond(Bad, EWho::Isolt).Wish == 0 && GloamTrust::Bond(Bad, EWho::Isolt).AwayFloors <= GloamTrust::AwayMost);
	TestTrue(TEXT("Animals of a later version stay, but not beside the hero"), Bad.Company.Young.Num() == 2 && Bad.Company.Young[0].Id != Bad.Company.Young[1].Id && Bad.With == EWho::None);
	TestEqual(TEXT("Corvin is at one place"), GloamJobs::AwayNow(Bad), 1);
	TestTrue(TEXT("No pay is lost"), Bad.Company.Jobs.Num() == 4 && Bad.Company.Offers.Num() == 0);
	const int32 Bonds = Bad.Company.Bonds.Num();
	Repair(Bad);
	TestTrue(TEXT("Repair is done after one time"), Bad.Company.Bonds.Num() == Bonds && Bad.Company.Young.Num() == 2 && Bad.Company.Jobs.Num() == 4);
	return true;
}

#endif
