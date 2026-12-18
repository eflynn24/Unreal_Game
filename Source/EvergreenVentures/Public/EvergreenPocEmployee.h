#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EvergreenPocEmployee.generated.h"

class UStaticMeshComponent;
class UEvergreenBusinessSubsystem;

UCLASS()
class EVERGREENVENTURES_API AEvergreenPocEmployee : public AActor
{
	GENERATED_BODY()

public:
	AEvergreenPocEmployee();
	virtual void Tick(float DeltaSeconds) override;

	void StartRoomPreparation(UEvergreenBusinessSubsystem* Subsystem, const FGuid& EmployeeId,
		FName BusinessId, FName RoomId, const FVector& Destination);

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY(Transient)
	TObjectPtr<UEvergreenBusinessSubsystem> BusinessSubsystem;

	FGuid EmployeeId;
	FName BusinessId = NAME_None;
	FName RoomId = NAME_None;
	FVector Destination = FVector::ZeroVector;
	bool bWalkingToTask = false;
};
