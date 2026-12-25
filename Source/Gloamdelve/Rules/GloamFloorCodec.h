// How a floor that is half explored is written down: a few plain lists of rows, each row a few named values.
// Plain C++ without Unreal, so the very same code runs in the game and in the tests of Ahead/Core/FloorSave.
//
// Why named values and not structs: every later round adds things to a floor (lamps, walls, weather, puzzles). A list or a
// value that this version does not know is stepped over, one that is missing has its default. Nothing is told by its number
// alone: kinds, traits and events are written as words, so an enum may grow without an old floor meaning something else.
//
// The bytes stand behind the hero in the hero's own file, see GloamFloorSave.h. All numbers have their low byte first.
//     front   "GLFL", version, least version that can read it, length of the body, check sum of the body      (16 bytes)
//     body    the head, the table of names, the lists
//     end     length of everything, "LFLG"                                                                      (8 bytes)
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace GloamFloorCodec
{
	constexpr uint16_t Version = 1;              // of this way of writing. A new list or value needs no new number
	constexpr uint16_t LeastReader = 1;          // raise it only when an older game would misread the bytes
	constexpr uint32_t FrontMark = 0x4C464C47;   // "GLFL"
	constexpr uint32_t EndMark = 0x474C464C;     // "LFLG"
	constexpr size_t FrontSize = 16;
	constexpr size_t EndSize = 8;

	// Far above what a floor needs (30 to 60 KB at most). More than this is no floor, whatever the check sum says.
	constexpr size_t MostBytes = 4u << 20;
	constexpr uint32_t MostNames = 4096;
	constexpr uint32_t MostLists = 256;
	constexpr uint32_t MostRows = 40000;
	constexpr uint32_t MostValues = 400000;

	uint32_t CheckSum(const uint8_t* Bytes, size_t Count);        // the usual CRC-32

	// What the title page and the first look need, readable without going through the lists.
	struct FHead
	{
		uint32_t World = 0;                      // number of the recipe for floors, see GloamFloorSave::WorldNumber
		uint8_t Hero[16] = {};                   // whose floor it is
		int32_t HeroSeed = 0;
		int32_t Floor = 0;
		int32_t Visit = 0;                       // how often this floor had been made when it was made
		int32_t Seed = 0;                        // of the floor
		uint32_t Plan = 0;                       // fingerprint of rooms and cells
		uint32_t Furniture = 0;                  // fingerprint of everything that can break or be worked
		uint8_t Seen = 0;                        // 0 to 100
		uint8_t Tries = 0;                       // how often it was opened without ever being saved again
		int64_t Taken = 0;                       // ticks, UTC
	};

	enum class EKind : uint8_t { Int = 1, Real = 2, Place = 3, Word = 4, Blob = 5 };

	// Writes straight into bytes, no tree in between. Use: List, then for each thing Row and its values.
	class FWriter
	{
	public:
		void Reset();                                             // keeps its memory
		void List(const char* Name);
		void Row();
		void Int(const char* Key, int64_t Value);                 // nothing is written for 0, so read it with the default 0
		void Flag(const char* Key, bool bValue) { Int(Key, bValue ? 1 : 0); }
		void Real(const char* Key, float Value);                  // the same for 0
		void Place(const char* Key, float X, float Y, float Z);   // always written
		void Word(const char* Key, const char* Value);            // through the table of names, so a word that comes often costs two bytes
		void Blob(const char* Key, const uint8_t* Bytes, size_t Count);

		// The whole piece, front and end included. False, and nothing in Out, when it grew beyond the limits.
		bool Finish(const FHead& Head, std::vector<uint8_t>& Out);

	private:
		struct FEntry { std::string Text; uint32_t Next; };

		uint32_t IndexOf(const char* Text);
		void Key(const char* Name, EKind Kind);
		void CloseRow();
		void CloseList();

		std::vector<uint8_t> Lists;
		std::vector<uint8_t> Values;                              // of the row that is open
		std::vector<FEntry> Names;
		std::vector<uint32_t> Buckets;                            // hash to the last name with it, plus one
		size_t CountAt = 0;                                       // where the row count of the open list stands
		uint32_t NumLists = 0;
		uint32_t RowsHere = 0;
		uint32_t RowsAll = 0;
		uint32_t ValuesAll = 0;
		uint32_t ValuesHere = 0;
		bool bList = false;
		bool bRow = false;
		bool bBroken = false;
	};

	class FReader;

	// One row. Asking for something that is not there, or is of another kind, gives the default.
	class FRow
	{
	public:
		FRow() = default;
		bool Has(const char* Key) const;
		int64_t Int(const char* Key, int64_t Default = 0) const;
		int32_t Int32(const char* Key, int32_t Default = 0) const;        // also the default when it does not fit
		bool Flag(const char* Key) const { return Int(Key) != 0; }
		float Real(const char* Key, float Default = 0.f) const;           // never a number that is none
		bool Place(const char* Key, float& X, float& Y, float& Z) const;  // false leaves the three alone
		const char* Word(const char* Key, const char* Default = "") const;
		bool Blob(const char* Key, const uint8_t*& Bytes, size_t& Count) const;

	private:
		friend class FReader;
		FRow(const FReader* InOwner, uint32_t InFirst, uint32_t InCount) : Owner(InOwner), First(InFirst), Count(InCount) {}
		int32_t Find(const char* Key, EKind Kind) const;

		const FReader* Owner = nullptr;
		uint32_t First = 0;
		uint32_t Count = 0;
	};

	enum class EFound : uint8_t
	{
		Good,
		None,            // nothing of ours stands there
		Damaged,
		TooNew           // written by a later game in a way this one cannot read
	};

	// Where a piece begins that ends with the last of these bytes. None, or Damaged when the end is ours and the rest is not.
	EFound FindAtEnd(const uint8_t* Bytes, size_t Count, size_t& OutStart);
	EFound Peek(const uint8_t* Piece, size_t Count, FHead& Out);          // the head alone, after the check sum
	bool SetTries(std::vector<uint8_t>& Piece, uint8_t Tries);           // changes that one number in place, and the check sum

	class FReader
	{
	public:
		// Checks everything before anything can be asked. The bytes are copied.
		EFound Open(const uint8_t* Piece, size_t Count);

		const FHead& Head() const { return Top; }
		uint32_t NumRows(const char* ListName) const;                    // 0 when there is no such list
		FRow Row(const char* ListName, uint32_t Index) const;            // an empty row when there is none
		bool HasList(const char* ListName) const;
		std::vector<std::string> ListNames() const;
		size_t Size() const { return Kept.size(); }

	private:
		friend class FRow;
		struct FOne { uint32_t Name; uint32_t FirstRow; uint32_t Rows; };
		struct FSpan { uint32_t First; uint32_t Count; };
		struct FValue { uint32_t Key; EKind Kind; int64_t Whole; float Reals[3]; uint32_t At; uint32_t Long; };

		const FOne* FindList(const char* Name) const;

		std::vector<uint8_t> Kept;
		FHead Top;
		std::vector<std::string> Names;
		std::vector<FOne> Lists;
		std::vector<FSpan> Rows;
		std::vector<FValue> Values;
	};
}
