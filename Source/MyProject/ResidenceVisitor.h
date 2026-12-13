#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ResidenceVisitor.generated.h"

class AResidenceDirector;
class UCameraComponent;
class UCanvas;
class UStereoLayerComponent;
struct FInputActionValue;

/** A single standing visitor for desktop and tracked OpenXR walkthroughs. */
UCLASS()
class MYPROJECT_API AResidenceVisitor : public ACharacter
{
    GENERATED_BODY()

public:
    AResidenceVisitor();
    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintPure, Category = "Residence")
    bool IsInVR() const { return bInVR; }

#if WITH_EDITOR
    /** Create the persistent mapping context before the first OpenXR session. */
    static bool BuildInputAssets();
#endif

protected:
    virtual void BeginPlay() override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
    UPROPERTY(VisibleAnywhere, Category = "Residence")
    TObjectPtr<USceneComponent> TrackingOrigin;

    UPROPERTY(VisibleAnywhere, Category = "Residence")
    TObjectPtr<UCameraComponent> Camera;

    UPROPERTY(Transient)
    TObjectPtr<UStereoLayerComponent> GuideLayer;

    TWeakObjectPtr<AResidenceDirector> Director;
    bool bInVR = false;
    bool bStickLatched = false;
    bool bTrackingCentered = false;
    bool bDesktopGuide = true;

    void SetViewMode(bool bUseHeadset);
    void Walk(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void Stick(const FInputActionValue& Value);
    void Turn(FVector2D Degrees);
    void Dispatch(FName Action);
    void ExitWalkthrough();
    void RefreshVRGuide();

    UFUNCTION()
    void DrawVRGuide(UCanvas* Surface, int32 Width, int32 Height);
};
