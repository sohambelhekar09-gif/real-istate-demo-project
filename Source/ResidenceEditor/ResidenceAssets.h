#pragma once
#include "CoreMinimal.h"
#include "Dom/JsonObject.h"
#include "UObject/Package.h"
namespace Residence
{
    using FRow = TSharedPtr<FJsonObject>;
    inline FString Work() { return FPaths::ProjectDir()/TEXT("Tools/Residence"); }
    inline UPackage* Package(const FString& Name) { return CreatePackage(*(TEXT("/Game/Residence/")+Name)); }
    inline FVector Vec(FRow Row, const TCHAR* Key)
    {
        const auto& A=Row->GetArrayField(Key);
        return {A[0]->AsNumber(),A[1]->AsNumber(),A[2]->AsNumber()};
    }
    void Save(UObject* Asset);
    using FPalette = TMap<FString,UMaterialInterface*>;
    FPalette MakePalette(FRow Data);
    UStaticMesh* MakeMesh(FRow Row, const FPalette& Palette);
    UClass* MakeBlueprint();
}
