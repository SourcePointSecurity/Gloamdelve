#include "Rules/GloamFloorSave.h"

#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamRules.h"
#include "GloamSaveDisk.h"
#include "GloamTypes.h"
#include "Serialization/MemoryReader.h"
#include "Serialization/MemoryWriter.h"
#include "Serialization/ObjectAndNameAsStringProxyArchive.h"

#define LOCTEXT_NAMESPACE "GloamFloorSave"

namespace GloamFloorSaveLocal
{
	// Where the floor begins inside the whole file; the length of the file when there is none.
	GloamFloorCodec::EFound Find(const TArray<uint8>& File, int32& OutStart)
	{
		OutStart = File.Num();
		if (!GloamSaveLocal::IsWhole(File)) { return GloamFloorCodec::EFound::None; }
		size_t Start = 0;
		const size_t Count = static_cast<size_t>(File.Num() - GloamSaveLocal::HeadSize);
		const GloamFloorCodec::EFound Found = GloamFloorCodec::FindAtEnd(File.GetData() + GloamSaveLocal::HeadSize, Count, Start);
		OutStart = GloamSaveLocal::HeadSize + static_cast<int32>(Start);
		return Found;
	}

	void Seal(TArray<uint8>& File)
	{
		const uint32 Long = static_cast<uint32>(File.Num() - GloamSaveLocal::HeadSize);
		const uint32 Sum = FCrc::MemCrc32(File.GetData() + GloamSaveLocal::HeadSize, static_cast<int32>(Long));
		for (int32 Part = 0; Part < 4; ++Part)
		{
			File[4 + Part] = static_cast<uint8>((Long >> (Part * 8)) & 0xFF);
			File[8 + Part] = static_cast<uint8>((Sum >> (Part * 8)) & 0xFF);
		}
	}

	template <typename T>
	void WriteStruct(const T& From, TArray<uint8>& Out)
	{
		Out.Reset();
		FMemoryWriter Plain(Out, true);
		FObjectAndNameAsStringProxyArchive Ar(Plain, false);
		T Copy = From;                           // an archive wants to be able to write to it
		T::StaticStruct()->SerializeTaggedProperties(Ar, reinterpret_cast<uint8*>(&Copy), T::StaticStruct(), nullptr);
	}

	template <typename T>
	bool ReadStruct(const GloamFloorCodec::FRow& Row, const char* Key, T& Out)
	{
		const uint8_t* Bytes = nullptr;
		size_t Count = 0;
		if (!Row.Blob(Key, Bytes, Count) || Count == 0 || Count > 1u << 20) { return false; }
		const TArray<uint8> Copy(Bytes, static_cast<int32>(Count));
		FMemoryReader Plain(Copy, true);
		FObjectAndNameAsStringProxyArchive Ar(Plain, false);
		Out = T();
		T::StaticStruct()->SerializeTaggedProperties(Ar, reinterpret_cast<uint8*>(&Out), T::StaticStruct(), nullptr);
		return !Ar.IsError() && !Plain.IsError();
	}
}

FText GloamFloorSave::FGlance::Words() const
{
	if (!bWaits) { return FText::GetEmpty(); }
	const FText Share = Seen < 20 ? LOCTEXT("Barely", "hardly begun") : Seen < 42 ? LOCTEXT("Third", "a third explored")
		: Seen < 60 ? LOCTEXT("Half", "half explored") : Seen < 90 ? LOCTEXT("Most", "mostly explored") : LOCTEXT("All", "all explored");
	return FText::Format(LOCTEXT("Waits", "Floor {0}, {1}"), Floor, Share);
}

GloamFloorSave::FGlance GloamFloorSave::Glance(const TArray<uint8>& File)
{
	FGlance Out;
	int32 Start = 0;
	GloamFloorCodec::FHead Head;
	if (GloamFloorSaveLocal::Find(File, Start) != GloamFloorCodec::EFound::Good
		|| GloamFloorCodec::Peek(File.GetData() + Start, static_cast<size_t>(File.Num() - Start), Head) != GloamFloorCodec::EFound::Good) { return Out; }
	Out.bWaits = Head.World == WorldNumber && Head.Tries < MostTries;       // the page must not promise what will not open
	Out.Floor = Head.Floor;
	Out.Seen = Head.Seen;
	return Out;
}

