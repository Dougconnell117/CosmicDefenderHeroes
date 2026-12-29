using UnrealBuildTool;

public class CosmicDefenderHeroesTarget : TargetRules
{
    public CosmicDefenderHeroesTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("CosmicDefenderHeroes");
    }
}
