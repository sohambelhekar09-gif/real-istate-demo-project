using UnrealBuildTool;
public class ResidenceEditor : ModuleRules
{
    public ResidenceEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new [] { "Core", "CoreUObject", "Engine", "MyProject",
            "UnrealEd", "Kismet", "KismetCompiler", "BlueprintGraph", "AssetRegistry", "Json", "ImageWrapper",
            "MeshDescription", "StaticMeshDescription", "PhysicsCore", "RenderCore", "ImageCore", "MaterialEditor" });
    }
}
