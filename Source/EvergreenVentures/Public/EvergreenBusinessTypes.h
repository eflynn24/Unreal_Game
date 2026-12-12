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

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FBusinessPersistentRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FName BusinessId = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	FName DistrictId = NAME_None;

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

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business", meta=(ClampMin="0.0"))
	double PurchasePrice = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	double CashOnHand = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	double LifetimeRevenue = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Business")
	double LifetimeExpenses = 0.0;
};

USTRUCT(BlueprintType)
struct EVERGREENVENTURES_API FEmployeePersistentRecord
{
	GENERATED_BODY()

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
	int64 CheckInDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	int64 CheckOutDay = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	uint8 Status = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Reservation")
	double QuotedTotal = 0.0;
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
