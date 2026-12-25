using UnrealBuildTool;

public class GloamdelveTarget : TargetRules
{
	public GloamdelveTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Gloamdelve");
		// What the properties of the program show. The title page reads ProjectVersion in DefaultGame.ini: keep both the same.
		BuildVersion = "1.0";
		WindowsPlatform.bSetResourceVersions = true;
	}
}
