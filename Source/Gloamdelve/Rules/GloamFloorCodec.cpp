// See GloamFloorCodec.h. No Unreal in here: this file is also compiled alone by Ahead/Core/FloorSave/build.cmd.
#include "Rules/GloamFloorCodec.h"

#include <cmath>
#include <cstring>

namespace GloamFloorCodec
{
	namespace Inner
	{
		constexpr uint32_t NumBuckets = 512;               // a power of two
		constexpr uint32_t HeadBytes = 4 + 16 + 4 * 4 + 4 + 4 + 1 + 1 + 8;
		constexpr uint32_t TriesAt = 4 + 16 + 4 * 4 + 4 + 4 + 1;                        // inside the head

		struct FSumTable
		{
			uint32_t Of[256];
			FSumTable()
			{
				for (uint32_t Index = 0; Index < 256; ++Index)
				{
					uint32_t Value = Index;
					for (int Bit = 0; Bit < 8; ++Bit) { Value = (Value & 1) ? 0xEDB88320u ^ (Value >> 1) : Value >> 1; }
					Of[Index] = Value;
				}
			}
		};

		void Put16(std::vector<uint8_t>& Out, uint32_t Value)
		{
			Out.push_back(static_cast<uint8_t>(Value));
			Out.push_back(static_cast<uint8_t>(Value >> 8));
		}

		void Put32(std::vector<uint8_t>& Out, uint32_t Value)
		{
			for (int Part = 0; Part < 4; ++Part) { Out.push_back(static_cast<uint8_t>(Value >> (Part * 8))); }
		}

		void Put64(std::vector<uint8_t>& Out, uint64_t Value)
		{
			for (int Part = 0; Part < 8; ++Part) { Out.push_back(static_cast<uint8_t>(Value >> (Part * 8))); }
		}

		// Seven bits to a byte: small numbers are short.
		void PutLong(std::vector<uint8_t>& Out, uint64_t Value)
		{
			while (Value >= 0x80)
			{
				Out.push_back(static_cast<uint8_t>(Value | 0x80));
				Value >>= 7;
			}
			Out.push_back(static_cast<uint8_t>(Value));
		}

		void PutReal(std::vector<uint8_t>& Out, float Value)
		{
			uint32_t Bits = 0;
			std::memcpy(&Bits, &Value, 4);
			Put32(Out, Bits);
		}

		void Set32(uint8_t* At, uint32_t Value)
		{
			for (int Part = 0; Part < 4; ++Part) { At[Part] = static_cast<uint8_t>(Value >> (Part * 8)); }
		}

		uint32_t Get32(const uint8_t* At)
		{
			return uint32_t(At[0]) | uint32_t(At[1]) << 8 | uint32_t(At[2]) << 16 | uint32_t(At[3]) << 24;
		}

		uint32_t Get16(const uint8_t* At) { return uint32_t(At[0]) | uint32_t(At[1]) << 8; }

		// Reads and never goes past the end. After the first miss everything gives 0 and bGood stays false.
		struct FCursor
		{
			const uint8_t* Bytes;
			size_t Count;
			size_t At = 0;
			bool bGood = true;

			bool Can(size_t Need)
			{
				bGood = bGood && Need <= Count - At;
				return bGood;
			}
			uint8_t Byte() { return Can(1) ? Bytes[At++] : 0; }
			uint32_t Four()
			{
				if (!Can(4)) { return 0; }
				At += 4;
				return Get32(Bytes + At - 4);
			}
			uint64_t Eight()
			{
				const uint64_t Low = Four();
				return Low | uint64_t(Four()) << 32;
			}
			float Real()
			{
				const uint32_t Bits = Four();
				float Value = 0.f;
				std::memcpy(&Value, &Bits, 4);
				return Value;
			}
			uint64_t Long()
			{
				uint64_t Value = 0;
				for (int Shift = 0; Shift < 64; Shift += 7)
				{
					const uint8_t One = Byte();
					if (!bGood) { return 0; }
					Value |= uint64_t(One & 0x7F) << Shift;
					if (!(One & 0x80)) { return Value; }
				}
				bGood = false;                             // longer than any number can be
				return 0;
			}
			uint32_t Small(uint32_t Most)                  // a count or an index
			{
				const uint64_t Value = Long();
				if (Value > Most) { bGood = false; }
				return bGood ? static_cast<uint32_t>(Value) : 0;
			}
		};

