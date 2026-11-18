using UnrealBuildTool;
public class ForgeTheBlade : ModuleRules {
 public ForgeTheBlade(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new string[]{"Core","CoreUObject","Engine","InputCore","Slate","SlateCore","ApplicationCore"});
 }
}
