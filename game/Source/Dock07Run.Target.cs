using UnrealBuildTool;

public class Dock07RunTarget : TargetRules
{
    public Dock07RunTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("Dock07Run");
    }
}
