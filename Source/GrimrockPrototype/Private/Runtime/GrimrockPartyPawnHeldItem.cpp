#include "Runtime/GrimrockPartyPawn.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Runtime/Items/GridItemSubsystem.h"
#include "GridItemMeshResolver.h"
#include "Engine/World.h"
#include "GridEquipmentSlotUtils.h"
#include "Kismet/GameplayStatics.h"
#include "Runtime/Combat/GridPlayerAttackPresentationTypes.h"
#include "Runtime/GridItemActor.h"
#include "Runtime/GridLevelRuntimeActor.h"
#include "Runtime/GridLightEmitterComponent.h"
#include "Runtime/GridPartyIlluminationComponent.h"
#include "Runtime/GridPartyInventoryComponent.h"

DEFINE_LOG_CATEGORY_STATIC(LogGridItemTransfer, Log, All);

bool AGrimrockPartyPawn::EquipHeldItem(FName ItemDefinitionId)
{
	// Compatibility of the reflected ID-only API, not of the old item data:
	// it can display an unlevelled canonical non-ARM, never invent ARM N1.
	const UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	const UGridItemSubsystem* Registry = GI ? GI->GetSubsystem<UGridItemSubsystem>() : nullptr;
	FGridResolvedItem Canonical;
	if (!Registry || !Registry->ResolveItem(ItemDefinitionId, 0, Canonical) ||
		!Canonical.IsValid() || Canonical.bIsArmament)
	{
		return false;
	}
	FGridItemInstance Visual;
	Visual.RuntimeObjectId = FGuid::NewGuid();
	Visual.ItemDefinitionId = ItemDefinitionId;
	Visual.ItemLevel = 0;
	Visual.Quantity = 1;
	Visual.bLightsEnabled = Canonical.LightEmitter.HasEmitter() && Canonical.LightEmitter.bDefaultEnabled;
	return EquipHeldItemFromInstance(Visual);
}

// X.42: the selected equipped instance is the only place where ARM
// ItemLevel N1-N5 is known. Resolve its complete visual without ever
// loading or inheriting a historical DA_Weapon.
bool AGrimrockPartyPawn::EquipHeldItemFromInstance(const FGridItemInstance& Item)
{
	AGridItemActor* Visual = SpawnHeldItemVisual(Item, true, NAME_None);
	if (!Visual)
	{
		return false;
	}
	HeldItemActor = Visual;
	HeldItemDefinitionId = Item.ItemDefinitionId;
	return true;
}

AGridItemActor* AGrimrockPartyPawn::SpawnHeldItemAttackVisual(const FGridItemInstance& Item, FName TrailSocket)
{
	AGridItemActor* Actor = TrailSocket.IsNone() ? nullptr : SpawnHeldItemVisual(Item, false, TrailSocket);
	if (Actor)
	{
		const FVector Pivot = GridAttackPresentationMotion::ResolveLocalPivot(Actor->MeshComponent);
		const FTransform Pose = Actor->GetRootComponent()->GetRelativeTransform();
		const FVector GripOffset = Pose.TransformVector(Pivot);
		FVector GripAnchor = Pose.GetLocation();
		// Frame the swing in front of the camera while retaining the held anchor's hand offsets.
		constexpr double GripDepthPerGripOffset = 1.5;
		GripAnchor.X = FMath::Max(GripAnchor.X, GripDepthPerGripOffset * GripOffset.Size());
		Actor->SetActorRelativeLocation(GripAnchor - GripOffset);
	}
	return Actor;
}

