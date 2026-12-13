#include "ResidenceVisitor.h"

#include "ResidenceDirector.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/StereoLayerComponent.h"
#include "Engine/Canvas.h"
#include "Engine/CanvasRenderTarget2D.h"
#include "Engine/Engine.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "IXRTrackingSystem.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

#if WITH_EDITOR
#include "AssetRegistry/AssetRegistryModule.h"
#include "Misc/PackageName.h"
#include "UObject/SavePackage.h"
#endif

namespace ResidenceInput
{
    constexpr TCHAR Directory[] = TEXT("/Game/Residence/Input/");
    constexpr TCHAR ContextName[] = TEXT("IMC_Residence");
    constexpr float EyeHeight = 157.f;

    bool HasTracking(UWorld& World)
    {
        return GEngine && GEngine->XRSystem.IsValid() &&
            GEngine->XRSystem->IsHeadTrackingAllowedForWorld(World);
    }

    FVector2D ApplyDeadZone(const FVector2D& Axis)
    {
        constexpr double DeadZone = 0.18;
        const double Length = Axis.Size();
        if (Length <= DeadZone)
        {
            return FVector2D::ZeroVector;
        }
        return (Axis / Length) * FMath::Min(1.0, (Length - DeadZone) / (1.0 - DeadZone));
    }
}

AResidenceVisitor::AResidenceVisitor()
{
    PrimaryActorTick.bCanEverTick = true;
    GetCapsuleComponent()->InitCapsuleSize(27.f, 88.f);
    bUseControllerRotationYaw = true;
    JumpMaxCount = 0;
    UCharacterMovementComponent* Movement = GetCharacterMovement();
    Movement->bOrientRotationToMovement = false;
    Movement->MaxWalkSpeed = 185.f;
    Movement->MaxAcceleration = 900.f;
    Movement->BrakingDecelerationWalking = 1050.f;
    Movement->MaxStepHeight = 12.f;

    TrackingOrigin = CreateDefaultSubobject<USceneComponent>(TEXT("TrackingOrigin"));
    TrackingOrigin->SetupAttachment(GetCapsuleComponent());
    Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("VisitorCamera"));
    Camera->SetupAttachment(TrackingOrigin);
    Camera->SetFieldOfView(86.f);
    Camera->bUsePawnControlRotation = true;
    Camera->bLockToHmd = false;
    // These per-camera overrides are blended only for the two-eye view.
    // Preserve the level's sky, direct lights and exposure on both paths.
    FPostProcessSettings& VR = Camera->PostProcessSettings;
    VR.bOverride_DynamicGlobalIlluminationMethod = true;
    VR.DynamicGlobalIlluminationMethod = EDynamicGlobalIlluminationMethod::None;
    VR.bOverride_ReflectionMethod = true;
    VR.ReflectionMethod = EReflectionMethod::None;
    VR.bOverride_AmbientOcclusionQuality = true;
    VR.AmbientOcclusionQuality = 20.f;
    VR.bOverride_MotionBlurAmount = true;
    VR.MotionBlurAmount = 0.f;
    VR.bOverride_BloomIntensity = true;
    VR.BloomIntensity = 0.f;
    VR.bOverride_LensFlareIntensity = true;
    VR.LensFlareIntensity = 0.f;
    Camera->SetPostProcessBlendWeight(0.f);
    BaseEyeHeight = ResidenceInput::EyeHeight - GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
    TrackingOrigin->SetRelativeLocation(FVector(0, 0, BaseEyeHeight));
}

void AResidenceVisitor::BeginPlay()
{
    Super::BeginPlay();
    Director = Cast<AResidenceDirector>(UGameplayStatics::GetActorOfClass(this, AResidenceDirector::StaticClass()));
    SetViewMode(ResidenceInput::HasTracking(*GetWorld()));
}

