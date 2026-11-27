using UnrealBuildTool;
public class VeiledRealms : ModuleRules {
 public VeiledRealms(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","Slate","SlateCore","ApplicationCore"});
 }
}
