#include "ResidenceDirector.h"
#include "ResidenceVisitor.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StaticMesh.h"
#include "Engine/Light.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "EngineUtils.h"
#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"

AResidenceMode::AResidenceMode()
{
    DefaultPawnClass = AResidenceVisitor::StaticClass();
    HUDClass = AResidenceHUD::StaticClass();
}

AResidenceDirector::AResidenceDirector()
{
    PrimaryActorTick.bCanEverTick = true;
}

void AResidenceDirector::BeginPlay()
{
    Super::BeginPlay();
    for (FResidenceDoor& D : Doors)
        if (D.Panel) D.Closed = D.Panel->GetActorLocation();
    for (ALight* Lamp : Lamps)
        Watts.Add(Lamp ? Lamp->GetLightComponent()->Intensity / .75f : 0.f);

    // The slot names survive cooking and allow multiple furniture pieces to share a switch.
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It)
    {
        UStaticMeshComponent* C = It->GetStaticMeshComponent();
        if (!C || !C->GetStaticMesh()) continue;
        const auto& Mats = C->GetStaticMesh()->GetStaticMaterials();
        for (int32 i = 0; i < Mats.Num(); ++i)
        {
            const FName Key = Mats[i].MaterialSlotName;
            if (Key == "Floor" || Key == "Wall" || Key == "Sofa" || Key == "Lamp")
                Slots.Add({C,i,Key,C->GetMaterial(i)});
        }
    }
    Apply();
    UE_LOG(LogTemp,Display,TEXT("Aster | %d finish slots, %d doors, %d lamps"),Slots.Num(),Doors.Num(),Lamps.Num());
}

void AResidenceDirector::Apply()
{
    for (const FSlot& S : Slots)
    {
        if (!S.Mesh.IsValid()) continue;
        UMaterialInterface* M = nullptr;
        if (S.Group == "Floor" && Floors.IsValidIndex(Floor)) M = Floors[Floor];
        if (S.Group == "Wall" && Walls.IsValidIndex(Wall)) M = Walls[Wall];
        if (S.Group == "Sofa" && Fabrics.IsValidIndex(Sofa)) M = Fabrics[Sofa];
        if (S.Group == "Lamp") M = bLit ? S.Original.Get() : LampOff.Get();
        if (M) S.Mesh->SetMaterial(S.Index,M);
    }
    for (int32 i = 0; i < Lamps.Num(); ++i)
        if (Lamps[i] && Watts.IsValidIndex(i))
            Lamps[i]->GetLightComponent()->SetIntensity(bLit ? Watts[i] * Brightness / 100.f : 0.f);
}

FString AResidenceDirector::Option(int32 Kind) const
{
    static const TCHAR* Names[][3] = {
        {TEXT("Carrara"),TEXT("Honey oak"),TEXT("Smoked oak")},
        {TEXT("Chalk"),TEXT("Soft sage"),TEXT("Rose clay")},
        {TEXT("Oat"),TEXT("Juniper"),TEXT("Cognac")}
    };
    if (Kind == 3) return bLit ? FString::Printf(TEXT("%d%%"),Brightness) : TEXT("Off");
    return Names[Kind][Kind == 0 ? Floor : (Kind == 1 ? Wall : Sofa)];
}

void AResidenceDirector::Notify(const FString& Text)
{
    Message = Text;
    MessageEnd = GetWorld()->GetTimeSeconds() + 2.25;
}

void AResidenceDirector::ChangeFinish(FName Action)
{
    Scheme = -1;
    int32 Kind = 0;
    if (Action=="Floor") Floor = (Floor+1)%3;
    else if (Action=="Wall") { Wall = (Wall+1)%3; Kind = 1; }
    else if (Action=="Sofa") { Sofa = (Sofa+1)%3; Kind = 2; }
    else return;
    Apply();
    Notify(Action.ToString() + TEXT("   /   ") + Option(Kind));
}

void AResidenceDirector::AdjustLighting(FName Action)
{
    if (Action=="Lights") bLit = !bLit;
    else
    {
        Brightness = FMath::Clamp(Brightness + (Action=="Up" ? 5 : -5),5,100);
        bLit = true;
    }
    Apply();
    Notify(TEXT("Lighting   /   ")+Option(3));
}

void AResidenceDirector::TourOptions(FName Action)
{
    if (Action=="Guide") { bGuide = !bGuide; MessageEnd = 0; return; }
    if (Action=="Reset")
    {
        Floor = Wall = Sofa = 0;
        Scheme = -1;
        bLit = true;
        Brightness = 75;
        Notify(TEXT("Original finishes restored"));
    }
    else if (Action=="Preset")
    {
        Scheme = (Scheme+1)%3;
        Floor = (Scheme+1)%3;
        Wall = (Scheme+1)%3;
        Sofa = (Scheme+1)%3;
        Brightness = Scheme==0 ? 60 : (Scheme==1 ? 95 : 75);
        bLit = true;
        Notify(Scheme==0 ? TEXT("01   /   Grove") : (Scheme==1 ? TEXT("02   /   Terracotta") : TEXT("03   /   Alabaster")));
    }
    Apply();
}

FString AResidenceDirector::Room() const
{
    const APawn* P = UGameplayStatics::GetPlayerPawn(this,0);
    if (!P) return TEXT("Residence");
    const FVector V = P->GetActorLocation();
    if (V.X > 1050) return TEXT("Terrace");
    if (V.Y > 360) return V.X > 540 ? TEXT("Bedroom") : TEXT("Bath");
    return V.X < 325 || (V.X < 410 && V.Y < 30) ? TEXT("Kitchen & dining") : TEXT("Living room");
}

