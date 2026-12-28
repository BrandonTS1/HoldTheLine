using UnrealBuildTool;

public class HoldTheLine : ModuleRules
{
	public HoldTheLine(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[]
		{
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"NavigationSystem",
			"AIModule",
			"EnhancedInput",
			"UMG",
			"Slate",
			"SlateCore",
			"ProceduralMeshComponent",
			"Sockets",
			"Networking",
			"AudioExtensions",
			"HTTP"
		});
	}
}
