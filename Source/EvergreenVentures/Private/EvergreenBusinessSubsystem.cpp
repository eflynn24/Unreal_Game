#include "EvergreenBusinessSubsystem.h"
#include "EvergreenPocVehiclePawn.h"
#include "EvergreenReceptionGameMode.h"
#include "EvergreenPlayerCharacter.h"
#include "EngineUtils.h"

#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"

namespace EvergreenBusinessIds
{
	const FName RoadsideMotel(TEXT("property:RoadsideMotel"));
}

const FString UEvergreenBusinessSubsystem::CampaignSlotName(TEXT("EvergreenCampaign_01"));

const TArray<FBusinessPropertyDefinition>& UEvergreenBusinessSubsystem::GetSourcePropertyDefinitions()
{
	static const TArray<FBusinessPropertyDefinition> Definitions = []	{
		TArray<FBusinessPropertyDefinition> Result;
		auto AddHotel = [&Result](const TCHAR* Id, const TCHAR* Name, int32 UnityId, int32 Rooms,
			int32 Price, int32 Rate, int32 OpeningCash, const TCHAR* Layout, bool bImplemented,
			const TCHAR* Requires = TEXT(""))
		{
			FBusinessPropertyDefinition Definition;
			Definition.BusinessId = FName(Id);
			Definition.RequiresBusinessId = FName(Requires);
			Definition.LayoutId = FName(Layout);
			Definition.DisplayName = FText::FromString(Name);
			Definition.Category = EBusinessCategory::Hotel;
			Definition.UnityPropertyId = UnityId;
			Definition.RoomCapacity = Rooms;
			Definition.PurchasePrice = Price;
			Definition.BaseNightlyRate = Rate;
			Definition.OpeningOperatingCapital = OpeningCash;
			Definition.bLayoutImplemented = bImplemented;
			Result.Add(Definition);
		};

		// Values and the currently incomplete Boutique layout are copied from
		// CountyPortfolio.Offers in the Unity source, not generated UE estimates.
		AddHotel(TEXT("property:RoadsideMotel"), TEXT("Roadside Motel"), 101, 8, 0, 65, 230, TEXT("Roadside"), true);
		AddHotel(TEXT("property:BudgetHotel"), TEXT("Riverside Hotel"), 205, 20, 1750, 85, 625, TEXT("BudgetLobby"), true);
		AddHotel(TEXT("property:BusinessHotel"), TEXT("Evergreen Lodge & Suites"), 310, 44, 3400, 129, 1200, TEXT("WoodlandHotel"), true);
		AddHotel(TEXT("property:BoutiqueHotel"), TEXT("Boutique Hotel"), 420, 60, 6800, 118, 980, TEXT("Dashboard"), false,
			TEXT("property:BusinessHotel"));
		AddHotel(TEXT("property:LuxuryHotel"), TEXT("Grand Evergreen Hotel"), 550, 72, 16800, 185, 4200, TEXT("UpscaleHotel"), true);
		return Result;
	}();
	return Definitions;
}

void UEvergreenBusinessSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	CampaignState = Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromSlot(CampaignSlotName, 0));
	const bool bFreshCampaign = CampaignState == nullptr;
	if (bFreshCampaign)
	{
		CampaignState = NewObject<UEvergreenCampaignSave>(this);
		CampaignState->SchemaVersion = 4;
		CampaignState->PlayerFunds = 0.0;
		CampaignState->CurrentGameMinute = 7 * 60;
		CampaignState->bTutorialActive = true;
		CampaignState->bTutorialCompleted = false;
		CampaignState->TutorialStage = 0;
	}
	EnsureSourcePropertyCatalog();
	if (bFreshCampaign)
	{
		if (FBusinessPersistentRecord* Motel = FindMutableBusiness(EvergreenBusinessIds::RoadsideMotel))
		{
			// The revised Unity first-day flow starts with protected operating cash.
			Motel->Ownership = EBusinessOwnershipStatus::Owned;
			Motel->CashOnHand = 2500.0;
			Motel->CurrentGameMinute = CampaignState->CurrentGameMinute;
		}
	}
}

void UEvergreenBusinessSubsystem::BeginReceptionPreview()
{
	bReceptionPreview = true;
	CampaignState = NewObject<UEvergreenCampaignSave>(this);
	EnsureSourcePropertyCatalog();
	FBusinessPersistentRecord* Motel = FindMutableBusiness(EvergreenBusinessIds::RoadsideMotel);
	check(Motel && Motel->Rooms.Num() >= 2);
	Motel->Ownership = EBusinessOwnershipStatus::Owned;
	Motel->CashOnHand = 2500.0;
	Motel->CurrentGameMinute = CampaignState->CurrentGameMinute;

}

