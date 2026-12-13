#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "ResidenceDirector.generated.h"

class AStaticMeshActor;
class UMaterialInterface;
class ALight;

USTRUCT(BlueprintType)
struct FResidenceDoor
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) TObjectPtr<AStaticMeshActor> Panel;
    UPROPERTY(EditAnywhere) FVector Travel = FVector::ZeroVector;
    UPROPERTY(EditAnywhere) FString Title;
    FVector Closed = FVector::ZeroVector;
    float Position = 0;
    bool bOpen = false;
};

UCLASS()
class MYPROJECT_API AResidenceDirector : public AActor
{
    GENERATED_BODY()
public:
    AResidenceDirector();
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditAnywhere, Category="Residence") TArray<TObjectPtr<UMaterialInterface>> Floors;
    UPROPERTY(EditAnywhere, Category="Residence") TArray<TObjectPtr<UMaterialInterface>> Walls;
    UPROPERTY(EditAnywhere, Category="Residence") TArray<TObjectPtr<UMaterialInterface>> Fabrics;
    UPROPERTY(EditAnywhere, Category="Residence") TObjectPtr<UMaterialInterface> LampOff;
    UPROPERTY(EditAnywhere, Category="Residence") TArray<FResidenceDoor> Doors;
    UPROPERTY(EditAnywhere, Category="Residence") TArray<TObjectPtr<ALight>> Lamps;

    UFUNCTION(BlueprintImplementableEvent, Category="Residence") void Request(FName Action);
    UFUNCTION(BlueprintCallable, Category="Residence") void UseNearest();
    UFUNCTION(BlueprintCallable, Category="Residence") void ChangeFinish(FName Action);
    UFUNCTION(BlueprintCallable, Category="Residence") void AdjustLighting(FName Action);
    UFUNCTION(BlueprintCallable, Category="Residence") void TourOptions(FName Action);

    int32 Floor = 0, Wall = 0, Sofa = 0, Scheme = -1;
    int32 Brightness = 75;
    bool bLit = true, bGuide = true;
    FString Message;
    double MessageEnd = 0;
    int32 NearestDoor() const;
    FString Room() const;
    FString Option(int32 Kind) const;
private:
    void Apply();
    void Notify(const FString& Text);
    struct FSlot
    {
        TWeakObjectPtr<class UStaticMeshComponent> Mesh;
        int32 Index;
        FName Group;
        TWeakObjectPtr<UMaterialInterface> Original;
    };
    TArray<FSlot> Slots;
    TArray<float> Watts;
};

UCLASS()
class MYPROJECT_API AResidenceHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
private:
    TWeakObjectPtr<AResidenceDirector> Director;
};

UCLASS()
class MYPROJECT_API AResidenceMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    AResidenceMode();
};