void AResidenceVisitor::SetViewMode(bool bUseHeadset)
{
    if (bInVR != bUseHeadset && Director.IsValid())
    {
        if (bUseHeadset)
        {
            bDesktopGuide = Director->bGuide;
        }
        Director->bGuide = !bUseHeadset && bDesktopGuide;
    }
    if (!bUseHeadset && GuideLayer)
    {
        GuideLayer->DestroyComponent();
        GuideLayer = nullptr;
    }
    bInVR = bUseHeadset;
    bTrackingCentered = false;
    bStickLatched = false;
    bUseControllerRotationYaw = !bInVR;
    Camera->bLockToHmd = bInVR;
    Camera->bUsePawnControlRotation = !bInVR;
    Camera->SetPostProcessBlendWeight(bInVR ? 1.f : 0.f);
    Camera->SetRelativeTransform(FTransform::Identity);
    TrackingOrigin->SetRelativeRotation(FRotator::ZeroRotator);
    GetCharacterMovement()->MaxWalkSpeed = bInVR ? 115.f : 185.f;

    // CharacterMovement keeps a small clearance between the capsule and the ground.
    const float Ground = -GetCapsuleComponent()->GetScaledCapsuleHalfHeight() -
        0.5f * (UCharacterMovementComponent::MIN_FLOOR_DIST + UCharacterMovementComponent::MAX_FLOOR_DIST);
    float Height = ResidenceInput::EyeHeight;
    if (bInVR)
    {
        UHeadMountedDisplayFunctionLibrary::SetTrackingOrigin(EHMDTrackingOrigin::LocalFloor);
        // Local-only runtimes report the head pose relative to eye level.
        if (UHeadMountedDisplayFunctionLibrary::GetTrackingOrigin() != EHMDTrackingOrigin::Local)
        {
            Height = 0.f;
        }
    }
    else
    {
        Camera->SetFieldOfView(86.f);
    }
    TrackingOrigin->SetRelativeLocation(FVector(0, 0, Ground + Height));
}

void AResidenceVisitor::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if (!IsLocallyControlled())
    {
        return;
    }
    const bool bTracking = ResidenceInput::HasTracking(*GetWorld());
    if (bTracking != bInVR)
    {
        SetViewMode(bTracking);
    }
    FQuat Orientation;
    FVector Position;
    if (!bInVR || !GEngine->XRSystem->GetCurrentPose(IXRTrackingSystem::HMDDeviceId, Orientation, Position))
    {
        bTrackingCentered = false;
        return;
    }

    // Keep the capsule beneath the headset. Cancel the initial room offset at
    // spawn and sweep subsequent physical steps against the apartment walls.
    if (!bTrackingCentered)
    {
        TrackingOrigin->SetRelativeRotation(FRotator(0, -Orientation.Rotator().Yaw, 0));
    }
    FVector Offset = TrackingOrigin->GetComponentTransform().TransformPosition(Position) - GetActorLocation();
    Offset.Z = 0;
    if (bTrackingCentered && !Offset.IsNearlyZero())
    {
        AddActorWorldOffset(Offset, true);
    }
    TrackingOrigin->AddWorldOffset(-Offset);
    bTrackingCentered = true;
}

void AResidenceVisitor::Walk(const FInputActionValue& Value)
{
    const FVector2D Axis = ResidenceInput::ApplyDeadZone(Value.Get<FVector2D>());
    const double Yaw = bInVR ? Camera->GetComponentRotation().Yaw : GetControlRotation().Yaw;
    const FRotationMatrix Heading(FRotator(0, Yaw, 0));
    AddMovementInput(Heading.GetUnitAxis(EAxis::X), Axis.Y);
    AddMovementInput(Heading.GetUnitAxis(EAxis::Y), Axis.X);
}

void AResidenceVisitor::Turn(FVector2D Degrees)
{
    if (!bInVR && Controller && !Controller->IsLookInputIgnored())
    {
        FRotator Rotation = Controller->GetControlRotation().GetNormalized();
        Rotation.Yaw += Degrees.X;
        Rotation.Pitch = FMath::Clamp(Rotation.Pitch + Degrees.Y, -84.0, 84.0);
        Controller->SetControlRotation(Rotation);
    }
}

void AResidenceVisitor::Look(const FInputActionValue& Value)
{
    Turn(Value.Get<FVector2D>() * 0.115);
}

