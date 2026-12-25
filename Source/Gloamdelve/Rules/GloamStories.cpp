#include "Rules/GloamStories.h"

#include "Gloamdelve.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

// The other parts of round six. Each stands in the game or does not; nothing here has to be changed when one of them comes.
#if __has_include("Rules/GloamLife.h")
#include "Rules/GloamLife.h"
#endif
#if __has_include("Rules/GloamTrades.h")
#include "Rules/GloamTrades.h"
#endif
#if __has_include("Rules/GloamStanding.h")
#include "Rules/GloamStanding.h"
#endif
#if __has_include("Rules/GloamHome.h")
#include "Rules/GloamHome.h"
#endif
#if __has_include("Rules/GloamTrust.h")
#include "Rules/GloamTrust.h"
#endif
#if __has_include("Rules/GloamForge.h")
#include "Rules/GloamForge.h"
#endif

namespace GloamStoriesLocal
{
#include "Rules/GloamStoryTexts.inl"

	struct FShelf
	{
		GloamStoryCore::FBook Book;
		TArray<FString> Complaints;
		bool bRead = false;
	};
	FShelf& Shelf()
	{
		static FShelf One;
		return One;
	}

	void BuiltIn(GloamStoryCore::FBook& Book, std::vector<std::string>& Out)
	{
		// The pieces are one text that was cut because the compiler takes no longer strings.
		std::string All;
		for (const char* const Piece : StoryPieces) { All += Piece; }
		Book.Read(All, "built in", Out);
	}

	void Fill(FShelf& Shelf)
	{
		using namespace GloamStoryCore;
		Shelf.bRead = true;
		Shelf.Book.Reset();
		Shelf.Complaints.Reset();
		std::vector<std::string> Said;

		const FString Folder = FPaths::ProjectContentDir() / TEXT("Stories");
		TArray<FString> Files;
		IFileManager::Get().FindFiles(Files, *Folder, TEXT("txt"));
		Files.Sort();                                   // the same order on every computer
		for (const FString& File : Files)
		{
			TArray<uint8> Bytes;
			if (File == TEXT("ids.txt") || !FFileHelper::LoadFileToArray(Bytes, *(Folder / File), FILEREAD_Silent)) { continue; }
			Shelf.Book.Read(std::string_view(reinterpret_cast<const char*>(Bytes.GetData()), static_cast<size_t>(Bytes.Num())), TCHAR_TO_UTF8(*File), Said);
		}
		if (Shelf.Book.Num(EKind::Crossing) == 0 || Shelf.Book.Num(EKind::Echo) == 0 || Shelf.Book.Num(EKind::Talk) == 0)
		{
			UE_LOG(LogGloam, Log, TEXT("Stories: none in %s, so the copy inside the program is used"), *Folder);
			Shelf.Book.Reset();
			BuiltIn(Shelf.Book, Said);
		}
		Shelf.Book.Check(Said);
		for (const std::string& One : Said) { Shelf.Complaints.Add(UTF8_TO_TCHAR(One.c_str())); }
		for (const FString& One : Shelf.Complaints) { UE_LOG(LogGloam, Warning, TEXT("Stories: %s"), *One); }
		UE_LOG(LogGloam, Log, TEXT("Stories: %d crossings, %d echoes, %d rumors"), Shelf.Book.Num(EKind::Crossing), Shelf.Book.Num(EKind::Echo), Shelf.Book.Num(EKind::Rumour));
	}

	// The questions to the other parts, one function for each. Templates only because the hero comes as const and as his own.
	template <typename TSave>
	void AskLife(const TSave& Hero, GloamStoryCore::FWho& Out)
	{
		Out.bOrigins = true;
		Out.bHabits = true;
		Out.Origin = GloamStories::Std(Hero.Life.Origin);
		for (const auto& One : Hero.Life.Habits) { if (!One.Habit.IsNone()) { Out.Habits.push_back(GloamStories::Std(One.Habit)); } }
	}

	template <typename TSave>
	int32 TradeIn(const TSave& Hero, FName Trade)
	{
		return GloamTrades::GradeOf(Hero.Trades, Trade);
	}

	template <typename TSave>
	bool LearnIn(TSave& Hero, FName Trade, int32 Points)
	{
		GloamTrades::Learn(Hero.Trades, Trade, Points); return true;
	}

