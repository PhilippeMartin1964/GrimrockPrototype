#pragma once

#include "CoreMinimal.h"

class FPropertyPath;

/** Native catalogue entry identity, resolved against the loaded asset at click time.
 * No array index, property handle or editor pointer is retained by the workshop. */
enum class EGridWorkshopNativeCatalogue : uint8
{
	None,
	Presentation,
	Visual
};

struct FGridWorkshopNativeFocus
{
	EGridWorkshopNativeCatalogue Catalogue = EGridWorkshopNativeCatalogue::None;
	FName EntryId = NAME_None;
	FString Property;

	bool IsRequested() const { return Catalogue != EGridWorkshopNativeCatalogue::None; }
	bool Resolve(const UObject* Asset, FPropertyPath& Out) const;
	bool Navigate(UObject* Asset) const;
};
