using UnrealBuildTool;
public class ForgeTheBladeEditorTarget : TargetRules {
 public ForgeTheBladeEditorTarget(TargetInfo Target) : base(Target) { Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.Latest; ExtraModuleNames.Add("ForgeTheBlade"); }
}
