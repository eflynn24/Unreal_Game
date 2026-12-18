#include "EvergreenReceptionWidget.h"
#include "EvergreenRegionManager.h"
#include "EvergreenPocVehiclePawn.h"

#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/ScrollBox.h"
#include "EvergreenMotelAudioSubsystem.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ComboBoxString.h"
#include "Components/EditableTextBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenReceptionGameMode.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Rendering/DrawElements.h"

namespace
{
	const FLinearColor PanelColor(0.027f, 0.044f, 0.038f, 0.96f);
	const FLinearColor Pale(0.91f, 0.94f, 0.89f);
	const FLinearColor Accent(0.73f, 0.84f, 0.60f);
	const FName MotelId(TEXT("property:RoadsideMotel"));

	FText RoomStatusText(EBusinessRoomStatus Status)
	{
		switch (Status)
		{
		case EBusinessRoomStatus::Ready: return NSLOCTEXT("Reception", "ReadyRoom", "Ready");
		case EBusinessRoomStatus::Reserved: return NSLOCTEXT("Reception", "ReservedRoom", "Reserved");
		case EBusinessRoomStatus::Occupied: return NSLOCTEXT("Reception", "OccupiedRoom", "Occupied");
		case EBusinessRoomStatus::CheckoutPending: return NSLOCTEXT("Reception", "CheckoutPendingRoom", "Checkout pending");
		case EBusinessRoomStatus::NeedsCleaning: return NSLOCTEXT("Reception", "DirtyRoom", "Dirty");
		case EBusinessRoomStatus::CleaningInProgress: return NSLOCTEXT("Reception", "CleaningRoom", "Cleaning");
		case EBusinessRoomStatus::OutOfService: return NSLOCTEXT("Reception", "OutOfServiceRoom", "Out of service");
		default: return NSLOCTEXT("Reception", "UnknownRoom", "Unavailable");
		}
	}

	FString FormatGameMinute(int64 Minute)
	{
		return FString::Printf(TEXT("Day %lld  %02lld:%02lld"), Minute / 1440 + 1, Minute / 60 % 24, Minute % 60);
	}
}

void UEvergreenReceptionWidget::Configure(AEvergreenReceptionGameMode* InMode, EReceptionWidgetPage InPage)
{
	Mode = InMode;
	Page = InPage;
	SetIsFocusable(Page != EReceptionWidgetPage::Hud);
}

TSharedRef<SWidget> UEvergreenReceptionWidget::RebuildWidget()
{
	if (!Layout)
	{
		Layout = WidgetTree->ConstructWidget<UCanvasPanel>();
		WidgetTree->RootWidget = Layout;
		if (Page == EReceptionWidgetPage::Hud)
		{
			BuildHud();
		}
		else if (Page == EReceptionWidgetPage::Desk)
		{
			BuildDesk();
		}
		else if (Page == EReceptionWidgetPage::Supplies)
		{
			BuildSupplies();
		}
		else if(Page==EReceptionWidgetPage::Audio){BuildAudio();}
 else if (Page == EReceptionWidgetPage::ChapterDialogue)
		{
			BuildChapterDialogue();
		}
		else
		{
			BuildMenu();
		}
	}
	return Super::RebuildWidget();
}

void UEvergreenReceptionWidget::RefreshChapterDialogue()
{
	if (Page == EReceptionWidgetPage::ChapterDialogue && Layout)
	{
		BuildChapterDialogue();
	}
}

void UEvergreenReceptionWidget::BuildChapterDialogue()
{
	Layout->ClearChildren();
	const bool bChoicePanel = Mode && (Mode->IsShowingSophieChoice() || Mode->IsShowingWalterResponseChoices());
	UVerticalBox* Box = CenterPanel(Layout, FVector2D(760, bChoicePanel ? 505 : 355));
	AddLabel(Box, NSLOCTEXT("ChapterOne", "ChapterHeader", "CHAPTER ONE  ·  AN OLD ARRANGEMENT"), 13, true);
	AddLabel(Box, Mode ? Mode->GetChapterTitle() : FText::GetEmpty(), 25, true);
	AddLabel(Box, Mode ? Mode->GetChapterText() : FText::GetEmpty(), 16);
	if (Mode && Mode->IsShowingSophieChoice())
	{
		AddButton(Box, NSLOCTEXT("ChapterOne", "SophieFree", "[1] Let Sophie stay temporarily for free"))
			->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ChooseSophieFreeStay);
		AddButton(Box, NSLOCTEXT("ChapterOne", "SophieWork", "[2] Offer work in exchange for accommodation · $15/hour"))
			->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ChooseSophieWorkExchange);
		AddButton(Box, NSLOCTEXT("ChapterOne", "SophiePay", "[3] Ask her to settle two nights of the outstanding balance · $130"))
			->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ChooseSophiePayment);
		AddButton(Box,FText::FromString(TEXT("[5] Agree a repayment plan · $20/day")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::ChooseSophieRepayment);
 AddButton(Box, NSLOCTEXT("ChapterOne", "SophieLeave", "[4] Ask her to leave and return the room to inventory"))
			->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ChooseSophieLeave);
		AddLabel(Box, NSLOCTEXT("ChapterOne", "SophieChoiceHint", "Choose with 1–5 or click an option."), 13, true);
	}
	else if (Mode && Mode->IsShowingWalterResponseChoices())
	{
		AddButton(Box, NSLOCTEXT("ChapterOne", "WalterChoiceHome", "[1] I wanted to see it for myself."))
			->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ChooseWalterResponseHome);
		AddButton(Box, NSLOCTEXT("ChapterOne", "WalterChoiceUndecided", "[2] I haven't decided what I'm going to do with it."))
			->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ChooseWalterResponseUndecided);
		AddButton(Box, NSLOCTEXT("ChapterOne", "WalterChoiceSell", "[3] Selling it might still be the plan."))
			->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ChooseWalterResponseSell);
		AddButton(Box, NSLOCTEXT("ChapterOne", "WalterChoiceFamily", "[4] What can you tell me about my family?"))
			->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ChooseWalterResponseFamily);
		AddLabel(Box, NSLOCTEXT("ChapterOne", "WalterChoiceHint", "Choose with 1–4 or click an option."), 13, true);
	}
	else
	{
		const FText ActionText = Mode ? Mode->GetChapterActionText() : NSLOCTEXT("ChapterOne", "Continue", "Continue");
		AddButton(Box, FText::Format(NSLOCTEXT("ChapterOne", "DialogueActionKeyHint", "{0}  [E / Enter]"), ActionText))
			->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::AdvanceChapterDialogue);
	}
	AddButton(Box, NSLOCTEXT("ChapterOne", "Close", "Close [Esc]"))
		->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::CloseChapterDialogue);
}

