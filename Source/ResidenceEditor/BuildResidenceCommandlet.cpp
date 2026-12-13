#include "BuildResidenceCommandlet.h"
#include "ResidenceAssets.h"
#include "MyProject/ResidenceDirector.h"
#include "MyProject/ResidenceVisitor.h"
#include "Engine/World.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Editor/UnrealEdTypes.h"
#include "Engine/ExponentialHeightFog.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Engine/PointLight.h"
#include "Engine/PostProcessVolume.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/WorldSettings.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Serialization/JsonSerializer.h"

UBuildResidenceCommandlet::UBuildResidenceCommandlet()
{
    IsEditor=true;
    IsClient=false;
    IsServer=false;
    LogToConsole=true;
}

int32 UBuildResidenceCommandlet::Main(const FString& Params)
{
    using namespace Residence;
    FString Json;
    FRow Data;
    if (!FFileHelper::LoadFileToString(Json,*(FPaths::ProjectSavedDir()/TEXT("Residence/scene.json"))) ||
        !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Json),Data)) return 1;

    if (!AResidenceVisitor::BuildInputAssets()) return 2;
    UClass* Class=MakeBlueprint();
    if (!Class) return 3;
    const FPalette M=MakePalette(Data->GetObjectField(TEXT("materials")));
    auto* P=Package(TEXT("Aster"));
    UWorld* W=UWorld::CreateWorld(EWorldType::Editor,false,TEXT("Aster"),P);
    W->SetFlags(RF_Public|RF_Standalone);
    P->SetPackageFlags(PKG_ContainsMap);
    W->GetWorldSettings()->DefaultGameMode=AResidenceMode::StaticClass();
    FLevelViewportInfo& Perspective=W->EditorViews[ELevelViewportType::LVT_Perspective];
    Perspective.CamPosition=FVector(342,150,157);
    Perspective.CamRotation=FRotator(-8,-37,0);
    Perspective.CamUpdated=true;
    auto* Start=W->SpawnActor<APlayerStart>(FVector(342,150,92), Perspective.CamRotation);
    Start->SetActorLabel(TEXT("01 | Arrival"));
    auto* D=W->SpawnActor<AResidenceDirector>(Class,FVector::ZeroVector,FRotator::ZeroRotator);
    D->SetActorLabel(TEXT("Design options"));
    D->Floors={M[TEXT("Marble")],M[TEXT("Oak")],M[TEXT("Smoked")]};
    D->Walls={M[TEXT("Chalk")],M[TEXT("Sage")],M[TEXT("Blush")]};
    D->Fabrics={M[TEXT("Sofa")],M[TEXT("Juniper")],M[TEXT("Cognac")]};
    D->LampOff=M[TEXT("Ivory")];

    for (const auto& Item:Data->GetArrayField(TEXT("meshes")))
    {
        auto Row=Item->AsObject();
        UStaticMesh* SM=MakeMesh(Row,M);
        auto* A=W->SpawnActor<AStaticMeshActor>(Vec(Row,TEXT("origin")),FRotator::ZeroRotator);
        A->SetActorLabel(Row->GetStringField(TEXT("name")));
        A->SetFolderPath(*Row->GetStringField(TEXT("folder")));
        auto* C=A->GetStaticMeshComponent();
        C->UnregisterComponent();
        if (Row->HasField(TEXT("travel")))
        {
            C->SetMobility(EComponentMobility::Movable);
            FResidenceDoor& Door=D->Doors.AddDefaulted_GetRef();
            Door.Panel=A;
            Door.Travel=Vec(Row,TEXT("travel"));
            Door.Title=Row->GetStringField(TEXT("title"));
        }
        C->SetStaticMesh(SM);
        C->SetCastShadow(Row->GetBoolField(TEXT("shadow")));
        C->SetCollisionProfileName(Row->GetArrayField(TEXT("collision")).IsEmpty() ? TEXT("NoCollision") : TEXT("BlockAll"));
        C->RegisterComponent();
    }

    W->SpawnActor<ASkyAtmosphere>()->SetActorLabel(TEXT("Clear sky"));
    auto* Mist=W->SpawnActor<AExponentialHeightFog>();
    Mist->SetActorLabel(TEXT("Distant haze"));
    Mist->GetComponent()->SetStartDistance(820.f);
    Mist->GetComponent()->SetFogDensity(.048f);
    Mist->GetComponent()->SetFogHeightFalloff(.098f);
    Mist->GetComponent()->SetFogInscatteringColor(FLinearColor(.75f,.845f,.9f));
    Mist->GetComponent()->SetFogMaxOpacity(.94f);
    auto* Sun=W->SpawnActor<ADirectionalLight>(FVector(800,-260,510),FRotator(-17,-152,0));
    Sun->SetActorLabel(TEXT("West sun"));
    Sun->SetMobility(EComponentMobility::Movable);
    Sun->GetComponent()->SetAtmosphereSunLight(true);
    Sun->GetComponent()->SetLightSourceAngle(2.9f);
    Sun->GetComponent()->SetIntensity(14.f);
    Sun->GetComponent()->SetLightColor(FLinearColor(1,.888f,.735f));
    auto* Sky=W->SpawnActor<ASkyLight>();
    Sky->SetActorLabel(TEXT("Sky fill"));
    Sky->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sky->GetLightComponent()->SetIntensity(1.55f);
    Sky->GetLightComponent()->SetLowerHemisphereColor(FLinearColor(.1f,.09f,.08f));
    auto* PP=W->SpawnActor<APostProcessVolume>();
    PP->SetActorLabel(TEXT("Interior exposure"));
    PP->bUnbound=true;
    auto& FX=PP->Settings;
    FX.bOverride_AutoExposureMinBrightness=FX.bOverride_AutoExposureMaxBrightness=true;
    FX.AutoExposureMinBrightness=.1f;
    FX.AutoExposureMaxBrightness=2.5f;
    FX.bOverride_AutoExposureBias=true;
    FX.AutoExposureBias=.25f;
    FX.bOverride_MotionBlurAmount=true;
    FX.MotionBlurAmount=0;
    FX.bOverride_BloomIntensity=true;
    FX.BloomIntensity=.22f;
    FX.bOverride_VignetteIntensity=true;
    FX.VignetteIntensity=.22f;
    for (const auto& Item:Data->GetArrayField(TEXT("lights")))
    {
        FRow Row=Item->AsObject();
        auto* A=W->SpawnActor<APointLight>(Vec(Row,TEXT("pos")),FRotator::ZeroRotator);
        A->SetMobility(EComponentMobility::Movable);
        A->SetActorLabel(Row->GetStringField(TEXT("name")));
        A->SetFolderPath(TEXT("Light"));
        auto* C=CastChecked<UPointLightComponent>(A->GetLightComponent());
        C->SetUseInverseSquaredFalloff(false);
        C->SetAttenuationRadius(Row->GetNumberField(TEXT("radius")));
        C->SetLightFalloffExponent(2.f);
        C->SetSourceRadius(18);
        C->SetCastShadows(A->GetActorLabel()==TEXT("Living"));
        C->SetSpecularScale(.28f);
        const bool bDay=Row->GetBoolField(TEXT("day"));
        C->SetLightColor(bDay ? FLinearColor(.87f,.94f,1) : FLinearColor(1.f,.737f,.475f));
        C->SetIntensity(Row->GetNumberField(TEXT("power")));
        if (!bDay) D->Lamps.Add(A);
    }
    Save(W);
    UE_LOG(LogTemp,Display,TEXT("ASTER SAVED | %d doors | %d light controls"),D->Doors.Num(),D->Lamps.Num());
    W->DestroyWorld(false);
    return 0;
}