		EFound Check(const uint8_t* Piece, size_t Count)
		{
			if (!Piece || Count < FrontSize || Get32(Piece) != FrontMark) { return EFound::None; }
			if (Get16(Piece + 6) > Version) { return EFound::TooNew; }
			if (Count < FrontSize + EndSize || Count > MostBytes) { return EFound::Damaged; }
			const uint32_t Long = Get32(Piece + 8);
			if (Long != Count - FrontSize - EndSize) { return EFound::Damaged; }
			const uint8_t* End = Piece + Count - EndSize;
			if (Get32(End) != Count || Get32(End + 4) != EndMark) { return EFound::Damaged; }
			return CheckSum(Piece + FrontSize, Long) == Get32(Piece + 12) ? EFound::Good : EFound::Damaged;
		}

		// The head carries its own size, so a later game may add to it.
		bool ReadHead(FCursor& From, FHead& Out)
		{
			const uint32_t Long = From.Small(4096);
			if (!From.bGood || Long < HeadBytes || !From.Can(Long)) { return false; }
			const size_t Next = From.At + Long;
			Out.World = From.Four();
			for (uint8_t& One : Out.Hero) { One = From.Byte(); }
			Out.HeroSeed = static_cast<int32_t>(From.Four());
			Out.Floor = static_cast<int32_t>(From.Four());
			Out.Visit = static_cast<int32_t>(From.Four());
			Out.Seed = static_cast<int32_t>(From.Four());
			Out.Plan = From.Four();
			Out.Furniture = From.Four();
			Out.Seen = From.Byte();
			Out.Tries = From.Byte();
			Out.Taken = static_cast<int64_t>(From.Eight());
			From.At = Next;
			if (Out.Seen > 100) { Out.Seen = 100; }
			return From.bGood;
		}

		uint64_t Fold(int64_t Value) { return (static_cast<uint64_t>(Value) << 1) ^ static_cast<uint64_t>(Value >> 63); }
		int64_t Unfold(uint64_t Value) { return static_cast<int64_t>(Value >> 1) ^ -static_cast<int64_t>(Value & 1); }
	}

	uint32_t CheckSum(const uint8_t* Bytes, size_t Count)
	{
		static const Inner::FSumTable Table;
		uint32_t Value = 0xFFFFFFFFu;
		for (size_t Index = 0; Index < Count; ++Index) { Value = Table.Of[(Value ^ Bytes[Index]) & 0xFF] ^ (Value >> 8); }
		return ~Value;
	}

	// ------------------------------------------------------------ Writing

	void FWriter::Reset()
	{
		Lists.clear();
		Values.clear();
		Names.clear();
		Buckets.assign(Inner::NumBuckets, 0);
		CountAt = 0;
		NumLists = RowsHere = RowsAll = ValuesAll = ValuesHere = 0;
		bList = bRow = bBroken = false;
	}

	uint32_t FWriter::IndexOf(const char* Text)
	{
		if (Buckets.empty()) { Buckets.assign(Inner::NumBuckets, 0); }
		uint32_t Hash = 2166136261u;
		for (const char* At = Text; *At; ++At) { Hash = (Hash ^ static_cast<uint8_t>(*At)) * 16777619u; }
		uint32_t& Bucket = Buckets[Hash & (Inner::NumBuckets - 1)];
		for (uint32_t At = Bucket; At != 0; At = Names[At - 1].Next)
		{
			if (Names[At - 1].Text == Text) { return At - 1; }
		}
		if (Names.size() >= MostNames) { bBroken = true; return 0; }
		Names.push_back({ Text, Bucket });
		Bucket = static_cast<uint32_t>(Names.size());
		return Bucket - 1;
	}

	void FWriter::CloseRow()
	{
		if (!bRow) { return; }
		bRow = false;
		Inner::PutLong(Lists, ValuesHere);
		Lists.insert(Lists.end(), Values.begin(), Values.end());
		Values.clear();
		ValuesHere = 0;
	}

	void FWriter::CloseList()
	{
		CloseRow();
		if (!bList) { return; }
		bList = false;
		Inner::Set32(Lists.data() + CountAt, RowsHere);
		Inner::Set32(Lists.data() + CountAt + 4, static_cast<uint32_t>(Lists.size() - CountAt - 8));
		RowsHere = 0;
	}

