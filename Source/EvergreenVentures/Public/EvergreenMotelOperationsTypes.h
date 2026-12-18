#pragma once
#include "CoreMinimal.h"
#include "EvergreenMotelOperationsTypes.generated.h"
UENUM() enum class EMotelRequestState : uint8 { Pending, Collected, Assigned, Completed, Missed };
USTRUCT()
struct FMotelGuestRequest
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) FGuid Id;
 UPROPERTY(SaveGame) FGuid ReservationId;
 UPROPERTY(SaveGame) FName RoomId;
 UPROPERTY(SaveGame) FString GuestName;
 UPROPERTY(SaveGame) FName Service=TEXT("towels");
 UPROPERTY(SaveGame) int32 Quantity=2;
 UPROPERTY(SaveGame) EMotelRequestState State=EMotelRequestState::Pending;
 UPROPERTY(SaveGame) FGuid EmployeeId;
 UPROPERTY(SaveGame) int64 CreatedMinute=0;
 UPROPERTY(SaveGame) bool bSuppliesCollected=false;
};
USTRUCT()
struct FMotelSupplyDelivery
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) FGuid Id;
 UPROPERTY(SaveGame) int32 Bundles=1;
 UPROPERTY(SaveGame) bool bReceived=false;
};
USTRUCT()
struct FMotelNpcCheckpoint
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) bool bPresent=false;
 UPROPERTY(SaveGame) bool bActive=true;
 UPROPERTY(SaveGame) bool bWaitingEntry=false;
 UPROPERTY(SaveGame) FString Name;
 UPROPERTY(SaveGame) FTransform Transform;
 UPROPERTY(SaveGame) TArray<FVector> Stops;
 UPROPERTY(SaveGame) TArray<FString> Doors;
 UPROPERTY(SaveGame) bool bCarrying=false;
 UPROPERTY(SaveGame) bool bCleaning=false;
};
USTRUCT()
struct FMotelTutorialCheckpoint
{
 GENERATED_BODY()
 UPROPERTY(SaveGame) bool bValid=false;
 UPROPERTY(SaveGame) int32 GuestNumber=1;
 UPROPERTY(SaveGame) FGuid ReservationId;
 UPROPERTY(SaveGame) FName RoomId;
 UPROPERTY(SaveGame) FName FirstRoomId;
 UPROPERTY(SaveGame) FName SecondRoomId;
 UPROPERTY(SaveGame) FName CleanerRoomId;
 UPROPERTY(SaveGame) FGuid BellhopId;
 UPROPERTY(SaveGame) FGuid HousekeeperId;
 UPROPERTY(SaveGame) FMotelNpcCheckpoint Walter;
 UPROPERTY(SaveGame) FMotelNpcCheckpoint Sophie;
 UPROPERTY(SaveGame) FMotelNpcCheckpoint Guest;
 UPROPERTY(SaveGame) FMotelNpcCheckpoint Bellhop;
 UPROPERTY(SaveGame) FMotelNpcCheckpoint Housekeeper;
 UPROPERTY(SaveGame) bool bHasGuestVehicle=false;
 UPROPERTY(SaveGame) FTransform GuestVehicle;
 UPROPERTY(SaveGame) bool bHasBag=false;
 UPROPERTY(SaveGame) FTransform BagTransform;
 UPROPERTY(SaveGame) uint8 BagState=0;
 UPROPERTY(SaveGame) int32 BellhopPhase=0;
 UPROPERTY(SaveGame) int32 CleanerPhase=0;
 UPROPERTY(SaveGame) bool bCheckedIn=false;
 UPROPERTY(SaveGame) bool bGuestAtRoom=false;
 UPROPERTY(SaveGame) bool bBagDelivered=false;
 UPROPERTY(SaveGame) bool bDeparting=false;
 UPROPERTY(SaveGame) bool bHasKit=false;
 UPROPERTY(SaveGame) bool bManualCleaning=false;
 UPROPERTY(SaveGame) bool bCarDeparting=false;
 UPROPERTY(SaveGame) int32 DialogueStep=0;
 UPROPERTY(SaveGame) bool bDialogueOpen=false;
 UPROPERTY(SaveGame) bool bResponseChoices=false;
 UPROPERTY(SaveGame) bool bSophieChoice=false;
 UPROPERTY(SaveGame) int32 ArrivalLine=0;
 UPROPERTY(SaveGame) bool bArrivalConversation=false;
 UPROPERTY(SaveGame) bool bCarArriving=false;
 UPROPERTY(SaveGame) float ArrivalSeconds=0;
 UPROPERTY(SaveGame) bool bHasCart=false;
 UPROPERTY(SaveGame) FTransform CartTransform;
 UPROPERTY(SaveGame) int32 CartCarrier=0;
 UPROPERTY(SaveGame) FGuid ServiceRequestId;
 UPROPERTY(SaveGame) int32 ServicePhase=0;
 UPROPERTY(SaveGame) int32 ServiceWorker=0;
};
