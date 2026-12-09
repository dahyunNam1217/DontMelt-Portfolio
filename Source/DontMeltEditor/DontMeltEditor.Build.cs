using UnrealBuildTool;

public class DontMeltEditor : ModuleRules
{
    public DontMeltEditor(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PrivateDependencyModuleNames.AddRange(new string[] {
            "Core", "CoreUObject", "Engine", "UnrealEd", "EnhancedInput"
        });
    }
}
