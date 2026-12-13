using UnrealBuildTool;
public class MyProject : ModuleRules
{
    public MyProject(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] { "Core", "CoreUObject", "Engine", "InputCore",
            "HeadMountedDisplay", "XRBase", "EnhancedInput", "AssetRegistry" });
    }
}
