#include "ResidenceDirector.h"

#if WITH_EDITOR
#include "ResidenceVisitor.h"
#include "AssetCompilingManager.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Misc/DelayedAutoRegister.h"
#include "Containers/Ticker.h"
#include "UnrealClient.h"

namespace
{
    // Capture real gameplay frames from fixed viewpoints so that changes in
    // aperture, collision, surface scale or exposure can be compared visually.
    struct FApartmentCamera
    {
        const TCHAR* File;
        FVector Feet;
        double Pitch;
        double Yaw;
        FName Action;
    };

    const FDelayedAutoRegisterHelper PreviewRegistration(EDelayedRegisterRunPhase::EndOfEngineInit, []
    {
        if (GIsEditor || IsRunningCommandlet() || !FParse::Param(FCommandLine::Get(),TEXT("ResidencePreview"))) return;
        FTSTicker::GetCoreTicker().AddTicker(TEXT("ResidencePreview"),0.f,
            [Index=0,Frames=0,Start=FPlatformTime::Seconds()](float) mutable
            {
                if (FPlatformTime::Seconds()-Start>420.)
                {
                    FPlatformMisc::RequestExitWithStatus(false,1,TEXT("Preview timed out"));
                    return false;
                }
                UWorld* W=nullptr;
                for (const auto& C : GEngine->GetWorldContexts()) if (C.WorldType==EWorldType::Game) W=C.World();
                if (!W || !W->HasBegunPlay() || !W->GetFirstPlayerController() ||
                    FAssetCompilingManager::Get().GetNumRemainingAssets()>0 || FScreenshotRequest::IsScreenshotRequested()) return true;
                TActorIterator<AResidenceDirector> D(W);
                auto* PC=W->GetFirstPlayerController();
                auto* Player=Cast<AResidenceVisitor>(PC->GetPawn());
                if (!D || !Player) return true;
                const FApartmentCamera Views[]={
                    {TEXT("01-Arrival"),{342,150,91},-8,-37,NAME_None},
                    {TEXT("02-Living"),{470,203,91},-8,-60,TEXT("Guide")},
                    {TEXT("03-Grove"),{470,203,91},-8,-60,TEXT("Preset")},
                    {TEXT("04-Kitchen"),{500,146,91},-9,-140,TEXT("Reset")},
                    {TEXT("05-Bedroom"),{637,412,91},-10,58,NAME_None},
                    {TEXT("06-Bath"),{316,410,91},-10,112,NAME_None},
                    {TEXT("07-Terrace"),{1140,346,91},-7,-79,NAME_None}
                };
                if (Index>=UE_ARRAY_COUNT(Views))
                {
                    FPlatformMisc::RequestExit(false,TEXT("Apartment preview complete"));
                    return false;
                }
                const auto& V=Views[Index];
                if (Frames==0)
                {
                    if (!V.Action.IsNone()) D->Request(V.Action);
                    D->MessageEnd=0;
                    Player->SetActorLocation(V.Feet,false,nullptr,ETeleportType::TeleportPhysics);
                    PC->SetControlRotation(FRotator(V.Pitch,V.Yaw,0));
                    UE_LOG(LogTemp,Display,TEXT("Aster preview | %s"),V.File);
                }
                if (++Frames>=(Index==0 ? 85 : 52))
                {
                    const FString Dir=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Preview"));
                    IFileManager::Get().MakeDirectory(*Dir,true);
                    FScreenshotRequest::RequestScreenshot(Dir/(FString(V.File)+TEXT(".png")),false,false);
                    Frames=0;
                    ++Index;
                }
                return true;
            });
    });
}
#endif
