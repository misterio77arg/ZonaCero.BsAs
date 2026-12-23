using UnrealBuildTool;

public class ZonaCeroEditorTarget : TargetRules
{
	public ZonaCeroEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("ZonaCero");
	}
}