void UEvergreenBusinessSubsystem::BeginNewCampaign()
{
	BeginReceptionPreview();
	bReceptionPreview = false;
}

void UEvergreenBusinessSubsystem::Deinitialize()
{
	if (CampaignState)
	{
		SaveCampaign();
	}
	Super::Deinitialize();
}

bool UEvergreenBusinessSubsystem::SaveCampaign()
{
 if(GetWorld())if(auto* Mode=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>())Mode->CaptureTutorialState();
	if (!CampaignState)
	{
		return false;
	}
	if(GetWorld())
 {
  auto* Pawn=UGameplayStatics::GetPlayerPawn(this,0);CampaignState->bPlayerWasDriving=Pawn && Pawn->IsA<AEvergreenPocVehiclePawn>();
  if(Pawn && !CampaignState->bPlayerWasDriving)RecordPlayerTransform(Pawn->GetActorLocation(),Pawn->GetActorRotation());
 }
 if(GetWorld())for (TActorIterator<AEvergreenPocVehiclePawn> It(GetWorld()); It; ++It)
		if (It->ActorHasTag(TEXT("EvergreenVehicle=Player")))
		{
			CampaignState->bHasSavedProtagonistCar = true;
			CampaignState->SavedProtagonistCarTransform = It->GetActorTransform();
   CampaignState->ProtagonistCarCondition=It->GetCondition();
   CampaignState->bProtagonistHeadlights=It->AreHeadlightsOn();
			break;
		}
	CampaignState->SchemaVersion = 7;
	if(bReceptionPreview)return false;
 return UGameplayStatics::SaveGameToSlot(CampaignState, CampaignSlotName, 0);
}

void UEvergreenBusinessSubsystem::RecordPlayerTransform(const FVector& Location, const FRotator& Rotation)
{
	if (!CampaignState || Location.ContainsNaN() || Rotation.ContainsNaN())
	{
		return;
	}
	CampaignState->SavedPlayerLocation = Location;
	CampaignState->SavedPlayerRotation = Rotation;
	CampaignState->bHasSavedPlayerTransform = true;
}

bool UEvergreenBusinessSubsystem::GetSavedPlayerTransform(FTransform& Transform) const
{
	if (!CampaignState || !CampaignState->bHasSavedPlayerTransform ||
		CampaignState->SavedPlayerLocation.ContainsNaN() || CampaignState->SavedPlayerRotation.ContainsNaN())
	{
		return false;
	}
	Transform = FTransform(CampaignState->SavedPlayerRotation, CampaignState->SavedPlayerLocation, FVector::OneVector);
	return true;
}

bool UEvergreenBusinessSubsystem::LoadCampaign()
{
	UEvergreenCampaignSave* Loaded = Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromSlot(CampaignSlotName, 0));
	if (!Loaded)
	{
		return false;
	}
	CampaignState = Loaded;
	EnsureSourcePropertyCatalog();
	RefreshGuestVehiclePresentation();
	return true;
}

