using UnrealBuildTool;

// Presentation: board, units, camera, input and HUD on top of FiveBellsCore.
public class FiveBells : ModuleRules
{
	public FiveBells(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "FiveBellsCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "ApplicationCore", "AudioExtensions", "ImageCore", "Json", "MeshDescription", "StaticMeshDescription", "ProceduralMeshComponent", "Slate", "SlateCore" });
	}
}