UVerticalBox* UEvergreenReceptionWidget::CenterPanel(UCanvasPanel* Canvas, const FVector2D& Size)
{
	UBorder* Panel = WidgetTree->ConstructWidget<UBorder>();
	Panel->SetBrushColor(PanelColor);
	Panel->SetPadding(FMargin(26));
	UCanvasPanelSlot* Placement = Canvas->AddChildToCanvas(Panel);
	Placement->SetAnchors(FAnchors(0.5f, 0.5f));
	Placement->SetAlignment(FVector2D(0.5, 0.5));
	Placement->SetSize(Size);
	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	UScrollBox* Scroll=WidgetTree->ConstructWidget<UScrollBox>();Scroll->AddChild(Box);Panel->SetContent(Scroll);
	return Box;
}

UTextBlock* UEvergreenReceptionWidget::AddLabel(UVerticalBox* Box, const FText& Text, int32 Size, bool bAccent)
{
	UTextBlock* Label = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = Size;
	Label->SetFont(Font);
	Label->SetText(Text);
	Label->SetColorAndOpacity(bAccent ? Accent : Pale);
	Label->SetAutoWrapText(true);
	Box->AddChildToVerticalBox(Label)->SetPadding(FMargin(0, 0, 0, 7));
	return Label;
}

UButton* UEvergreenReceptionWidget::AddButton(UVerticalBox* Box, const FText& Text)
{
	UButton* Button = WidgetTree->ConstructWidget<UButton>();
	UTextBlock* Caption = WidgetTree->ConstructWidget<UTextBlock>();
	Caption->SetText(Text);
	Caption->SetColorAndOpacity(Pale);
	Caption->SetJustification(ETextJustify::Center);
	Button->SetBackgroundColor(FLinearColor(0.25f, 0.42f, 0.32f));
	Button->SetContent(Caption);
	Box->AddChildToVerticalBox(Button)->SetPadding(FMargin(0, 4, 0, 6));
	return Button;
}

