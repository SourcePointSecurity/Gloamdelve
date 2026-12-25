// The other half of a job that ended in trouble, on a floor that is kept. The guards come back with the floor's own foes; this says
// which of them they were and where the bundle lies, so that nobody has to fell them twice.
#include "CoreMinimal.h"
#include "Foes/GloamCompanyKeeper.h"
#include "GloamGameMode.h"
#include "Rules/GloamFloorCodec.h"
#include "World/GloamFloorParts.h"

namespace GloamCompanyKept
{
	const char* const KeptList = "PartJobGuards";       // in a kept floor: never rename

	struct FGuardsPart : FGloamFloorPart
	{
		virtual const char* Id() const override { return KeptList; }
		virtual uint32 Mark(const AGloamGameMode& Mode) const override
		{
			const UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(&Mode);
			const UGloamCompanyKeeper::FKeptGuards Now = Keeper ? Keeper->KeepGuards() : UGloamCompanyKeeper::FKeptGuards();
			return Now.Seed == 0 ? 0u : Now.bFelled ? 2u : 1u;
		}
		virtual void Write(const AGloamGameMode& Mode, GloamFloorCodec::FWriter& Out) const override
		{
			const UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(&Mode);
			const UGloamCompanyKeeper::FKeptGuards Now = Keeper ? Keeper->KeepGuards() : UGloamCompanyKeeper::FKeptGuards();
			if (Now.Seed == 0) { return; }
			Out.Row();
			Out.Int("Seed", Now.Seed);
			Out.Place("At", static_cast<float>(Now.At.X), static_cast<float>(Now.At.Y), 0.f);
			for (const int32 One : Now.Numbers) { Out.Row(); Out.Int("Number", One); }
		}
		virtual void Read(AGloamGameMode& Mode, const GloamFloorCodec::FReader& In) override
		{
			UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(&Mode);
			const uint32 Rows = In.NumRows(KeptList);
			if (!Keeper || Rows == 0) { return; }
			UGloamCompanyKeeper::FKeptGuards Kept;
			const GloamFloorCodec::FRow Head = In.Row(KeptList, 0);
			float X = 0.f;
			float Y = 0.f;
			float Z = 0.f;
			Kept.Seed = Head.Int32("Seed");
			if (!Head.Place("At", X, Y, Z)) { return; }
			Kept.At = FVector(X, Y, 0.0);
			for (uint32 Index = 1; Index < Rows; ++Index) { Kept.Numbers.Add(In.Row(KeptList, Index).Int32("Number")); }
			Kept.bFelled = Kept.Numbers.Num() == 0;
			Keeper->RaiseGuards(Kept);
		}
		virtual void Leave(AGloamGameMode& Mode) override { if (UGloamCompanyKeeper* Keeper = UGloamCompanyKeeper::Get(&Mode)) { Keeper->RaiseGuards(UGloamCompanyKeeper::FKeptGuards()); } }
	};
	FGuardsPart GuardsPart;
}
