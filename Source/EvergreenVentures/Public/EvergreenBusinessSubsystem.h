#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "EvergreenCampaignSave.h"
#include "EvergreenBusinessSubsystem.generated.h"

UCLASS(BlueprintType)
class EVERGREENVENTURES_API UEvergreenBusinessSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
 bool ApplyStoryDecision(FName Topic,int32 Choice,FString& FailureReason);
 void BeginReceptionPreview();
 void RestoreReceptionPreviewSnapshot(UEvergreenCampaignSave* Snapshot);
 bool AddGuestRequest(FGuid ReservationId,FName Service,int32 Quantity=2);
 bool CollectGuestRequest(FGuid RequestId);
 bool CompleteGuestRequest(FGuid RequestId,FGuid EmployeeId=FGuid());
 bool OrderMotelSupplies(int32 Bundles=1);
 bool ReceiveMotelSupplies();
 bool StockHousekeepingCart();
 bool ConsumeCartSupplies();
 bool ReviewMotelFinances();
 FString GetMotelFinanceReport() const;
 FString GetMotelStockSummary() const;

	void BeginNewCampaign();
	bool CreateDeskArrival(FName BusinessId, const FString& GuestName, int64 Arrival, int64 Departure, FGuid& ReservationId);
	bool AssignDeskRoom(FGuid ReservationId, FName RoomId);
	bool GetReservation(FGuid ReservationId, FReservationPersistentRecord& Record) const;
	bool CreateSophieStay(int32 Choice, FGuid& ReservationId, FGuid& EmployeeId);
	bool GetEmployee(FGuid EmployeeId, FEmployeePersistentRecord& Record) const;
	bool SetEmployeeTaskState(FGuid EmployeeId, FName TaskId, FName RoomId = NAME_None);
	bool TakeHousekeepingKit();
	bool BeginManualTurnover(FName BusinessId, FName RoomId);
	bool FinishManualTurnover(FName BusinessId, FName RoomId);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category="Campaign|Save")
	bool SaveCampaign();

	UFUNCTION(BlueprintCallable, Category="Campaign|Save")
	bool LoadCampaign();

	UFUNCTION(BlueprintCallable, Category="Campaign|Save")
	void RecordPlayerTransform(const FVector& Location, const FRotator& Rotation);

	UFUNCTION(BlueprintPure, Category="Campaign|Save")
	bool GetSavedPlayerTransform(FTransform& Transform) const;

	UFUNCTION(BlueprintPure, Category="Campaign|Save")
	UEvergreenCampaignSave* GetCampaignState() const { return CampaignState; }

	UFUNCTION(BlueprintCallable, Category="Business")
	bool RegisterBusiness(const FBusinessPersistentRecord& Record);

	UFUNCTION(BlueprintPure, Category="Business")
	bool FindBusiness(FName BusinessId, FBusinessPersistentRecord& Record) const;

	UFUNCTION(BlueprintPure, Category="Business|Catalog")
	TArray<FBusinessPropertyDefinition> GetPropertyCatalog() const;

	UFUNCTION(BlueprintCallable, Category="Campaign|Time")
	bool AdvanceCampaignTime(int64 Minutes);

	UFUNCTION(BlueprintCallable, Category="Hotel|Housekeeping")
	bool SetRoomReady(FName BusinessId, FName RoomId, bool bReady);

	UFUNCTION(BlueprintPure, Category="Hotel|Reservations")
	bool IsRoomAvailable(FName BusinessId, FName RoomId, int64 ArrivalMinute, int64 DepartureMinute) const;

	UFUNCTION(BlueprintPure, Category="Hotel|Reservations")
	static bool IsReservationWindowValid(int64 CurrentMinute, int64 ArrivalMinute, int64 DepartureMinute);

	UFUNCTION(BlueprintPure, Category="Hotel|Reservations")
	static int32 CalculateStayNights(int64 ArrivalMinute, int64 DepartureMinute);

	UFUNCTION(BlueprintPure, Category="Hotel|Reservations")
	static bool ReservationIntervalsOverlap(int64 FirstStart, int64 FirstEnd, int64 SecondStart, int64 SecondEnd);

	UFUNCTION(BlueprintCallable, Category="Hotel|Reservations")
	bool CreateReservation(FName BusinessId, FName RoomId, FGuid GuestId, int64 ArrivalMinute,
		int64 DepartureMinute, EBusinessBookingChannel Channel, FGuid& OutReservationId);

	UFUNCTION(BlueprintCallable, Category="Hotel|Reservations")
	bool ConfirmReservation(FGuid ReservationId);

	UFUNCTION(BlueprintCallable, Category="Hotel|Reservations")
	bool CancelReservation(FGuid ReservationId);

	UFUNCTION(BlueprintCallable, Category="Hotel|Reservations")
	bool CheckInReservation(FGuid ReservationId);

	UFUNCTION(BlueprintCallable, Category="Hotel|Reservations")
	bool CheckOutReservation(FGuid ReservationId);

	UFUNCTION(BlueprintCallable, Category="Hotel|Guest Vehicles")
	void RefreshGuestVehiclePresentation();

	UFUNCTION(BlueprintCallable, Category="Finance")
	bool PostBusinessTransaction(FName BusinessId, EBusinessAccount Account, double Amount, const FText& Description);

	UFUNCTION(BlueprintCallable, Category="Business|Employees")
	bool HireEmployee(FName BusinessId, FName RoleId, const FText& DisplayName, double WagePerShift, FGuid& OutEmployeeId);

	UFUNCTION(BlueprintCallable, Category="Business|Employees")
	bool AssignEmployeeToRoom(FGuid EmployeeId, FName RoomId);

	UFUNCTION(BlueprintCallable, Category="Business|Employees")
	bool CompleteEmployeeTask(FGuid EmployeeId);

	UFUNCTION(BlueprintPure, Category="Business|Inventory")
	int32 GetHousekeepingSupplyKitsForBusiness(FName BusinessId) const;

	UFUNCTION(BlueprintCallable, Category="Business|Inventory")
	bool RestockHousekeepingSupplies(FName BusinessId, int32 KitsToOrder = 5);

	UFUNCTION(BlueprintPure, Category="Business|Inventory")
	int32 GetHousekeepingSupplyKits() const { return CampaignState ? CampaignState->HousekeepingSupplyKits : 0; }

private:
	static const FString CampaignSlotName;
	static const TArray<FBusinessPropertyDefinition>& GetSourcePropertyDefinitions();
	static FName MakeRoomId(int32 ZeroBasedRoomIndex);
	void EnsureSourcePropertyCatalog();
	const FBusinessPropertyDefinition* FindPropertyDefinition(FName BusinessId) const;
	FBusinessPersistentRecord* FindMutableBusiness(FName BusinessId);
	FBusinessRoomPersistentRecord* FindMutableRoom(FName BusinessId, FName RoomId);
	FReservationPersistentRecord* FindMutableReservation(FGuid ReservationId);
	FEmployeePersistentRecord* FindMutableEmployee(FGuid EmployeeId);
	void PostBusinessTransactionInternal(FBusinessPersistentRecord& Business, EBusinessAccount Account,
		double Amount, const FText& Description);
	UPROPERTY(Transient)
	TObjectPtr<UEvergreenCampaignSave> CampaignState;
	bool bReceptionPreview = false;
};
