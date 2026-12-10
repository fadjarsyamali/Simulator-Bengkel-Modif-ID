using UnrealBuildTool;

public class NusaModifTarget : TargetRules
{
	public NusaModifTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NusaModif");
	}
}
