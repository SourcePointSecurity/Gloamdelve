#include "Rules/GloamHire.h"

#include "GloamRules.h"
#include "Rules/GloamStoryCore.h"

// The vows are another part of round six and may be joined later than this one.
#if __has_include("Rules/GloamVows.h")
#include "Rules/GloamVows.h"
#define GLOAM_HIRE_VOWS 1
#else
#define GLOAM_HIRE_VOWS 0
#endif

#define LOCTEXT_NAMESPACE "GloamHire"

namespace GloamHireLocal
{
	using EKind = EGloamFoeKind;
	enum EFrom : int32 { Office, Choir, Hands };

	struct FRow { EKind Kind; const TCHAR* Word; EFrom From; EKind Mate; };
	// The kinds that can kneel (GloamStoryCore, C4), and whom they bring. The word is saved: never rename.
	constexpr FRow Rows[] = {
		{ EKind::ShieldBailiff, TEXT("ShieldBailiff"), Office, EKind::BrassUsher },
		{ EKind::BrassUsher,    TEXT("BrassUsher"),    Office, EKind::ShieldBailiff },
		{ EKind::TideCantor,    TEXT("TideCantor"),    Choir,  EKind::DrownedDiver },
		{ EKind::DrownedDiver,  TEXT("DrownedDiver"),  Choir,  EKind::DrownedDiver },
		{ EKind::WickPriest,    TEXT("WickPriest"),    Choir,  EKind::DrownedDiver },
		{ EKind::HookMan,       TEXT("HookMan"),       Hands,  EKind::LampThief },
		{ EKind::LampThief,     TEXT("LampThief"),     Hands,  EKind::HookMan },
	};
	const FRow* Find(EKind Kind)
	{
		for (const FRow& Each : Rows) { if (Each.Kind == Kind) { return &Each; } }
		return nullptr;
	}

	// What a common foe is at floor one: the middle of the rows of GloamTables that can be met anywhere.
	constexpr float CommonHealth = 62.f;
	constexpr float CommonBlow = 13.f;
}

FName GloamHire::WordOf(EGloamFoeKind Kind)
{
	const GloamHireLocal::FRow* Row = GloamHireLocal::Find(Kind);
	return Row ? FName(Row->Word) : FName();
}

EGloamFoeKind GloamHire::KindOf(FName Word)
{
	for (const GloamHireLocal::FRow& Each : GloamHireLocal::Rows) { if (Word == FName(Each.Word)) { return Each.Kind; } }
	return EGloamFoeKind::Count;
}

EGloamFoeKind GloamHire::WorksAs(EGloamFoeKind Kind) { return Kind == EGloamFoeKind::BombRunner ? EGloamFoeKind::HookMan : Kind; }

EGloamFoeKind GloamHire::MateOf(EGloamFoeKind Kind)
{
	const GloamHireLocal::FRow* Row = GloamHireLocal::Find(WorksAs(Kind));
	return Row ? Row->Mate : EGloamFoeKind::Count;
}

int32 GloamHire::Fee(int32 Floor) { return GloamStoryCore::Worth(FeeAtOne, Floor); }

bool GloamHire::HasRoom(const FGloamHeroSave& Hero) { return Hero.Hire.Here.Num() == 0; }

bool GloamHire::MayWalk(const FGloamHeroSave& Hero)
{
#if GLOAM_HIRE_VOWS
	return !GloamVows::Against(Hero, EGloamVowAct::Friend);
#else
	return true;
#endif
}

bool GloamHire::Take(FGloamHeroSave& Hero, EGloamFoeKind Kind, int32 Floor, int32 Seed, int32 Comes)
{
	const FName First = WordOf(WorksAs(Kind));
	const int32 Costs = Fee(Floor);
	if (First.IsNone() || !HasRoom(Hero) || !MayWalk(Hero) || Hero.Filings < Costs) { return false; }
	Hero.Filings -= Costs;
	const int32 Start = static_cast<int32>(static_cast<uint32>(Seed) % static_cast<uint32>(Names));
	for (int32 Index = 0; Index < FMath::Clamp(Comes, 1, Most); ++Index)
	{
		FGloamHiredHand& One = Hero.Hire.Here.AddDefaulted_GetRef();
		One.Kind = Index == 0 ? First : WordOf(MateOf(Kind));
		One.Called = (Start + Index * 3) % Names;
		One.From = Floor;
		++Hero.Hire.Hired;
	}
	return true;
}

bool GloamHire::Fell(FGloamHeroSave& Hero, int32 Index, FGloamHiredHand* OutWho)
{
	if (!Hero.Hire.Here.IsValidIndex(Index)) { return false; }
	if (OutWho) { *OutWho = Hero.Hire.Here[Index]; }
	Hero.Hire.Here.RemoveAt(Index);
	++Hero.Hire.Lost;
	return true;
}

int32 GloamHire::Part(FGloamHeroSave& Hero)
{
	const int32 Out = Hero.Hire.Here.Num();
	Hero.Hire.Here.Reset();
	return Out;
}

void GloamHire::Repair(FGloamHeroSave& Hero)
{
	FGloamHireSave& All = Hero.Hire;
	All.Here.RemoveAll([](const FGloamHiredHand& Each) { return KindOf(Each.Kind) == EGloamFoeKind::Count; });
	if (All.Here.Num() > Most) { All.Here.SetNum(Most); }
	for (FGloamHiredHand& Each : All.Here)
	{
		Each.Called = FMath::Clamp(Each.Called, 0, Names - 1);
		Each.From = FMath::Max(Each.From, 0);
	}
	All.Hired = FMath::Max(All.Hired, All.Here.Num());
	All.Lost = FMath::Clamp(All.Lost, 0, All.Hired);
}