GloamFloorSave::FGlance GloamFloorSave::GlanceAt(const FGuid& HeroId)
{
	TArray<uint8> Bytes;
	return HeroId.IsValid() && GloamSaveLocal::ReadHero(HeroId, &Bytes) ? Glance(Bytes) : FGlance();
}

std::vector<uint8> GloamFloorSave::Take(const TArray<uint8>& File, const FGuid& HeroId)
{
	using GloamFloorCodec::EFound;
	int32 Start = 0;
	const EFound Found = GloamFloorSaveLocal::Find(File, Start);
	if (Found == EFound::Damaged) { UE_LOG(LogGloam, Warning, TEXT("The floor behind hero %s is damaged. The hero is not touched by that."), *HeroId.ToString()); }
	if (Found == EFound::TooNew) { UE_LOG(LogGloam, Warning, TEXT("The floor behind hero %s was written by a later game."), *HeroId.ToString()); }
	if (Found != EFound::Good) { return {}; }
	std::vector<uint8> Out(File.GetData() + Start, File.GetData() + File.Num());
	GloamFloorCodec::FHead Head;
	if (GloamFloorCodec::Peek(Out.data(), Out.size(), Head) != EFound::Good || !IsOf(Head, HeroId)) { return {}; }
	return Out;
}

bool GloamFloorSave::Attach(TArray<uint8>& File, const std::vector<uint8>& Floor)
{
	GloamFloorCodec::FHead Head;
	if (!GloamSaveLocal::IsWhole(File) || GloamFloorCodec::Peek(Floor.data(), Floor.size(), Head) != GloamFloorCodec::EFound::Good) { return false; }
	int32 Start = 0;
	if (GloamFloorSaveLocal::Find(File, Start) == GloamFloorCodec::EFound::Good) { File.SetNum(Start, EAllowShrinking::No); }
	File.Append(Floor.data(), static_cast<int32>(Floor.size()));
	GloamFloorSaveLocal::Seal(File);
	return true;
}

void GloamFloorSave::Sign(GloamFloorCodec::FHead& Head, const FGuid& HeroId)
{
	for (int32 Part = 0; Part < 4; ++Part)
	{
		for (int32 Byte = 0; Byte < 4; ++Byte) { Head.Hero[Part * 4 + Byte] = static_cast<uint8>((HeroId[Part] >> (Byte * 8)) & 0xFF); }
	}
}

bool GloamFloorSave::IsOf(const GloamFloorCodec::FHead& Head, const FGuid& HeroId)
{
	GloamFloorCodec::FHead Mine;
	Sign(Mine, HeroId);
	return FMemory::Memcmp(Mine.Hero, Head.Hero, sizeof(Head.Hero)) == 0;
}

void GloamFloorSave::WriteItem(const FGloamItem& Item, TArray<uint8>& Out) { GloamFloorSaveLocal::WriteStruct(Item, Out); }

bool GloamFloorSave::ReadItem(const GloamFloorCodec::FRow& Row, const char* Key, FGloamItem& Out)
{
	return GloamFloorSaveLocal::ReadStruct(Row, Key, Out) && Out.IsValid() && GloamRulesInner::RepairItem(Out);
}

void GloamFloorSave::WriteLens(const FGloamLens& Lens, TArray<uint8>& Out) { GloamFloorSaveLocal::WriteStruct(Lens, Out); }

bool GloamFloorSave::ReadLens(const GloamFloorCodec::FRow& Row, const char* Key, FGloamLens& Out)
{
	return GloamFloorSaveLocal::ReadStruct(Row, Key, Out) && Out.IsValid();
}

std::vector<std::string> GloamFloorSave::WordsOf(const UEnum* Enum)
{
	std::vector<std::string> Out;
	for (int32 Index = 0; Enum && Index < Enum->NumEnums(); ++Index)
	{
		const FString Name = Enum->GetNameStringByIndex(Index);
		if (Enum->GetValueByIndex(Index) != Index || Name == TEXT("Count") || Name.EndsWith(TEXT("_MAX"))) { break; }
		Out.push_back(TCHAR_TO_UTF8(*Name));
	}
	return Out;
}

#undef LOCTEXT_NAMESPACE
