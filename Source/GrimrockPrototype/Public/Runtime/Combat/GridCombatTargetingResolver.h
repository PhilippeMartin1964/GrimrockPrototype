#pragma once

#include "CoreMinimal.h"
#include "Runtime/Combat/GridCombatTypes.h"
#include "Runtime/GridInventoryTypes.h"

class UGridStatusEffectDefinitionAsset;

/** One eligible hostile used by deterministic chain targeting. */
struct GRIMROCKPROTOTYPE_API FGridCombatChainTargetCandidate
{
	FGuid TargetId;
	FIntPoint Cell = FIntPoint::ZeroValue;

	bool IsValid() const
	{
		return TargetId.IsValid();
	}
};

/** Pure C8 target/filter helpers shared by combat, statuses and batch resolution. */
class GRIMROCKPROTOTYPE_API FGridCombatTargetingResolver
{
public:
	static bool IsDirectHostileTargetable(const FGridStatusEffectCollection& StatusEffects);

	static bool MatchesTargetFilter(const FGridCombatTargetFilterProfile& Filter, FName MonsterCategoryId,
		const FGridStatusEffectCollection& StatusEffects, const FGuid& ActingSourceId,
		const FGridAttackTargetStats* TargetStats = nullptr, int32 MaximumHealth = 0);

	static bool MatchesStatusRemoval(const FGridStatusEffectRuntimeState& State, const FGridCombatStatusRemovalProfile& Profile,
		EGridCombatStatusRemovalTargetSide TargetSide = EGridCombatStatusRemovalTargetSide::Any);

	/** Definition-only portion of the runtime removal predicate; no simulated status or target. */
	static bool MatchesStatusRemovalFilter(FName EffectId, const UGridStatusEffectDefinitionAsset& Definition,
		const FGridCombatStatusRemovalProfile& Profile);

	static void CollectStatusRemovalIds(const FGridStatusEffectCollection& StatusEffects,
		const TArray<FGridCombatStatusRemovalProfile>& Profiles, TArray<FName>& OutEffectIds,
		EGridCombatStatusRemovalTargetSide TargetSide = EGridCombatStatusRemovalTargetSide::Any);

	static void CollectPartyTargets(const FGridPartyInventoryState& PartyState, EGridCombatTargetingPolicy Policy,
		int32 SourceCharacterIndex, int32 ExplicitTargetCharacterIndex, int32 FrontLineSlotCount, TArray<int32>& OutCharacterIndices);

	static void CollectPartyTargets(const FGridPartyInventoryState& PartyState, EGridCombatTargetingPolicy Policy,
		int32 SourceCharacterIndex, const TArray<int32>& ExplicitTargetCharacterIndices, int32 FrontLineSlotCount, TArray<int32>& OutCharacterIndices);

	static bool ShouldApplyStatusApplication(const FGridCombatStatusApplicationProfile& Profile, int32 TargetOrdinal);

	/** Primary target first, then nearest legal jump; ties are Y then X then TargetId. */
	static void BuildDeterministicChain(const FGuid& PrimaryTargetId, const FIntPoint& PrimaryCell,
		const TArray<FGridCombatChainTargetCandidate>& Candidates, int32 JumpRangeCells, int32 MaximumTargets,
		TArray<FGridCombatChainTargetCandidate>& OutTargets);
};
