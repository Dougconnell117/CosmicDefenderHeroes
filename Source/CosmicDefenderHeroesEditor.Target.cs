using UnrealBuildTool;

public class CosmicDefenderHeroesEditorTarget : TargetRules
{
    public CosmicDefenderHeroesEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("CosmicDefenderHeroes");
    }
}