void AResidenceVisitor::Stick(const FInputActionValue& Value)
{
    const FVector2D Axis = Value.Get<FVector2D>();
    if (!bInVR)
    {
        Turn(ResidenceInput::ApplyDeadZone(Axis) * (106.0 * GetWorld()->GetDeltaSeconds()));
        return;
    }

    // Require a return to centre before another snap or brightness step.
    if (Axis.SizeSquared() < 0.35 * 0.35)
    {
        bStickLatched = false;
    }
    if (bStickLatched || Axis.GetAbsMax() < 0.70)
    {
        return;
    }
    bStickLatched = true;
    if (FMath::Abs(Axis.X) > FMath::Abs(Axis.Y))
    {
        AddActorWorldRotation(FRotator(0, Axis.X > 0 ? 30 : -30, 0));
    }
    else
    {
        Dispatch(Axis.Y > 0 ? TEXT("Up") : TEXT("Down"));
    }
}

void AResidenceVisitor::Dispatch(FName Action)
{
    if (!Director.IsValid())
    {
        Director = Cast<AResidenceDirector>(UGameplayStatics::GetActorOfClass(this, AResidenceDirector::StaticClass()));
    }
    if (Director.IsValid())
    {
        Director->Request(Action);
        if (bInVR)
        {
            RefreshVRGuide();
        }
    }
}

void AResidenceVisitor::RefreshVRGuide()
{
    if (!Director->bGuide)
    {
        if (GuideLayer)
        {
            GuideLayer->SetVisibility(false);
        }
        return;
    }

    // A stereo overlay remains legible in either eye, even near a wall.
    // Allocate on first request and redraw only when an option changes.
    if (!GuideLayer)
    {
        auto* Target = UCanvasRenderTarget2D::CreateCanvasRenderTarget2D(
            this, UCanvasRenderTarget2D::StaticClass(), 1024, 576);
        if (!Target)
        {
            return;
        }
        Target->ClearColor = FLinearColor(.013f, .023f, .024f);
        Target->RenderTargetFormat = RTF_RGBA8_SRGB;
        Target->OnCanvasRenderTargetUpdate.AddDynamic(this, &AResidenceVisitor::DrawVRGuide);
        Target->UpdateResource();
        GuideLayer = NewObject<UStereoLayerComponent>(this);
        GuideLayer->SetupAttachment(Camera);
        GuideLayer->SetRelativeLocation(FVector(135, 0, -15));
        GuideLayer->SetQuadSize(FVector2D(112, 63));
        GuideLayer->bNoAlphaChannel = true;
        GuideLayer->SetTexture(Target);
        GuideLayer->RegisterComponent();
    }
    else
    {
        CastChecked<UCanvasRenderTarget2D>(GuideLayer->GetTexture())->FastUpdateResource();
        GuideLayer->MarkTextureForUpdate();
        GuideLayer->SetVisibility(true);
    }
}

