#include "ResidenceCheck.h"

#if !UE_BUILD_SHIPPING
#include "ResidenceDirector.h"
#include "ResidenceVisitor.h"
#include "Components/CapsuleComponent.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Containers/Ticker.h"
#include "Engine/Engine.h"
#include "Engine/Light.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Materials/MaterialInterface.h"
#include "Misc/CommandLine.h"
#include "Misc/DelayedAutoRegister.h"

namespace
{
    const FDelayedAutoRegisterHelper RegisterResidenceCheck(EDelayedRegisterRunPhase::EndOfEngineInit, []
    {
        const TCHAR* Args = FCommandLine::Get();
        if (!GIsEditor && !IsRunningCommandlet() && FParse::Param(Args, TEXT("game")) &&
            FParse::Param(Args, TEXT("ResidenceCheck")))
        {
            UE_LOG(LogTemp, Display, TEXT("ResidenceCheck | Starting standalone verification"));
            FTSTicker::GetCoreTicker().AddTicker(TEXT("ResidenceCheck"), 0.f,
                [Run = FResidenceCheck()](float) mutable { return Run.Tick(); });
        }
    });

    bool MatchesFinish(UWorld* World, FName Slot, UMaterialInterface* Expected)
    {
        int32 Count = 0;
        for (TActorIterator<AStaticMeshActor> It(World); It; ++It)
        {
            const auto* Mesh = It->GetStaticMeshComponent();
            if (!Mesh || !Mesh->GetStaticMesh()) continue;
            const auto& Materials = Mesh->GetStaticMesh()->GetStaticMaterials();
            for (int32 Index = 0; Index < Materials.Num(); ++Index)
            {
                if (Materials[Index].MaterialSlotName != Slot) continue;
                if (Mesh->GetMaterial(Index) != Expected) return false;
                ++Count;
            }
        }
        return Expected && Count > 0;
    }
}

void FResidenceCheck::Expect(bool bPassed, const FString& Label)
{
    if (!bPassed) ++Failures;
    UE_LOG(LogTemp, Display, TEXT("ResidenceCheck | %s | %s"), bPassed ? TEXT("PASS") : TEXT("FAIL"), *Label);
}

bool FResidenceCheck::Stop(const TCHAR* Error)
{
    if (Error) Expect(false, Error);
    UE_LOG(LogTemp, Display, TEXT("ResidenceCheck RESULT %s | %d failures"), Failures ? TEXT("FAIL") : TEXT("PASS"), Failures);
    FPlatformMisc::RequestExitWithStatus(false, Failures ? 1 : 0, TEXT("ResidenceCheck"));
    return false;
}

