using UnrealBuildTool;
public class VeiledRealmsTarget : TargetRules {
 public VeiledRealmsTarget(TargetInfo Target) : base(Target) { Type = TargetType.Game; DefaultBuildSettings = BuildSettingsVersion.Latest; ExtraModuleNames.Add("VeiledRealms"); }
}