void AResidenceVisitor::DrawVRGuide(UCanvas* Surface, int32 Width, int32 Height)
{
    if (!Surface || !Director.IsValid())
    {
        return;
    }
    const FLinearColor Gold(.95f, .665f, .31f);
    const FLinearColor Paper(.98f, .944f, .838f);
    auto Label = [&](float X, float Y, const FString& Text, FLinearColor Color, float MaxWidth)
    {
        UFont* Font = GEngine->GetMediumFont();
        const double Size = FMath::Min(2.05, MaxWidth / FMath::Max(1.0, Surface->K2_TextSize(Font, Text).X));
        Surface->K2_DrawText(Font, Text, FVector2D(X, Y), FVector2D(Size, Size), Color);
    };
    Label(48, 35, TEXT("A S T E R    /    0 1"), Gold, 400);
    Label(642, 35, TEXT("Right grip    Hide guide"), Paper, 334);
    Surface->K2_DrawLine({48, 100}, {Width - 48.0, 100}, 2.f, Gold);
    static const TCHAR* MotionKeys[] = {TEXT("Left stick"), TEXT("Right stick"), TEXT("Up / down"), TEXT("R trigger")};
    static const TCHAR* Motion[] = {TEXT("Walk"), TEXT("Snap turn"), TEXT("Brightness"), TEXT("Door")};
    static const TCHAR* Finishes[] = {TEXT("X    Floor"), TEXT("Y    Walls"), TEXT("A    Sofa"), TEXT("B    Lights")};
    for (int32 Index = 0; Index < 4; ++Index)
    {
        const float Y = 140.f + 82.f * Index;
        Label(48, Y, MotionKeys[Index], Gold, 170);
        Label(248, Y, Motion[Index], Paper, 210);
        Label(536, Y, Finishes[Index], Gold, 172);
        Label(732, Y, Director->Option(Index), Paper, 245);
    }
    Surface->K2_DrawLine({48, Height - 110.0}, {Width - 48.0, Height - 110.0}, 2.f, Gold);
    Label(48, Height - 78.f, TEXT("L trigger    Collection"), Paper, 405);
    Label(536, Height - 78.f, TEXT("L grip    Reset finishes"), Paper, 434);
}

void AResidenceVisitor::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
    Super::SetupPlayerInputComponent(PlayerInputComponent);
#if !WITH_EDITOR
    PlayerInputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AResidenceVisitor::ExitWalkthrough);
#endif
    auto* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
    const FString Path = FString(ResidenceInput::Directory) + ResidenceInput::ContextName +
        TEXT(".") + ResidenceInput::ContextName;
    auto* Context = LoadObject<UInputMappingContext>(nullptr, *Path);
    if (!ensureMsgf(Context, TEXT("Build residence input assets first.")))
    {
        return;
    }
    if (auto* PC = Cast<APlayerController>(Controller))
    {
        auto* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer());
        if (Subsystem && !Subsystem->HasMappingContext(Context))
        {
            Subsystem->AddMappingContext(Context, 0);
        }
    }

    // A single action can be reached through multiple devices. Bind each once.
    TSet<const UInputAction*> Bound;
    for (const FEnhancedActionKeyMapping& Mapping : Context->GetMappings())
    {
        const UInputAction* Action = Mapping.Action;
        if (!Action || Bound.Contains(Action))
        {
            continue;
        }
        Bound.Add(Action);
        const FName Id(*Action->GetName().RightChop(3)); // IA_<command>
        if (Id == TEXT("Walk"))
        {
            Input->BindAction(Action, ETriggerEvent::Triggered, this, &AResidenceVisitor::Walk);
        }
        else if (Id == TEXT("Look"))
        {
            Input->BindAction(Action, ETriggerEvent::Triggered, this, &AResidenceVisitor::Look);
        }
        else if (Id == TEXT("Stick"))
        {
            Input->BindAction(Action, ETriggerEvent::Triggered, this, &AResidenceVisitor::Stick);
            Input->BindAction(Action, ETriggerEvent::Completed, this, &AResidenceVisitor::Stick);
        }
        else
        {
            Input->BindAction(Action, ETriggerEvent::Started, this, &AResidenceVisitor::Dispatch, Id);
        }
    }
}

void AResidenceVisitor::ExitWalkthrough()
{
    UKismetSystemLibrary::QuitGame(this, Cast<APlayerController>(Controller), EQuitPreference::Quit, false);
}

#if WITH_EDITOR
namespace ResidenceInput
{
    template<typename T>
    T* GetOrCreate(const FString& Name)
    {
        const FString PackageName = FString(Directory) + Name;
        if (FPackageName::DoesPackageExist(PackageName))
        {
            return LoadObject<T>(nullptr, *(PackageName + TEXT(".") + Name));
        }
        T* Asset = NewObject<T>(CreatePackage(*PackageName), *Name, RF_Public | RF_Standalone);
        FAssetRegistryModule::AssetCreated(Asset);
        return Asset;
    }