bool FResidenceCheck::Tick()
{
    if (FPlatformTime::Seconds() >= Deadline) return Stop(TEXT("Timed out after 90 seconds"));
    UWorld* World = nullptr;
    for (const FWorldContext& Context : GEngine->GetWorldContexts())
    {
        if (Context.WorldType == EWorldType::Game) World = Context.World();
    }
    if (!World || !World->HasBegunPlay() || World->GetTimeSeconds() < FMath::Max(Next, 0.45)) return true;
    auto* PC = World->GetFirstPlayerController();
    auto* Player = PC ? Cast<AResidenceVisitor>(PC->GetPawn()) : nullptr;
    TActorIterator<AResidenceDirector> Found(World);
    if (!Player || !Found) return Stop(TEXT("Missing possessed visitor or director"));
    AResidenceDirector& D = **Found;
    const double Now = World->GetTimeSeconds();
    auto Key = [PC](const FKey& Button, bool bDown)
    {
        PC->InputKey(FInputKeyEventArgs::CreateSimulated(Button, bDown ? IE_Pressed : IE_Released, bDown ? 1.f : 0.f));
    };
    auto Advance = [&](EStage To, double Delay)
    {
        Next = Now + Delay;
        Stage = To;
        return true;
    };
    if (Stage == EStage::Begin)
    {
        Start = Player->GetActorLocation();
        Expect(Player->GetCharacterMovement()->IsMovingOnGround(), TEXT("Visitor spawned on a walkable floor"));
        if (D.Doors.Num() != 3 || D.Floors.Num() != 3 || D.Walls.Num() != 3 || D.Fabrics.Num() != 3 || D.Lamps.IsEmpty())
            return Stop(TEXT("Expected three doors, three options per finish and working lamps"));
        Expect(MatchesFinish(World, TEXT("Floor"), D.Floors[0]) && MatchesFinish(World, TEXT("Wall"), D.Walls[0]) &&
            MatchesFinish(World, TEXT("Sofa"), D.Fabrics[0]), TEXT("Initial mesh materials"));
        Key(EKeys::W, true);
        return Advance(EStage::Walk, .32);
    }
    if (Stage == EStage::Walk)
    {
        Key(EKeys::W, false);
        const double Distance = FVector::Dist2D(Start, Player->GetActorLocation());
        Expect(Distance > 8.0, FString::Printf(TEXT("W walked %.1f cm"), Distance));
        for (const FKey& K : {EKeys::One, EKeys::Two, EKeys::Three, EKeys::L}) Key(K, true);
        return Advance(EStage::Finish, .12);
    }
    if (Stage == EStage::Finish)
    {
        for (const FKey& K : {EKeys::One, EKeys::Two, EKeys::Three, EKeys::L}) Key(K, false);
        Expect(D.Floor == 1 && MatchesFinish(World, TEXT("Floor"), D.Floors[1]), TEXT("1 changes floor material"));
        Expect(D.Wall == 1 && MatchesFinish(World, TEXT("Wall"), D.Walls[1]), TEXT("2 changes paint material"));
        Expect(D.Sofa == 1 && MatchesFinish(World, TEXT("Sofa"), D.Fabrics[1]), TEXT("3 changes upholstery"));
        bool bDark = !D.bLit;
        for (ALight* Light : D.Lamps) bDark &= Light && Light->GetLightComponent()->Intensity == 0.f;
        Expect(bDark, TEXT("L turns off every controlled light"));
        D.Request(TEXT("Up"));
        TArray<float> High;
        for (ALight* Light : D.Lamps)
        {
            if (!Light) return Stop(TEXT("Missing light actor"));
            High.Add(Light->GetLightComponent()->Intensity);
        }
        D.Request(TEXT("Down"));
        bool bDimmed = D.bLit && D.Brightness == 75;
        for (int32 i = 0; i < D.Lamps.Num(); ++i)
        {
            const float Power = D.Lamps[i]->GetLightComponent()->Intensity;
            bDimmed &= Power > 0.f && Power < High[i];
        }
        Expect(bDimmed, TEXT("Blueprint raises and lowers light intensities"));
        D.Request(TEXT("Preset"));
        Expect(D.Scheme == 0 && D.Brightness == 60, TEXT("Collection changes lighting and finishes"));
        D.Request(TEXT("Reset"));
        Expect(D.Scheme == -1 && D.Brightness == 75 && MatchesFinish(World, TEXT("Floor"), D.Floors[0]) &&
            MatchesFinish(World, TEXT("Wall"), D.Walls[0]) && MatchesFinish(World, TEXT("Sofa"), D.Fabrics[0]),
            TEXT("Reset restores all three mesh finishes and light settings"));
        return Advance(EStage::Approach, .1);
    }

    const FResidenceDoor& Door = D.Doors[DoorIndex];
    if (!Door.Panel) return Stop(TEXT("Door panel missing"));
    auto ThroughDoor = [&]()
    {
        FHitResult Hit;
        const FCollisionQueryParams Params(TEXT("ResidenceDoorCheck"), false, Player);
        World->SweepSingleByChannel(Hit, Threshold - Across, Threshold + Across, FQuat::Identity,
            ECC_Pawn, Player->GetCapsuleComponent()->GetCollisionShape(), Params);
        return Hit.GetActor();
    };
    if (Stage == EStage::Approach)
    {
        Threshold = FVector(Door.Closed.X, Door.Closed.Y, 90.2);
        Across = (FMath::Abs(Door.Travel.X) > FMath::Abs(Door.Travel.Y) ? FVector::RightVector : FVector::ForwardVector) * 65.;
        Player->GetCharacterMovement()->StopMovementImmediately();
        Player->SetActorLocation(Threshold - Across, false, nullptr, ETeleportType::TeleportPhysics);
        Expect(!Door.bOpen && ThroughDoor() == Door.Panel.Get(), Door.Title + TEXT(" blocks a closed passage"));
        Key(EKeys::E, true);
        return Advance(EStage::Open, 1.08);
    }
    if (Stage == EStage::Open)
    {
        Key(EKeys::E, false);
        Expect(Door.bOpen && Door.Panel->GetActorLocation().Equals(Door.Closed + Door.Travel, .2) && !ThroughDoor(),
            Door.Title + TEXT(" opens fully with E and clears a capsule"));
        Player->SetActorLocation(Threshold, true);
        Expect(Player->GetActorLocation().Equals(Threshold, 2.), Door.Title + TEXT(" allows entry"));
        D.Request(TEXT("Use"));
        Expect(!Door.bOpen, Door.Title + TEXT(" received close request"));
        return Advance(EStage::Obstruct, .16);
    }
    if (Stage == EStage::Obstruct)
    {
        Expect(Door.bOpen && Door.Position >= .99f, Door.Title + TEXT(" reverses for a visitor in the doorway"));
        Player->SetActorLocation(Threshold + Across, true);
        Expect(Player->GetActorLocation().Equals(Threshold + Across, 2.), Door.Title + TEXT(" allows full passage"));
        D.Request(TEXT("Use"));
        return Advance(EStage::Close, 1.08);
    }
    Expect(!Door.bOpen && ThroughDoor() == Door.Panel.Get(), Door.Title + TEXT(" closes once clear"));
    if (++DoorIndex < D.Doors.Num()) return Advance(EStage::Approach, .05);
    Player->SetActorLocation(Start, false, nullptr, ETeleportType::TeleportPhysics);
    D.Request(TEXT("Reset"));
    return Stop();
}
#endif
