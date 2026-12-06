#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "GridArmamentLevel05StageCommandlet.generated.h"

UCLASS()
class GRIMROCKPROTOTYPEEDITOR_API UGridArmamentLevel05StageCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UGridArmamentLevel05StageCommandlet();
    virtual int32 Main(const FString& Params) override;
};
