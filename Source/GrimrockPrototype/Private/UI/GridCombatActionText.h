#pragma once

#include "Runtime/Combat/GridCombatTypes.h"

/** Shared player-facing targeting vocabulary; never decides eligibility. */
namespace GridCombatActionText
{
	inline FName TargetingPolicyTextId(EGridCombatTargetingPolicy Policy)
	{
		switch (Policy)
		{
			case EGridCombatTargetingPolicy::Self: return TEXT("Talent.Target.Self");
			case EGridCombatTargetingPolicy::Ally: return TEXT("Talent.Target.Ally");
			case EGridCombatTargetingPolicy::FirstAxialTarget: return TEXT("Talent.Target.FirstAxialTarget");
			case EGridCombatTargetingPolicy::Cell: return TEXT("Talent.Target.Cell");
			case EGridCombatTargetingPolicy::Area: return TEXT("Talent.Target.Area");
			case EGridCombatTargetingPolicy::Hostile: return TEXT("Talent.Target.Hostile");
			case EGridCombatTargetingPolicy::Party: return TEXT("Talent.Target.Party");
			case EGridCombatTargetingPolicy::FrontRowParty: return TEXT("Talent.Target.FrontRowParty");
			case EGridCombatTargetingPolicy::AllyOrHostile: return TEXT("Talent.Target.AllyOrHostile");
			default: return NAME_None;
		}
	}
}
