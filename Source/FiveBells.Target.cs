using UnrealBuildTool;

public class FiveBellsTarget : TargetRules
{
	public FiveBellsTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "FiveBellsCore", "FiveBells" });
	}
}
