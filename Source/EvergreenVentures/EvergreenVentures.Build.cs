using UnrealBuildTool;

public class EvergreenVentures : ModuleRules
{
	public EvergreenVentures(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new[]
		{
			"Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput",
			"UMG", "AIModule", "NavigationSystem", "ChaosVehicles", "Landscape", "LevelSequence", "MovieScene"
		});
		PrivateDependencyModuleNames.AddRange(new[] { "Slate", "SlateCore", "HairStrandsCore" });
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new[] { "UnrealEd", "AssetRegistry", "BlueprintGraph", "Kismet" });
		}
	}
}
