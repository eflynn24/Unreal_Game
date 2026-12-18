#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "EvergreenMigrationEditorLibrary.generated.h"

/** Editor-only helpers used by the repeatable Unity-to-Unreal reconstruction pipeline. */
UCLASS()
class EVERGREENVENTURES_API UEvergreenMigrationEditorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category="Evergreen Navigation", meta=(DevelopmentOnly))
	static bool BuildMotelNavigation();
 UFUNCTION(BlueprintCallable, Category="Evergreen Navigation", meta=(DevelopmentOnly))
 static bool BuildRegionalNavigation();
 UFUNCTION(BlueprintCallable, Category="Evergreen Animation", meta=(DevelopmentOnly))
 static bool RepairKellanAnimationPrerequisites();
	UFUNCTION(BlueprintCallable, Category="Evergreen Animation", meta=(DevelopmentOnly))
	static bool CreateServiceAnimations();
	/** Builds a smoothed locomotion asset from the imported Game Animation Sample clips. */
	UFUNCTION(BlueprintCallable, Category="Evergreen Animation", meta=(DevelopmentOnly))
	static class UBlendSpace* CreateMotelLocomotionBlendSpace();
	UFUNCTION(BlueprintCallable, Category="Evergreen Animation", meta=(DevelopmentOnly))
	static class UAnimSequence* CreateSeatedDriverAnimation();
 UFUNCTION(BlueprintCallable, Category="Evergreen Animation", meta=(DevelopmentOnly))
 static class UAnimSequence* CreateDinerSeatedAnimation();

	/** Imports adjacent Unity 16-bit height tiles into one native Landscape in the active editor world. */
	UFUNCTION(BlueprintCallable, Category="Evergreen Migration", meta=(DevelopmentOnly))
	static bool ImportUnityLandscapeTiles(
		const TArray<FString>& HeightmapPaths,
		const TArray<int32>& TileX,
		const TArray<int32>& TileY,
		const TArray<FString>& WeightmapPaths,
		const TArray<FName>& LayerNames,
		int32 TileResolution,
		FVector LandscapeOriginCm,
		FVector LandscapeScaleCm,
		FString ActorLabel);
};