AGridItemActor* AGrimrockPartyPawn::SpawnHeldItemVisual(const FGridItemInstance& Item, bool bReplaceHeldItem, FName RequiredSocket)
{
	if (!Item.IsValid())
	{
		return nullptr;
	}
	const UWorld* OwningWorld = GetWorld();
	UGameInstance* GI = OwningWorld ? OwningWorld->GetGameInstance() : nullptr;
	const UGridItemSubsystem* Registry = GI ? GI->GetSubsystem<UGridItemSubsystem>() : nullptr;
	if (!Registry || !Registry->ContainsItem(Item.ItemDefinitionId))
	{
		return nullptr;
	}

	FGridResolvedItem Canonical;
	if (!Registry->ResolveItem(Item.ItemDefinitionId, Item.ItemLevel, Canonical) ||
		!Canonical.IsValid() || (!Canonical.bIsArmament && Item.ItemLevel != 0))
	{
		return nullptr; // No canonical ARM N0, non-ARM N1 or implicit promotion.
	}
	UStaticMesh* EquippedMesh = Canonical.EquippedMesh.LoadSynchronous();
	if (!RequiredSocket.IsNone() &&
		(!EquippedMesh || !EquippedMesh->FindSocket(RequiredSocket) ||
			!EquippedMesh->FindSocket(GridAttackPresentationMotion::GripSocketName())))
	{
		return nullptr;
	}
	if (!LevelRuntimeActor)
	{
		LevelRuntimeActor = Cast<AGridLevelRuntimeActor>(
			UGameplayStatics::GetActorOfClass(GetWorld(), AGridLevelRuntimeActor::StaticClass()));
	}
	if (!GetWorld())
	{
		return nullptr;
	}

	if (bReplaceHeldItem)
	{
		ClearHeldItem();
	}
	USceneComponent* AttachParent = HeldItemRoot ? HeldItemRoot.Get() : GetRootComponent();
	AGridItemActor* Actor = nullptr;
	if (LevelRuntimeActor)
	{
		Actor = LevelRuntimeActor->SpawnItemActorForDefinitionId(
			Item.ItemDefinitionId, this, AttachParent);
	}
	else
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.Owner = this;
		SpawnParams.Instigator = GetInstigator();
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		Actor = GetWorld()->SpawnActor<AGridItemActor>(
			AGridItemActor::StaticClass(), FTransform::Identity, SpawnParams);
	}
	if (!Actor)
	{
		return nullptr;
	}

	// The held mesh has its own ephemeral presentation GUID; the source
	// equipped instance retains its actual GUID for inventory/save logic.
	FGridItemInstance Visual = Item;
	Visual.RuntimeObjectId = FGuid::NewGuid();
	if (!Actor->InitializeFromItemInstance(Visual, Registry))
	{
		Actor->Destroy();
		return nullptr;
	}
	if (Actor->MeshComponent)
	{
		Actor->SetPresentationMesh(EquippedMesh);
	}
	if (Actor->LightEmitterComponent)
	{
		// The party proxy emits the actual PointLight; attached Niagara stays.
		Actor->LightEmitterComponent->SetPointLightPresentationEnabled(false);
	}
	Actor->ConfigureAsAttachedItem();
	Actor->AttachToComponent(AttachParent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	Actor->SetActorRelativeLocation(HeldItemRelativeLocation);
	Actor->SetActorRelativeRotation(HeldItemRelativeRotation);
	Actor->SetActorRelativeScale3D(HeldItemRelativeScale);
	Actor->OnPlacedInWorld();
	Actor->SetItemLightsEnabled(bReplaceHeldItem && Item.bLightsEnabled && Canonical.LightEmitter.HasEmitter());
	return Actor;
}

void AGrimrockPartyPawn::ClearHeldItem()
{
	if (HeldItemActor)
	{
		HeldItemActor->OnRemovedFromWorld();
		HeldItemActor->Destroy();
		HeldItemActor = nullptr;
	}

	HeldItemDefinitionId = NAME_None;
}

FName AGrimrockPartyPawn::GetHeldItemDefinitionId() const
{
	return HeldItemActor ? HeldItemDefinitionId : NAME_None;
}

bool AGrimrockPartyPawn::IsHoldingItem(FName ItemDefinitionId) const
{
	return !ItemDefinitionId.IsNone() && GetHeldItemDefinitionId() == ItemDefinitionId;
}

bool AGrimrockPartyPawn::DoesEquippedItemEmitLight(const FGridItemInstance& Item) const
{
	if (!Item.IsValid() || !Item.bLightsEnabled)
	{
		return false;
	}
	const UWorld* World = GetWorld();
	UGameInstance* GI = World ? World->GetGameInstance() : nullptr;
	const UGridItemSubsystem* Registry = GI
		? GI->GetSubsystem<UGridItemSubsystem>() : nullptr;
	if (Registry && Registry->ContainsItem(Item.ItemDefinitionId))
	{
		FGridResolvedItem Canonical;
		if (!Registry->ResolveItem(Item.ItemDefinitionId, Item.ItemLevel, Canonical))
		{
			return false; // No invalid ARM N0 -> N1 default.
		}
		// X.41: the 22 ARM emitter profiles are already native-verified
		// equal to DA_Weapon_* (X.38). A registered item must never get its
		// held-light status from a stale historical definition. Only N0 is
		// physically valid for registered non-ARM items.
		return (Canonical.bIsArmament || Item.ItemLevel == 0) &&
			Canonical.LightEmitter.HasEmitter();
	}
	return false; // Unknown identities have no held-light authority.
}

