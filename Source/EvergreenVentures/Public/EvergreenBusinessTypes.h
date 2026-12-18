#pragma once

#include "CoreMinimal.h"
#include "EvergreenBusinessTypes.generated.h"

UENUM(BlueprintType)
enum class EBusinessCategory : uint8
{
	Hotel,
	Restaurant,
	Bar,
	Cafe,
	GasStation,
	Retail,
	Supermarket,
	ShoppingMall,
	Warehouse,
	Automotive,
	RealEstate,
	PublicService,
	Other
};

UENUM(BlueprintType)
enum class EBusinessOwnershipStatus : uint8
{
	Locked,
	Available,
	Owned,
	UnderDevelopment,
	ForSale
};

UENUM(BlueprintType)
enum class EBusinessRoomStatus : uint8
{
	Ready,
	Reserved,
	Occupied,
	NeedsCleaning,
	OutOfService,
	CheckoutPending,
	CleaningInProgress
};

UENUM(BlueprintType)
enum class EBusinessReservationStatus : uint8
{
	PendingApproval,
	Confirmed,
	CheckedIn,
	Completed,
	Cancelled,
	NoShow
};

UENUM(BlueprintType)
enum class EBusinessBookingChannel : uint8
{
	WalkIn,
	Online,
	Telephone,
	Conference
};

UENUM(BlueprintType)
enum class EBusinessAccount : uint8
{
	RoomRevenue,
	ServiceRevenue,
	Payroll,
	Supplies,
	Maintenance,
	Electricity,
	Water,
	Internet,
	Adjustments,
	Financing
};

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FBusinessPropertyDefinition
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business")
	FName BusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business")
	FName RequiresBusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business")
	FName LayoutId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business")
	EBusinessCategory Category = EBusinessCategory::Hotel;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business")
	int32 UnityPropertyId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business", meta=(ClampMin="0"))
	int32 RoomCapacity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business", meta=(ClampMin="0"))
	int32 PurchasePrice = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business", meta=(ClampMin="0"))
	int32 BaseNightlyRate = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business", meta=(ClampMin="0"))
	int32 OpeningOperatingCapital = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Business")
	bool bLayoutImplemented = false;
};

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FBusinessRoomPersistentRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Room")
	FName BusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Room")
	FName RoomId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Room")
	EBusinessRoomStatus Status = EBusinessRoomStatus::Ready;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Room")
	bool bReadyForGuest = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Room")
	FName RoomTypeId = FName(TEXT("standard"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Room")
	double NightlyRate = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Room")
	FGuid CurrentReservationId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Room")
	FGuid CurrentGuestId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Room")
	int64 DepartureMinute = 0;
};

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FBusinessPersistentRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FName BusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FName DistrictId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	int32 UnityPropertyId = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FName LayoutId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FName RequiresBusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	int32 RoomCapacity = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	int32 BaseNightlyRate = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	int32 OpeningOperatingCapital = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	bool bLayoutImplemented = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	bool bManualOnlineApproval = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	int64 CurrentGameMinute = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	EBusinessCategory Category = EBusinessCategory::Other;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	EBusinessOwnershipStatus Ownership = EBusinessOwnershipStatus::Available;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FVector WorldLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FVector EntranceLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FVector ParkingLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FVector2D FootprintMeters = FVector2D::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	TArray<FBusinessRoomPersistentRecord> Rooms;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business", meta=(ClampMin="0.0"))
	double PurchasePrice = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	double CashOnHand = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	double LifetimeRevenue = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	double LifetimeExpenses = 0.0;
 UPROPERTY(SaveGame) float GuestSatisfaction=70.f;
 UPROPERTY(SaveGame) float Reputation=50.f;
 UPROPERTY(SaveGame) int32 GuestReviews=0;

};

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FEmployeePersistentRecord
{
	GENERATED_BODY()

 UPROPERTY(SaveGame) FString AppearanceAsset;
 UPROPERTY(SaveGame) FName VoiceId;
 UPROPERTY(SaveGame) FString Personality;
 UPROPERTY(SaveGame) int32 SkillLevel=1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Employee")
	FGuid EmployeeId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Employee")
	FName BusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Employee")
	FName RoleId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Employee")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Employee")
	double WagePerShift = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Employee")
	bool bEmployed = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Employee")
	FName CurrentTaskId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Employee")
	FName ActivityId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Employee")
	FName AssignedRoomId = NAME_None;
};

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FReservationPersistentRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	FGuid ReservationId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	FName BusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	FName RoomId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	FGuid GuestId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	FString GuestName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	int64 ArrivalMinute = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	int64 DepartureMinute = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	int64 CheckInMinute = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	int64 CheckOutMinute = -1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	EBusinessReservationStatus Status = EBusinessReservationStatus::Confirmed;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	EBusinessBookingChannel Channel = EBusinessBookingChannel::WalkIn;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	int32 NightlyRate = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	double QuotedTotal = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	bool bRevenueDeferred = false;
};

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FBusinessTransactionRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Finance")
	FGuid TransactionId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Finance")
	FName BusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Finance")
	int64 GameMinute = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Finance")
	EBusinessAccount Account = EBusinessAccount::Adjustments;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Finance")
	double Amount = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Finance")
	double BalanceAfter = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Finance")
	FText Description;
};

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FVehiclePersistentRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Vehicle")
	FGuid VehicleId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Vehicle")
	FName BusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Vehicle")
	FName VehicleTypeId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Vehicle")
	FTransform WorldTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Vehicle")
	FName StatusId = NAME_None;
};

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FIncidentPersistentRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Incident")
	FGuid IncidentId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Incident")
	FName BusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Incident")
	FGuid SuspectId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Incident")
	FName IncidentTypeId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Incident")
	FName StateId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Incident")
	FName PlayerDecisionId = NAME_None;
};