	const FName PowerWord(const std::string& Power)
	{
		return Power == "Office" ? FName(TEXT("BrassOffice")) : Power == "Choir" ? FName(TEXT("LowChoir")) : Power == "Hands" ? FName(TEXT("FreeHands")) : NAME_None;
	}

	template <typename TSave>
	bool HasPowers(const TSave& Hero)
	{
		return true;
	}

	template <typename TSave>
	int32 StandingIn(const TSave& Hero, FName Word)
	{
		const auto Power = GloamStanding::FromId(Word);
		return Power == GloamStanding::EPower::Count ? 0 : GloamStanding::Get(Hero, Power);
	}

	template <typename TSave>
	bool MoveIn(TSave& Hero, FName Word, int32 By)
	{
		const auto Power = GloamStanding::FromId(Word);
		if (Power == GloamStanding::EPower::Count) { return false; }
		GloamStanding::Change(Hero, Power, By);
		return true;
	}

	template <typename TSave>
	bool MeetIn(TSave& Hero, FName Person)
	{
		return GloamHome::MayMeet(Hero, Person) && GloamHome::Meet(Hero, Person);
	}

	template <typename TSave>
	int32 SarkIn(const TSave& Hero)
	{
		return FMath::Max(0, GloamHome::MoreDebts(Hero));
	}

	template <typename TSave>
	bool TrustIn(TSave& Hero, int32 By)
	{
		float Spent = 0.f;                          // a choice is none of the small things of a floor, and there are two in a descent
		GloamTrust::Move(Hero, Hero.With, static_cast<float>(By), Spent);
		return true;
	}

	template <typename TSave>
	bool PieceIn(TSave& Hero, bool bSpared, int32 ItemLevel, int32 Roll, FGloamItem& Out)
	{
		const EGloamStoryWay Way = bSpared ? EGloamStoryWay::Spared : EGloamStoryWay::Debt;
		if (!GloamForge::IsOpen(Hero, Way)) { return false; }
		Out = GloamForge::Offer(Hero, Way, ItemLevel, Roll);
		return Out.IsValid();
	}

	template <typename TSave>
	FName OriginIn(const TSave& Hero)
	{
		return Hero.Life.Origin;
	}
}

// ---------------------------------------------------------------- The book

const GloamStoryCore::FBook& GloamStories::Book()
{
	GloamStoriesLocal::FShelf& Shelf = GloamStoriesLocal::Shelf();
	if (!Shelf.bRead) { GloamStoriesLocal::Fill(Shelf); }
	return Shelf.Book;
}

void GloamStories::ReadAgain() { GloamStoriesLocal::Fill(GloamStoriesLocal::Shelf()); }
const TArray<FString>& GloamStories::Complaints() { Book(); return GloamStoriesLocal::Shelf().Complaints; }

// ---------------------------------------------------------------- Words

std::string GloamStories::Std(FName Word) { return Word.IsNone() ? std::string() : Std(Word.ToString()); }
std::string GloamStories::Std(const FString& Words) { return std::string(TCHAR_TO_UTF8(*Words)); }
FName GloamStories::Name(const std::string& Words) { return Words.empty() ? NAME_None : FName(UTF8_TO_TCHAR(Words.c_str())); }
FString GloamStories::Text(const std::string& Words) { return FString(UTF8_TO_TCHAR(Words.c_str())); }

const char* GloamStories::LandOf(EGloamBiome Biome)
{
	switch (Biome)
	{
	case EGloamBiome::DrownedHalls: return "DrownedHalls";
	case EGloamBiome::KelpGardens:  return "KelpGardens";
	case EGloamBiome::BoilerDeeps:  return "BoilerDeeps";
	case EGloamBiome::GlassReef:    return "GlassReef";
	case EGloamBiome::StarVault:    return "StarVault";
	case EGloamBiome::InkArchive:   return "InkArchive";
	case EGloamBiome::FrostedPumps: return "FrostedPumps";
	case EGloamBiome::Town:         return "Town";
	case EGloamBiome::Maw:          return "Maw";
	default:                        return "";           // a region of a later round: only what fits everywhere
	}
}

bool GloamStories::KindOf(const std::string& Word, EGloamFoeKind& Out)
{
	const int64 Value = StaticEnum<EGloamFoeKind>()->GetValueByNameString(Text(Word));
	if (Value < 0 || Value >= static_cast<int64>(EGloamFoeKind::Count)) { return false; }
	Out = static_cast<EGloamFoeKind>(Value);
	return true;
}

// ---------------------------------------------------------------- Who asks

