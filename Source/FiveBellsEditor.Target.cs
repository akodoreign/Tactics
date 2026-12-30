using UnrealBuildTool;

public class FiveBellsEditorTarget : TargetRules
{
	public FiveBellsEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "FiveBellsCore", "FiveBells" });
	}
}
