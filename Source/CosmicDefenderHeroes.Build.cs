using UnrealBuildTool;

public class CosmicDefenderHeroes : ModuleRules
{
    public CosmicDefenderHeroes(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "AIModule", "NavigationSystem" });
    }
}
