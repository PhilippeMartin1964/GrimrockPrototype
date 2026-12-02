#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Runtime/Combat/GridCombatTypes.h"
#include "GridItemExaminationActionWidget.generated.h"

class UImage;
class UTextBlock;
struct FGridResolvedItem;

/** Transient formatted view of one resolved action, not a gameplay definition. */
struct GRIMROCKPROTOTYPE_API FGridItemExaminationActionText
{
	FText Cost;
	FText Usage;
	FText Effects;
	FText Conditions;

	static FText BuildCost(const FGridCombatActionDefinition& Action);
	static FText BuildName(const FGridCombatActionDefinition& Action, const FGridResolvedItem& Item);
	static FText BuildDescription(const FGridCombatActionDefinition& Action, const FGridResolvedItem& Item);
	static FGridItemExaminationActionText Build(const FGridCombatActionDefinition& Action);
};

/** Designer owns the entire action row. No tooltip dependency or action execution. */
UCLASS(BlueprintType, Blueprintable)
class GRIMROCKPROTOTYPE_API UGridItemExaminationActionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	bool PresentAction(const FGridCombatActionDefinition& Action, const FGridResolvedItem& Item);

protected:
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_ActionIcon;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_ActionName;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_ActionDescription;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_ActionCost;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_ActionUsage;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_ActionEffects;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_ActionConditions;
};
