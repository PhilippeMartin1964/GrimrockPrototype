#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Core/GridTypes.h"
#include "GridEditorPreviewObjectActor.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UGridMonsterDefinitionAsset;
class UGridWorldObjectDefinitionAsset;
class UGridItemVisualEffectsComponent;
class UMaterialInstanceDynamic;
struct FGridWeaponFinish;
struct FGridItemVisualEffectsConfig;
struct FGridMonsterSpawnInstance;
struct FGridWorldObjectInstanceConfig;

UCLASS()
class GRIMROCKPROTOTYPE_API AGridEditorPreviewObjectActor : public AActor
{
	GENERATED_BODY()

public:
	AGridEditorPreviewObjectActor();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USceneComponent* SceneRoot;

	/** StaticPart for the target visual composition. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* MeshComponent;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Transient, Category = "Components")
	TArray<TObjectPtr<UStaticMeshComponent>> MovingPartMeshComponents;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USkeletalMeshComponent* SkeletalMeshComponent;

	UPROPERTY(BlueprintReadOnly, Category = "Grid")
	FGuid ObjectId;

	UPROPERTY(BlueprintReadOnly, Category = "Grid")
	EGridLevelObjectType ObjectType = EGridLevelObjectType::None;

	/** Initializes a standalone single-mesh preview from native typed placement identity. */
	void InitializePreviewObject(FGuid InObjectId, EGridLevelObjectType InObjectType, UStaticMesh* Mesh);

	/** Applies the canonical placed item's presentation, without gameplay state or collision. */
	void InitializeItemPreview(FGuid InObjectId, UStaticMesh* Mesh, const FTransform& VisualTransform,
		const FGridWeaponFinish& Finish, const FGridItemVisualEffectsConfig& Effects, bool bShowEffects);
	void SetItemEffectsVisible(bool bVisible);
	virtual void Destroyed() override;

	/** Renders StaticPart + all resolved moving parts using the same sparse instance overrides as runtime. */
	void InitializePreviewObjectFromDefinition(
		FGuid InObjectId,
		EGridLevelObjectType InObjectType,
		const UGridWorldObjectDefinitionAsset* Definition,
		const FGridWorldObjectInstanceConfig* InstanceConfig = nullptr);

	/** Typed monster preview entry point. */
	void InitializeMonsterPreviewObject(const FGridMonsterSpawnInstance& SpawnData, UGridMonsterDefinitionAsset* MonsterDefinition);

	UFUNCTION(BlueprintCallable, Category = "Preview")
	void SetHovered(bool bHovered);

	UFUNCTION(BlueprintCallable, Category = "Preview")
	void SetSelected(bool bSelected);

private:
	UPROPERTY(Transient)
	TObjectPtr<UGridItemVisualEffectsComponent> ItemEffectsComponent;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> FinishMaterials;

	void ResetStaticPreviewComponents();
	void RefreshStencilState();

	bool bIsHovered = false;
	bool bIsSelected = false;
};
