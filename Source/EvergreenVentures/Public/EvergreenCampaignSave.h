#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "EvergreenBusinessTypes.h"
#include "EvergreenCampaignSave.generated.h"

UCLASS(BlueprintType)
class EVERGREENVENTURES_API UEvergreenCampaignSave : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	int32 SchemaVersion = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	int32 TutorialStage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	double PlayerFunds = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FBusinessPersistentRecord> Businesses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FEmployeePersistentRecord> Employees;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FReservationPersistentRecord> Reservations;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FVehiclePersistentRecord> Vehicles;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FIncidentPersistentRecord> Incidents;
};
