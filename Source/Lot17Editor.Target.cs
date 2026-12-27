using UnrealBuildTool;

public class Lot17EditorTarget : TargetRules
{
    public Lot17EditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V8;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
        ExtraModuleNames.Add("Lot17");
    }
}
