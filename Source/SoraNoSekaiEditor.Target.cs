using UnrealBuildTool;

public class SoraNoSekaiEditorTarget : TargetRules
{
	public SoraNoSekaiEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("SoraNoSekai");
	}
}
