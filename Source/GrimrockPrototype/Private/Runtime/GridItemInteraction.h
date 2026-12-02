#pragma once

#include "Runtime/GridReadableContentAsset.h"
#include "GridQuickItemUseReadModel.h"
#include "GridPhysicalThrowPreflightReadModel.h"

namespace GridItemInteraction
{
	/** These are presentation capabilities, not execution permissions.
	 * Resolved must come from the current physical instance's resolution. */
	inline bool CanRead(const FGridItemInstance& Item, const FGridResolvedItem& Resolved)
	{
		return Item.IsValid() && Resolved.IsValid() &&
			Resolved.ItemId == Item.ItemDefinitionId && Resolved.ItemLevel == Item.ItemLevel &&
			(!Item.ReadTextOverride.IsEmpty() ||
			 (IsValid(Item.ReadableContentAsset) && !Item.ReadableContentAsset->BodyText.IsEmpty()) ||
			 Resolved.bReadable || !Resolved.ReadText.IsEmpty());
	}

	/** Only direct self restoration is offered by the inline Consume menu.
	 * The caller still checks the target, resources and execution context. */
	inline bool CanConsume(const FGridQuickItemUseReadView& Use)
	{
		return Use.bResolved &&
			Use.Action.TargetingPolicy == EGridCombatTargetingPolicy::Self &&
			Use.Action.EffectProfile.IsValid();
	}

	inline bool CanBindHotbar(const FGridItemInstance& Item, const FGridResolvedItem& Resolved,
		const FGridQuickItemUseReadView& Use)
	{
		return Item.IsValid() && Resolved.IsValid() &&
			Resolved.ItemId == Item.ItemDefinitionId && Resolved.ItemLevel == Item.ItemLevel &&
			(Use.bResolved || FGridPhysicalThrowPreflightReadModel::CanBind(Resolved, Item));
	}
}