float GloamHire::HealthShare(EGloamFoeKind Kind, int32 Floor)
{
	const float Own = GloamRules::Foe(Kind).Health * GloamRules::FoeHealthScale(Floor);
	return Own > 0.f ? FMath::Clamp(BlowsToFall * GloamHireLocal::CommonBlow * GloamRules::FoeDamageScale(Floor) / Own, 0.02f, 8.f) : 1.f;
}

float GloamHire::DamageShare(EGloamFoeKind Kind, int32 Floor)
{
	const float Own = GloamRules::Foe(Kind).Damage * GloamRules::FoeDamageScale(Floor);
	return Own > 0.f ? FMath::Clamp(GloamHireLocal::CommonHealth * GloamRules::FoeHealthScale(Floor) / (BlowsToFell * Own), 0.1f, 40.f) : 1.f;
}

// ---------------------------------------------------------------- Words

FText GloamHire::NameOf(const FGloamHiredHand& Who)
{
	static const FText Office[] = {
		LOCTEXT("O0", "Bartle Keyes"), LOCTEXT("O1", "Clerk Imelda Post"), LOCTEXT("O2", "Ned Tally"), LOCTEXT("O3", "Mistress Quill"),
		LOCTEXT("O4", "Osgood Latch"), LOCTEXT("O5", "Third-Class Finch"), LOCTEXT("O6", "Wilma Docket"), LOCTEXT("O7", "Percy Seal") };
	static const FText Choir[] = {
		LOCTEXT("C0", "Brother Shallow"), LOCTEXT("C1", "Sister Halyard"), LOCTEXT("C2", "Amos Low"), LOCTEXT("C3", "Little Refrain"),
		LOCTEXT("C4", "Mother Fathom"), LOCTEXT("C5", "Second Verse"), LOCTEXT("C6", "Tobit Reed"), LOCTEXT("C7", "Old Humming Jo") };
	static const FText Hands[] = {
		LOCTEXT("H0", "Pocket Annie"), LOCTEXT("H1", "Rufus No-Change"), LOCTEXT("H2", "Crowbar Dell"), LOCTEXT("H3", "The Younger Smew"),
		LOCTEXT("H4", "Barnacle Tom"), LOCTEXT("H5", "Lucky Prudence"), LOCTEXT("H6", "Half-Boot Harry"), LOCTEXT("H7", "Mags of the Pier") };
	static_assert(UE_ARRAY_COUNT(Office) == Names && UE_ARRAY_COUNT(Choir) == Names && UE_ARRAY_COUNT(Hands) == Names, "Eight for each power");
	const GloamHireLocal::FRow* Row = GloamHireLocal::Find(KindOf(Who.Kind));
	const int32 Index = FMath::Clamp(Who.Called, 0, Names - 1);
	return !Row || Row->From == GloamHireLocal::Hands ? Hands[Index] : Row->From == GloamHireLocal::Office ? Office[Index] : Choir[Index];
}

FText GloamHire::Greeting(EGloamFoeKind Kind)
{
	switch (Kind)
	{
	case EGloamFoeKind::ShieldBailiff: return LOCTEXT("HiBailiff", "I walk in front. That is what the shield is for.");
	case EGloamFoeKind::BrassUsher:    return LOCTEXT("HiUsher", "Paid until the next great one falls. After that I have a home.");
	case EGloamFoeKind::TideCantor:    return LOCTEXT("HiCantor", "I know a song for those who fell. They will sing it on your side.");
	case EGloamFoeKind::DrownedDiver:  return LOCTEXT("HiDiver", "I am slow. I am also very hard to move.");
	case EGloamFoeKind::WickPriest:    return LOCTEXT("HiPriest", "One flame is like another. Yours pays.");
	case EGloamFoeKind::HookMan:       return LOCTEXT("HiHook", "I bring them closer, you do the rest. Fair?");
	default:                           return LOCTEXT("HiThief", "I shall keep my hands off your lamp. Mostly.");
	}
}

FText GloamHire::Farewell(EGloamFoeKind Kind)
{
	switch (Kind)
	{
	case EGloamFoeKind::ShieldBailiff:
	case EGloamFoeKind::BrassUsher: return LOCTEXT("ByeOffice", "Contract fulfilled. I shall write that I had a cold all week.");
	case EGloamFoeKind::HookMan:
	case EGloamFoeKind::LampThief:  return LOCTEXT("ByeHands", "Paid, alive and out of here. Do ask again.");
	default:                        return LOCTEXT("ByeChoir", "The song ends here. It was a good one.");
	}
}

FText GloamHire::LastWords(EGloamFoeKind Kind)
{
	switch (Kind)
	{
	case EGloamFoeKind::ShieldBailiff:
	case EGloamFoeKind::BrassUsher: return LOCTEXT("LostOffice", "We strike a name off the list, and write yours beside it.");
	case EGloamFoeKind::HookMan:
	case EGloamFoeKind::LampThief:  return LOCTEXT("LostHands", "One chair stays empty tonight. We know who sat beside it.");
	default:                        return LOCTEXT("LostChoir", "We are one voice short. We have heard whose fault it is.");
	}
}

#undef LOCTEXT_NAMESPACE
