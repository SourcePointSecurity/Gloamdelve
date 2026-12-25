#include "Rules/GloamDeeds.h"

#include "Engine/Engine.h"
#include "Engine/World.h"

GloamDeeds::FOnDeed& GloamDeeds::OnDeed()
{
	static FOnDeed Event;
	return Event;
}

void GloamDeeds::Tell(const UObject* WorldContext, const FGloamDeed& Deed)
{
	check(IsInGameThread());
	const UWorld* World = GEngine && WorldContext ? GEngine->GetWorldFromContextObject(WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	if (World && OnDeed().IsBound()) { OnDeed().Broadcast(World, Deed); }
}

void GloamDeeds::Tell(const UObject* WorldContext, EGloamDeed What, int32 Count)
{
	FGloamDeed Deed;
	Deed.What = What;
	Deed.Count = Count;
	Tell(WorldContext, Deed);
}
