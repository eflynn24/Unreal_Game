#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EvergreenMotelLuggage.generated.h"

class UStaticMeshComponent;
class USkeletalMeshComponent;

UENUM()
enum class EEvergreenLuggageState : uint8 { InVehicle, Carried, Delivered };

/** The imported travel case belongs to one reservation throughout its journey. */
UCLASS()
class EVERGREENVENTURES_API AEvergreenMotelLuggage : public AActor
{
	GENERATED_BODY()
public:
	AEvergreenMotelLuggage();
	virtual void Tick(float DeltaSeconds) override;
	void AssignToVehicle(AActor* Vehicle, const FGuid& Reservation, const FString& Guest);
	void RestoreCheckpoint(AActor* Vehicle,FGuid Reservation,const FString& Guest,FName Room,EEvergreenLuggageState SavedState,USkeletalMeshComponent* Employee);
 void SetDestinationRoom(FName Room) { RoomId = Room; }
	bool AttachToBellhop(USkeletalMeshComponent* EmployeeMesh);
	bool AttachToCarrier(USkeletalMeshComponent* Carrier, float MaxDistance = 145.0f);
	bool LeaveInRoom(const FVector& Location, const FRotator& Rotation);
	FGuid GetReservationId() const { return ReservationId; }
	FName GetRoomId() const { return RoomId; }
	EEvergreenLuggageState GetLuggageState() const { return State; }
private:
	TWeakObjectPtr<USkeletalMeshComponent> CarrierMesh;
	UPROPERTY() TObjectPtr<AActor> CustomerVehicle;
	UPROPERTY() FGuid ReservationId;
	UPROPERTY() FString GuestName;
	UPROPERTY() FName RoomId;
	UPROPERTY() EEvergreenLuggageState State = EEvergreenLuggageState::InVehicle;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> SceneRoot;
	UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> CaseBody;
};
