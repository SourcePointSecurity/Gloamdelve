#include "GloamNavBounds.h"

#include "NavigationSystem.h"

AGloamNavBounds::AGloamNavBounds(const FObjectInitializer& Init)
	: Super(Init)
{
}

void AGloamNavBounds::SetFloorBox(const FBox& InBox)
{
	// Far below everything and small, not nothing: with no size at all the engine warns in every picture while the next floor is put up.
	FloorBox = InBox.IsValid ? InBox : FBox(FVector(-100.0, -100.0, -20100.0), FVector(100.0, 100.0, -19900.0));
	if (UNavigationSystemV1* Nav = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld()))
	{
		Nav->OnNavigationBoundsUpdated(this);   // queued; the navigation system applies it on its next tick
	}
}

FBox AGloamNavBounds::GetComponentsBoundingBox(bool bNonColliding, bool bIncludeFromChildActors) const
{
	return FloorBox;
}