	void FWriter::List(const char* Name)
	{
		CloseList();
		bBroken |= ++NumLists > MostLists;
		Inner::PutLong(Lists, IndexOf(Name));
		CountAt = Lists.size();
		Inner::Put64(Lists, 0);                            // the count of rows and the length are filled in when it closes
		bList = true;
	}

	void FWriter::Row()
	{
		CloseRow();
		if (!bList) { bBroken = true; return; }
		bBroken |= ++RowsAll > MostRows || Lists.size() > MostBytes;
		++RowsHere;
		bRow = true;
	}

	void FWriter::Key(const char* Name, EKind Kind)
	{
		bBroken |= !bRow || ++ValuesAll > MostValues;
		++ValuesHere;
		Inner::PutLong(Values, uint64_t(IndexOf(Name)) << 3 | static_cast<uint64_t>(Kind));
	}

	void FWriter::Int(const char* Name, int64_t Value)
	{
		if (Value == 0) { return; }
		Key(Name, EKind::Int);
		Inner::PutLong(Values, Inner::Fold(Value));
	}

	void FWriter::Real(const char* Name, float Value)
	{
		if (Value == 0.f || !std::isfinite(Value)) { return; }
		Key(Name, EKind::Real);
		Inner::PutReal(Values, Value);
	}

	void FWriter::Place(const char* Name, float X, float Y, float Z)
	{
		if (!std::isfinite(X) || !std::isfinite(Y) || !std::isfinite(Z)) { return; }
		Key(Name, EKind::Place);
		Inner::PutReal(Values, X);
		Inner::PutReal(Values, Y);
		Inner::PutReal(Values, Z);
	}

	void FWriter::Word(const char* Name, const char* Value)
	{
		Key(Name, EKind::Word);
		Inner::PutLong(Values, IndexOf(Value ? Value : ""));
	}

	void FWriter::Blob(const char* Name, const uint8_t* Bytes, size_t Count)
	{
		if (Count > MostBytes) { bBroken = true; return; }
		Key(Name, EKind::Blob);
		Inner::PutLong(Values, Count);
		if (Count > 0) { Values.insert(Values.end(), Bytes, Bytes + Count); }
	}

	bool FWriter::Finish(const FHead& Head, std::vector<uint8_t>& Out)
	{
		using namespace Inner;
		CloseList();
		Out.clear();
		if (bBroken || Lists.size() > MostBytes) { return false; }
		Out.reserve(FrontSize + EndSize + HeadBytes + Lists.size() + Names.size() * 16 + 64);
		Out.resize(FrontSize);
		PutLong(Out, HeadBytes);
		Put32(Out, Head.World);
		Out.insert(Out.end(), Head.Hero, Head.Hero + 16);
		Put32(Out, static_cast<uint32_t>(Head.HeroSeed));
		Put32(Out, static_cast<uint32_t>(Head.Floor));
		Put32(Out, static_cast<uint32_t>(Head.Visit));
		Put32(Out, static_cast<uint32_t>(Head.Seed));
		Put32(Out, Head.Plan);
		Put32(Out, Head.Furniture);
		Out.push_back(Head.Seen);
		Out.push_back(Head.Tries);
		Put64(Out, static_cast<uint64_t>(Head.Taken));
		PutLong(Out, Names.size());
		for (const FEntry& One : Names)
		{
			PutLong(Out, One.Text.size());
			Out.insert(Out.end(), One.Text.begin(), One.Text.end());
		}
		PutLong(Out, NumLists);
		Out.insert(Out.end(), Lists.begin(), Lists.end());
		const size_t Body = Out.size() - FrontSize;
		if (Out.size() + EndSize > MostBytes) { Out.clear(); return false; }
		Set32(Out.data(), FrontMark);
		Out[4] = static_cast<uint8_t>(Version);
		Out[5] = static_cast<uint8_t>(Version >> 8);
		Out[6] = static_cast<uint8_t>(LeastReader);
		Out[7] = static_cast<uint8_t>(LeastReader >> 8);
		Set32(Out.data() + 8, static_cast<uint32_t>(Body));
		Set32(Out.data() + 12, CheckSum(Out.data() + FrontSize, Body));
		Put32(Out, static_cast<uint32_t>(Out.size() + EndSize));
		Put32(Out, EndMark);
		return true;
	}

