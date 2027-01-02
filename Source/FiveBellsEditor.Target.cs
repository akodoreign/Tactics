using UnrealBuildTool;

public class FiveBellsEditorTarget : TargetRules
{
	public FiveBellsEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		bUseAdaptiveUnityBuild = false; // merge changed files as the packaged build does, so that clashing names are found here
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.AddRange(new string[] { "FiveBellsCore", "FiveBells" });
	}
}
