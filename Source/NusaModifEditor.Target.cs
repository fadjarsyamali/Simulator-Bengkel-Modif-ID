using UnrealBuildTool;

public class NusaModifEditorTarget : TargetRules
{
	public NusaModifEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.Latest;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("NusaModif");
	}
}