	// ------------------------------------------------------------ Finding and reading

	EFound FindAtEnd(const uint8_t* Bytes, size_t Count, size_t& OutStart)
	{
		OutStart = Count;
		if (!Bytes || Count < FrontSize + EndSize || Inner::Get32(Bytes + Count - 4) != EndMark) { return EFound::None; }
		const uint32_t Long = Inner::Get32(Bytes + Count - EndSize);
		if (Long < FrontSize + EndSize || Long > Count) { return EFound::Damaged; }
		const size_t Start = Count - Long;
		const EFound Found = Inner::Check(Bytes + Start, Long);
		if (Found == EFound::None) { return EFound::Damaged; }
		OutStart = Start;
		return Found;
	}

	EFound Peek(const uint8_t* Piece, size_t Count, FHead& Out)
	{
		Out = FHead();
		const EFound Found = Inner::Check(Piece, Count);
		if (Found != EFound::Good) { return Found; }
		Inner::FCursor From{ Piece + FrontSize, Count - FrontSize - EndSize };
		return Inner::ReadHead(From, Out) ? EFound::Good : EFound::Damaged;
	}

	bool SetTries(std::vector<uint8_t>& Piece, uint8_t Tries)
	{
		FHead Head;
		if (Peek(Piece.data(), Piece.size(), Head) != EFound::Good) { return false; }
		// The size of the head is below 128 or two bytes long; go over it the way it was written.
		size_t At = FrontSize;
		while (Piece[At] & 0x80) { ++At; }
		Piece[At + 1 + Inner::TriesAt] = Tries;
		Inner::Set32(Piece.data() + 12, CheckSum(Piece.data() + FrontSize, Piece.size() - FrontSize - EndSize));
		return true;
	}

	EFound FReader::Open(const uint8_t* Piece, size_t Count)
	{
		using namespace Inner;
		Kept.clear();
		Names.clear();
		Lists.clear();
		Rows.clear();
		Values.clear();
		Top = FHead();
		const EFound Found = Check(Piece, Count);
		if (Found != EFound::Good) { return Found; }
		Kept.assign(Piece, Piece + Count);

		// The check sum says that the bytes are what was written. Every step is still watched: what was written may be wrong.
		FCursor From{ Kept.data() + FrontSize, Count - FrontSize - EndSize };
		const auto Spoilt = [this]()
		{
			Kept.clear();
			Names.clear();
			Lists.clear();
			Rows.clear();
			Values.clear();
			Top = FHead();
			return EFound::Damaged;
		};
		if (!ReadHead(From, Top)) { return Spoilt(); }
		const uint32_t NumNames = From.Small(MostNames);
		for (uint32_t Index = 0; Index < NumNames && From.bGood; ++Index)
		{
			const uint32_t Long = From.Small(1024);
			if (!From.Can(Long)) { break; }
			Names.emplace_back(reinterpret_cast<const char*>(From.Bytes + From.At), Long);
			From.At += Long;
		}
		const uint32_t NumLists = From.Small(MostLists);
		for (uint32_t Index = 0; Index < NumLists && From.bGood; ++Index)
		{
			FOne One;
			One.Name = From.Small(MostNames);
			One.Rows = From.Four();
			const uint32_t Long = From.Four();
			One.FirstRow = static_cast<uint32_t>(Rows.size());
			if (!From.Can(Long) || One.Name >= Names.size() || One.Rows > MostRows - Rows.size()) { return Spoilt(); }
			const size_t Next = From.At + Long;
			for (uint32_t Row = 0; Row < One.Rows && From.bGood; ++Row)
			{
				FSpan Span;
				Span.First = static_cast<uint32_t>(Values.size());
				Span.Count = From.Small(static_cast<uint32_t>(MostValues - Values.size()));
				for (uint32_t Which = 0; Which < Span.Count && From.bGood; ++Which)
				{
					FValue Value = {};
					const uint64_t Key = From.Long();
					Value.Key = static_cast<uint32_t>(Key >> 3);
					Value.Kind = static_cast<EKind>(Key & 7);
					if (Key >> 3 >= Names.size()) { return Spoilt(); }
					switch (Value.Kind)
					{
					case EKind::Int: Value.Whole = Unfold(From.Long()); break;
					case EKind::Real: Value.Reals[0] = From.Real(); break;
					case EKind::Place: for (float& Each : Value.Reals) { Each = From.Real(); } break;
					case EKind::Word:
						Value.At = From.Small(MostNames);
						if (Value.At >= Names.size()) { return Spoilt(); }
						break;
					case EKind::Blob:
						Value.Long = From.Small(static_cast<uint32_t>(MostBytes));
						if (!From.Can(Value.Long)) { return Spoilt(); }
						Value.At = static_cast<uint32_t>(FrontSize + From.At);
						From.At += Value.Long;
						break;
					default:
						return Spoilt();                   // a new kind of value needs a new LeastReader
					}
					Values.push_back(Value);
				}
				Rows.push_back(Span);
			}
			if (!From.bGood || From.At > Next) { return Spoilt(); }
			From.At = Next;
			Lists.push_back(One);
		}
		return From.bGood ? EFound::Good : Spoilt();
	}

