#pragma once

#include "GridItemWorkshopSession.h"

enum class EGridWorkshopTransfer : uint8 { Audio, VFX, Motion, Finish };

/** Builds a candidate from the live native entry without mutating the asset.
 * Source mismatch, unbound fields, invalid values and no-op proposals fail closed.
 * Only the explicit workshop-authored fields may change. */
namespace GridWorkshopTransfer
{
	bool BuildPresentation(const FGridActionPresentation& Live, const FGridWorkshopMediaChannel& Channel,
		const FGridWorkshopMotionTrial& Motion, EGridWorkshopTransfer Kind, FGridActionPresentation& Out, FString& Changes);
	bool BuildFinish(const UGridWeaponVisualCatalogueAsset& Catalogue, const FGridWeaponVisual& Live,
		const FGridItemInspectionView& View, const FGridWorkshopFinishTrial& Trial, FGridWeaponVisual& Out, FString& Changes);
}
