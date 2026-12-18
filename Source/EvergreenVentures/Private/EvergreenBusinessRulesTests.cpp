#if WITH_DEV_AUTOMATION_TESTS

#include "EvergreenCampaignSave.h"
#include "EvergreenBusinessSubsystem.h"
#include "Misc/AutomationTest.h"
#include "Kismet/GameplayStatics.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEvergreenReservationRulesTest,
	"Evergreen.Business.ReservationRules",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEvergreenReservationRulesTest::RunTest(const FString& Parameters)
{
	static_cast<void>(Parameters);

	TestTrue(TEXT("A same-day reservation window is valid"),
		UEvergreenBusinessSubsystem::IsReservationWindowValid(420, 540, 1080));
	TestTrue(TEXT("The 14-day upper boundary is inclusive"),
		UEvergreenBusinessSubsystem::IsReservationWindowValid(420, 420, 420 + 14LL * 1440LL));
	TestFalse(TEXT("Arrival before the business clock is rejected"),
		UEvergreenBusinessSubsystem::IsReservationWindowValid(420, 419, 1080));
	TestFalse(TEXT("A zero-length reservation is rejected"),
		UEvergreenBusinessSubsystem::IsReservationWindowValid(420, 540, 540));
	TestFalse(TEXT("Bookings beyond fourteen days are rejected"),
		UEvergreenBusinessSubsystem::IsReservationWindowValid(420, 420, 421 + 14LL * 1440LL));

	TestEqual(TEXT("Unity bills at least one night for a same-day stay"),
		UEvergreenBusinessSubsystem::CalculateStayNights(540, 1080), 1);
	TestEqual(TEXT("A stay crossing one midnight is one night"),
		UEvergreenBusinessSubsystem::CalculateStayNights(1380, 1500), 1);
	TestEqual(TEXT("A stay crossing two midnights is two nights"),
		UEvergreenBusinessSubsystem::CalculateStayNights(1380, 2940), 2);

	TestTrue(TEXT("Overlapping room intervals are rejected"),
		UEvergreenBusinessSubsystem::ReservationIntervalsOverlap(100, 200, 199, 300));
	TestFalse(TEXT("Back-to-back reservations do not overlap"),
		UEvergreenBusinessSubsystem::ReservationIntervalsOverlap(100, 200, 200, 300));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FEvergreenCampaignSaveRoundTripTest,
	"Evergreen.Persistence.VersionedCampaignRoundTrip",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FEvergreenCampaignSaveRoundTripTest::RunTest(const FString& Parameters)
{
	static_cast<void>(Parameters);
	const FString SlotName = FString::Printf(TEXT("EvergreenMigrationTest_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UEvergreenCampaignSave* Save = NewObject<UEvergreenCampaignSave>();
	Save->SchemaVersion = 3;
	Save->TutorialStage = 7;
	Save->bTutorialActive = true;
	Save->CurrentGameMinute = 1080;
	Save->PlayerFunds = 1245.50;

	FBusinessPersistentRecord Business;
	Business.BusinessId = FName(TEXT("property:RoadsideMotel"));
	Business.UnityPropertyId = 101;
	Business.CashOnHand = 812.25;
	FBusinessRoomPersistentRecord Room;
	Room.BusinessId = Business.BusinessId;
	Room.RoomId = FName(TEXT("room_01"));
	Room.Status = EBusinessRoomStatus::Occupied;
	Room.bReadyForGuest = false;
	Business.Rooms.Add(Room);
	Save->Businesses.Add(Business);

	FReservationPersistentRecord Reservation;
	Reservation.ReservationId = FGuid::NewGuid();
	Reservation.BusinessId = Business.BusinessId;
	Reservation.RoomId = Room.RoomId;
	Reservation.ArrivalMinute = 900;
	Reservation.DepartureMinute = 1800;
	Reservation.Status = EBusinessReservationStatus::CheckedIn;
	Save->Reservations.Add(Reservation);

	FBusinessTransactionRecord Transaction;
	Transaction.TransactionId = FGuid::NewGuid();
	Transaction.BusinessId = Business.BusinessId;
	Transaction.Amount = -24.50;
	Transaction.BalanceAfter = Business.CashOnHand;
	Save->Transactions.Add(Transaction);

	if (!UGameplayStatics::SaveGameToSlot(Save, SlotName, 0))
	{
		AddError(TEXT("Could not write the temporary campaign test slot."));
		return false;
	}

	UEvergreenCampaignSave* Loaded = Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	TestNotNull(TEXT("Versioned campaign save reloads"), Loaded);
	if (Loaded)
	{
		TestEqual(TEXT("Schema version persists"), Loaded->SchemaVersion, 3);
		TestEqual(TEXT("Tutorial stage persists"), Loaded->TutorialStage, 7);
		TestEqual(TEXT("Tutorial clock persists"), Loaded->CurrentGameMinute, static_cast<int64>(1080));
		TestEqual(TEXT("Player funds persist"), Loaded->PlayerFunds, 1245.50);
		TestEqual(TEXT("Business record count persists"), Loaded->Businesses.Num(), 1);
		if (Loaded->Businesses.Num() == 1)
		{
			TestTrue(TEXT("Stable property identifier persists"), Loaded->Businesses[0].BusinessId == Business.BusinessId);
			TestEqual(TEXT("Unity property identity persists"), Loaded->Businesses[0].UnityPropertyId, 101);
			TestEqual(TEXT("Room occupancy persists"), Loaded->Businesses[0].Rooms.Num(), 1);
			if (Loaded->Businesses[0].Rooms.Num() == 1)
			{
				TestTrue(TEXT("Room status persists"), Loaded->Businesses[0].Rooms[0].Status == EBusinessRoomStatus::Occupied);
			}
		}
		TestEqual(TEXT("Reservation count persists"), Loaded->Reservations.Num(), 1);
		if (Loaded->Reservations.Num() == 1)
		{
			TestTrue(TEXT("Reservation identifier persists"),
				Loaded->Reservations[0].ReservationId == Reservation.ReservationId);
			TestTrue(TEXT("Reservation status persists"),
				Loaded->Reservations[0].Status == EBusinessReservationStatus::CheckedIn);
		}
		TestEqual(TEXT("Transaction count persists"), Loaded->Transactions.Num(), 1);
	}

	TestTrue(TEXT("Temporary campaign test slot is removed"), UGameplayStatics::DeleteGameInSlot(SlotName, 0));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