void UEvergreenBusinessSubsystem::RefreshGuestVehiclePresentation()
{
	UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	TSet<FName> OccupiedVehicleTags;
	// A freshly opened map, a new campaign, or a failed save load must start with
	// an empty lot. Only checked-in guests own a visible guest vehicle.
	if (CampaignState)
	{
		for (const FReservationPersistentRecord& Reservation : CampaignState->Reservations)
		{
			if (Reservation.BusinessId == EvergreenBusinessIds::RoadsideMotel &&
				Reservation.Status == EBusinessReservationStatus::CheckedIn && !Reservation.RoomId.IsNone())
			{
				OccupiedVehicleTags.Add(Reservation.RoomId);
			}
		}
	}

	int32 UpdatedVehicleGroups = 0;
	int32 UpdatedVehicleActors = 0;
	for (TActorIterator<AActor> ActorIt(World); ActorIt; ++ActorIt)
	{
		AActor* VehicleActor = *ActorIt;
		FName GuestVehicleTag = NAME_None;
		bool bIsVehicleGroup = false;
		bool bReservationVehicle = false;
		bool bReservationPresent = false;
		for (const FName& Tag : VehicleActor->Tags)
		{
			const FString TagString = Tag.ToString();
			const FString ReservationPrefix(TEXT("EvergreenGuestReservation="));
			if (TagString.StartsWith(ReservationPrefix) && CampaignState)
			{
				FGuid ReservationId;
				if (FGuid::Parse(TagString.Mid(ReservationPrefix.Len()), ReservationId))
				{
					bReservationVehicle = true;
					bReservationPresent = CampaignState->Reservations.ContainsByPredicate(
						[ReservationId](const FReservationPersistentRecord& Reservation)
						{
							return Reservation.ReservationId == ReservationId &&
								Reservation.Status != EBusinessReservationStatus::Cancelled &&
								Reservation.Status != EBusinessReservationStatus::NoShow;
						});
				}
			}
			if (TagString.StartsWith(TEXT("EvergreenGuestVehicle=")))
			{
				GuestVehicleTag = FName(*TagString.Mid(22));
				bIsVehicleGroup = true;
			}
			else if (TagString.StartsWith(TEXT("EvergreenGuestVehiclePart=")))
			{
				GuestVehicleTag = FName(*TagString.Mid(26));
			}
		}
		if (GuestVehicleTag.IsNone() && !bReservationVehicle)
		{
			continue;
		}

		const bool bGuestIsCheckedIn = bReservationVehicle ? bReservationPresent : OccupiedVehicleTags.Contains(GuestVehicleTag);
		VehicleActor->SetActorHiddenInGame(!bGuestIsCheckedIn);
		VehicleActor->SetActorEnableCollision(false);
		TArray<UPrimitiveComponent*> PrimitiveComponents;
		VehicleActor->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		for (UPrimitiveComponent* Primitive : PrimitiveComponents)
		{
			if (IsValid(Primitive))
			{
				Primitive->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			}
		}
		UpdatedVehicleActors++;
		if (bIsVehicleGroup)
		{
			++UpdatedVehicleGroups;
		}
	}

	UE_LOG(LogTemp, Display,
		TEXT("Guest parking presentation refreshed: %d room groups / %d independently tagged car actors, %d checked-in motel guests."),
		UpdatedVehicleGroups, UpdatedVehicleActors, OccupiedVehicleTags.Num());
}

bool UEvergreenBusinessSubsystem::RegisterBusiness(const FBusinessPersistentRecord& Record)
{
	if (!CampaignState || Record.BusinessId.IsNone())
	{
		return false;
	}

	if (FBusinessPersistentRecord* Existing = FindMutableBusiness(Record.BusinessId))
	{
		*Existing = Record;
	}
	else
	{
		CampaignState->Businesses.Add(Record);
	}
	return true;
}

bool UEvergreenBusinessSubsystem::FindBusiness(FName BusinessId, FBusinessPersistentRecord& Record) const
{
	if (!CampaignState)
	{
		return false;
	}
	const FBusinessPersistentRecord* Existing = CampaignState->Businesses.FindByPredicate(
		[BusinessId](const FBusinessPersistentRecord& Entry) { return Entry.BusinessId == BusinessId; });
	if (!Existing)
	{
		return false;
	}
	Record = *Existing;
	return true;
}

TArray<FBusinessPropertyDefinition> UEvergreenBusinessSubsystem::GetPropertyCatalog() const
{
	return GetSourcePropertyDefinitions();
}

