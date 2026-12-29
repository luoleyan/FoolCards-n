using UnrealBuildTool;

public class FoolCardsNEditorTarget : TargetRules
{
	public FoolCardsNEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("FoolCardsN");
	}
}
