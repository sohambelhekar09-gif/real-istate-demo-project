#pragma once
#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "BuildResidenceCommandlet.generated.h"

UCLASS()
class UBuildResidenceCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    UBuildResidenceCommandlet();
    virtual int32 Main(const FString& Params) override;
};
