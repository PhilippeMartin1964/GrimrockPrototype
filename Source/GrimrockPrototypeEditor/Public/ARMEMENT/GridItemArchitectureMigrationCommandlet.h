#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "GridItemArchitectureMigrationCommandlet.generated.h"

/** OPT01: capture or verify the native authoring witness; no package writes. */
UCLASS()
class GRIMROCKPROTOTYPEEDITOR_API UGridItemArchitectureMigrationCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    UGridItemArchitectureMigrationCommandlet();
    virtual int32 Main(const FString& Params) override;
};
