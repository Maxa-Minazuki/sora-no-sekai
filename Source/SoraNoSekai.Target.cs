using UnrealBuildTool;

public class SoraNoSekaiTarget : TargetRules
{
	public SoraNoSekaiTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("SoraNoSekai");
	}
}