    bool Save(UObject* Asset)
    {
        UPackage* Package = Asset->GetOutermost();
        const FString Filename = FPackageName::LongPackageNameToFilename(
            Package->GetName(), FPackageName::GetAssetPackageExtension());
        FSavePackageArgs Args;
        Args.TopLevelFlags = RF_Public | RF_Standalone;
        return UPackage::SavePackage(Package, Asset, *Filename, Args);
    }
}

bool AResidenceVisitor::BuildInputAssets()
{
    // OpenXR builds its action sets before pawn possession. These bindings
    // must be persistent assets in Enhanced Input's default mapping contexts.
    auto* Context = ResidenceInput::GetOrCreate<UInputMappingContext>(ResidenceInput::ContextName);
    if (!Context)
    {
        return false;
    }
    Context->ContextDescription = FText::FromString(TEXT("Residence walkthrough"));
    Context->UnmapAll();
    struct FCommand
    {
        FString Name;
        TArray<FKey> Keys;
        EInputActionValueType Type = EInputActionValueType::Boolean;
    };
    const FCommand Commands[] = {
        {TEXT("Walk"), {EKeys::W, EKeys::A, EKeys::S, EKeys::D, EKeys::Gamepad_Left2D, EKeys::OculusTouch_Left_Thumbstick_2D}, EInputActionValueType::Axis2D},
        {TEXT("Look"), {EKeys::Mouse2D}, EInputActionValueType::Axis2D},
        {TEXT("Stick"), {EKeys::Gamepad_Right2D, EKeys::OculusTouch_Right_Thumbstick_2D}, EInputActionValueType::Axis2D},
        {TEXT("Use"), {EKeys::E, EKeys::LeftMouseButton, EKeys::Gamepad_RightTrigger, EKeys::OculusTouch_Right_Trigger_Click}},
        {TEXT("Floor"), {EKeys::One, EKeys::Gamepad_FaceButton_Left, EKeys::OculusTouch_Left_X_Click}},
        {TEXT("Wall"), {EKeys::Two, EKeys::Gamepad_FaceButton_Top, EKeys::OculusTouch_Left_Y_Click}},
        {TEXT("Sofa"), {EKeys::Three, EKeys::Gamepad_FaceButton_Bottom, EKeys::OculusTouch_Right_A_Click}},
        {TEXT("Preset"), {EKeys::Four, EKeys::Gamepad_LeftTrigger, EKeys::OculusTouch_Left_Trigger_Click}},
        {TEXT("Lights"), {EKeys::L, EKeys::Gamepad_FaceButton_Right, EKeys::OculusTouch_Right_B_Click}},
        {TEXT("Up"), {EKeys::MouseScrollUp, EKeys::Equals, EKeys::Add, EKeys::Gamepad_DPad_Up}},
        {TEXT("Down"), {EKeys::MouseScrollDown, EKeys::Hyphen, EKeys::Subtract, EKeys::Gamepad_DPad_Down}},
        {TEXT("Reset"), {EKeys::R, EKeys::Gamepad_LeftShoulder, EKeys::OculusTouch_Left_Grip_Click}},
        {TEXT("Guide"), {EKeys::H, EKeys::Gamepad_RightShoulder, EKeys::OculusTouch_Right_Grip_Click}}
    };
    for (const FCommand& Command : Commands)
    {
        auto* Action = ResidenceInput::GetOrCreate<UInputAction>(TEXT("IA_") + Command.Name);
        if (!Action)
        {
            return false;
        }
        Action->ActionDescription = FText::FromString(Command.Name);
        Action->ValueType = Command.Type;
        if (Command.Name == TEXT("Walk"))
        {
            Action->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;
        }
        if (!ResidenceInput::Save(Action))
        {
            return false;
        }
        for (const FKey& Key : Command.Keys)
        {
            FEnhancedActionKeyMapping& Binding = Context->MapKey(Action, Key);
            if (Key == EKeys::A || Key == EKeys::S)
            {
                Binding.Modifiers.Add(NewObject<UInputModifierNegate>(Context));
            }
            if (Key == EKeys::W || Key == EKeys::S)
            {
                Binding.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(Context));
            }
        }
    }
    return ResidenceInput::Save(Context);
}
#endif
