using UnrealBuildTool;

public class Gloamdelve : ModuleRules
{
	public Gloamdelve(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new[] { "MeshDescription", "StaticMeshDescription" });
		}
		PublicIncludePaths.Add(ModuleDirectory);
		PublicDependencyModuleNames.AddRange(new string[] {
			"Core", "CoreUObject", "ApplicationCore", "Engine", "InputCore", "EnhancedInput",
			"AIModule", "NavigationSystem", "GameplayTasks",
			"UMG", "Slate", "SlateCore",
			"Niagara"                                       // Fx/GloamSparks
		});
		PrivateDependencyModuleNames.Add("RHI");             // Rules/GloamQuality.cpp: graphics memory and the card's frame time
		PrivateDependencyModuleNames.Add("RenderCore");      // Rules/GloamFast.cpp: the clocks of game and drawing
	}
}
