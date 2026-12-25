// Version 1.0: what the graphics card still has to be prepared for, and preparing it early.
//   Left:    how much is being made right now: pipelines the engine was asked for, things in the world that are not drawn because
//            theirs are not there yet, and in an editor build shaders and shapes that are still compiled.
//   Hurry:   while the cover is up only what the floor cannot do without is counted.
//   Primer:  on the title, at the harbor and near a hatch: asks for the pipelines of shapes that have been read, a few at a time.
//            Nothing is put into the world: a part that is not registered asks for them just the same.
#pragma once

#include "GloamTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/WeakObjectPtr.h"

class UPrimitiveComponent;
class UStaticMesh;

namespace GloamPipelines
{
	int32 Left(const UWorld& World);
	void Hurry(bool bOn, bool bFirst);
	FText Words(bool bFirst, int32 Percent);            // the line below the lantern
	// Packages of what every hero throws, drops and meets, and of what the skills of this class make (Count: no class). In Hero/GloamFlow4.cpp.
	void CommonShapes(EGloamHeroClass Who, TArray<FString>& Packages);
	// For the log: made in play instead of before, since the last time this was asked.
	int32 MadeInPlay();
}

class FGloamPrimer
{
public:
	void Add(UObject* Thing);                           // a shape or a material; anything else is left out
	void Step(UWorld& World);                           // once in each picture outside the cover
	void Clear();
	int32 Asked() const { return Count; }               // since the program began
	bool IsBusy() const { return Next < Things.Num() || Parts.Num() > 0; }

private:
	void Ask(UWorld& World, UObject& Thing);

	TArray<TWeakObjectPtr<UObject>> Things;
	TArray<TStrongObjectPtr<UPrimitiveComponent>> Parts;
	TWeakObjectPtr<UStaticMesh> Any;                    // wears materials that came without a shape
	int32 Next = 0;
	int32 Age = 0;
	int32 Count = 0;
};
