#pragma once

#include "CoreMinimal.h"

struct FGridArtRecord;
struct FGridWorkshopReport;

/** Facts observed during the existing preflight traversal. No persisted state,
 * second resolver, or artistic decision. Counts refer to routes, not assets. */
struct FGridWorkshopRecipeLevel
{
	int32 Level = 0;
	bool bResolved = false;
	bool bLocalProgression = false;
	bool bMotion = false;
	int32 AudioRoutes = 0;
	int32 NiagaraRoutes = 0;
	int32 PersistentEffects = 0;
	float Prestige = 0.f;
	FString VisualId, WorldMesh, WeightKg;
	TArray<FString> Contexts, Strikes, DualSources, Projectiles, Defense, Gaps;
};

namespace GridWorkshopRecipe
{
	void Append(FGridWorkshopReport& Report, const TArray<FGridWorkshopRecipeLevel>& Levels, const FGridArtRecord* Record, bool bIdentityMatches);
}