	const FReader::FOne* FReader::FindList(const char* Name) const
	{
		for (const FOne& One : Lists)
		{
			if (Names[One.Name] == Name) { return &One; }
		}
		return nullptr;
	}

	bool FReader::HasList(const char* ListName) const { return FindList(ListName) != nullptr; }

	uint32_t FReader::NumRows(const char* ListName) const
	{
		const FOne* One = FindList(ListName);
		return One ? One->Rows : 0;
	}

	FRow FReader::Row(const char* ListName, uint32_t Index) const
	{
		const FOne* One = FindList(ListName);
		if (!One || Index >= One->Rows) { return FRow(); }
		const FSpan& Span = Rows[One->FirstRow + Index];
		return FRow(this, Span.First, Span.Count);
	}

	std::vector<std::string> FReader::ListNames() const
	{
		std::vector<std::string> Out;
		for (const FOne& One : Lists) { Out.push_back(Names[One.Name]); }
		return Out;
	}

	int32_t FRow::Find(const char* Key, EKind Kind) const
	{
		for (uint32_t Index = 0; Index < Count; ++Index)
		{
			const FReader::FValue& Value = Owner->Values[First + Index];
			if (Owner->Names[Value.Key] == Key) { return Value.Kind == Kind ? static_cast<int32_t>(First + Index) : -1; }
		}
		return -1;
	}

	bool FRow::Has(const char* Key) const
	{
		for (uint32_t Index = 0; Index < Count; ++Index)
		{
			if (Owner->Names[Owner->Values[First + Index].Key] == Key) { return true; }
		}
		return false;
	}

	int64_t FRow::Int(const char* Key, int64_t Default) const
	{
		const int32_t At = Find(Key, EKind::Int);
		return At >= 0 ? Owner->Values[At].Whole : Default;
	}

	int32_t FRow::Int32(const char* Key, int32_t Default) const
	{
		const int64_t Value = Int(Key, Default);
		return Value >= INT32_MIN && Value <= INT32_MAX ? static_cast<int32_t>(Value) : Default;
	}

	float FRow::Real(const char* Key, float Default) const
	{
		const int32_t At = Find(Key, EKind::Real);
		return At >= 0 && std::isfinite(Owner->Values[At].Reals[0]) ? Owner->Values[At].Reals[0] : Default;
	}

	bool FRow::Place(const char* Key, float& X, float& Y, float& Z) const
	{
		const int32_t At = Find(Key, EKind::Place);
		if (At < 0) { return false; }
		const float* Three = Owner->Values[At].Reals;
		if (!std::isfinite(Three[0]) || !std::isfinite(Three[1]) || !std::isfinite(Three[2])) { return false; }
		X = Three[0];
		Y = Three[1];
		Z = Three[2];
		return true;
	}

	const char* FRow::Word(const char* Key, const char* Default) const
	{
		const int32_t At = Find(Key, EKind::Word);
		return At >= 0 ? Owner->Names[Owner->Values[At].At].c_str() : Default;
	}

	bool FRow::Blob(const char* Key, const uint8_t*& Bytes, size_t& OutCount) const
	{
		const int32_t At = Find(Key, EKind::Blob);
		if (At < 0) { return false; }
		Bytes = Owner->Kept.data() + Owner->Values[At].At;
		OutCount = Owner->Values[At].Long;
		return true;
	}
}
