using UnrealBuildTool;

public class ZonaCero : ModuleRules
{
	public ZonaCero(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"NavigationSystem",
			"UMG",
			"Slate",
			"SlateCore",
			"ApplicationCore"
		});

		PublicIncludePaths.Add("ZonaCero");
	}
}