GloamStoryCore::FWho GloamStories::WhoIs(const FGloamHeroSave& Hero, int32 Floor, float Health, int32 Tonics)
{
	using namespace GloamStoriesLocal;
	GloamStoryCore::FWho Who;
	Who.Class = Std(StaticEnum<EGloamHeroClass>()->GetNameStringByValue(static_cast<int64>(Hero.HeroClass)));
	Who.Floor = Floor;
	Who.Health = Health;
	Who.Tonics = Tonics;
	Who.Filings = Hero.Filings;
	Who.bCompanion = Hero.With != EGloamCompanion::None;
	AskLife(Hero, Who);
	for (const TCHAR* const Trade : { TEXT("Locks"), TEXT("Salvaging"), TEXT("Fieldcraft"), TEXT("Listening"), TEXT("Bargaining"), TEXT("Wayfinding") })
	{
		const int32 Grade = TradeIn(Hero, FName(Trade));
		if (Grade < 0) { break; }
		Who.bTrades = true;
		Who.Trades.emplace(Std(FString(Trade)), Grade);
	}
	Who.bFindsWords = TradeIn(Hero, TEXT("Listening")) >= 3;                    // the same grade as GloamTrades::MoreAnswers
	Who.bPowers = HasPowers(Hero);
	for (const char* const Power : { "Office", "Choir", "Hands" }) { Who.Powers.emplace(Power, StandingOf(Hero, Power)); }
	return Who;
}

int32 GloamStories::StandingOf(const FGloamHeroSave& Hero, const std::string& Power) { return GloamStoriesLocal::StandingIn(Hero, GloamStoriesLocal::PowerWord(Power)); }
bool GloamStories::MovePower(FGloamHeroSave& Hero, const std::string& Power, int32 By) { return By != 0 && GloamStoriesLocal::MoveIn(Hero, GloamStoriesLocal::PowerWord(Power), By); }
bool GloamStories::MeetPerson(FGloamHeroSave& Hero, const std::string& Person) { return GloamStoriesLocal::MeetIn(Hero, Name(Person)); }
bool GloamStories::MoveTrust(FGloamHeroSave& Hero, int32 By) { return By != 0 && Hero.With != EGloamCompanion::None && GloamStoriesLocal::TrustIn(Hero, By); }
int32 GloamStories::TradeOf(const FGloamHeroSave& Hero, const TCHAR* Trade) { return FMath::Max(0, GloamStoriesLocal::TradeIn(Hero, FName(Trade))); }
void GloamStories::Teach(FGloamHeroSave& Hero, const TCHAR* Trade, int32 Points) { GloamStoriesLocal::LearnIn(Hero, FName(Trade), Points); }
int32 GloamStories::DebtsAllowed(const FGloamHeroSave& Hero) { return 1 + GloamStoriesLocal::SarkIn(Hero); }
bool GloamStories::StoryPiece(FGloamHeroSave& Hero, bool bSpared, int32 ItemLevel, uint32 Seed, FGloamItem& Out)
{
	return GloamStoriesLocal::PieceIn(Hero, bSpared, ItemLevel, static_cast<int32>(Seed & 0x7FFFFFFFu), Out);
}

bool GloamStories::IsDebtor(const FGloamHeroSave& Hero) { return GloamStoriesLocal::OriginIn(Hero) == FName(TEXT("Debtor")); }

FName GloamStories::OriginEcho(const FGloamHeroSave& Hero)
{
#if __has_include("Rules/GloamLife.h")
	const FName Origin = GloamStoriesLocal::OriginIn(Hero);
	const FName Echo = Origin.IsNone() ? NAME_None : GloamLife::EchoOf(Origin);
	return Book().Find(GloamStoryCore::EKind::Echo, Std(Echo)) ? Echo : NAME_None;       // the debtor's is his debt, and no story here
#else
	return NAME_None;
#endif
}

bool GloamStories::MayHire(const FGloamHeroSave& Hero, const std::string& Power)
{
	constexpr int32 GradeAsked = 2;
	constexpr int32 TrustAsked = 60;
	const FHire& How = Hire();
	if (!How.Take || !How.HasRoom || !How.HasRoom(Hero)) { return false; }
	return TradeOf(Hero, TEXT("Bargaining")) >= GradeAsked || StandingOf(Hero, Power) >= TrustAsked;
}

GloamStories::FHire& GloamStories::Hire()
{
	static FHire One;
	return One;
}
