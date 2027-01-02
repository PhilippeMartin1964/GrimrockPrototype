#pragma once

#include "CoreMinimal.h"

class UStaticMesh;
struct FGridWorkshopReport;

/** Native source-model inspection for the production report and its optional mask input. */
namespace GridWorkshopGeometry
{
	void Inspect(const UStaticMesh& Mesh, const FString& Group, FGridWorkshopReport& Report, FString* MaskSource = nullptr);
}
