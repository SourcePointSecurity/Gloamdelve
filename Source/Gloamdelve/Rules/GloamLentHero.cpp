// The lent hero of the daily floor. The flag that keeps it off the disk is the one of every temporary hero (bTemporaryHero): WriteHero,
// OnHeroChanged and the stash already obey it. Its test is Gloamdelve.Daily.LentHeroIsNeverWritten in
// Rules/GloamDailyTests.cpp: when that one fails, nobody may start a dive.
#include "Gloamdelve.h"
#include "GloamGameInstance.h"
#include "GloamHero.h"

bool UGloamGameInstance::LendHero(const FGloamHeroSave& Lent)
{
	if (!Hero || OwnHero.IsValid()) { return false; }
	// Nobody may lose an hour because the computer went dark in a game that did not count.
	if (!bTemporaryHero && !WriteHero(true))
	{
		UE_LOG(LogGloam, Warning, TEXT("No hero was lent: the own one could not be written first."));
		return false;
	}
	const TSharedPtr<FGloamHeroSave> Kept = MakeShared<FGloamHeroSave>(Hero->Data());
	const bool bKeptTemporary = bTemporaryHero;
	const FGloamHeroSave Copy = Lent;        // the caller may have built it on the very data that goes now
	Detach();
	Attach(Copy, true);
	OwnHero = Kept;
	bOwnTemporary = bKeptTemporary;
	return true;
}

bool UGloamGameInstance::ReturnHero()
{
	if (!OwnHero.IsValid()) { return false; }
	const FGloamHeroSave Own = *OwnHero;
	const bool bOwnWasTemporary = bOwnTemporary;
	Detach();                                // lets go of OwnHero too
	Attach(Own, bOwnWasTemporary);
	return true;
}
