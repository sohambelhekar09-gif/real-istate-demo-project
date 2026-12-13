#pragma once

#include "CoreMinimal.h"

#if !UE_BUILD_SHIPPING
/** Standalone walkthrough check. Advances once per frame without blocking the game thread. */
class FResidenceCheck
{
public:
    bool Tick();

private:
    enum class EStage { Begin, Walk, Finish, Approach, Open, Obstruct, Close };
    EStage Stage = EStage::Begin;
    double Deadline = FPlatformTime::Seconds() + 90.0;
    double Next = 0;
    FVector Start = FVector::ZeroVector;
    FVector Threshold = FVector::ZeroVector;
    FVector Across = FVector::ZeroVector;
    int32 DoorIndex = 0;
    int32 Failures = 0;

    void Expect(bool bPassed, const FString& Label);
    bool Stop(const TCHAR* Error = nullptr);
};
#endif
