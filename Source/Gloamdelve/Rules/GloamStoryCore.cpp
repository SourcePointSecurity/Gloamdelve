#include "GloamStoryCore.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace GloamStoryCore
{
	namespace
	{
		constexpr const char* DoWords[] = {
			"fight", "ambush", "elite", "loot", "chest", "lens", "parts", "tonic", "heal", "xp", "filings", "fine", "gamble", "boon", "shop",
			"show", "open", "hush", "loud", "dark", "wake", "helper", "carry", "power", "person", "trust" };
		static_assert(std::size(DoWords) == static_cast<size_t>(EDo::Count));
		constexpr const char* FormWords[] = { "", "letter", "visitor", "trader", "ambush", "room", "help", "price", "elite", "gift" };
		constexpr const char* NeedWords[] = { "trade", "class", "origin", "habit", "power", "companion" };
		constexpr const char* KindWords[] = { "crossing", "echo", "talk", "rumour" };
		constexpr const char* Rarities[] = { "Plain", "Etched", "Gilded", "Moonlit" };
		constexpr const char* Boons[] = { "Swift", "Sharp", "Hale", "Lucky" };
		constexpr const char* Shown[] = { "secrets", "chests", "hatch", "foes" };

		// "950", "1,284", "12.4K", "50K": like GloamRules::ShortNumber, which this file cannot ask because it knows no engine.
		std::string Sum(int Value)
		{
			const long long Size = Value < 0 ? -static_cast<long long>(Value) : Value;
			const std::string Sign = Value < 0 ? "-" : "";
			if (Size < 1000) { return Sign + std::to_string(Size); }
			if (Size < 10000) { const std::string Low = std::to_string(1000 + Size % 1000); return Sign + std::to_string(Size / 1000) + "," + Low.substr(1); }
			const bool bMillions = Size >= 999500;
			const long long Unit = bMillions ? 1000000 : 1000;
			const long long Tenths = (Size * 10 + Unit / 2) / Unit;
			const std::string Tail = Tenths < 1000 && Tenths % 10 != 0 ? "." + std::to_string(Tenths % 10) : "";
			return Sign + std::to_string(Tail.empty() ? (Size + Unit / 2) / Unit : Tenths / 10) + Tail + (bMillions ? "M" : "K");
		}

		std::string_view Trim(std::string_view Text)
		{
			while (!Text.empty() && (Text.front() == ' ' || Text.front() == '\t')) { Text.remove_prefix(1); }
			while (!Text.empty() && (Text.back() == ' ' || Text.back() == '\t' || Text.back() == '\r')) { Text.remove_suffix(1); }
			return Text;
		}

		// Takes the first word away and gives it back.
		std::string_view Next(std::string_view& Text)
		{
			Text = Trim(Text);
			const size_t End = Text.find(' ');
			const std::string_view Word = Text.substr(0, End);
			Text = End == std::string_view::npos ? std::string_view() : Trim(Text.substr(End));
			return Word;
		}

		std::string_view UpTo(std::string_view& Text, char Mark)
		{
			const size_t End = Text.find(Mark);
			const std::string_view Piece = Trim(Text.substr(0, End));
			Text = End == std::string_view::npos ? std::string_view() : Text.substr(End + 1);
			return Piece;
		}

		bool Number(std::string_view Word, int& Out)
		{
			if (Word.empty() || Word.size() > 7) { return false; }
			int Value = 0;
			const bool bMinus = Word.front() == '-';
			if (bMinus) { Word.remove_prefix(1); }
			if (Word.empty()) { return false; }
			for (const char Each : Word)
			{
				if (Each < '0' || Each > '9') { return false; }
				Value = Value * 10 + (Each - '0');
			}
			Out = bMinus ? -Value : Value;
			return true;
		}

		template <size_t N>
		int IndexOf(const char* const (&List)[N], std::string_view Word)
		{
			for (size_t i = 0; i < N; ++i) { if (Word == List[i]) { return static_cast<int>(i); } }
			return -1;
		}

		// "do" lines. The order of name and number is the one that reads best: fight ShieldBailiff 2, chest 3 Gilded.
		bool ReadDo(std::string_view Text, FDo& Out)
		{
			const int Verb = IndexOf(DoWords, Next(Text));
			if (Verb < 0) { return false; }
			Out.Verb = static_cast<EDo>(Verb);
			Out.Amount = 0;
			switch (Out.Verb)
			{
			case EDo::Fight:
			case EDo::Ambush:
			case EDo::Power:
				Out.Name = Next(Text);
				return !Out.Name.empty() && Number(Next(Text), Out.Amount) && Out.Amount != 0 && Text.empty();
			case EDo::Loot:
			case EDo::Chest:
				if (!Number(Next(Text), Out.Amount) || Out.Amount < 1) { return false; }
				Out.Name = Next(Text);
				return IndexOf(Rarities, Out.Name) >= 0 && Text.empty();
			case EDo::Boon:
				Out.Name = Next(Text);
				return IndexOf(Boons, Out.Name) >= 0 && Text.empty();
			case EDo::Show:
				Out.Name = Next(Text);
				return IndexOf(Shown, Out.Name) >= 0 && Text.empty();
			case EDo::Helper:
			case EDo::Person:
				Out.Name = Next(Text);
				return !Out.Name.empty() && Text.empty();
			case EDo::Elite:                             // the rest is its name
				Out.Name = Text;
				return !Out.Name.empty();
			case EDo::Open:
				return Text.empty();
			case EDo::Heal:
				return Number(Next(Text), Out.Amount) && Out.Amount != 0 && Text.empty();
			default:
				return Number(Next(Text), Out.Amount) && Out.Amount > 0 && Text.empty();
			}
		}

		// "trade Listening 2, filings 80"
		bool ReadNeeds(std::string_view Text, FAnswer& Out)
		{
			while (!Trim(Text).empty())
			{
				std::string_view One = UpTo(Text, ',');
				const std::string_view Word = Next(One);
				int* const Cost = Word == "filings" ? &Out.Filings : Word == "tonic" ? &Out.Tonics : Word == "health" ? &Out.Health : nullptr;
				if (Cost)
				{
					if (!Number(One, *Cost) || *Cost <= 0) { return false; }
					continue;
				}
				const int Kind = IndexOf(NeedWords, Word);
				if (Kind < 0) { return false; }
				FNeed Need;
				Need.Kind = static_cast<ENeed>(Kind);
				if (Need.Kind != ENeed::Companion)
				{
					Need.Name = Next(One);
					if (Need.Name.empty()) { return false; }
					if ((Need.Kind == ENeed::Trade || Need.Kind == ENeed::Power) && !Number(Next(One), Need.Grade)) { return false; }
				}
				if (!One.empty()) { return false; }
				Out.Needs.push_back(std::move(Need));
			}
			return true;
		}

		// "DriverTells 50 HunterKnows 50"
		bool ReadPlant(std::string_view Text, FPlant& Out)
		{
			int All = 0;
			while (!Trim(Text).empty())
			{
				const std::string Id(Next(Text));
				int Chance = 0;
				if (!Number(Next(Text), Chance) || Chance <= 0) { return false; }
				All += Chance;
				Out.Any.emplace_back(Id, Chance);
			}
			return !Out.Any.empty() && All <= 100;
		}

		bool ReadLook(std::string_view Text, bool bBody, FLook& Out)
		{
			Out.Name = Next(Text);
			if (Out.Name.size() < 4) { return false; }
			if (bBody)
			{
				Out.Act = Next(Text);
				return Text.empty() && (Out.Name.rfind("SK_", 0) == 0 || Out.Name.rfind("SM_", 0) == 0);
			}
			if (Text.empty()) { return Out.Name.rfind("SM_", 0) == 0; }
			return Out.Name.rfind("SM_", 0) == 0 && Number(Next(Text), Out.Largest) && Number(Next(Text), Out.Right) && Number(Next(Text), Out.Back) && Text.empty();
		}

		std::string KeyOf(EKind Kind, std::string_view Id)
		{
			std::string Key(1, static_cast<char>('0' + static_cast<int>(Kind)));
			Key.append(Id);
			return Key;
		}

		bool FitsHere(const FStory& Story, std::string_view Land, int Floor, int Waves)
		{
			if (Story.Wave > Waves || Floor < Story.FromFloor) { return false; }
			return Story.Lands.empty() || std::find(Story.Lands.begin(), Story.Lands.end(), Land) != Story.Lands.end();
		}

		std::string Plain(std::string_view Name)           // "ShieldBailiff" becomes "Shield Bailiff"
		{
			std::string Out;
			for (const char Each : Name)
			{
				if (Each >= 'A' && Each <= 'Z' && !Out.empty()) { Out += ' '; }
				Out += Each;
			}
			return Out;
		}
	}

	const char* WordOf(EDo Verb) { return Verb < EDo::Count ? DoWords[static_cast<int>(Verb)] : ""; }
	const char* WordOf(EForm Form) { return FormWords[static_cast<int>(Form)]; }

	int Words(std::string_view Text)
	{
		int Count = 0;
		while (!Next(Text).empty()) { ++Count; }
		return Count;
	}

	int ReadingWords(const FStory& Story)
	{
		int Count = Words(Story.Name) + Words(Story.Why);
		for (const std::string& Line : Story.Says) { Count += Words(Line); }
		int Longest = 0;
		for (const FAnswer& One : Story.Answers)
		{
			Count += Words(One.Text) + Words(One.Hint);
			Longest = std::max(Longest, Words(One.Reply));
		}
		return Count + Longest;
	}

	// ---------------------------------------------------------------- Reading

	void FBook::Read(std::string_view Text, std::string_view FileName, std::vector<std::string>& Out)
	{
		FStory Now;
		bool bOpen = false;
		bool bBad = false;
		int Line = 0;
		const auto Complain = [&](const std::string& What) { Out.push_back(std::string(FileName) + ":" + std::to_string(Line) + ": " + What); bBad = true; };
		const auto Close = [&]
		{
			if (bOpen && !bBad)
			{
				const std::string Key = KeyOf(Now.Kind, Now.Id);
				if (Index.count(Key)) { Out.push_back(std::string(FileName) + ":" + std::to_string(Now.Line) + ": " + Now.Id + " is there twice"); }
				else
				{
					Index[Key] = static_cast<int>(Stories.size());
					Stories.push_back(std::move(Now));
				}
			}
			Now = FStory();
			bOpen = false;
			bBad = false;
		};

		while (!Text.empty())
		{
			++Line;
			const size_t End = Text.find('\n');
			std::string_view Row = Trim(Text.substr(0, End));
			Text = End == std::string_view::npos ? std::string_view() : Text.substr(End + 1);
			if (Row.empty() || Row.front() == '#') { continue; }
			const std::string_view Whole = Row;
			const std::string_view Word = Next(Row);

			// "echo Name" alone begins an echo, "echo Name 50" belongs to an answer.
			const int Kind = IndexOf(KindWords, Word);
			if (Kind >= 0 && !Row.empty() && Row.find(' ') == std::string_view::npos)
			{
				Close();
				bOpen = true;
				Now.Kind = static_cast<EKind>(Kind);
				Now.Id = Row;
				Now.Line = Line;
				if (Now.Kind == EKind::Rumour) { Now.Mood = EMood::Good; }
				continue;
			}
			if (!bOpen) { Complain("stands before the first story: " + std::string(Whole)); continue; }
			if (bBad) { continue; }                    // one complaint for each story is enough

			FAnswer* const Last = Now.Answers.empty() ? nullptr : &Now.Answers.back();
			bool bGood = true;
			if (Word == "name") { Now.Name = Row; }
			else if (Word == "wave") { bGood = Number(Row, Now.Wave); }
			else if (Word == "from") { bGood = Number(Row, Now.FromFloor); }
			else if (Word == "land") { while (!Row.empty()) { Now.Lands.emplace_back(Next(Row)); } }
			else if (Word == "speaker") { Now.Speaker = Row; }
			else if (Word == "say") { Now.Says.emplace_back(Row); }
			else if (Word == "stand") { FLook Look; bGood = ReadLook(Row, true, Look); Now.Bodies.push_back(std::move(Look)); }
			else if (Word == "prop") { FLook Look; bGood = ReadLook(Row, false, Look); Now.Things.push_back(std::move(Look)); }
			else if (Word == "why") { Now.Why = Row; }
			else if (Word == "found") { Now.Found = Row; }
			else if (Word == "put") { Now.Puts = Row; }
			else if (Word == "form") { const int Form = IndexOf(FormWords, Row); bGood = Form > 0; Now.Form = static_cast<EForm>(std::max(Form, 0)); }
			else if (Word == "mood")
			{
				bGood = Row == "good" || Row == "bad" || Row == "mixed";
				Now.Mood = Row == "good" ? EMood::Good : Row == "bad" ? EMood::Bad : EMood::Mixed;
			}
			else if (Word == "when")
			{
				bGood = Number(Next(Row), Now.WhenFrom) && Number(Row, Now.WhenTo) && Now.WhenFrom >= 1 && Now.WhenTo >= Now.WhenFrom && Now.WhenTo <= OldestEcho;
			}
			else if (Word == "answer")
			{
				FAnswer One;
				One.Id = UpTo(Row, '|');
				One.Text = UpTo(Row, '|');
				bGood = ReadNeeds(UpTo(Row, '|'), One) && !One.Id.empty() && !One.Text.empty();
				One.Hint = Trim(Row);
				Now.Answers.push_back(std::move(One));
			}
			else if (Word == "do")
			{
				FDo Do;
				bGood = ReadDo(Row, Do);
				(Last ? Last->Does : Now.Does).push_back(std::move(Do));
			}
			else if (Word == "reply") { bGood = Last != nullptr; if (Last) { Last->Reply = Row; } }
			else if (Word == "echo") { FPlant Plants; bGood = Last && ReadPlant(Row, Plants); if (Last) { Last->Plants.push_back(std::move(Plants)); } }
			else { bGood = false; }
			if (!bGood) { Complain(Now.Id + ": cannot read \"" + std::string(Whole) + "\""); }
		}
		Close();
	}

	void FBook::Check(std::vector<std::string>& Out) const
	{
		for (const FStory& One : Stories)
		{
			const auto Bad = [&](const std::string& What) { Out.push_back(std::string(KindWords[static_cast<int>(One.Kind)]) + " " + One.Id + ": " + What); };
			for (const std::string& Say : One.Says) { if (Words(Say) > 14) { Bad("a line of more than 14 words: " + Say); } }
			int All = 0;
			for (const std::string& Say : One.Says) { All += Words(Say); }
			if (All > 60) { Bad("more than 60 words"); }
			if (One.Says.empty() || One.Says.size() > 4) { Bad("one to four lines"); }
			if (One.Kind == EKind::Crossing)
			{
				if (One.Says.size() < 2) { Bad("two lines at least"); }
				if (One.Answers.size() < 2 || One.Answers.size() > 3) { Bad("two or three answers"); }
				if (std::none_of(One.Answers.begin(), One.Answers.end(), [](const FAnswer& A) { return A.AsksNothing(); })) { Bad("no answer is open to everybody"); }
			}
			if (One.Kind == EKind::Echo)
			{
				if (One.Why.empty()) { Bad("does not say why it comes"); }
				if (One.Form == EForm::None) { Bad("has no form"); }
				if (One.Does.empty() && One.Answers.empty()) { Bad("does nothing"); }
			}
			if (One.Kind == EKind::Rumour && (One.Found.empty() || One.Does.empty() || One.Says[0].find("{where}") == std::string::npos)) { Bad("needs a found line, something to put and {where}"); }
			for (const FAnswer& Answer : One.Answers)
			{
				if (Words(Answer.Text) > 12) { Bad("answer " + Answer.Id + " has more than 12 words"); }
				if (Answer.Reply.empty() || Words(Answer.Reply) > 14) { Bad("answer " + Answer.Id + " needs a reply of at most 14 words"); }
				if (Answer.Plants.size() > 2) { Bad("answer " + Answer.Id + " plants more than two echoes"); }
				for (const FPlant& Group : Answer.Plants)
				{
					for (const auto& Each : Group.Any) { if (!Find(EKind::Echo, Each.first)) { Bad("there is no echo " + Each.first); } }
				}
			}
		}
	}

	const FStory* FBook::Find(EKind Kind, std::string_view Id) const
	{
		const auto At = Index.find(KeyOf(Kind, Id));
		return At == Index.end() ? nullptr : &Stories[At->second];
	}

	std::vector<const FStory*> FBook::All(EKind Kind, std::string_view Starts) const
	{
		std::vector<const FStory*> Out;
		for (const FStory& One : Stories) { if (One.Kind == Kind && One.Id.compare(0, Starts.size(), Starts) == 0) { Out.push_back(&One); } }
		return Out;
	}

	int FBook::Num(EKind Kind) const
	{
		return static_cast<int>(std::count_if(Stories.begin(), Stories.end(), [Kind](const FStory& One) { return One.Kind == Kind; }));
	}

	// ---------------------------------------------------------------- Dice

	uint32_t Hash(std::string_view Text)
	{
		uint32_t Value = 2166136261u;
		for (const char Each : Text) { Value = (Value ^ static_cast<uint8_t>(Each)) * 16777619u; }
		return Value;
	}

	uint32_t Mix(uint32_t Seed, uint32_t A, uint32_t B)
	{
		uint64_t Value = (static_cast<uint64_t>(Seed) << 32) ^ (static_cast<uint64_t>(A) * 0x9E3779B97F4A7C15ull) ^ (static_cast<uint64_t>(B) * 0xC2B2AE3D27D4EB4Full);
		Value = (Value ^ (Value >> 30)) * 0xBF58476D1CE4E5B9ull;
		Value = (Value ^ (Value >> 27)) * 0x94D049BB133111EBull;
		return static_cast<uint32_t>((Value ^ (Value >> 31)) >> 16);
	}

	double Share(uint32_t Seed) { return Mix(Seed, 0x5EED) / 4294967296.0; }
	int Below(uint32_t Seed, int Count) { return Count > 0 ? std::min(static_cast<int>(Share(Seed) * Count), Count - 1) : 0; }

	// ---------------------------------------------------------------- Answers

	int Worth(int Filings, int Floor)
	{
		const double Scaled = Filings * (1.0 + 0.05 * (std::clamp(Floor, 1, 100) - 1));
		return Filings <= 0 ? 0 : std::max(5, static_cast<int>(std::lround(Scaled / 5.0)) * 5);
	}

	std::vector<FOffer> Offers(const FStory& Story, const FWho& Who)
	{
		std::vector<FOffer> Out;
		int BestGrey = -1;
		int BestRank = -1;
		bool bWordsWouldDo = false;                      // the grey one lacks a trade or trust and nothing else
		for (size_t i = 0; i < Story.Answers.size(); ++i)
		{
			const FAnswer& Answer = Story.Answers[i];
			FOffer One;
			One.Answer = static_cast<int>(i);
			One.Filings = Worth(Answer.Filings, Who.Floor);
			One.Tonics = Answer.Tonics;
			One.Health = Answer.Health;
			const auto Say = [&One](const std::string& What) { One.Price += (One.Price.empty() ? "" : ", ") + What; };
			if (One.Filings > 0) { Say(Sum(One.Filings) + " filings"); }
			if (One.Tonics > 0) { Say(One.Tonics == 1 ? std::string("one tonic") : std::to_string(One.Tonics) + " tonics"); }
			if (One.Health > 0) { Say(std::to_string(One.Health) + "% of your health"); }

			int Lacking = 0;
			bool bWords = true;
			int Rank = 0;                                // what can be had soon is worth showing before what can never be had
			const auto Lacks = [&One, &Rank, &Lacking](const std::string& What, int How)
			{
				++Lacking;
				if (One.State == EOpen::Open) { One.State = EOpen::Grey; One.Why = What; Rank = How; }
			};
			for (const FNeed& Need : Answer.Needs)
			{
				const auto Hide = [&One] { One.State = EOpen::Hidden; };
				switch (Need.Kind)
				{
				case ENeed::Trade:
				{
					const auto At = Who.Trades.find(Need.Name);
					if (!Who.bTrades) { Hide(); }
					else if ((At == Who.Trades.end() ? 0 : At->second) < Need.Grade) { Lacks("Needs " + Need.Name + " " + std::to_string(Need.Grade), 3); }
					break;
				}
				case ENeed::Power:
				{
					const auto At = Who.Powers.find(Need.Name);
					if (!Who.bPowers) { Hide(); }
					else if ((At == Who.Powers.end() ? 0 : At->second) < Need.Grade)
					{
						Lacks(std::string("Needs the trust of the ") + (Need.Name == "Office" ? "Brass Office" : Need.Name == "Choir" ? "Low Choir" : "Free Hands"), 2);
					}
					break;
				}
				case ENeed::Habit:
					if (!Who.bHabits) { Hide(); }
					else if (std::find(Who.Habits.begin(), Who.Habits.end(), Need.Name) == Who.Habits.end()) { Lacks("Needs the habit " + Plain(Need.Name), 1); }
					break;
				case ENeed::Origin:
					if (!Who.bOrigins) { Hide(); }
					else if (bWords &= Who.Origin == Need.Name; Who.Origin != Need.Name) { Lacks("Only for a " + Plain(Need.Name), 0); }
					break;
				case ENeed::Class:
					bWords &= Who.Class == Need.Name;
					if (Who.Class != Need.Name) { Lacks("Only for a " + Need.Name, 1); }
					break;
				case ENeed::Companion:
					bWords &= Who.bCompanion;
					if (!Who.bCompanion) { Lacks("Needs somebody at your side", 3); }
					break;
				}
				if (One.State == EOpen::Hidden) { break; }
			}
			if (One.State != EOpen::Hidden)
			{
				const bool bPays = Who.Filings >= One.Filings && Who.Tonics >= One.Tonics && (One.Health <= 0 || Who.Health * 100.f > One.Health + 5.f);
				bWords &= bPays;
				if (Who.Filings < One.Filings) { Lacks("You have " + Sum(Who.Filings) + " filings", 4); }
				if (Who.Tonics < One.Tonics) { Lacks("You have no tonic left", 4); }
				if (One.Health > 0 && Who.Health * 100.f <= One.Health + 5.f) { Lacks("You are too weak for that", 4); }
			}
			if (One.State == EOpen::Grey)
			{
				if (Rank > BestRank)
				{
					if (BestGrey >= 0) { Out[BestGrey].State = EOpen::Hidden; }
					BestGrey = static_cast<int>(Out.size());
					BestRank = Rank;
					bWordsWouldDo = bWords && Lacking == 1;
				}
				else { One.State = EOpen::Hidden; }
			}
			Out.push_back(std::move(One));
		}
		// Who listens well finds the words for one answer that his trades or his name would not open.
		if (Who.bFindsWords && BestGrey >= 0 && bWordsWouldDo)
		{
			Out[BestGrey].State = EOpen::Open;
			Out[BestGrey].Why.clear();
		}
		return Out;
	}

	// ---------------------------------------------------------------- Crossings

	bool IsBossDepth(int Floor) { return Floor > 0 && Floor % FloorsOfDescent == 0; }

	bool IsCrossingStep(uint32_t HeroSeed, int Walk)
	{
		if (Walk < 1) { return false; }
		constexpr int Normal = FloorsOfDescent - 1;
		const uint32_t Seed = Mix(HeroSeed, 0xC055, static_cast<uint32_t>((Walk - 1) / Normal));
		const int First = Below(Seed, Normal);
		const int Second = (First + 1 + Below(Mix(Seed, 1), Normal - 1)) % Normal;
		const int Here = (Walk - 1) % Normal;
		return Here == First || Here == Second;
	}

	const FStory* PickCrossing(const FBook& Book, const std::vector<std::string>& Pile, uint32_t Seed, std::string_view Land, int Floor, int Waves)
	{
		std::vector<const FStory*> Fits;
		int All = 0;
		for (const FStory* One : Book.All(EKind::Crossing))
		{
			All += One->Wave <= Waves;
			if (FitsHere(*One, Land, Floor, Waves)) { Fits.push_back(One); }
		}
		if (Fits.empty()) { return nullptr; }
		const auto Place = [&Pile](const FStory* One)      // -1: never met on this computer
		{
			const auto At = std::find(Pile.begin(), Pile.end(), One->Id);
			return At == Pile.end() ? -1 : static_cast<int>(At - Pile.begin());
		};
		std::vector<const FStory*> New;
		for (const FStory* One : Fits) { if (Place(One) < 0) { New.push_back(One); } }
		if (!New.empty()) { return New[Below(Seed, static_cast<int>(New.size()))]; }

		// All have been met: one of those that lie deepest, never one of the last two thirds.
		std::sort(Fits.begin(), Fits.end(), [&Place](const FStory* A, const FStory* B) { return Place(A) < Place(B); });
		const int Free = static_cast<int>(Pile.size()) - (2 * All + 2) / 3;
		int Open = 1;                                      // the oldest that fits, even when nothing else is allowed
		while (Open < static_cast<int>(Fits.size()) && Place(Fits[Open]) < Free) { ++Open; }
		return Fits[Below(Seed, Open)];
	}

	void MovePile(std::vector<std::string>& Pile, const std::string& Id)
	{
		Pile.erase(std::remove(Pile.begin(), Pile.end(), Id), Pile.end());
		Pile.push_back(Id);
	}

	// ---------------------------------------------------------------- Echoes

	std::vector<std::string> Chosen(const FAnswer& Answer, uint32_t Seed)
	{
		std::vector<std::string> Out;
		for (size_t Group = 0; Group < Answer.Plants.size(); ++Group)
		{
			int Die = Below(Mix(Seed, 0xEC40, static_cast<uint32_t>(Group)), 100);
			for (const auto& Each : Answer.Plants[Group].Any)
			{
				if (Die < Each.second) { Out.push_back(Each.first); break; }
				Die -= Each.second;
			}
		}
		return Out;
	}

	bool Plant(const FBook& Book, std::vector<FWaiting>& Waiting, const std::string& Echo, const std::string& From, int Step, int Floor, uint32_t Seed)
	{
		const FStory* Row = Book.Find(EKind::Echo, Echo);
		if (!Row || static_cast<int>(Waiting.size()) >= MostWaiting) { return false; }
		for (const FWaiting& One : Waiting) { if (One.Echo == Echo) { return false; } }       // the same story twice at once is one too many
		const auto IsFree = [&](int Later)
		{
			if (IsBossDepth(Floor + Later)) { return false; }
			return std::none_of(Waiting.begin(), Waiting.end(), [&](const FWaiting& One) { return One.Due == Step + Later; });
		};
		std::vector<int> Slots;
		for (int Later = Row->WhenFrom; Later <= std::min(Row->WhenTo, OldestEcho); ++Later) { if (IsFree(Later)) { Slots.push_back(Later); } }
		for (int Later = 1; Slots.empty() && Later <= OldestEcho; ++Later) { if (IsFree(Later)) { Slots.push_back(Later); } }
		FWaiting One;
		One.Echo = Echo;
		One.From = From;
		One.Planted = Step;
		One.Due = Step + (Slots.empty() ? OldestEcho : Slots[Below(Seed, static_cast<int>(Slots.size()))]);
		Waiting.push_back(std::move(One));
		return true;
	}

	int Arriving(const std::vector<FWaiting>& Waiting, int Step, int Floor)
	{
		if (IsBossDepth(Floor)) { return -1; }
		int Best = -1;
		for (int i = 0; i < static_cast<int>(Waiting.size()); ++i)
		{
			if (Waiting[i].Due <= Step && (Best < 0 || Waiting[i].Due < Waiting[Best].Due)) { Best = i; }
		}
		return Best;
	}

	// ---------------------------------------------------------------- Those who kneel

	const char* WordOf(EKneel Answer)
	{
		switch (Answer)
		{
		case EKneel::LetGo: return "LetGo";
		case EKneel::Ask:   return "Ask";
		case EKneel::Take:  return "Take";
		case EKneel::Come:  return "Come";
		default:            return "";
		}
	}

	bool MayKneel(uint32_t FloorSeed, int Pack) { return Pack > 0 && Share(Mix(FloorSeed, 0x4EE1, static_cast<uint32_t>(Pack))) < KneelChance; }

	FStory KneelTalk(const FBook& Book, std::string_view Foe, uint32_t Seed, bool bCome)
	{
		FStory Out;
		std::vector<const FStory*> Fits;
		for (const FStory* One : Book.All(EKind::Talk, "Kneel"))
		{
			const std::string_view Tail = std::string_view(One->Id).substr(5);
			const bool bOwn = Foe.find(Tail) != std::string_view::npos;
			if (bOwn || Tail.compare(0, 3, "Any") == 0) { Fits.push_back(One); }
			if (bOwn) { Fits.push_back(One); Fits.push_back(One); }         // its own words come more often
		}
		if (!Fits.empty()) { Out = *Fits[Below(Seed, static_cast<int>(Fits.size()))]; }
		else
		{
			Out.Id = "Kneel";
			Out.Says = { "The weapon falls. The hands go up." };
		}
		Out.Kind = EKind::Talk;
		Out.Answers.clear();
		const auto Add = [&Out](EKneel What, const char* Text, const char* Hint, const char* Reply)
		{
			FAnswer One;
			One.Id = WordOf(What);
			One.Text = Text;
			One.Hint = Hint;
			One.Reply = Reply;
			Out.Answers.push_back(std::move(One));
		};
		Add(EKneel::LetGo, "Let them go", "Their people hear of it. May come back", "They run without turning round. You hear them on the stairs.");
		Add(EKneel::Ask, "Ask what they know", "A secret, or an ambush, on your map", "They talk fast, and point with both hands.");
		Add(EKneel::Take, "Take what they carry, then let them go", "One item. Their people hear of that too", "They hold it out before you have finished asking.");
		if (bCome) { Add(EKneel::Come, "Offer them work at your side", "They come with you", "They look at the weapon, and pick it up by the other end."); }
		return Out;
	}

	bool AskTellsSecret(uint32_t Seed) { return Share(Mix(Seed, 0xA5C)) < 0.6; }

	std::string KneelEcho(EKneel Answer, uint32_t Seed)
	{
		const int Die = Below(Mix(Seed, 0x4EEC), 100);
		if (Answer == EKneel::LetGo) { return Die < 18 ? "SparedReturns" : Die < 30 ? "SparedLetter" : Die < 48 ? "SparedFriends" : ""; }
		if (Answer == EKneel::Take) { return Die < 40 ? "RobbedComesBack" : ""; }
		return "";
	}

	// ---------------------------------------------------------------- Debts

	std::vector<int> Loans(int Floor)
	{
		std::vector<int> Out;
		const int Most = std::clamp(LeastLoan + (std::max(Floor, 1) - 1) * 45, LeastLoan, MostLoan);
		for (const int One : { 200, 400, 700, 1000, 1500, 2000 }) { if (One <= Most) { Out.push_back(One); } }
		while (Out.size() > 3) { Out.erase(Out.begin()); }                   // three choices, the largest of those that fit
		return Out;
	}

	int Owed(int Borrowed) { return Borrowed <= 0 ? 0 : (Borrowed * (100 + DebtOnTop) + 99) / 100; }

	EDebt DebtNow(int Owing, int Due, int WorkUntil, int Step)
	{
		if (Owing <= 0) { return EDebt::None; }
		if (WorkUntil >= Step && WorkUntil > 0) { return EDebt::Working; }
		return Step > Due ? EDebt::Late : EDebt::Open;
	}

	EWork WorkFor(uint32_t Seed) { return static_cast<EWork>(Below(Mix(Seed, 0x3042), static_cast<int>(EWork::Count))); }

	int WorkCount(EWork Work, int Owing)
	{
		const int More = std::clamp(Owing / 800, 0, 3);
		switch (Work)
		{
		case EWork::Foes:   return 40 + 10 * More;
		case EWork::Elites: return 2 + (More + 1) / 2;
		default:            return 3 + More;
		}
	}

	const char* WordOf(EWork Work)
	{
		switch (Work)
		{
		case EWork::Foes:   return "foes to fell";
		case EWork::Elites: return "elites to fell";
		default:            return "chests to open";
		}
	}

	// ---------------------------------------------------------------- Rumours

	std::vector<FHeard> Hear(const FBook& Book, uint32_t Seed, int Roads, const std::vector<std::string>& Lately)
	{
		std::vector<FHeard> Out;
		std::vector<const FStory*> Left;
		for (const FStory* One : Book.All(EKind::Rumour)) { if (std::find(Lately.begin(), Lately.end(), One->Id) == Lately.end()) { Left.push_back(One); } }
		if (Roads < 1) { return Out; }
		const int Turn = Below(Mix(Seed, 7), Roads);
		std::string Puts;                                 // three of one kind would be a dull evening
		for (int i = 0; i < RumoursHeard && !Left.empty(); ++i)
		{
			int Pick = Below(Mix(Seed, 100, static_cast<uint32_t>(i)), static_cast<int>(Left.size()));
			for (int Try = 0; Try < 6 && Left[Pick]->Puts == Puts; ++Try) { Pick = (Pick + 1 + Try * 3) % static_cast<int>(Left.size()); }
			Puts = Left[Pick]->Puts;
			FHeard One;
			One.Id = Left[Pick]->Id;
			One.Road = (Turn + i) % Roads;
			One.Floor = Below(Mix(Seed, 200, static_cast<uint32_t>(i)), FloorsOfDescent - 1);
			Out.push_back(std::move(One));
			Left.erase(Left.begin() + Pick);
		}
		if (Out.size() == static_cast<size_t>(RumoursHeard)) { Out[Below(Mix(Seed, 300), RumoursHeard)].bTrue = false; }
		return Out;
	}

	std::string Filled(std::string Text, std::string_view Where)
	{
		constexpr std::string_view Mark = "{where}";
		for (size_t At = Text.find(Mark); At != std::string::npos; At = Text.find(Mark, At + Where.size())) { Text.replace(At, Mark.size(), Where); }
		return Text;
	}
}
