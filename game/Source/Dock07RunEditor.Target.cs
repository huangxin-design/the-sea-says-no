using UnrealBuildTool;

public class Dock07RunEditorTarget : TargetRules
{
    public Dock07RunEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("Dock07Run");
    }
}
