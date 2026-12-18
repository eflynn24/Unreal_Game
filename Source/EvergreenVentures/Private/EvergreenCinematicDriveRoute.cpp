#include "EvergreenCinematicDriveRoute.h"

#include "Components/SplineComponent.h"

AEvergreenCinematicDriveRoute::AEvergreenCinematicDriveRoute()
{
	PrimaryActorTick.bCanEverTick = false;
	DriveSpline = CreateDefaultSubobject<USplineComponent>(TEXT("DriveSpline"));
	SetRootComponent(DriveSpline);
	DriveSpline->SetClosedLoop(false);
	DriveSpline->SetMobility(EComponentMobility::Static);
	DriveSpline->SetHiddenInGame(true);
}
