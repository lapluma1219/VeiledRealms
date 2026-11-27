using UnrealBuildTool;
public class VeiledRealmsEditorTarget : TargetRules {
 public VeiledRealmsEditorTarget(TargetInfo Target) : base(Target) { Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.Latest; ExtraModuleNames.Add("VeiledRealms"); }
}
