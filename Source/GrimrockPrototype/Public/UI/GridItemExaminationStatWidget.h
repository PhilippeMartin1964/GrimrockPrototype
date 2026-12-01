#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "UI/GridInventoryUiTypes.h"
#include "GridItemExaminationStatWidget.generated.h"

class UImage;
class UTextBlock;
class UTexture2D;

/** One Designer-authored absolute item characteristic; no comparison columns. */
UCLASS(BlueprintType, Blueprintable)
class GRIMROCKPROTOTYPE_API UGridItemExaminationStatWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	bool PresentFact(const FGridWeaponTooltipFact& Fact);

protected:
	/** Reuse existing textures by stable StatId; independent Designer styling. */
	UPROPERTY(EditDefaultsOnly, Category="Inspection|Designer")
	TMap<FName, TObjectPtr<UTexture2D>> StatIconTextures;

	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UImage> Image_StatIcon;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Label;
	UPROPERTY(meta=(BindWidget))
	TObjectPtr<UTextBlock> Text_Value;
};
