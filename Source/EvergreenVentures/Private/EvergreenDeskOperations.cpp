#include "EvergreenBusinessSubsystem.h"

bool UEvergreenBusinessSubsystem::CreateDeskArrival(FName BusinessId, const FString& GuestName,
	int64 Arrival, int64 Departure, FGuid& ReservationId)
{
	ReservationId.Invalidate();
	const FBusinessPersistentRecord* Business = FindMutableBusiness(BusinessId);
	if (!Business || Business->Ownership != EBusinessOwnershipStatus::Owned || GuestName.IsEmpty() ||
		!IsReservationWindowValid(CampaignState->CurrentGameMinute, Arrival, Departure))
	{
		return false;
	}
	FReservationPersistentRecord& Reservation = CampaignState->Reservations.AddDefaulted_GetRef();
	Reservation.ReservationId = FGuid::NewGuid();
	Reservation.BusinessId = BusinessId;
	const auto* Prior=CampaignState->Reservations.FindByPredicate([&GuestName](const FReservationPersistentRecord& R){return R.GuestName==GuestName;});
 Reservation.GuestId=Prior?Prior->GuestId:FGuid::NewGuid();
	Reservation.GuestName = GuestName;
	Reservation.ArrivalMinute = Arrival;
	Reservation.DepartureMinute = Departure;
	ReservationId = Reservation.ReservationId;
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::AssignDeskRoom(FGuid ReservationId, FName RoomId)
{
	FReservationPersistentRecord* Reservation = FindMutableReservation(ReservationId);
	if (!Reservation || Reservation->Status != EBusinessReservationStatus::Confirmed ||
		!Reservation->RoomId.IsNone() || CampaignState->CurrentGameMinute < Reservation->ArrivalMinute ||
		CampaignState->CurrentGameMinute >= Reservation->DepartureMinute)
	{
		return false;
	}
	FBusinessRoomPersistentRecord* Room = FindMutableRoom(Reservation->BusinessId, RoomId);
	if (!Room || !Room->bReadyForGuest || Room->Status != EBusinessRoomStatus::Ready ||
		!IsRoomAvailable(Reservation->BusinessId, RoomId, CampaignState->CurrentGameMinute, Reservation->DepartureMinute))
	{
		return false;
	}
	Room->Status = EBusinessRoomStatus::Reserved;
	Room->CurrentReservationId = ReservationId;
	Reservation->RoomId = RoomId;
 for(auto& Request:CampaignState->GuestRequests)if(Request.ReservationId==ReservationId)Request.RoomId=RoomId;
	Reservation->NightlyRate = FMath::RoundToInt(Room->NightlyRate);
	Reservation->QuotedTotal = Reservation->NightlyRate * CalculateStayNights(Reservation->ArrivalMinute, Reservation->DepartureMinute);
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::GetReservation(FGuid ReservationId, FReservationPersistentRecord& Record) const
{
	const FReservationPersistentRecord* Reservation = CampaignState ? CampaignState->Reservations.FindByPredicate(
		[ReservationId](const FReservationPersistentRecord& Entry) { return Entry.ReservationId == ReservationId; }) : nullptr;
	if (!Reservation)
	{
		return false;
	}
	Record = *Reservation;
	return true;
}

bool UEvergreenBusinessSubsystem::CreateSophieStay(int32 Choice, FGuid& ReservationId, FGuid& EmployeeId)
{
	ReservationId.Invalidate();
	EmployeeId.Invalidate();
	if (!CampaignState || CampaignState->bSophieAccommodationChoiceMade || Choice < 0 || Choice > 4)
	{
		return false;
	}

	FBusinessPersistentRecord* Motel = FindMutableBusiness(FName(TEXT("property:RoadsideMotel")));
	FBusinessRoomPersistentRecord* Room = FindMutableRoom(FName(TEXT("property:RoadsideMotel")), MakeRoomId(3));
	if (!Motel || !Room || Room->Status != EBusinessRoomStatus::Ready || !Room->bReadyForGuest)
	{
		return false;
	}
	if (Choice == 1 && Motel->CashOnHand < 120.0)
	{
		return false;
	}

	CampaignState->bSophieAccommodationChoiceMade = true;
	CampaignState->SophieAccommodationChoice = Choice;
 CampaignState->SophieTrust=Choice==0?20:Choice==1?15:Choice==4?5:Choice==2?-10:-30;
 CampaignState->SophieRepaymentPerDay=Choice==4?20.:0.;
 if(Choice==2)CampaignState->SophieOutstandingBalance=0.;
	if (Choice == 3)
	{
		CampaignState->SophieReservationId.Invalidate();
		return SaveCampaign();
	}

	FReservationPersistentRecord& Stay = CampaignState->Reservations.AddDefaulted_GetRef();
	Stay.ReservationId = FGuid::NewGuid();
	Stay.BusinessId = Motel->BusinessId;
	Stay.RoomId = Room->RoomId;
	Stay.GuestId = FGuid::NewGuid();
	Stay.GuestName = TEXT("Sophie Reed");
	Stay.ArrivalMinute = CampaignState->CurrentGameMinute;
	Stay.DepartureMinute = CampaignState->CurrentGameMinute + (Choice == 2 ? 2 : 4) * 1440;
	Stay.CheckInMinute = CampaignState->CurrentGameMinute;
	Stay.Status = EBusinessReservationStatus::CheckedIn;
	Stay.Channel = EBusinessBookingChannel::WalkIn;
	Stay.NightlyRate = Choice == 2 ? FMath::RoundToInt(Room->NightlyRate) : 0;
	Stay.QuotedTotal = Choice == 2 ? Stay.NightlyRate * UEvergreenBusinessSubsystem::CalculateStayNights(
		Stay.ArrivalMinute, Stay.DepartureMinute) : 0.0;
	Stay.bRevenueDeferred = false;
	ReservationId = Stay.ReservationId;
	CampaignState->SophieReservationId = Stay.ReservationId;

	Room->Status = EBusinessRoomStatus::Occupied;
	Room->bReadyForGuest = false;
	Room->CurrentReservationId = Stay.ReservationId;
	Room->CurrentGuestId = Stay.GuestId;
	Room->DepartureMinute = Stay.DepartureMinute;

	if (Choice == 1)
	{
		FEmployeePersistentRecord Employee;
		Employee.EmployeeId = FGuid::NewGuid();
		Employee.BusinessId = Motel->BusinessId;
		Employee.RoleId = FName(TEXT("housekeeper_frontdesk_assistant"));
		Employee.DisplayName = FText::FromString(TEXT("Sophie Reed"));
		Employee.WagePerShift = 120.0; // $15/hour for an eight-hour shift.
		Employee.bEmployed = true;
		CampaignState->Employees.Add(Employee);
		PostBusinessTransactionInternal(*Motel, EBusinessAccount::Payroll, -Employee.WagePerShift,
			FText::FromString(TEXT("Sophie Reed · first shift at $15/hour")));
		EmployeeId = Employee.EmployeeId;
		CampaignState->SophieEmployeeId = Employee.EmployeeId;
	}
	else if (Choice == 2)
	{
		PostBusinessTransactionInternal(*Motel, EBusinessAccount::RoomRevenue, Stay.QuotedTotal,
			FText::FromString(TEXT("Sophie Reed · two-night outstanding balance")));
	}

	SaveCampaign();
	RefreshGuestVehiclePresentation();
	return true;
}

bool UEvergreenBusinessSubsystem::GetEmployee(FGuid EmployeeId, FEmployeePersistentRecord& Record) const
{
	const FEmployeePersistentRecord* Employee = CampaignState ? CampaignState->Employees.FindByPredicate(
		[EmployeeId](const FEmployeePersistentRecord& Entry) { return Entry.EmployeeId == EmployeeId; }) : nullptr;
	if (!Employee)
	{
		return false;
	}
	Record = *Employee;
	return true;
}

bool UEvergreenBusinessSubsystem::SetEmployeeTaskState(FGuid EmployeeId, FName TaskId, FName RoomId)
{
	FEmployeePersistentRecord* Employee = FindMutableEmployee(EmployeeId);
	if (!CampaignState || !Employee || !Employee->bEmployed)
	{
		return false;
	}
	Employee->ActivityId = TaskId;
	// Presentation phases must not overwrite the housekeeper's assigned
	// clean_room job. Completion validates that job and its room separately.
	if (Employee->RoleId != FName(TEXT("housekeeper")))
	{
		Employee->CurrentTaskId = TaskId;
		Employee->AssignedRoomId = TaskId.IsNone() ? NAME_None : RoomId;
	}
	return SaveCampaign();
}

bool UEvergreenBusinessSubsystem::TakeHousekeepingKit()
{
	if (!CampaignState || CampaignState->HousekeepingSupplyKits <= 0)
	{
		return false;
	}
	--CampaignState->HousekeepingSupplyKits;
	SaveCampaign();
	return true;
}

int32 UEvergreenBusinessSubsystem::GetHousekeepingSupplyKitsForBusiness(FName BusinessId) const
{
	const FBusinessPersistentRecord* Business = CampaignState ? CampaignState->Businesses.FindByPredicate(
		[BusinessId](const FBusinessPersistentRecord& Entry) { return Entry.BusinessId == BusinessId; }) : nullptr;
	return Business && Business->Ownership == EBusinessOwnershipStatus::Owned
		? CampaignState->HousekeepingSupplyKits : 0;
}

bool UEvergreenBusinessSubsystem::BeginManualTurnover(FName BusinessId, FName RoomId)
{
	FBusinessRoomPersistentRecord* Room = FindMutableRoom(BusinessId, RoomId);
	if (!Room || Room->Status != EBusinessRoomStatus::NeedsCleaning)
	{
		return false;
	}
	Room->Status = EBusinessRoomStatus::CleaningInProgress;
	SaveCampaign();
	return true;
}

bool UEvergreenBusinessSubsystem::FinishManualTurnover(FName BusinessId, FName RoomId)
{
	const FBusinessRoomPersistentRecord* Room = FindMutableRoom(BusinessId, RoomId);
	return Room && Room->Status == EBusinessRoomStatus::CleaningInProgress && SetRoomReady(BusinessId, RoomId, true);
}
