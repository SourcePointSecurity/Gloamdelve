// Writes a file so that a power cut, a full disk or another program can never leave half of one.
#pragma once

#include "CoreMinimal.h"

namespace GloamSafeFile
{
	// The bytes go into a new file beside Path and really onto the disk, are read back, and take the place of the old file in one
	// step. When anything fails the old file is still there, untouched. Makes the folder. May wait up to a second for a program
	// that holds the file (virus scanners do), so call it from a worker.
	bool Write(const FString& Path, TConstArrayView<uint8> Bytes);
}
