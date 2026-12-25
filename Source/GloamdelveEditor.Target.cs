using UnrealBuildTool;

public class GloamdelveEditorTarget : TargetRules
{
	public GloamdelveEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("Gloamdelve");
	}
}