int32 AResidenceDirector::NearestDoor() const
{
    const APawn* P = UGameplayStatics::GetPlayerPawn(this,0);
    if (!P) return INDEX_NONE;
    const FVector V = P->GetActorLocation();
    double Best = 210;
    int32 Choice = INDEX_NONE;
    for (int32 i=0; i<Doors.Num(); ++i)
    {
        const auto& D = Doors[i];
        if (!D.Panel) continue;
        const double Dist = FVector::Dist2D(V,D.Closed);
        if (Dist<Best) { Best=Dist; Choice=i; }
    }
    return Choice;
}

void AResidenceDirector::UseNearest()
{
    const int32 Id = NearestDoor();
    if (!Doors.IsValidIndex(Id)) { Notify(TEXT("Move closer to a door")); return; }
    FResidenceDoor& D = Doors[Id];
    D.bOpen = !D.bOpen;
    Notify(D.Title + (D.bOpen ? TEXT("   /   Opening") : TEXT("   /   Closing")));
}

void AResidenceDirector::Tick(float Dt)
{
    Super::Tick(Dt);
    const APawn* P = UGameplayStatics::GetPlayerPawn(this,0);
    for (FResidenceDoor& D : Doors)
    {
        if (!D.Panel || D.Position==(D.bOpen ? 1.f : 0.f)) continue;
        // Reverse before the moving panel can push a visitor in the doorway.
        if (!D.bOpen && P)
        {
            const FVector ToPawn = P->GetActorLocation() - D.Closed;
            const FVector Axis = D.Travel.GetSafeNormal();
            const float Along = FVector::DotProduct(Axis,ToPawn);
            if (FMath::Abs(Along) < D.Travel.Size()*.5+32 &&
                (ToPawn-Axis*Along).Size2D()<38)
            {
                D.bOpen=true;
                Notify(TEXT("Clear the doorway to close"));
            }
        }
        D.Position = FMath::FInterpConstantTo(D.Position,D.bOpen ? 1.f : 0.f,Dt,1.25f);
        D.Panel->SetActorLocation(D.Closed+D.Travel*FMath::SmoothStep(0.f,1.f,D.Position));
    }
}

void AResidenceHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GEngine) return;
    if (!Director.IsValid())
    {
        TActorIterator<AResidenceDirector> It(GetWorld());
        if (!It) return;
        Director=*It;
    }
    const AResidenceVisitor* Player = Cast<AResidenceVisitor>(GetOwningPawn());
    if (Player && Player->IsInVR()) return;
    AResidenceDirector& D=*Director.Get();
    const float W=Canvas->SizeX, H=Canvas->SizeY;
    const float S=FMath::Min(W/1280.f,H/720.f);
    const FLinearColor Paper(.98f,.944f,.838f), Gold(.95f,.665f,.31f), Ink(.013f,.023f,.024f,.89f);
    auto Box=[&](float X,float Y,float A,float B,FLinearColor C){ DrawRect(C,X*S,Y*S,A*S,B*S); };
    auto Label=[&](float X,float Y,const FString& T,FLinearColor C,float Size=1.f)
    { DrawText(T,C,X*S,Y*S,GEngine->GetMediumFont(),Size*S,false); };
    if (D.bGuide)
    {
        Box(24,24,213,64,Ink); Box(24,24,3,64,Gold);
        Label(42,33,TEXT("A S T E R    /    0 1"),Gold,.96f);
        Label(42,54,D.Room(),Paper,1.22f);
        const float Y=H/S-94;
        const float X=(W/S-1018)/2;
        Box(X,Y,1018,72,Ink);
        static const TCHAR* Caps[]={TEXT("1   FLOOR"),TEXT("2   WALLS"),TEXT("3   SOFA"),TEXT("L   LIGHTS")};
        for (int32 i=0; i<4; ++i)
        {
            Label(X+18+i*144,Y+12,Caps[i],Gold,.9f);
            Label(X+18+i*144,Y+35,D.Option(i),Paper,1.12f);
            Box(X+142+i*144,Y+15,1,42,FLinearColor(.5f,.5f,.5f,.25f));
        }
        Label(X+605,Y+13,TEXT("4   Collection       R   Reset       Scroll   Brightness"),Paper,1.f);
        Label(X+605,Y+39,TEXT("WASD   Walk       E   Door          H   Hide guide"),Paper,1.f);
    }
    const int32 Id=D.NearestDoor();
    FString Hint;
    if (D.MessageEnd>GetWorld()->GetTimeSeconds()) Hint=D.Message;
    else if (D.bGuide && Id!=INDEX_NONE)
        Hint=FString(D.Doors[Id].bOpen ? TEXT("E    Close  /  ") : TEXT("E    Open  /  "))+D.Doors[Id].Title;
    if (!Hint.IsEmpty())
    {
        float TW, TH;
        GetTextSize(Hint,TW,TH,GEngine->GetMediumFont(),1.12f);
        const float X=(W/S-TW)*.5f, Y=H/S-(D.bGuide ? 152 : 66);
        Box(X-18,Y,TW+36,40,Ink);
        Label(X,Y+(40-TH)*.5f,Hint,Paper,1.12f);
    }
}
