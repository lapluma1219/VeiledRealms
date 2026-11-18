using UnrealBuildTool;
public class ForgeTheBladeTarget : TargetRules {
 public ForgeTheBladeTarget(TargetInfo Target) : base(Target) { Type = TargetType.Game; DefaultBuildSettings = BuildSettingsVersion.Latest; ExtraModuleNames.Add("ForgeTheBlade"); }
}
