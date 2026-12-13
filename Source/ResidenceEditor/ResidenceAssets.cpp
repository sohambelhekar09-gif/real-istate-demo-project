#include "ResidenceAssets.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "UObject/SavePackage.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "ImageCore.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionTextureSample.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "MaterialEditingLibrary.h"
#include "StaticMeshAttributes.h"
#include "MeshDescription.h"
#include "PhysicsEngine/BodySetup.h"
#include "AssetCompilingManager.h"

namespace Residence
{
void Save(UObject* Asset)
{
    UPackage* P=Asset->GetOutermost();
    const bool bMap=Asset->IsA<UWorld>();
    const FString File=FPackageName::LongPackageNameToFilename(P->GetName(),
        bMap ? FPackageName::GetMapPackageExtension() : FPackageName::GetAssetPackageExtension());
    // Each generated package is constructed in full from the scene sources.
    // Otherwise a second invocation sees an existing, partially loaded file.
    P->MarkAsFullyLoaded();
    FAssetRegistryModule::AssetCreated(Asset);
    P->MarkPackageDirty();
    FSavePackageArgs Args;
    Args.TopLevelFlags=RF_Public|RF_Standalone;
    if (!UPackage::SavePackage(P,Asset,*File,Args))
        UE_LOG(LogTemp,Error,TEXT("Cannot save %s"),*File);
}

FPalette MakePalette(FRow Data)
{
    TMap<FString,UTexture2D*> Textures;
    TArray<FString> Names;
    IFileManager::Get().FindFiles(Names,*(Work()/TEXT("Surfaces/*.png")),true,false);
    for (const FString& File : Names)
    {
        const FString Name=FPaths::GetBaseFilename(File);
        const bool bNormal=Name.EndsWith(TEXT("_N"));
        FImage Pixels;
        if (!FImageUtils::LoadImage(*(Work()/TEXT("Surfaces")/File),Pixels))
            UE_LOG(LogTemp,Fatal,TEXT("Invalid texture %s"),*File);
        Pixels.ChangeFormat(ERawImageFormat::BGRA8,EGammaSpace::sRGB);
        auto* Tex=NewObject<UTexture2D>(Package(TEXT("Surfaces/")+Name),*Name,RF_Public|RF_Standalone);
        Tex->Source.Init(Pixels.SizeX,Pixels.SizeY,1,1,TSF_BGRA8,Pixels.RawData.GetData());
        Tex->SRGB=!bNormal;
        Tex->CompressionSettings=bNormal ? TC_Normalmap : TC_Default;
        Tex->LODGroup=bNormal ? TEXTUREGROUP_WorldNormalMap : TEXTUREGROUP_World;
        Tex->PostEditChange();
        Textures.Add(Name,Tex);
        Save(Tex);
    }
    FPalette Palette;
    using E=UMaterialEditingLibrary;
    for (auto& Pair : Data->Values)
    {
        const FString Finish(*Pair.Key);
        const FString Name=TEXT("M_")+Finish;
        auto Row=Pair.Value->AsObject();
        auto* M=NewObject<UMaterial>(Package(TEXT("Finishes/")+Name),*Name,RF_Public|RF_Standalone);
        M->PreEditChange(nullptr);
        auto Scalar=[&](float Value,EMaterialProperty Output,int Y)
        {
            auto* Node=CastChecked<UMaterialExpressionConstant>(E::CreateMaterialExpression(M,UMaterialExpressionConstant::StaticClass(),-260,Y));
            Node->R=Value;
            E::ConnectMaterialProperty(Node,TEXT(""),Output);
        };
        auto Sample=[&](UTexture2D* Texture,int Y,bool bNormal)
        {
            auto* Node=CastChecked<UMaterialExpressionTextureSample>(E::CreateMaterialExpression(M,UMaterialExpressionTextureSample::StaticClass(),-680,Y));
            Node->Texture=Texture;
            Node->SamplerType=bNormal ? SAMPLERTYPE_Normal : SAMPLERTYPE_Color;
            return Node;
        };
        auto* Color=CastChecked<UMaterialExpressionConstant3Vector>(E::CreateMaterialExpression(M,UMaterialExpressionConstant3Vector::StaticClass(),-680,-275));
        Color->Constant=FLinearColor::FromSRGBColor(FColor::FromHex(Row->GetStringField(TEXT("color"))));
        UMaterialExpression* Base=Color;
        const FString Tex=Row->GetStringField(TEXT("texture"));
        if (!Tex.IsEmpty())
        {
            const FString Key=TEXT("T_")+Tex;
            auto* Mul=CastChecked<UMaterialExpressionMultiply>(E::CreateMaterialExpression(M,UMaterialExpressionMultiply::StaticClass(),-340,-160));
            Mul->A.Connect(0,Color);
            Mul->B.Connect(0,Sample(Textures.FindChecked(Key),-55,false));
            Base=Mul;
            if (auto** N=Textures.Find(Key+TEXT("_N")))
                E::ConnectMaterialProperty(Sample(*N,300,true),TEXT(""),MP_Normal);
        }
        const float Emit=Row->GetNumberField(TEXT("emit"));
        if (Emit>0)
        {
            auto* Mul=CastChecked<UMaterialExpressionMultiply>(E::CreateMaterialExpression(M,UMaterialExpressionMultiply::StaticClass(),-220,-300));
            Mul->A.Connect(0,Base);
            Mul->ConstB=Emit;
            E::ConnectMaterialProperty(Mul,TEXT(""),MP_EmissiveColor);
        }
        if (Finish==TEXT("Glass"))
        {
            M->BlendMode=BLEND_Translucent;
            M->TranslucencyLightingMode=TLM_Surface;
            Scalar(.115f,MP_Opacity,350);
        }
        E::ConnectMaterialProperty(Base,TEXT(""),MP_BaseColor);
        Scalar(Row->GetNumberField(TEXT("rough")),MP_Roughness,155);
        Scalar(Row->GetNumberField(TEXT("metal")),MP_Metallic,45);
        M->PostEditChange();
        Palette.Add(Finish,M);
        Save(M);
    }
    return Palette;
}

UStaticMesh* MakeMesh(FRow Row, const FPalette& Palette)
{
    const FString Key=Row->GetStringField(TEXT("name"));
    const FString Name=TEXT("SM_")+Key;
    UE_LOG(LogTemp,Display,TEXT("Building %s"),*Name);
    auto* SM=NewObject<UStaticMesh>(Package(TEXT("Meshes/")+Name),*Name,RF_Public|RF_Standalone);
    TUniquePtr<FArchive> Reader(IFileManager::Get().CreateFileReader(*(FPaths::ProjectSavedDir()/TEXT("Residence")/(Key+TEXT(".bin")))));
    check(Reader);
    auto Num=[&](){ int32 N; *Reader<<N; return N; };
    auto String=[&](){ int32 Length=Num(); check(Length>=0 && Length<128); ANSICHAR B[128]={}; Reader->Serialize(B,Length); return FString(ANSI_TO_TCHAR(B)); };
    FMeshDescription MD;
    FStaticMeshAttributes Att(MD);
    Att.Register();
    auto P=Att.GetVertexPositions();
    auto N=Att.GetVertexInstanceNormals();
    auto UV=Att.GetVertexInstanceUVs();
    auto Slots=Att.GetPolygonGroupMaterialSlotNames();
    UV.SetNumChannels(1);
    const int32 Total=Num();
    for (int32 S=0; S<Total; ++S)
    {
        const FString Mat=String(), Group=String();
        const FName Slot(*(Group.IsEmpty() ? FString::Printf(TEXT("Fixed_%s_%d"),*Mat,S) : Group));
        SM->GetStaticMaterials().Add(FStaticMaterial(Palette.FindChecked(Mat),Slot,Slot));
        const auto PG=MD.CreatePolygonGroup();
        Slots[PG]=Slot;
        const int32 Count=Num();
        TArray<FVertexInstanceID> IDs;
        IDs.Reserve(Count);
        for (int32 i=0;i<Count;++i)
        {
            float V[8];
            Reader->Serialize(V,sizeof(V));
            const FVertexID ID=MD.CreateVertex();
            P[ID]=FVector3f(V[0],V[1],V[2]);
            const auto VI=MD.CreateVertexInstance(ID);
            IDs.Add(VI);
            N[VI]=FVector3f(V[3],V[4],V[5]);
            UV.Set(VI,0,FVector2f(V[6],V[7]));
        }
        const int32 Tris=Num();
        for (int32 i=0;i<Tris;++i)
        {
            const FVertexInstanceID Corners[3]={IDs[Num()],IDs[Num()],IDs[Num()]};
            MD.CreateTriangle(PG,MakeArrayView(Corners));
        }
    }
    check(!Reader->IsError() && Reader->AtEnd());
    auto& Settings=SM->AddSourceModel().BuildSettings;
    Settings.bRecomputeNormals=false;
    Settings.bRecomputeTangents=true;
    Settings.bGenerateLightmapUVs=false;
    Settings.bUseFullPrecisionUVs=true;
    Settings.DistanceFieldResolutionScale=Row->GetNumberField(TEXT("df"));
    SM->CreateMeshDescription(0,MoveTemp(MD));
    SM->CommitMeshDescription(0);
    SM->CreateBodySetup();
    auto* Body=SM->GetBodySetup();
    Body->CollisionTraceFlag=CTF_UseSimpleAsComplex;
    for (const auto& Item : Row->GetArrayField(TEXT("collision")))
    {
        FRow C=Item->AsObject();
        const FVector Size=Vec(C,TEXT("size")), Rot=Vec(C,TEXT("rot"));
        FKBoxElem Box(Size.X,Size.Y,Size.Z);
        Box.Center=Vec(C,TEXT("center"))-Vec(Row,TEXT("origin"));
        Box.Rotation=FRotator(Rot.Y,Rot.Z,Rot.X);
        Body->AggGeom.BoxElems.Add(Box);
    }
    SM->Build(false);
    FAssetCompilingManager::Get().FinishAllCompilation();
    Save(SM);
    return SM;
}
}
