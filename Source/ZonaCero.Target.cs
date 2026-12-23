using UnrealBuildTool;

public class ZonaCeroTarget : TargetRules
{
	public ZonaCeroTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V8;
		IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_9;
		ExtraModuleNames.Add("ZonaCero");
	}
}