bool UEvergreenBusinessSubsystem::AdvanceCampaignTime(int64 Minutes)
{
	if (!CampaignState || Minutes <= 0 || Minutes > MAX_int64 - CampaignState->CurrentGameMinute)
	{
		return false;
	}
	CampaignState->CurrentGameMinute += Minutes;
	for (FBusinessPersistentRecord& Business : CampaignState->Businesses)
	{
		Business.CurrentGameMinute = CampaignState->CurrentGameMinute;
		for (FBusinessRoomPersistentRecord& Room : Business.Rooms)
		{
			if (Room.Status == EBusinessRoomStatus::Occupied && Room.DepartureMinute <= Business.CurrentGameMinute)
			{
				Room.Status = EBusinessRoomStatus::CheckoutPending;
			}
		}
	}
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::SetRoomReady(FName BusinessId, FName RoomId, bool bReady)
{
	const FBusinessPersistentRecord* Business = CampaignState ? CampaignState->Businesses.FindByPredicate(
		[BusinessId](const FBusinessPersistentRecord& Entry) { return Entry.BusinessId == BusinessId; }) : nullptr;
	FBusinessRoomPersistentRecord* Room = FindMutableRoom(BusinessId, RoomId);
	if (!Business || Business->Ownership != EBusinessOwnershipStatus::Owned || !Room ||
		Room->Status == EBusinessRoomStatus::Occupied || Room->Status == EBusinessRoomStatus::CheckoutPending ||
		Room->Status == EBusinessRoomStatus::OutOfService || Room->Status == EBusinessRoomStatus::Reserved)
	{
		return false;
	}
	Room->bReadyForGuest = bReady;
	Room->Status = bReady ? EBusinessRoomStatus::Ready : EBusinessRoomStatus::NeedsCleaning;
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::IsRoomAvailable(FName BusinessId, FName RoomId, int64 ArrivalMinute, int64 DepartureMinute) const
{
 if(BusinessId==EvergreenBusinessIds::RoadsideMotel && RoomId==MakeRoomId(6))return false;
	if (!CampaignState || !IsReservationWindowValid(CampaignState->CurrentGameMinute, ArrivalMinute, DepartureMinute))
	{
		return false;
	}
	const FBusinessPersistentRecord* Business = CampaignState->Businesses.FindByPredicate(
		[BusinessId](const FBusinessPersistentRecord& Entry) { return Entry.BusinessId == BusinessId; });
	if (!Business || Business->Ownership != EBusinessOwnershipStatus::Owned || !Business->bLayoutImplemented ||
		!Business->Rooms.ContainsByPredicate([RoomId](const FBusinessRoomPersistentRecord& Room) { return Room.RoomId == RoomId; }))
	{
		return false;
	}
	const FBusinessRoomPersistentRecord* RoomRecord = Business->Rooms.FindByPredicate(
		[RoomId](const FBusinessRoomPersistentRecord& Room) { return Room.RoomId == RoomId; });
	if (!RoomRecord || !RoomRecord->bReadyForGuest || RoomRecord->Status != EBusinessRoomStatus::Ready)
	{
		return false;
	}
	const bool bRoomOccupied = Business->Rooms.ContainsByPredicate([RoomId](const FBusinessRoomPersistentRecord& Room)
	{
		return Room.RoomId == RoomId && (Room.Status == EBusinessRoomStatus::Occupied || Room.Status == EBusinessRoomStatus::CheckoutPending ||
			Room.Status == EBusinessRoomStatus::OutOfService);
	});
	if (bRoomOccupied)
	{
		return false;
	}
	for (const FReservationPersistentRecord& Existing : CampaignState->Reservations)
	{
		if (Existing.BusinessId != BusinessId || Existing.RoomId != RoomId ||
			Existing.Status == EBusinessReservationStatus::Cancelled ||
			Existing.Status == EBusinessReservationStatus::Completed ||
			Existing.Status == EBusinessReservationStatus::NoShow)
		{
			continue;
		}
		if (ReservationIntervalsOverlap(ArrivalMinute, DepartureMinute, Existing.ArrivalMinute, Existing.DepartureMinute))
		{
			return false;
		}
	}
	return true;
}

bool UEvergreenBusinessSubsystem::CreateReservation(FName BusinessId, FName RoomId, FGuid GuestId,
	int64 ArrivalMinute, int64 DepartureMinute, EBusinessBookingChannel Channel, FGuid& OutReservationId)
{
	OutReservationId.Invalidate();
	FBusinessPersistentRecord* Business = FindMutableBusiness(BusinessId);
	if (!Business || Channel == EBusinessBookingChannel::Telephone ||
		!IsRoomAvailable(BusinessId, RoomId, ArrivalMinute, DepartureMinute))
	{
		return false;
	}
	FBusinessRoomPersistentRecord* Room = FindMutableRoom(BusinessId, RoomId);
	if (!Room)
	{
		return false;
	}
	FReservationPersistentRecord Reservation;
	Reservation.ReservationId = FGuid::NewGuid();
	Reservation.BusinessId = BusinessId;
	Reservation.RoomId = RoomId;
	Reservation.GuestId = GuestId.IsValid() ? GuestId : FGuid::NewGuid();
	Reservation.ArrivalMinute = ArrivalMinute;
	Reservation.DepartureMinute = DepartureMinute;
	Reservation.Channel = Channel;
	Reservation.Status = Channel == EBusinessBookingChannel::Online && Business->bManualOnlineApproval
		? EBusinessReservationStatus::PendingApproval : EBusinessReservationStatus::Confirmed;
	Reservation.NightlyRate = Room->NightlyRate > 0.0 ? FMath::RoundToInt(Room->NightlyRate) : Business->BaseNightlyRate;
	Reservation.QuotedTotal = static_cast<double>(Reservation.NightlyRate * CalculateStayNights(ArrivalMinute, DepartureMinute));
	CampaignState->Reservations.Add(Reservation);
	OutReservationId = Reservation.ReservationId;
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::ConfirmReservation(FGuid ReservationId)
{
	FReservationPersistentRecord* Reservation = FindMutableReservation(ReservationId);
	if (!Reservation || Reservation->Status != EBusinessReservationStatus::PendingApproval)
	{
		return false;
	}
	Reservation->Status = EBusinessReservationStatus::Confirmed;
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::CancelReservation(FGuid ReservationId)
{
	FReservationPersistentRecord* Reservation = FindMutableReservation(ReservationId);
	if (!Reservation || Reservation->Status == EBusinessReservationStatus::CheckedIn ||
		Reservation->Status == EBusinessReservationStatus::Completed ||
		Reservation->Status == EBusinessReservationStatus::Cancelled)
	{
		return false;
	}
	if (Reservation->Status != EBusinessReservationStatus::PendingApproval && CampaignState &&
		Reservation->ArrivalMinute - CampaignState->CurrentGameMinute <= 120)
	{
		if (FBusinessPersistentRecord* Business = FindMutableBusiness(Reservation->BusinessId))
		{
			PostBusinessTransactionInternal(*Business, EBusinessAccount::Adjustments, 10.0,
				FText::FromString(TEXT("Late reservation cancellation")));
		}
	}
	if (FBusinessRoomPersistentRecord* Room = FindMutableRoom(Reservation->BusinessId, Reservation->RoomId))
	{
		if (Room->Status == EBusinessRoomStatus::Reserved && Room->CurrentReservationId == ReservationId)
		{
			Room->Status = EBusinessRoomStatus::Ready;
			Room->CurrentReservationId.Invalidate();
		}
	}
	Reservation->Status = EBusinessReservationStatus::Cancelled;
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::CheckInReservation(FGuid ReservationId)
{
	FReservationPersistentRecord* Reservation = FindMutableReservation(ReservationId);
	if (!Reservation || !CampaignState || Reservation->Status != EBusinessReservationStatus::Confirmed ||
		CampaignState->CurrentGameMinute < Reservation->ArrivalMinute ||
		CampaignState->CurrentGameMinute >= Reservation->DepartureMinute)
	{
		return false;
	}
	FBusinessPersistentRecord* Business = FindMutableBusiness(Reservation->BusinessId);
	FBusinessRoomPersistentRecord* Room = FindMutableRoom(Reservation->BusinessId, Reservation->RoomId);
	const bool bReservedForGuest = Room && Room->Status == EBusinessRoomStatus::Reserved &&
		Room->CurrentReservationId == ReservationId;
	if (!Business || !Room || !Room->bReadyForGuest || (Room->Status != EBusinessRoomStatus::Ready && !bReservedForGuest))
	{
		return false;
	}
	Reservation->Status = EBusinessReservationStatus::CheckedIn;
	Reservation->CheckInMinute = CampaignState->CurrentGameMinute;
	Room->Status = EBusinessRoomStatus::Occupied;
	Room->CurrentReservationId = Reservation->ReservationId;
	Room->CurrentGuestId = Reservation->GuestId;
	Room->DepartureMinute = Reservation->DepartureMinute;
	const bool bTutorialGuest = CampaignState->bTutorialActive && Reservation->BusinessId == EvergreenBusinessIds::RoadsideMotel &&
		(Reservation->RoomId == MakeRoomId(0) || Reservation->RoomId == MakeRoomId(1));
	Reservation->bRevenueDeferred = bTutorialGuest;
	if (!Reservation->bRevenueDeferred)
	{
		PostBusinessTransactionInternal(*Business, EBusinessAccount::RoomRevenue, Reservation->QuotedTotal,
			FText::FromString(TEXT("Guest check-in")));
	}
	if (Reservation->BusinessId == EvergreenBusinessIds::RoadsideMotel)
	{
		PostBusinessTransactionInternal(*Business, EBusinessAccount::Financing, 20.0,
			FText::FromString(TEXT("Check-in float")));
	}
	SaveCampaign();
	RefreshGuestVehiclePresentation();
	return true;
}

bool UEvergreenBusinessSubsystem::CheckOutReservation(FGuid ReservationId)
{
	FReservationPersistentRecord* Reservation = FindMutableReservation(ReservationId);
	if (!Reservation || !CampaignState || Reservation->Status != EBusinessReservationStatus::CheckedIn ||
		CampaignState->CurrentGameMinute < Reservation->DepartureMinute)
	{
		return false;
	}
	FBusinessPersistentRecord* Business = FindMutableBusiness(Reservation->BusinessId);
	FBusinessRoomPersistentRecord* Room = FindMutableRoom(Reservation->BusinessId, Reservation->RoomId);
	if (!Business || !Room || Room->CurrentReservationId != ReservationId)
	{
		return false;
	}
	if (Reservation->bRevenueDeferred)
	{
		PostBusinessTransactionInternal(*Business, EBusinessAccount::RoomRevenue, Reservation->QuotedTotal,
			FText::FromString(TEXT("Tutorial guest checkout")));
		Reservation->bRevenueDeferred = false;
	}
	for(auto& Q:CampaignState->GuestRequests)if(Q.ReservationId==ReservationId && Q.State!=EMotelRequestState::Completed && Q.State!=EMotelRequestState::Missed)
 {Q.State=EMotelRequestState::Missed;Business->GuestSatisfaction=FMath::Max(0.f,Business->GuestSatisfaction-8);Business->Reputation=FMath::Max(0.f,Business->Reputation-2);if(CampaignState->CarriedRequestId==Q.Id)CampaignState->CarriedRequestId.Invalidate();}
 Reservation->Status = EBusinessReservationStatus::Completed;
	Reservation->CheckOutMinute = CampaignState->CurrentGameMinute;
	Room->Status = EBusinessRoomStatus::NeedsCleaning;
	Room->bReadyForGuest = false;
	Room->CurrentReservationId.Invalidate();
	Room->CurrentGuestId.Invalidate();
	Room->DepartureMinute = 0;
	SaveCampaign();
	RefreshGuestVehiclePresentation();
	return true;
}

bool UEvergreenBusinessSubsystem::PostBusinessTransaction(FName BusinessId, EBusinessAccount Account,
	double Amount, const FText& Description)
{
	FBusinessPersistentRecord* Business = FindMutableBusiness(BusinessId);
	if (!Business || FMath::IsNearlyZero(Amount) || (CampaignState->bTutorialActive && Amount<0 && Account!=EBusinessAccount::Supplies && Account!=EBusinessAccount::Payroll && Account!=EBusinessAccount::Electricity))
	{
		return false;
	}
	PostBusinessTransactionInternal(*Business, Account, Amount, Description);
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::HireEmployee(FName BusinessId, FName RoleId, const FText& DisplayName,
	double WagePerShift, FGuid& OutEmployeeId)
{
	OutEmployeeId.Invalidate();
	FBusinessPersistentRecord* Business = FindMutableBusiness(BusinessId);
	if (!CampaignState || !Business || Business->Ownership != EBusinessOwnershipStatus::Owned ||
		RoleId.IsNone() || DisplayName.IsEmpty() || WagePerShift <= 0.0 || Business->CashOnHand < WagePerShift)
	{
		return false;
	}

	FEmployeePersistentRecord Employee;
	Employee.EmployeeId = FGuid::NewGuid();
	Employee.BusinessId = BusinessId;
	Employee.RoleId = RoleId;
	Employee.DisplayName = DisplayName;
	Employee.WagePerShift = WagePerShift;
	Employee.bEmployed = true;
	CampaignState->Employees.Add(Employee);
	PostBusinessTransactionInternal(*Business, EBusinessAccount::Payroll, -WagePerShift,
		FText::Format(NSLOCTEXT("EvergreenBusiness", "HiringWage", "First shift wage: {0}"), DisplayName));
	OutEmployeeId = Employee.EmployeeId;
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::AssignEmployeeToRoom(FGuid EmployeeId, FName RoomId)
{
	FEmployeePersistentRecord* Employee = FindMutableEmployee(EmployeeId);
	FBusinessPersistentRecord* Business = Employee ? FindMutableBusiness(Employee->BusinessId) : nullptr;
	FBusinessRoomPersistentRecord* Room = Employee ? FindMutableRoom(Employee->BusinessId, RoomId) : nullptr;
	if (!CampaignState || !Employee || !Employee->bEmployed || Employee->RoleId != FName(TEXT("housekeeper")) ||
		!Business || Business->Ownership != EBusinessOwnershipStatus::Owned || !Room ||
		Room->Status != EBusinessRoomStatus::NeedsCleaning || Room->bReadyForGuest ||
		Employee->CurrentTaskId != NAME_None || CampaignState->HousekeepingSupplyKits <= 0)
	{
		return false;
	}
	--CampaignState->HousekeepingSupplyKits;
	Employee->CurrentTaskId = FName(TEXT("clean_room"));
	Employee->AssignedRoomId = RoomId;
	Room->Status = EBusinessRoomStatus::CleaningInProgress;
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::CompleteEmployeeTask(FGuid EmployeeId)
{
	FEmployeePersistentRecord* Employee = FindMutableEmployee(EmployeeId);
	if (!Employee || !Employee->bEmployed ||
		(Employee->CurrentTaskId != FName(TEXT("prepare_room")) && Employee->CurrentTaskId != FName(TEXT("clean_room"))) ||
		Employee->AssignedRoomId.IsNone() || (Employee->BusinessId==EvergreenBusinessIds::RoadsideMotel && Employee->CurrentTaskId==TEXT("clean_room") && !ConsumeCartSupplies()))
	{
		return false;
	}
	const FName BusinessId = Employee->BusinessId;
	const FName RoomId = Employee->AssignedRoomId;
	if (!SetRoomReady(BusinessId, RoomId, true))
	{
		return false;
	}
	Employee = FindMutableEmployee(EmployeeId);
	if (Employee)
	{
		Employee->CurrentTaskId = NAME_None;
		Employee->AssignedRoomId = NAME_None;
	}
	return SaveCampaign();
}

bool UEvergreenBusinessSubsystem::RestockHousekeepingSupplies(FName BusinessId, int32 KitsToOrder)
{
	FBusinessPersistentRecord* Business = FindMutableBusiness(BusinessId);
	if (!CampaignState || !Business || Business->Ownership != EBusinessOwnershipStatus::Owned ||
		KitsToOrder <= 0 || KitsToOrder > 20 || CampaignState->HousekeepingSupplyKits > MAX_int32 - KitsToOrder)
	{
		return false;
	}
	constexpr double CostPerKit = 5.0;
	const double TotalCost = CostPerKit * KitsToOrder;
	if (Business->CashOnHand < TotalCost)
	{
		return false;
	}
	CampaignState->HousekeepingSupplyKits += KitsToOrder;
	PostBusinessTransactionInternal(*Business, EBusinessAccount::Supplies, -TotalCost,
		FText::Format(NSLOCTEXT("EvergreenBusiness", "HousekeepingRestock", "Ordered {0} housekeeping kits"), KitsToOrder));
	return SaveCampaign();
}

FName UEvergreenBusinessSubsystem::MakeRoomId(int32 ZeroBasedRoomIndex)
{
	return FName(*FString::Printf(TEXT("room_%02d"), ZeroBasedRoomIndex + 1));
}

bool UEvergreenBusinessSubsystem::IsReservationWindowValid(int64 CurrentMinute, int64 ArrivalMinute, int64 DepartureMinute)
{
	constexpr int64 MaximumBookingMinutes = 14LL * 1440LL;
	return CurrentMinute <= MAX_int64 - MaximumBookingMinutes && ArrivalMinute >= CurrentMinute &&
		DepartureMinute > ArrivalMinute && DepartureMinute <= CurrentMinute + MaximumBookingMinutes;
}

int32 UEvergreenBusinessSubsystem::CalculateStayNights(int64 ArrivalMinute, int64 DepartureMinute)
{
	if (DepartureMinute <= ArrivalMinute)
	{
		return 0;
	}
	const int64 NightCount = FMath::Max<int64>(1, DepartureMinute / 1440 - ArrivalMinute / 1440);
	return static_cast<int32>(FMath::Min<int64>(NightCount, MAX_int32));
}

bool UEvergreenBusinessSubsystem::ReservationIntervalsOverlap(int64 FirstStart, int64 FirstEnd, int64 SecondStart, int64 SecondEnd)
{
	return FirstStart < SecondEnd && SecondStart < FirstEnd;
}

void UEvergreenBusinessSubsystem::EnsureSourcePropertyCatalog()
{
	if (!CampaignState)
	{
		return;
	}
	if (CampaignState->Transactions.Num() == 0 && CampaignState->SchemaVersion < 2)
	{
		// Schema 1 had no transaction list. Existing financial totals remain authoritative;
		// do not synthesize historical transactions from balances.
		CampaignState->Transactions.Reset();
	}
 // Existing campaigns reached Sophie/final handover only after both tutorial
 // stays. Preserve those completed stays when upgrading the explicit counters.
 if(CampaignState->SchemaVersion<7 && (CampaignState->bFinalWalterConversationComplete || CampaignState->bSophieAccommodationChoiceMade))
 {CampaignState->IntroGuestCheckIns=2;CampaignState->IntroGuestCheckOuts=2;if(CampaignState->bSophieAccommodationChoiceMade)CampaignState->bFinalWalterConversationComplete=true;}
	for (const FBusinessPropertyDefinition& Definition : GetSourcePropertyDefinitions())
	{
		FBusinessPersistentRecord* Business = FindMutableBusiness(Definition.BusinessId);
		if (!Business)
		{
			FBusinessPersistentRecord NewBusiness;
			NewBusiness.BusinessId = Definition.BusinessId;
			NewBusiness.DisplayName = Definition.DisplayName;
			NewBusiness.Category = Definition.Category;
			NewBusiness.Ownership = Definition.bLayoutImplemented
				? EBusinessOwnershipStatus::Available : EBusinessOwnershipStatus::UnderDevelopment;
			CampaignState->Businesses.Add(NewBusiness);
			Business = &CampaignState->Businesses.Last();
		}
		Business->UnityPropertyId = Definition.UnityPropertyId;
		Business->LayoutId = Definition.LayoutId;
		Business->RequiresBusinessId = Definition.RequiresBusinessId;
		Business->DisplayName = Definition.DisplayName;
		Business->Category = Definition.Category;
		Business->RoomCapacity = Definition.RoomCapacity;
		Business->PurchasePrice = Definition.PurchasePrice;
		Business->BaseNightlyRate = Definition.BaseNightlyRate;
		Business->OpeningOperatingCapital = Definition.OpeningOperatingCapital;
		Business->bLayoutImplemented = Definition.bLayoutImplemented;
		if (Business->Rooms.Num() == 0)
		{
			for (int32 RoomIndex = 0; RoomIndex < Definition.RoomCapacity; ++RoomIndex)
			{
				FBusinessRoomPersistentRecord Room;
				Room.BusinessId = Definition.BusinessId;
				Room.RoomId = MakeRoomId(RoomIndex);
				Room.NightlyRate = Definition.BaseNightlyRate;
				Business->Rooms.Add(Room);
			}
		}
		if (Definition.BusinessId == EvergreenBusinessIds::RoadsideMotel && Business->Ownership == EBusinessOwnershipStatus::Available)
		{
			Business->Ownership = EBusinessOwnershipStatus::Owned;
		}
	}
	CampaignState->SchemaVersion = 7;
}

const FBusinessPropertyDefinition* UEvergreenBusinessSubsystem::FindPropertyDefinition(FName BusinessId) const
{
	return GetSourcePropertyDefinitions().FindByPredicate(
		[BusinessId](const FBusinessPropertyDefinition& Definition) { return Definition.BusinessId == BusinessId; });
}

FBusinessPersistentRecord* UEvergreenBusinessSubsystem::FindMutableBusiness(FName BusinessId)
{
	return CampaignState ? CampaignState->Businesses.FindByPredicate(
		[BusinessId](const FBusinessPersistentRecord& Entry) { return Entry.BusinessId == BusinessId; }) : nullptr;
}

FBusinessRoomPersistentRecord* UEvergreenBusinessSubsystem::FindMutableRoom(FName BusinessId, FName RoomId)
{
	FBusinessPersistentRecord* Business = FindMutableBusiness(BusinessId);
	return Business ? Business->Rooms.FindByPredicate(
		[RoomId](const FBusinessRoomPersistentRecord& Room) { return Room.RoomId == RoomId; }) : nullptr;
}

FReservationPersistentRecord* UEvergreenBusinessSubsystem::FindMutableReservation(FGuid ReservationId)
{
	return CampaignState ? CampaignState->Reservations.FindByPredicate(
		[ReservationId](const FReservationPersistentRecord& Reservation) { return Reservation.ReservationId == ReservationId; }) : nullptr;
}

FEmployeePersistentRecord* UEvergreenBusinessSubsystem::FindMutableEmployee(FGuid EmployeeId)
{
	return CampaignState ? CampaignState->Employees.FindByPredicate(
		[EmployeeId](const FEmployeePersistentRecord& Employee) { return Employee.EmployeeId == EmployeeId; }) : nullptr;
}

void UEvergreenBusinessSubsystem::PostBusinessTransactionInternal(FBusinessPersistentRecord& Business,
	EBusinessAccount Account, double Amount, const FText& Description)
{
	Business.CashOnHand += Amount;
	switch (Account)
	{
	case EBusinessAccount::RoomRevenue:
	case EBusinessAccount::ServiceRevenue:
		Business.LifetimeRevenue += Amount;
		break;
	case EBusinessAccount::Financing:
		break;
	default:
		if (Amount < 0.0)
		{
			Business.LifetimeExpenses += -Amount;
		}
		break;
	}
	FBusinessTransactionRecord Transaction;
	Transaction.TransactionId = FGuid::NewGuid();
	Transaction.BusinessId = Business.BusinessId;
	Transaction.GameMinute = CampaignState ? CampaignState->CurrentGameMinute : 0;
	Transaction.Account = Account;
	Transaction.Amount = Amount;
	Transaction.BalanceAfter = Business.CashOnHand;
	Transaction.Description = Description;
	if (CampaignState)
	{
		CampaignState->Transactions.Add(Transaction);
		constexpr int32 LedgerLimit = 2048;
		if (CampaignState->Transactions.Num() > LedgerLimit)
		{
			CampaignState->Transactions.RemoveAt(0, CampaignState->Transactions.Num() - LedgerLimit, EAllowShrinking::No);
		}
	}
}

void UEvergreenBusinessSubsystem::RestoreReceptionPreviewSnapshot(UEvergreenCampaignSave* Snapshot){if(Snapshot){CampaignState=DuplicateObject<UEvergreenCampaignSave>(Snapshot,this);bReceptionPreview=true;}}