void AGrimrockPartyPawn::SyncHeldVisualFromSelectedCharacterEquipment()
{
	if (UGridPartyIlluminationComponent* PartyIllumination = FindComponentByClass<UGridPartyIlluminationComponent>())
	{
		PartyIllumination->RefreshFromEquipment(PartyInventoryComponent, LevelRuntimeActor);
	}

	if (!PartyInventoryComponent)
	{
		ClearHeldItem();
		return;
	}

	const int32 CharacterIndex = PartyInventoryComponent->GetSelectedCharacterIndex();
	FGridItemInstance MainHandItem;
	FGridItemInstance OffHandItem;
	const bool bHasMainHandItem = PartyInventoryComponent->GetEquippedItem(CharacterIndex, EGridEquipmentSlot::MainHand, MainHandItem);
	const bool bHasOffHandItem = PartyInventoryComponent->GetEquippedItem(CharacterIndex, EGridEquipmentSlot::OffHand, OffHandItem);

	const bool bMainLight = bHasMainHandItem && DoesEquippedItemEmitLight(MainHandItem);
	const bool bOffLight = bHasOffHandItem && DoesEquippedItemEmitLight(OffHandItem);
	const bool bAnyEquippedLight = bMainLight || bOffLight;

	const FGridItemInstance* VisualItem = nullptr;
	EGridEquipmentSlot VisualSlot = EGridEquipmentSlot::None;
	if (bMainLight)
	{
		VisualItem = &MainHandItem;
		VisualSlot = EGridEquipmentSlot::MainHand;
	}
	else if (bOffLight)
	{
		VisualItem = &OffHandItem;
		VisualSlot = EGridEquipmentSlot::OffHand;
	}

	if (!VisualItem || VisualSlot == EGridEquipmentSlot::None)
	{
		ClearHeldItem();
		UE_LOG(LogGridItemTransfer, Verbose, TEXT("GridInventory HeldVisual Sync None Character=%d MainHand=%s MainLight=%s OffHand=%s OffLight=%s Reason=NoEquippedLight"),
			CharacterIndex, bHasMainHandItem ? *MainHandItem.ItemDefinitionId.ToString() : TEXT("None"), bMainLight ? TEXT("true") : TEXT("false"),
			bHasOffHandItem ? *OffHandItem.ItemDefinitionId.ToString() : TEXT("None"), bOffLight ? TEXT("true") : TEXT("false"));
		return;
	}

	const bool bNeedsNewHeldVisual =
		GetHeldItemDefinitionId() != VisualItem->ItemDefinitionId ||
		!HeldItemActor || HeldItemActor->WorldItemLevel != VisualItem->ItemLevel;
	if (bNeedsNewHeldVisual && !EquipHeldItemFromInstance(*VisualItem))
	{
		return; // Never build an ARM held visual from an invented physical N-level.
	}

	if (HeldItemActor)
	{
		// Only this path has the actual equipped instance and its N1-N5 level.
		// A registered ARM may not take its held mesh from DA_Weapon_* copies.
		if (UWorld* World = GetWorld())
		{
			if (UGameInstance* GameInstance = World->GetGameInstance())
			{
				if (const UGridItemSubsystem* Registry = GameInstance->GetSubsystem<UGridItemSubsystem>())
				{
					const FGridItemMeshView Visual =
						FGridItemMeshResolver::Resolve(Registry, *VisualItem);
					if (Visual.bRegisteredIdentity && HeldItemActor->MeshComponent)
					{
						UStaticMesh* ResolvedHeldMesh = Visual.bResolved
							? Visual.EquippedMesh.LoadSynchronous() : nullptr;
						if (HeldItemActor->MeshComponent->GetStaticMesh() != ResolvedHeldMesh)
						{
							HeldItemActor->SetPresentationMesh(ResolvedHeldMesh);
						}
					}
				}
			}
		}
		HeldItemActor->SetItemLightsEnabled(bAnyEquippedLight);
	}

	UE_LOG(LogGridItemTransfer, Verbose, TEXT("GridInventory HeldVisual Sync Equipped Character=%d Slot=%s Item=%s"), CharacterIndex,
		GridEquipmentSlotUtils::GetLogName(VisualSlot), *VisualItem->ItemDefinitionId.ToString());
}
