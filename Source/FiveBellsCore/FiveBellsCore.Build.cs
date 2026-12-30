using UnrealBuildTool;

// Rules only: no actors, no rendering, no UI. Keep Engine out of this module.
public class FiveBellsCore : ModuleRules
{
	public FiveBellsCore(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Json" });
	}
}
