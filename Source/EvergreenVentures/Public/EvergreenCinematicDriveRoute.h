#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EvergreenCinematicDriveRoute.generated.h"

class USplineComponent;

/** Editable spline that defines the single, non-looping Chapter One drive. */
UCLASS(BlueprintType)
class EVERGREENVENTURES_API AEvergreenCinematicDriveRoute : public AActor
{
	GENERATED_BODY()

public:
	AEvergreenCinematicDriveRoute();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Opening Route")
	TObjectPtr<USplineComponent> DriveSpline;
};
