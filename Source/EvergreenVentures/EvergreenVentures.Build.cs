using UnrealBuildTool;

public class EvergreenVentures : ModuleRules
{
	public EvergreenVentures(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"UMG", "AIModule", "NavigationSystem", "ChaosVehicles"
		});
		PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore" });
	}
}