void UEvergreenReceptionWidget::BuildMenu()
{
	Layout->ClearChildren();
	const bool bCharacter = Page == EReceptionWidgetPage::Character;
	UVerticalBox* Box = CenterPanel(Layout, FVector2D(412, bCharacter ? 248 : 240));
	AddLabel(Box, NSLOCTEXT("Reception", "Game", "Evergreen Ventures"), 28, true);
	if (bCharacter)
	{
		AddLabel(Box, NSLOCTEXT("Reception", "Create", "Create your character"), 17);
		NameEntry = WidgetTree->ConstructWidget<UEditableTextBox>();
		NameEntry->SetText(NSLOCTEXT("Reception", "Caretaker", "Caretaker"));
		Box->AddChildToVerticalBox(NameEntry)->SetPadding(FMargin(0, 2, 0, 7));
		AddButton(Box, NSLOCTEXT("Reception", "StartRoadHome", "Begin the road home"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::StartGame);
		Status = AddLabel(Box, FText(), 12);
	}
	else
	{
		AddButton(Box,FText::FromString(TEXT("Audio settings")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::ShowAudio);
 AddButton(Box, NSLOCTEXT("Reception", "New", "New game"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ShowCharacterCreation);
		UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
		const UEvergreenCampaignSave* Save = Business ? Business->GetCampaignState() : nullptr;
		if (Save && (Save->bChapterOneMotelArrivalComplete || Save->ChapterOneStage > 0))
			AddButton(Box, NSLOCTEXT("Reception", "ContinueCampaign", "Continue"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ContinueGame);
	}
}

void UEvergreenReceptionWidget::ShowCharacterCreation()
{
	Page = EReceptionWidgetPage::Character;
	BuildMenu();
	NameEntry->SetKeyboardFocus();
}

void UEvergreenReceptionWidget::StartGame()
{
	if (NameEntry->GetText().ToString().TrimStartAndEnd().IsEmpty()) return;
	GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->BeginNewCampaign();
	if (!Mode->StartReception(GetOwningPlayer(), NameEntry->GetText().ToString()))
	{
		Status->SetText(Mode->GetStartFailureMessage());
	}
}

void UEvergreenReceptionWidget::ContinueGame()
{
	UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	const UEvergreenCampaignSave* Save = Business ? Business->GetCampaignState() : nullptr;
	if (Save) Mode->StartReception(GetOwningPlayer(), Save->PlayerCharacterName.IsEmpty() ? TEXT("Caretaker") : Save->PlayerCharacterName);
}

void UEvergreenReceptionWidget::BuildHud()
{
	SetVisibility(ESlateVisibility::HitTestInvisible);
	ObjectivePanel = WidgetTree->ConstructWidget<UBorder>();
	ObjectivePanel->SetBrushColor(PanelColor);
	ObjectivePanel->SetPadding(FMargin(13, 11, 13, 4));
	UCanvasPanelSlot* ObjectivePlacement = Layout->AddChildToCanvas(ObjectivePanel);
	ObjectivePlacement->SetPosition(Mode->ObjectiveOffset);
	ObjectivePlacement->SetSize(FVector2D(Mode->ObjectiveWidth, 174));
	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	ObjectivePanel->SetContent(Box);
	Objective = AddLabel(Box, Mode->GetObjectiveTitle(), 15, true);
	Instructions = AddLabel(Box, Mode->GetInstructions(), 12);
 WorldNavigationLabel = AddLabel(Box, FText(), 11, true);
	Feedback = AddLabel(Box, FText(), 11, true);
	Feedback->SetVisibility(ESlateVisibility::Collapsed);

	PromptPanel = WidgetTree->ConstructWidget<UBorder>();
	PromptPanel->SetBrushColor(PanelColor);
	PromptPanel->SetPadding(FMargin(10, 6));
	UCanvasPanelSlot* PromptPlacement = Layout->AddChildToCanvas(PromptPanel);
	PromptPlacement->SetAnchors(FAnchors(0.5f, 0.91f));
	PromptPlacement->SetAlignment(FVector2D(0.5, 0.5));
	PromptPlacement->SetAutoSize(true);
	Prompt = WidgetTree->ConstructWidget<UTextBlock>();
	Prompt->SetColorAndOpacity(Pale);
	PromptPanel->SetContent(Prompt);
	PromptPanel->SetVisibility(ESlateVisibility::Collapsed);

	SubtitlePanel = WidgetTree->ConstructWidget<UBorder>();
	SubtitlePanel->SetBrushColor(FLinearColor(0.015f, 0.02f, 0.017f, 0.88f));
	SubtitlePanel->SetPadding(FMargin(18, 10));
	UCanvasPanelSlot* SubtitlePlacement = Layout->AddChildToCanvas(SubtitlePanel);
	SubtitlePlacement->SetAnchors(FAnchors(0.12f, 0.83f, 0.88f, 0.97f));
	SubtitlePlacement->SetOffsets(FMargin(0));
	Subtitle = WidgetTree->ConstructWidget<UTextBlock>();
	Subtitle->SetColorAndOpacity(Pale);
	Subtitle->SetJustification(ETextJustify::Center);
	Subtitle->SetAutoWrapText(true);
	FSlateFontInfo SubtitleFont = Subtitle->GetFont();
	SubtitleFont.Size = 19;
	Subtitle->SetFont(SubtitleFont);
	SubtitlePanel->SetContent(Subtitle);
	SubtitlePanel->SetVisibility(ESlateVisibility::Collapsed);
}

void UEvergreenReceptionWidget::SetOpeningCinematicMode(bool bEnabled)
{
	if (ObjectivePanel) ObjectivePanel->SetVisibility(bEnabled ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (PromptPanel) PromptPanel->SetVisibility(bEnabled || !Prompt || Prompt->GetText().IsEmpty()
		? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	if (!bEnabled) SetCinematicSubtitle(FText::GetEmpty());
}

void UEvergreenReceptionWidget::SetCinematicSubtitle(const FText& Text)
{
	if (!Subtitle || !SubtitlePanel) return;
	Subtitle->SetText(Text);
	SubtitlePanel->SetVisibility(Text.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void UEvergreenReceptionWidget::RefreshIntroduction(bool bShowFeedback)
{
	if (Objective && Instructions)
	{
		Objective->SetText(Mode->GetObjectiveTitle());
		Instructions->SetText(Mode->GetInstructions());
		Feedback->SetText(NSLOCTEXT("Reception", "ObjectiveComplete", "Previous objective complete"));
		Feedback->SetVisibility(bShowFeedback ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		FeedbackTime = bShowFeedback ? 3.5f : 0.0f;
	}
}

void UEvergreenReceptionWidget::NativeTick(const FGeometry& Geometry, float DeltaSeconds)
{
	Super::NativeTick(Geometry, DeltaSeconds);
	if (Page != EReceptionWidgetPage::Hud || !Prompt || !Mode)
	{
		return;
	}
	if(auto* Region=AEvergreenRegionManager::Find(GetWorld()))
 {
  const auto* Save=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();
  if(Save->bTutorialCompleted){Objective->SetText(Mode->GetObjectiveTitle());Instructions->SetText(Mode->GetInstructions());if(WorldNavigationLabel)WorldNavigationLabel->SetText(FText::FromString(Region->NavigationText()));}

 }
 const FString& Context = Mode->GetWorldPrompt();
	if (!Prompt->GetText().ToString().Equals(Context))
	{
		Prompt->SetText(FText::FromString(Context));
		Prompt->GetParent()->SetVisibility(Context.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	if (FeedbackTime > 0.0f)
	{
		FeedbackTime -= DeltaSeconds;
		if (FeedbackTime <= 0.0f)
		{
			Feedback->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

int32 UEvergreenReceptionWidget::NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
	FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bParentEnabled) const
{
	const int32 BaseLayer = Super::NativePaint(Args, Geometry, CullingRect, Elements, Layer, Style, bParentEnabled);
	if (Page != EReceptionWidgetPage::Hud || !Mode || !GetOwningPlayerPawn())
	{
		return BaseLayer;
	}
	static const FSlateRoundedBoxBrush Rim(FLinearColor(0.22f, 0.34f, 0.26f), 64.0f);
	static const FSlateRoundedBoxBrush Ground(FLinearColor(0.042f, 0.086f, 0.064f), 62.0f);
	static const FSlateRoundedBoxBrush Pin(Accent, 5.0f);
	const FVector2D Origin = Mode->MinimapOffset;
	const FVector2D Center = Origin + FVector2D(64, 64);
	const FVector Position = GetOwningPlayerPawn()->GetActorLocation();
	const float MapScale=GetOwningPlayerPawn()->IsA<AEvergreenPocVehiclePawn>()?.003f:Position.X>40000?.012f:.068f;
 const auto Project = [Position, Center,MapScale](FVector2D World)
	{
		return Center + FVector2D(World.Y - Position.Y, -(World.X - Position.X)) * MapScale;
	};
	FSlateDrawElement::MakeBox(Elements, BaseLayer + 1, Geometry.ToPaintGeometry(FVector2f(128), FSlateLayoutTransform(FVector2f(Origin))), &Rim, ESlateDrawEffect::None, FLinearColor(0.22f, 0.34f, 0.26f));
	FSlateDrawElement::MakeBox(Elements, BaseLayer + 2, Geometry.ToPaintGeometry(FVector2f(124), FSlateLayoutTransform(FVector2f(Origin + FVector2D(2)))), &Ground, ESlateDrawEffect::None, FLinearColor(0.042f, 0.086f, 0.064f));
	const auto Segment = [&](FVector2D A, FVector2D B, FLinearColor Color, float Width)
	{
		A = Project(A);
		B = Project(B);
		const FVector2D Delta = B - A;
		const FVector2D Rel = A - Center;
		const double A2 = Delta.SizeSquared();
		const double B2 = 2.0 * FVector2D::DotProduct(Rel, Delta);
		const double C2 = Rel.SizeSquared() - FMath::Square(59.0);
		const double D = B2 * B2 - 4.0 * A2 * C2;
		if (D < 0.0 || A2 <= UE_SMALL_NUMBER)
		{
			return;
		}
		const double Start = FMath::Max(0.0, (-B2 - FMath::Sqrt(D)) / (2.0 * A2));
		const double End = FMath::Min(1.0, (-B2 + FMath::Sqrt(D)) / (2.0 * A2));
		if (Start < End)
		{
			FSlateDrawElement::MakeLines(Elements, BaseLayer + 3, Geometry.ToPaintGeometry(),
				{ A + Delta * Start, A + Delta * End }, ESlateDrawEffect::None, Color, true, Width);
		}
	};
	if(auto* Region=AEvergreenRegionManager::Find(GetWorld()))
 {
  for(const auto& Road:Region->Roads)for(int32 I=1;I<Road.Points.Num();++I)Segment({Road.Points[I-1].X,Road.Points[I-1].Y},{Road.Points[I].X,Road.Points[I].Y},FLinearColor(.5f,.53f,.45f),3);
  const auto& Route=Region->GetRoute();for(int32 I=1;I<Route.Num();++I)Segment({Route[I-1].X,Route[I-1].Y},{Route[I].X,Route[I].Y},FLinearColor(.95f,.74f,.3f),2);
 }
 const FLinearColor Wall(0.35f, 0.47f, 0.36f);
	// Reception, the employee office and the guest-facing side of the counter.
	Segment({0, -355}, {485, -355}, Wall, 1.5f);
	Segment({601, -355}, {775, -355}, Wall, 1.5f);
	Segment({775, -355}, {775, 96}, Wall, 1.5f);
	Segment({775, 224}, {775, 355}, Wall, 1.5f);
	Segment({775, 355}, {0, 355}, Wall, 1.5f);
	Segment({0, 355}, {0, -355}, Wall, 1.5f);
	Segment({408, -355}, {408, -637}, Wall, 1.5f);
	Segment({408, -637}, {691, -637}, Wall, 1.5f);
	Segment({691, -637}, {691, -355}, Wall, 1.5f);
	Segment({43, -66}, {435, -66}, Accent, 2.0f);
	if (const AActor* Marker = Mode->GetDeskMarker())
	{
		const FVector DeskPosition = Marker->GetActorLocation();
		const FVector2D Dot = Project({DeskPosition.X, DeskPosition.Y});
		if (FVector2D::Distance(Dot, Center) < 56.0)
		{
			FSlateDrawElement::MakeBox(Elements, BaseLayer + 4, Geometry.ToPaintGeometry(FVector2f(6),
				FSlateLayoutTransform(FVector2f(Dot - FVector2D(3)))), &Pin, ESlateDrawEffect::None, Accent);
		}
	}
	if (Mode->IsWaitingForMotelParking())
	{
		if (const AActor* Marker = Mode->GetArrivalMarker())
		{
			const FVector Location = Marker->GetActorLocation();
			FVector2D Direction = Project({Location.X, Location.Y}) - Center;
			const float Distance = Direction.Size();
			if (Distance > 55.0f) Direction = Direction.GetSafeNormal() * 55.0f;
			const FVector2D PinPosition = Center + Direction;
			static const FSlateRoundedBoxBrush Waypoint(Accent, 6.0f);
			FSlateDrawElement::MakeBox(Elements, BaseLayer + 4, Geometry.ToPaintGeometry(FVector2f(12),
				FSlateLayoutTransform(FVector2f(PinPosition - FVector2D(6)))), &Waypoint,
				ESlateDrawEffect::None, Accent);
		}
	}
	const FVector Forward = GetOwningPlayer()->GetControlRotation().Vector();
	const FVector2D Heading(Forward.Y, -Forward.X);
	FSlateDrawElement::MakeLines(Elements, BaseLayer + 5, Geometry.ToPaintGeometry(),
		{Center - Heading * 3.0, Center + Heading * 9.0}, ESlateDrawEffect::None, Pale, true, 3.0f);
	return BaseLayer + 5;
}

void UEvergreenReceptionWidget::BuildDesk()
{
	Layout->ClearChildren();
	UVerticalBox* Box = CenterPanel(Layout, FVector2D(620, 580));
	const UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	const UEvergreenCampaignSave* Save = Business->GetCampaignState();
	FBusinessPersistentRecord Motel;
	Business->FindBusiness(MotelId, Motel);
	AddLabel(Box, NSLOCTEXT("Reception", "FrontDesk", "Desert Lantern · Front Desk"), 24, true);
	const int64 Clock = Save->CurrentGameMinute;
	AddLabel(Box, FText::FromString(FString::Printf(TEXT("%s    ·    Operating funds  $%s"),
		*FormatGameMinute(Clock), *FText::AsNumber(FMath::RoundToInt(Motel.CashOnHand)).ToString())), 14);
	AddLabel(Box, NSLOCTEXT("Reception", "ActiveArrival", "Arriving guest"), 15, true);
	FReservationPersistentRecord TutorialStay;
	const bool bHasTutorialStay = Mode && Business->GetReservation(Mode->GetTutorialReservationId(), TutorialStay);
	if (bHasTutorialStay)
	{
		const FString GuestName = TutorialStay.GuestName.IsEmpty() ? TEXT("Walk-in guest") : TutorialStay.GuestName;
		const FString AssignedRoom = TutorialStay.RoomId.IsNone() ? TEXT("Room not assigned")
			: FString::Printf(TEXT("Room %s"), *FString::Printf(TEXT("%s%d"), TutorialStay.RoomId.ToString().Right(2).StartsWith(TEXT("0")) ? TEXT("10") : TEXT(""),
				FCString::Atoi(*TutorialStay.RoomId.ToString().Right(2))));
		const FText ReservationStatus = TutorialStay.Status == EBusinessReservationStatus::CheckedIn
			? NSLOCTEXT("Reception", "GuestCheckedIn", "Checked in")
			: TutorialStay.Status == EBusinessReservationStatus::Completed
				? NSLOCTEXT("Reception", "GuestCompleted", "Checked out")
				: NSLOCTEXT("Reception", "GuestExpected", "Expected");
		AddLabel(Box, FText::FromString(FString::Printf(TEXT("%s  ·  Arrival %s\n%s  ·  %s"), *GuestName,
			*FormatGameMinute(TutorialStay.ArrivalMinute), *AssignedRoom, *ReservationStatus.ToString())), 14);
	}
	else
	{
		AddLabel(Box, NSLOCTEXT("Reception", "NoTutorialArrival", "No active arrivals."), 14);
	}
	int32 Available = 0;
	int32 Ready = 0;
	AddLabel(Box, NSLOCTEXT("Reception", "Rooms", "Room board"), 15, true);
	for (int32 Index = 0; Index < FMath::Min(4, Motel.Rooms.Num()); ++Index)
	{
		const FBusinessRoomPersistentRecord& Room = Motel.Rooms[Index];
		Ready += Room.bReadyForGuest ? 1 : 0;
		Available += Business->IsRoomAvailable(MotelId, Room.RoomId, Clock, Clock + 60) ? 1 : 0;
		AddLabel(Box, FText::FromString(FString::Printf(TEXT("%s     %s"),
			*FString::Printf(TEXT("Room %d"), 101 + Index),
			*RoomStatusText(Room.Status).ToString())), 12);
	}
	AddLabel(Box, FText::FromString(FString::Printf(TEXT("%d available  ·  %d ready  ·  %d operational rooms"),
		Available, Ready, Motel.Rooms.Num())), 12);
	const int32 Employees = Save->Employees.FilterByPredicate([](const FEmployeePersistentRecord& Employee)
		{ return Employee.BusinessId == MotelId && Employee.bEmployed; }).Num();
	AddLabel(Box, FText::FromString(FString::Printf(TEXT("Housekeeping kits %d   ·   Employees %d"),
		Business->GetHousekeepingSupplyKits(), Employees)), 12);
	for (const FEmployeePersistentRecord& Employee : Save->Employees)
	{
		if (Employee.BusinessId == MotelId && Employee.bEmployed)
		{
			const FName Activity = Employee.ActivityId.IsNone() ? Employee.CurrentTaskId : Employee.ActivityId;
			const FString State = Activity.IsNone() ? TEXT("Available") : Activity.ToString();
			AddLabel(Box, FText::FromString(FString::Printf(TEXT("%s  ·  %s  ·  %s"),
				*Employee.DisplayName.ToString(), *Employee.RoleId.ToString(), *State)), 11);
		}
	}

	if (Mode)
	{
		switch (Mode->GetIntroduction())
		{
		case EReceptionIntroduction::HireBellhop:
			AddLabel(Box, NSLOCTEXT("Reception", "HireBellhopIntro", "A guest is due. Hire a bellhop to collect and deliver luggage."), 13);
			AddButton(Box, NSLOCTEXT("Reception", "HireBellhopAction", "Hire Elliot Ward · $80/shift · Skill 2 · Friendly"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::HireBellhop);
 AddButton(Box,FText::FromString(TEXT("Hire Jordan Brooks · $88/shift · Skill 3 · Methodical")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::HireAlternateBellhop);
			break;
		case EReceptionIntroduction::Upcoming:
			AddButton(Box, NSLOCTEXT("Reception", "WaitArrival", "Wait for scheduled arrival"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::WaitForGuest);
			break;
		case EReceptionIntroduction::SecondUpcoming:
			AddButton(Box, NSLOCTEXT("Reception", "WaitSecondArrival", "Wait for Adrian's scheduled arrival"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::WaitForGuest);
			break;
		case EReceptionIntroduction::ReadyForCheckIn:
		case EReceptionIntroduction::SecondReadyForCheckIn:
			AddButton(Box, NSLOCTEXT("Reception", "BeginGuestCheckIn", "Begin guest check-in"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::BeginCheckIn);
			break;
		case EReceptionIntroduction::AssignRoom:
		case EReceptionIntroduction::SecondAssignRoom:
			RoomChoice = WidgetTree->ConstructWidget<UComboBoxString>();
			for (int32 Index = 0; Index < FMath::Min(4, Motel.Rooms.Num()); ++Index)
			{
				if (Motel.Rooms[Index].Status == EBusinessRoomStatus::Ready)
					RoomChoice->AddOption(FString::Printf(TEXT("Room %d"), 101 + Index));
			}
			if (RoomChoice->GetOptionCount() > 0) RoomChoice->SetSelectedIndex(0);
			Box->AddChildToVerticalBox(RoomChoice)->SetPadding(FMargin(0, 5));
			AddButton(Box, NSLOCTEXT("Reception", "AssignSelectedRoom", "Assign selected room"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::AssignRoom);
			break;
		case EReceptionIntroduction::ConfirmCheckIn:
		case EReceptionIntroduction::SecondConfirmCheckIn:
			AddButton(Box, NSLOCTEXT("Reception", "ConfirmGuestCheckIn", "Confirm check-in"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ConfirmCheckIn);
			break;
		case EReceptionIntroduction::GuestStaying:
		case EReceptionIntroduction::SecondGuestStaying:
			AddButton(Box, NSLOCTEXT("Reception", "AdvanceStay", "Advance to scheduled checkout"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::AdvanceGuestStay);
			break;
		case EReceptionIntroduction::Checkout:
		case EReceptionIntroduction::SecondCheckout:
			AddButton(Box, NSLOCTEXT("Reception", "ProcessCheckout", "Complete guest checkout"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::ProcessGuestCheckout);
			break;
		case EReceptionIntroduction::HireHousekeeper:
			AddLabel(Box, NSLOCTEXT("Reception", "HireHousekeeperIntro", "Your first room is ready. Choose a housekeeper to clean the second room independently."), 13);
			AddButton(Box, NSLOCTEXT("Reception", "HireHousekeeperAction", "Hire Nora Ellis · $96/shift · Skill 3 · Attentive"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::HireHousekeeper);
 AddButton(Box,FText::FromString(TEXT("Hire June Parker · $104/shift · Skill 4 · Experienced")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::HireAlternateHousekeeper);
			break;
		default:
			break;
		}
	}

 AddLabel(Box,FText::FromString(TEXT("Guest requests")),15,true);
 for(const auto& Q:Save->GuestRequests)
 {
  int32 I=FCString::Atoi(*Q.RoomId.ToString().Right(2));const int32 Number=Q.RoomId.IsNone()?0:I<=4?100+I:196+I;
  const TCHAR* State=Q.State==EMotelRequestState::Completed?TEXT("Completed"):Q.State==EMotelRequestState::Collected?TEXT("Supplies collected"):Q.State==EMotelRequestState::Assigned?TEXT("Employee assigned"):Q.State==EMotelRequestState::Missed?TEXT("Unfulfilled at checkout"):TEXT("Pending");
  AddLabel(Box,FText::FromString(FString::Printf(TEXT("%s · %s · %d %s · %s"),*Q.GuestName,*(Q.RoomId.IsNone()?FString(TEXT("Room pending")):FString::Printf(TEXT("Room %d"),Number)),Q.Quantity,*Q.Service.ToString(),State)),12);
 }
 if(Save->bPersonalRequestCompleted && Save->GuestRequests.ContainsByPredicate([](const FMotelGuestRequest& Q){return Q.State==EMotelRequestState::Pending;}))AddButton(Box,FText::FromString(TEXT("Delegate next request to an available employee")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::DelegateService);
 if(Save->bTutorialCompleted)
 {AddButton(Box,FText::FromString(TEXT("Schedule the next guest arrival")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::ScheduleArrival);AddButton(Box,FText::FromString(TEXT("County portfolio · Businesses, improvements & staff")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::CountyPortfolio);}
 AddLabel(Box,FText::FromString(Business->GetMotelStockSummary()),12);
 AddButton(Box,FText::FromString(TEXT("Order supply bundle · $20 · Receive at service parking bay")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::OrderSupplies);
 if(Mode && (Mode->GetIntroduction()==EReceptionIntroduction::ReviewFinances || Save->bDailyReportReviewed))
 {
  AddLabel(Box,FText::FromString(Business->GetMotelFinanceReport()),13);
  if(!Save->bDailyReportReviewed)AddButton(Box,FText::FromString(TEXT("Review and close the day’s accounts")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::ReviewFinances);
 }
 Status = AddLabel(Box, FText(), 12, true);
 Status->SetVisibility(ESlateVisibility::Collapsed);
 AddButton(Box, NSLOCTEXT("Reception", "Leave", "Leave desk [Esc]"))->OnClicked.AddDynamic(this, &UEvergreenReceptionWidget::CloseDesk);
}

void UEvergreenReceptionWidget::BuildSupplies()
{
	UVerticalBox* Box = CenterPanel(Layout, FVector2D(560, 350));
	const UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	AddLabel(Box, NSLOCTEXT("Reception", "SupplyRoom", "Linen & housekeeping room"), 23, true);
	AddLabel(Box, NSLOCTEXT("Reception", "SupplyRoomContents", "Clean towels · fresh linen · cleaning kit"), 13);
	AddLabel(Box, FText::Format(NSLOCTEXT("Reception", "SupplyCount", "Kits in stock: {0}"),
		FText::AsNumber(Business->GetHousekeepingSupplyKits())), 15);
	AddLabel(Box,FText::FromString(Business->GetMotelStockSummary()),13);
 if(Business->GetCampaignState()->GuestRequests.ContainsByPredicate([](const FMotelGuestRequest& R){return R.State==EMotelRequestState::Pending;}))
 AddButton(Box,FText::FromString(TEXT("Collect supplies for the next guest request")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::CollectSupplies);
 if (Mode && (Mode->GetIntroduction() == EReceptionIntroduction::GetCleaningKit || Business->GetCampaignState()->bTutorialCompleted))
	{
		AddButton(Box, NSLOCTEXT("Reception", "TakeCleaningKit", "Restock and take the housekeeping cart"))->OnClicked.AddDynamic(
			this, &UEvergreenReceptionWidget::TakeCleaningKit);
	}
	AddButton(Box, NSLOCTEXT("Reception", "LeaveSupplies", "Close inventory [Esc]"))->OnClicked.AddDynamic(
		this, &UEvergreenReceptionWidget::CloseDesk);
}

void UEvergreenReceptionWidget::RefreshDesk()
{
	if (Page == EReceptionWidgetPage::Desk && Layout)
	{
		BuildDesk();
	}
}

void UEvergreenReceptionWidget::WaitForGuest()
{
	if (!Mode || !Mode->WaitForGuest())
	{
		if (Status) { Status->SetText(NSLOCTEXT("Reception", "ArrivalWaitFailed", "Could not advance to the arrival.")); Status->SetVisibility(ESlateVisibility::Visible); }
	}
}

void UEvergreenReceptionWidget::HireBellhop()
{
	if (!Mode || !Mode->HireBellhop()) RefreshDesk();
}

void UEvergreenReceptionWidget::HireHousekeeper()
{
	if (!Mode || !Mode->HireHousekeeper()) RefreshDesk();
}

void UEvergreenReceptionWidget::BeginCheckIn()
{
	if (!Mode || !Mode->BeginCheckIn()) RefreshDesk();
}

void UEvergreenReceptionWidget::AssignRoom()
{
	if (!Mode || !RoomChoice || RoomChoice->GetSelectedOption().IsEmpty()) return;
	const FString Selected = RoomChoice->GetSelectedOption();
	const int32 Number = FCString::Atoi(*Selected.Right(3));
	const int32 Index = Number >= 200 ? Number - 201 + 2 : Number - 101;
	if (Index < 0 || !Mode->AssignGuestRoom(FName(*FString::Printf(TEXT("room_%02d"), Index + 1)))) RefreshDesk();
}

void UEvergreenReceptionWidget::ConfirmCheckIn()
{
	if (!Mode || !Mode->ConfirmGuestCheckIn()) RefreshDesk();
}

void UEvergreenReceptionWidget::AdvanceGuestStay()
{
	if (!Mode || !Mode->AdvanceGuestStay()) RefreshDesk();
}

void UEvergreenReceptionWidget::ProcessGuestCheckout()
{
	if (!Mode || !Mode->ProcessGuestCheckout()) RefreshDesk();
}

void UEvergreenReceptionWidget::TakeCleaningKit()
{
	if (!Mode || !Mode->TakeCleaningKit()) RefreshDesk();
}

void UEvergreenReceptionWidget::CloseDesk()
{
	Mode->CloseDesk();
}

FReply UEvergreenReceptionWidget::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
 if(Page==EReceptionWidgetPage::Audio && (Event.GetKey()==EKeys::Escape || Event.GetKey()==EKeys::F10)){ShowAudio();return FReply::Handled();}
	if (Page == EReceptionWidgetPage::ChapterDialogue)
	{
		const FKey Key = Event.GetKey();
		if (Key == EKeys::Escape)
		{
			CloseChapterDialogue();
			return FReply::Handled();
		}
		if (Mode && (Key == EKeys::E || Key == EKeys::Enter || Key == EKeys::SpaceBar))
		{
			if (!Mode->IsShowingWalterResponseChoices() && !Mode->IsShowingSophieChoice())
			{
				AdvanceChapterDialogue();
			}
			return FReply::Handled();
		}
		const int32 Choice = Key == EKeys::One ? 0 : Key == EKeys::Two ? 1 :
			Key == EKeys::Three ? 2 : Key == EKeys::Four ? 3 : Key==EKeys::Five?4:INDEX_NONE;
		if (Mode && Choice != INDEX_NONE)
		{
			if (Mode->IsShowingSophieChoice()) Mode->ChooseSophieAccommodation(Choice);
			else if (Mode->IsShowingWalterResponseChoices() && Choice<4) Mode->SelectWalterResponse(Choice);
			else return Super::NativeOnKeyDown(Geometry, Event);
			return FReply::Handled();
		}
	}
	if ((Page == EReceptionWidgetPage::Desk || Page == EReceptionWidgetPage::Supplies) && Event.GetKey() == EKeys::Escape)
	{
		CloseDesk();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

void UEvergreenReceptionWidget::AdvanceChapterDialogue()
{
	if (Mode) Mode->AdvanceChapterDialogue();
}

void UEvergreenReceptionWidget::ChooseWalterResponseHome()
{
	if (Mode) Mode->SelectWalterResponse(0);
}

void UEvergreenReceptionWidget::ChooseWalterResponseUndecided()
{
	if (Mode) Mode->SelectWalterResponse(1);
}

void UEvergreenReceptionWidget::ChooseWalterResponseSell()
{
	if (Mode) Mode->SelectWalterResponse(2);
}

void UEvergreenReceptionWidget::ChooseWalterResponseFamily()
{
	if (Mode) Mode->SelectWalterResponse(3);
}

void UEvergreenReceptionWidget::ChooseSophieFreeStay()
{
	if (Mode) Mode->ChooseSophieAccommodation(0);
}

void UEvergreenReceptionWidget::ChooseSophieWorkExchange()
{
	if (Mode) Mode->ChooseSophieAccommodation(1);
}

void UEvergreenReceptionWidget::ChooseSophiePayment()
{
	if (Mode) Mode->ChooseSophieAccommodation(2);
}

void UEvergreenReceptionWidget::ChooseSophieLeave()
{
	if (Mode) Mode->ChooseSophieAccommodation(3);
}

void UEvergreenReceptionWidget::CloseChapterDialogue()
{
	if (Mode) Mode->CloseChapterDialogue();
}

void UEvergreenReceptionWidget::BuildAudio()
{
 UVerticalBox* Box=CenterPanel(Layout,FVector2D(440,440));AddLabel(Box,FText::FromString(TEXT("Audio")),25,true);
 auto* Audio=GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>();
 const TCHAR* Names[]={TEXT("Music"),TEXT("Dialogue"),TEXT("Environment"),TEXT("Sound effects")};
 for(int32 I=0;I<4;++I)
 {
  AddLabel(Box,FText::FromString(Names[I]),16);USlider* Slider=WidgetTree->ConstructWidget<USlider>();Slider->SetValue(Audio->GetVolume(static_cast<EMotelAudioChannel>(I)));Slider->SetStepSize(.01f);Box->AddChildToVerticalBox(Slider)->SetPadding(FMargin(0,4,0,12));
  switch(I){case 0:Slider->OnValueChanged.AddDynamic(this,&UEvergreenReceptionWidget::MusicVolume);break;case 1:Slider->OnValueChanged.AddDynamic(this,&UEvergreenReceptionWidget::DialogueVolume);break;case 2:Slider->OnValueChanged.AddDynamic(this,&UEvergreenReceptionWidget::EnvironmentVolume);break;default:Slider->OnValueChanged.AddDynamic(this,&UEvergreenReceptionWidget::EffectsVolume);}
 }
 AddLabel(Box,FText::FromString(TEXT("Changes are saved automatically. F10 opens audio settings during play.")),12);AddButton(Box,FText::FromString(TEXT("Return [Esc]")))->OnClicked.AddDynamic(this,&UEvergreenReceptionWidget::ShowAudio);
}
void UEvergreenReceptionWidget::ShowAudio(){if(Mode)Mode->ToggleAudioSettings();}
void UEvergreenReceptionWidget::MusicVolume(float V){GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->SetVolume(EMotelAudioChannel::Music,V);}
void UEvergreenReceptionWidget::DialogueVolume(float V){GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->SetVolume(EMotelAudioChannel::Dialogue,V);}
void UEvergreenReceptionWidget::EnvironmentVolume(float V){GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->SetVolume(EMotelAudioChannel::Environment,V);}
void UEvergreenReceptionWidget::EffectsVolume(float V){GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->SetVolume(EMotelAudioChannel::Effects,V);}
void UEvergreenReceptionWidget::CollectSupplies(){if(Mode && !Mode->CollectRequestSupplies())BuildSupplies();}
void UEvergreenReceptionWidget::OrderSupplies(){if(Mode && !Mode->OrderSupplies()){if(Status){Status->SetText(FText::FromString(TEXT("An order is pending, or funds are reserved for tutorial staffing.")));Status->SetVisibility(ESlateVisibility::Visible);}}}
void UEvergreenReceptionWidget::ReviewFinances(){if(Mode)Mode->ReviewDailyFinances();}
void UEvergreenReceptionWidget::HireAlternateBellhop(){if(Mode)Mode->HireBellhop(1);}
void UEvergreenReceptionWidget::HireAlternateHousekeeper(){if(Mode)Mode->HireHousekeeper(1);}

void UEvergreenReceptionWidget::DelegateService(){if(Mode && !Mode->DelegateNextGuestRequest() && Status){Status->SetText(FText::FromString(TEXT("No suitable employee is available. Services already in progress must finish first.")));Status->SetVisibility(ESlateVisibility::Visible);}}
void UEvergreenReceptionWidget::ScheduleArrival(){if(Mode && !Mode->ScheduleNextGuest() && Status){const auto* S=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();Status->SetText(FText::FromString(!S->bClaireCallCompleted?TEXT("Answer Claire's call before scheduling another guest."):TEXT("Prepare a ready room and wait for the current guest's vehicle to leave.")));Status->SetVisibility(ESlateVisibility::Visible);}}
void UEvergreenReceptionWidget::CountyPortfolio(){if(Mode)Mode->OpenCountyPortfolio();}

void UEvergreenReceptionWidget::ChooseSophieRepayment(){if(Mode)Mode->ChooseSophieAccommodation(4);}
