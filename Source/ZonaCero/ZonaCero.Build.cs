using UnrealBuildTool;

public class ZonaCero : ModuleRules
{
	public ZonaCero(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		// Cada .cpp se compila por separado: juntos, chocan las constantes que se llaman igual en dos archivos.
		bUseUnity = false;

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
			"ApplicationCore",
			"Json",
			"JsonUtilities", "RHI", "RenderCore"
		});

		PublicIncludePaths.Add("ZonaCero");
	}
}
