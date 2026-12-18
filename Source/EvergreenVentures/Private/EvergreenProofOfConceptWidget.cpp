#include "EvergreenProofOfConceptWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenCampaignSave.h"
#include "EvergreenPocEmployee.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace EvergreenProofOfConcept
{
	const FName MotelBusinessId(TEXT("property:RoadsideMotel"));
	const FName FirstRoomId(TEXT("room_01"));
	const FName SecondRoomId(TEXT("room_02"));
}

void UEvergreenProofOfConceptWidget::Configure(UEvergreenBusinessSubsystem* InSubsystem, FName InBusinessId)
{
	BusinessSubsystem = InSubsystem;
	BusinessId = InBusinessId;
}

void UEvergreenProofOfConceptWidget::CloseFromPlayer()
{
	OnClose();
}

void UEvergreenProofOfConceptWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (!WidgetTree)
	{
		return;
	}

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>(UCanvasPanel::StaticClass(), TEXT("Canvas"));
	WidgetTree->RootWidget = Canvas;
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), TEXT("FrontDeskPanel"));
	Panel->SetBrushColor(FLinearColor(0.035f, 0.055f, 0.058f, 0.97f));
	Panel->SetPadding(FMargin(24.0f));
	Canvas->AddChild(Panel);
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Panel->Slot))
	{
		CanvasSlot->SetAnchors(FAnchors(0.5f, 0.5f));
		CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		CanvasSlot->SetPosition(FVector2D::ZeroVector);
		CanvasSlot->SetSize(FVector2D(680.0f, 770.0f));
	}

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>(UVerticalBox::StaticClass(), TEXT("FrontDeskLayout"));
	Panel->SetContent(Box);
	UTextBlock* Header = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Header"));
	Header->SetText(FText::FromString(TEXT("DESERT LANTERN  |  FRONT DESK")));
	FSlateFontInfo HeaderFont = Header->GetFont();
	HeaderFont.Size = 25;
	Header->SetFont(HeaderFont);
	Header->SetColorAndOpacity(FSlateColor(FLinearColor(0.91f, 0.77f, 0.42f, 1.0f)));
	Box->AddChildToVerticalBox(Header);

	StatusText = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Status"));
	StatusText->SetAutoWrapText(true);
	StatusText->SetColorAndOpacity(FSlateColor(FLinearColor(0.9f, 0.93f, 0.91f, 1.0f)));
	if (UVerticalBoxSlot* StatusSlot = Box->AddChildToVerticalBox(StatusText))
	{
		StatusSlot->SetPadding(FMargin(0.0f, 15.0f, 0.0f, 12.0f));
	}

	UButton* Button = nullptr;
	AddActionButton(Box, FText::FromString(TEXT("Prepare Room 01")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnPrepareRoom);
	AddActionButton(Box, FText::FromString(TEXT("Create Walk-in Reservation")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnCreateReservation);
	AddActionButton(Box, FText::FromString(TEXT("Check In Guest")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnCheckIn);
	AddActionButton(Box, FText::FromString(TEXT("Check Out Guest")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnCheckOut);
	AddActionButton(Box, FText::FromString(TEXT("Order Housekeeping Supplies  (-$25)")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnRestockSupplies);
	AddActionButton(Box, FText::FromString(TEXT("Hire Housekeeper  (-$25 first shift)")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnHireHousekeeper);
	AddActionButton(Box, FText::FromString(TEXT("Assign Room 02 Preparation")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnAssignHousekeeper);
	AddActionButton(Box, FText::FromString(TEXT("Save Campaign")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnSaveCampaign);
	AddActionButton(Box, FText::FromString(TEXT("Reload Saved Campaign")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnReloadCampaign);
	AddActionButton(Box, FText::FromString(TEXT("Exit Front Desk  [Esc]")), Button);
	Button->OnClicked.AddDynamic(this, &UEvergreenProofOfConceptWidget::OnClose);
	RefreshStatus();
}

void UEvergreenProofOfConceptWidget::AddActionButton(UVerticalBox* Box, const FText& Label, UButton*& OutButton)
{
	OutButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass());
	OutButton->SetBackgroundColor(FLinearColor(0.11f, 0.16f, 0.15f, 1.0f));
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass());
	Text->SetText(Label);
	Text->SetJustification(ETextJustify::Center);
	Text->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.96f, 0.93f, 1.0f)));
	OutButton->SetContent(Text);
	if (UVerticalBoxSlot* ButtonSlot = Box->AddChildToVerticalBox(OutButton))
	{
		ButtonSlot->SetPadding(FMargin(0.0f, 3.0f));
		ButtonSlot->SetHorizontalAlignment(HAlign_Fill);
	}
}

FGuid UEvergreenProofOfConceptWidget::FindReservation(EBusinessReservationStatus Status) const
{
	const UEvergreenCampaignSave* Save = BusinessSubsystem ? BusinessSubsystem->GetCampaignState() : nullptr;
	if (!Save)
	{
		return FGuid();
	}
	for (int32 Index = Save->Reservations.Num() - 1; Index >= 0; --Index)
	{
		const FReservationPersistentRecord& Reservation = Save->Reservations[Index];
		if (Reservation.BusinessId == BusinessId && Reservation.RoomId == EvergreenProofOfConcept::FirstRoomId &&
			Reservation.Status == Status)
		{
			return Reservation.ReservationId;
		}
	}
	return FGuid();
}

FGuid UEvergreenProofOfConceptWidget::FindHousekeeper() const
{
	const UEvergreenCampaignSave* Save = BusinessSubsystem ? BusinessSubsystem->GetCampaignState() : nullptr;
	if (!Save)
	{
		return FGuid();
	}
	for (int32 Index = Save->Employees.Num() - 1; Index >= 0; --Index)
	{
		const FEmployeePersistentRecord& Employee = Save->Employees[Index];
		if (Employee.BusinessId == BusinessId && Employee.RoleId == FName(TEXT("housekeeper")) && Employee.bEmployed)
		{
			return Employee.EmployeeId;
		}
	}
	return FGuid();
}

void UEvergreenProofOfConceptWidget::RefreshStatus(const FText& Result)
{
	if (!StatusText || !BusinessSubsystem)
	{
		return;
	}
	FBusinessPersistentRecord Business;
	BusinessSubsystem->FindBusiness(BusinessId, Business);
	const UEvergreenCampaignSave* Save = BusinessSubsystem->GetCampaignState();
	const FBusinessRoomPersistentRecord* FirstRoom = Business.Rooms.FindByPredicate([](const FBusinessRoomPersistentRecord& Room)
	{
		return Room.RoomId == EvergreenProofOfConcept::FirstRoomId;
	});
	FString RoomStatus = FirstRoom ? StaticEnum<EBusinessRoomStatus>()->GetNameStringByValue(static_cast<int64>(FirstRoom->Status)) : TEXT("Missing");
	const FString Selected = Result.IsEmpty() ? TEXT("Walk to the reception computer and use this panel to run the demo.") : Result.ToString();
	const FString Text = FString::Printf(
		TEXT("%s\n\nCash: $%.2f    Housekeeping kits: %d\nRoom 01: %s    Reservations: %d    Employees: %d\n\nDemo path: prepare → reserve → check in → check out → save/reload.\nHire and assign a housekeeper to see a physical task run to Room 02."),
		*Selected, Business.CashOnHand, BusinessSubsystem->GetHousekeepingSupplyKits(), *RoomStatus,
		Save ? Save->Reservations.Num() : 0, Save ? Save->Employees.Num() : 0);
	StatusText->SetText(FText::FromString(Text));
}

void UEvergreenProofOfConceptWidget::OnPrepareRoom()
{
	const bool bOk = BusinessSubsystem && BusinessSubsystem->SetRoomReady(BusinessId, EvergreenProofOfConcept::FirstRoomId, true);
	RefreshStatus(FText::FromString(bOk ? TEXT("Room 01 is clean and ready for a guest.") : TEXT("Room preparation was rejected.")));
}

void UEvergreenProofOfConceptWidget::OnCreateReservation()
{
	if (!BusinessSubsystem || !BusinessSubsystem->GetCampaignState()) return;
	const int64 Arrival = BusinessSubsystem->GetCampaignState()->CurrentGameMinute;
	FGuid ReservationId;
	const bool bOk = BusinessSubsystem->CreateReservation(BusinessId, EvergreenProofOfConcept::FirstRoomId,
		FGuid::NewGuid(), Arrival, Arrival + 600, EBusinessBookingChannel::WalkIn, ReservationId);
	RefreshStatus(FText::FromString(bOk ? TEXT("Walk-in reservation created for Guest Demo.") : TEXT("No valid reservation window or room is available.")));
}

void UEvergreenProofOfConceptWidget::OnCheckIn()
{
	const FGuid Reservation = FindReservation(EBusinessReservationStatus::Confirmed);
	const bool bOk = BusinessSubsystem && Reservation.IsValid() && BusinessSubsystem->CheckInReservation(Reservation);
	RefreshStatus(FText::FromString(bOk ? TEXT("Guest checked in. Room status and business ledger were updated.") : TEXT("Check-in needs a prepared room and an active reservation.")));
}

void UEvergreenProofOfConceptWidget::OnCheckOut()
{
	const FGuid ReservationId = FindReservation(EBusinessReservationStatus::CheckedIn);
	const UEvergreenCampaignSave* Save = BusinessSubsystem ? BusinessSubsystem->GetCampaignState() : nullptr;
	if (!ReservationId.IsValid() || !Save)
	{
		RefreshStatus(FText::FromString(TEXT("No checked-in guest is ready to check out.")));
		return;
	}
	const FReservationPersistentRecord* Reservation = Save->Reservations.FindByPredicate(
		[ReservationId](const FReservationPersistentRecord& Entry) { return Entry.ReservationId == ReservationId; });
	if (Reservation && Save->CurrentGameMinute < Reservation->DepartureMinute)
	{
		BusinessSubsystem->AdvanceCampaignTime(Reservation->DepartureMinute - Save->CurrentGameMinute);
	}
	const bool bOk = BusinessSubsystem->CheckOutReservation(ReservationId);
	RefreshStatus(FText::FromString(bOk ? TEXT("Guest checked out. Revenue was posted and the room needs cleaning.") : TEXT("Checkout could not be completed.")));
}

void UEvergreenProofOfConceptWidget::OnRestockSupplies()
{
	const bool bOk = BusinessSubsystem && BusinessSubsystem->RestockHousekeepingSupplies(BusinessId, 5);
	RefreshStatus(FText::FromString(bOk ? TEXT("Five supply kits ordered. A $25 expense was posted to the business ledger.") : TEXT("The business does not have enough funds to order supplies.")));
}

void UEvergreenProofOfConceptWidget::OnHireHousekeeper()
{
	if (!BusinessSubsystem)
	{
		return;
	}
	FGuid EmployeeId;
	const bool bOk = BusinessSubsystem->HireEmployee(BusinessId, FName(TEXT("housekeeper")),
		FText::FromString(TEXT("Avery Cole")), 25.0, EmployeeId);
	if (bOk && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, TEXT("Avery Cole hired as the motel housekeeper."));
	}
	RefreshStatus(FText::FromString(bOk ? TEXT("Housekeeper hired and first shift wage recorded.") : TEXT("Hiring failed: check motel funds or the staff record.")));
}

void UEvergreenProofOfConceptWidget::OnAssignHousekeeper()
{
	const FGuid EmployeeId = FindHousekeeper();
	if (!BusinessSubsystem || !EmployeeId.IsValid() || !BusinessSubsystem->AssignEmployeeToRoom(EmployeeId, EvergreenProofOfConcept::SecondRoomId))
	{
		RefreshStatus(FText::FromString(TEXT("Hire a housekeeper and keep at least one supply kit available first.")));
		return;
	}

	FVector Start(734.0f, 1023.0f, 0.0f);
	TArray<AActor*> Markers;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName(TEXT("EvergreenInteractable=FrontDesk")), Markers);
	if (!Markers.IsEmpty())
	{
		Start = Markers[0]->GetActorLocation();
		Start.Z = 0.0f;
	}
	const FVector RoomTwoLocation(991.0f, -100.0f, 0.0f);
	AEvergreenPocEmployee* Worker = GetWorld()->SpawnActor<AEvergreenPocEmployee>(Start, FRotator::ZeroRotator);
	if (Worker)
	{
		Worker->Tags.Add(FName(TEXT("EvergreenEmployee=Housekeeper")));
		Worker->StartRoomPreparation(BusinessSubsystem, EmployeeId, BusinessId,
			EvergreenProofOfConcept::SecondRoomId, RoomTwoLocation);
		RefreshStatus(FText::FromString(TEXT("Avery is walking from reception to Room 02. The employee will finish the task in the world.")));
	}
	else
	{
		BusinessSubsystem->CompleteEmployeeTask(EmployeeId);
		RefreshStatus(FText::FromString(TEXT("The housekeeper task could not spawn in this map.")));
	}
}

void UEvergreenProofOfConceptWidget::OnSaveCampaign()
{
	const bool bOk = BusinessSubsystem && BusinessSubsystem->SaveCampaign();
	RefreshStatus(FText::FromString(bOk ? TEXT("Campaign saved to the Evergreen versioned save slot.") : TEXT("Campaign save failed.")));
}

void UEvergreenProofOfConceptWidget::OnReloadCampaign()
{
	const bool bOk = BusinessSubsystem && BusinessSubsystem->LoadCampaign();
	RefreshStatus(FText::FromString(bOk ? TEXT("Saved campaign reloaded. Business, room, reservation, inventory and staff data restored.") : TEXT("No saved campaign could be loaded.")));
}

void UEvergreenProofOfConceptWidget::OnClose()
{
	RemoveFromParent();
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->SetShowMouseCursor(false);
		FInputModeGameOnly InputMode;
		PlayerController->SetInputMode(InputMode);
	}
}
