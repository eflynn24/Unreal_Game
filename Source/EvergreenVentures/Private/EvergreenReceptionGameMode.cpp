#include "EvergreenReceptionGameMode.h"
#include "EvergreenRegionManager.h"
#include "EvergreenStoryRules.h"

#include "EvergreenBusinessSubsystem.h"
#include "EvergreenMotelWeather.h"
#include "EvergreenMotelAudioSubsystem.h"
#include "EvergreenCinematicDriveRoute.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenMotelLuggage.h"
#include "EvergreenMotelKeyring.h"
#include "EvergreenPocVehiclePawn.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenReceptionWidget.h"
#include "ChaosVehicleMovementComponent.h"
#include "EngineUtils.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Components/LightComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SplineComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/StaticMeshActor.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "Sound/SoundBase.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FName MotelId(TEXT("property:RoadsideMotel"));
	#include "EvergreenRadioTiming.inl"

	AActor* FindTaggedActor(const UObject* Context, const FString& Tag)
	{
		TArray<AActor*> Matches;
		UGameplayStatics::GetAllActorsWithTag(Context, FName(*Tag), Matches);
		return Matches.IsEmpty() ? nullptr : Matches[0];
	}

	FString RoomNumber(FName RoomId)
	{
		const FString Id = RoomId.ToString();
		if (!Id.StartsWith(TEXT("room_"))) return Id;
		const int32 Index = FCString::Atoi(*Id.Right(2));
		return Index <= 4 ? FString::FromInt(100 + Index) : FString::FromInt(196 + Index);
	}
}

AEvergreenReceptionGameMode::AEvergreenReceptionGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	WelcomeTitle = NSLOCTEXT("Reception", "Welcome", "Welcome to Desert Lantern Motel");
	WelcomeInstructions = NSLOCTEXT("Reception", "WelcomeControls", "Get your bearings. Walk with WASD, look around with the mouse, hold Shift to run and scroll to zoom.");
	ComputerTitle = NSLOCTEXT("Reception", "Computer", "Open the reception computer");
	ComputerInstructions = NSLOCTEXT("Reception", "ComputerControls", "Walk around the right end of the counter and press E at the computer from the staff side.");
	UpcomingTitle = NSLOCTEXT("Reception", "Upcoming", "A guest is due at the desk");
	UpcomingInstructions = NSLOCTEXT("Reception", "UpcomingInstructions", "Check the arrival on the computer, then wait for Maya Bennett to reach the lobby.");
	ArrivingTitle = NSLOCTEXT("Reception", "Arriving", "Welcome the arriving guest");
	ArrivingInstructions = NSLOCTEXT("Reception", "ArrivingInstructions", "Watch Maya walk in. When she reaches the desk, return to the computer to begin check-in.");
	CheckInTitle = NSLOCTEXT("Reception", "CheckIn", "Check in the guest");
	CheckInInstructions = NSLOCTEXT("Reception", "CheckInInstructions", "Begin check-in, assign a ready room, and confirm her stay at the front desk.");
	StayTitle = NSLOCTEXT("Reception", "Stay", "Maya is staying at the motel");
	StayInstructions = NSLOCTEXT("Reception", "StayInstructions", "Her room is occupied. Advance the motel clock to her scheduled departure.");
	CheckoutTitle = NSLOCTEXT("Reception", "Checkout", "Complete guest checkout");
	CheckoutInstructions = NSLOCTEXT("Reception", "CheckoutInstructions", "Maya has returned to reception. Process checkout, then collect a housekeeping kit.");
	CleaningTitle = NSLOCTEXT("Reception", "Cleaning", "Turn over the guest room");
	CleaningInstructions = NSLOCTEXT("Reception", "CleaningInstructions", "Collect a kit from the linen room. In room {0}, start at the beds, then reset the bathroom.");
	CompleteTitle = NSLOCTEXT("Reception", "Complete", "Room ready for its next guest");
	CompleteInstructions = NSLOCTEXT("Reception", "CompleteInstructions", "Room {0} is clean and available. The front desk tutorial loop is complete.");
}

void AEvergreenReceptionGameMode::InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage)
{
	Super::InitGame(MapName, Options, ErrorMessage);
	if (UWorld* World = GetWorld(); World && World->GetMapName().EndsWith(TEXT("DesertLantern_Motel")))
	{
		if (UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>())
		{
			if (UEvergreenCampaignSave* Save = Business->GetCampaignState())
			{
				Save->SchemaVersion = FMath::Max(Save->SchemaVersion, 5);
			}
		}
	}
}

void AEvergreenReceptionGameMode::RestartPlayer(AController* NewPlayer)
{
	if (bEnteredReception)
	{
		Super::RestartPlayer(NewPlayer);
		return;
	}
	APlayerController* Controller = Cast<APlayerController>(NewPlayer);
	if (!Controller || !Controller->IsLocalController() || Menu)
	{
		return;
	}
	// Development-only launch switches make it easy to replay or bypass the
	// prologue in packaged validation. Normal launches still use character creation.
	if (FParse::Param(FCommandLine::Get(), TEXT("EVSkipOpening")))
	{
		if (UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>())
		{
			Business->BeginReceptionPreview();
			if (UEvergreenCampaignSave* Save = Business->GetCampaignState())
			{
				Save->bChapterOneMotelArrivalComplete = true;
				Save->bWalterHandoverComplete = true;
				Save->ChapterOneStage = 2;
				Save->bTutorialActive = true;
				Save->bTutorialCompleted = false;
			}
		}
		StartReception(Controller, TEXT("Test Protagonist"));
		return;
	}
	const bool bTestWalterWalk = FParse::Param(FCommandLine::Get(), TEXT("EVTestWalterWalk"));
	if (bTestWalterWalk || FParse::Param(FCommandLine::Get(), TEXT("EVTestWalterHandover")))
	{
		if (UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>())
		{
			Business->BeginReceptionPreview();
			if (UEvergreenCampaignSave* Save = Business->GetCampaignState())
			{
				Save->bChapterOneMotelArrivalComplete = true;
				Save->bWalterHandoverComplete = false;
				Save->ChapterOneStage = 0;
				Save->bTutorialActive = false;
				Save->bTutorialCompleted = false;
			}
		}
		if (!StartReception(Controller, TEXT("Test Protagonist")))
		{
			UE_LOG(LogTemp, Error, TEXT("Walter gameplay verification could not enter the motel handover state."));
		}
		else if (bTestWalterWalk)
		{
			CompleteWalterHandover();
			UE_LOG(LogTemp, Display, TEXT("Walter walk retarget preview started from the real handover action."));
		}
		return;
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("EVTestOpening")))
	{
		if (UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>())
		{
			Business->BeginReceptionPreview();
		}
		if (StartReception(Controller, TEXT("Test Protagonist"))) return;
		UE_LOG(LogTemp, Warning, TEXT("Opening preview could not start; showing menu with its asset requirement."));
	}
	if (AActor* Camera = FindTaggedActor(this, TEXT("EvergreenReceptionMenuCamera")))
	{
		Controller->SetViewTarget(Camera);
	}
	Menu = CreateWidget<UEvergreenReceptionWidget>(Controller, UEvergreenReceptionWidget::StaticClass());
	Menu->Configure(this, EReceptionWidgetPage::MainMenu);
	Menu->AddToViewport(20);
	FInputModeUIOnly Input;
	Input.SetWidgetToFocus(Menu->TakeWidget());
	Controller->SetInputMode(Input);
	Controller->SetShowMouseCursor(true);
}

bool AEvergreenReceptionGameMode::StartReception(APlayerController* Controller, const FString& Name)
{
	bStartBlockedForVehicleAsset = false;
	if (bEnteredReception || !Controller || Name.TrimStartAndEnd().IsEmpty())
	{
		return false;
	}
	UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	UEvergreenCampaignSave* Save = Business ? Business->GetCampaignState() : nullptr;
	if (!Save) return false;
 bRestoringCheckpoint=Save->MotelCheckpoint.bValid && Save->bChapterOneMotelArrivalComplete;
	Save->PlayerCharacterName = Name.TrimStartAndEnd().Left(32);
	const bool bOpeningDrive = Save && Save->ChapterOneStage == 0 && !Save->bWalterHandoverComplete &&
		!Save->bChapterOneMotelArrivalComplete;
	// The opening starts on the authored forest-road spline. The route controller
	// owns all cinematic vehicle movement while the sequence is playing.
	const FVector RoadStart(30000, 2600, 74);
	const FRotator RoadHeading(0, 174.29f, 0);
	ArrivalVehicle = nullptr;
	if (Save)
	{
		TArray<AActor*> Vehicles;
		UGameplayStatics::GetAllActorsWithTag(this, FName(TEXT("EvergreenVehicle=Player")), Vehicles);
		for (AActor* Actor : Vehicles)
		{
			if (AEvergreenPocVehiclePawn* Vehicle = Cast<AEvergreenPocVehiclePawn>(Actor))
			{
				ArrivalVehicle = Vehicle;
				break;
			}
		}
	}
	if (bOpeningDrive && (!ArrivalVehicle || !ArrivalVehicle->HasValidatedProjectVehicleVisual()))
	{
		bStartBlockedForVehicleAsset = true;
		return false;
	}
	if (ArrivalVehicle)
	{
		ArrivalVehicle->SetActorHiddenInGame(false);
		ArrivalVehicle->SetVehicleInputLocked(true);
		if (bOpeningDrive)
		{
			ArrivalVehicle->SetActorLocationAndRotation(RoadStart, RoadHeading, false, nullptr,
				ETeleportType::TeleportPhysics);
		}
		else
		{
			AActor* ParkingTarget = FindTaggedActor(this, TEXT("EvergreenObjective=MotelArrival"));
			const FVector ParkingLocation = ParkingTarget ? ParkingTarget->GetActorLocation() : FVector(1450, -334, 74);
			const FRotator ParkingRotation = ParkingTarget ? ParkingTarget->GetActorRotation() : FRotator(0, 180, 0);
			if (Save && Save->bHasSavedProtagonistCar)
				ArrivalVehicle->SetActorTransform(Save->SavedProtagonistCarTransform, false, nullptr, ETeleportType::TeleportPhysics);
			else
			ArrivalVehicle->SetActorLocationAndRotation(ParkingLocation, ParkingRotation, false, nullptr,
				ETeleportType::TeleportPhysics);
			ArrivalVehicle->SetVehicleInputLocked(false);
   ArrivalVehicle->RestoreVehicleState(Save->ProtagonistCarCondition,Save->bProtagonistHeadlights);
		}
	}
	bEnteredReception = true;
	AEvergreenPlayerCharacter* Player = nullptr;
	if (bOpeningDrive)
	{
		// The opening uses exterior car shots. Create the gameplay MetaHuman
		// only after the car parks; it must never inherit vehicle wheel physics.
		Controller->SetIgnoreMoveInput(true);
		Controller->SetIgnoreLookInput(true);
		bWaitingForMotelParking = true;
		bHasParkedAtMotel = false;
	}
	else
	{
		FTransform ContinueTransform;
 if(Business->GetSavedPlayerTransform(ContinueTransform))RestartPlayerAtTransform(Controller,ContinueTransform);
 else if (Save->bChapterOneMotelArrivalComplete && !Save->bWalterHandoverComplete)
		{
			FTransform SavedPlayer;
			RestartPlayerAtTransform(Controller, Business->GetSavedPlayerTransform(SavedPlayer)
				? SavedPlayer : FTransform(FRotator(0, -90, 0), FVector(924, 320, 90)));
		}
		else
		{
			RestartPlayerAtPlayerStart(Controller, ChoosePlayerStart(Controller));
		}
		Player = Cast<AEvergreenPlayerCharacter>(Controller->GetPawn());
		if (!Player)
		{
			bEnteredReception = false;
			return false;
		}
		Player->ApplyReceptionCameraDistance(StartingCameraDistance);
		if (ArrivalVehicle)
		{
			ArrivalVehicle->SetPreviousDriver(Player);
			Player->SetDesignatedVehicle(ArrivalVehicle);
		}
		bHasParkedAtMotel = Save->bChapterOneMotelArrivalComplete;
	}
	DeskMarker = FindTaggedActor(this, TEXT("EvergreenInteractable=FrontDesk"));
	SupplyMarker = FindTaggedActor(this, TEXT("EvergreenInteractable=Supplies"));
	RoomCleaningMarker = FindTaggedActor(this, TEXT("EvergreenRoomService=Start"));
	RoomResetMarker = FindTaggedActor(this, TEXT("EvergreenRoomService=Finish"));
	TutorialRoomDoor = FindDoorById(TEXT("Guest_room_101_door"));
	ReceptionDoor = FindDoorById(TEXT("Glass_reception_entrance"));
	RecordMarker = FindActorByLabel(TEXT("Relative belongings interaction"));
 if(!RecordMarker.IsValid())RecordMarker=FindActorByLabel(TEXT("Open registration book"));
	CartActor = FindActorByLabel(TEXT("Cart loaded with towels and cleaning kit"));
	ArrivalMarker = FindTaggedActor(this, TEXT("EvergreenObjective=MotelArrival"));
	UE_LOG(LogTemp, Display, TEXT("Motel tutorial started at %s (desk=%s supplies=%s room service=%s/%s)"),
		*(Player ? Player->GetActorLocation() : RoadStart).ToCompactString(), *GetNameSafe(DeskMarker.Get()), *GetNameSafe(SupplyMarker.Get()),
		*GetNameSafe(RoomCleaningMarker.Get()), *GetNameSafe(RoomResetMarker.Get()));
	TutorialGuestNumber = 1;
	TutorialReservationId.Invalidate();
	bHasCleaningKit = false;
	bLuggageReadyForDelivery = false;
	bLuggageDelivered = false;
	bTutorialGuestCheckedIn = false;
	BellhopTaskPhase = 0;
	HousekeeperTaskPhase = 0;
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	if (Save)
	{
		Save->PlayerCharacterName = Name.TrimStartAndEnd().Left(32);
		if (!WalterActor)
		{
			WalterActor = GetWorld()->SpawnActor<AEvergreenMotelGuest>(Save->bWalterHandoverComplete ? FVector(455, -175, 90) : FVector(924, 158, 90), FRotator(0, -90, 0), SpawnParameters);
			if (WalterActor) { WalterActor->SetGuestName(FText::FromString(TEXT("Walter Bennett  ·  Maintenance"))); WalterActor->SetNarrativeActive(!bOpeningDrive); }
		}
		if (Save->ChapterOneStage == 4 && !Save->bSophieAccommodationChoiceMade)
		{
			SophieActor = GetWorld()->SpawnActor<AEvergreenMotelGuest>(FVector(862, -2224, 90), FRotator(0, 90, 0), SpawnParameters);
			if (SophieActor) SophieActor->SetGuestName(FText::FromString(TEXT("Sophie Reed  ·  Long-term guest")));
		}
	}
	if (Menu) Menu->RemoveFromParent();
	Menu = nullptr;
	Hud = CreateWidget<UEvergreenReceptionWidget>(Controller, UEvergreenReceptionWidget::StaticClass());
	Hud->Configure(this, EReceptionWidgetPage::Hud);
	Hud->AddToViewport(5);
	Controller->ResetIgnoreMoveInput();Controller->ResetIgnoreLookInput();
 Controller->SetInputMode(FInputModeGameOnly());
	Controller->SetShowMouseCursor(false);
	if(bRestoringCheckpoint)RestoreTutorialState();else SetIntroduction(Save->bTutorialCompleted?EReceptionIntroduction::Complete:EReceptionIntroduction::Welcome);
	GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->StartMotel(bOpeningDrive);
 for(TActorIterator<AActor> It(GetWorld());It;++It)if(It->ActorHasTag(TEXT("EvergreenEveningExteriorLight")))if(auto* Light=It->FindComponentByClass<ULightComponent>())Light->SetVisibility(Save->bEveningAtMotel);
 if(Save->bEveningAtMotel){bEveningWeatherStarted=true;auto* Weather=GetWorld()->SpawnActor<AEvergreenMotelWeather>();if(Weather)Weather->RestoreEvening();GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->SetEvening(true);}
 if(!bOpeningDrive && Save->bPlayerWasDriving && ArrivalVehicle && Player)
 {
  ArrivalVehicle->SetPreviousDriver(Player);Player->SetActorHiddenInGame(true);Player->SetMetaHumanVisualHidden(true);Player->SetActorEnableCollision(false);Player->GetCharacterMovement()->DisableMovement();Controller->Possess(ArrivalVehicle);ArrivalVehicle->SetSeatedDriverVisible(true);
 }

 if (bOpeningDrive && ArrivalVehicle) StartOpeningSequence();
	return true;
}

FText AEvergreenReceptionGameMode::GetStartFailureMessage() const
{
	if (bStartBlockedForVehicleAsset)
	{
		return NSLOCTEXT("Reception", "VehicleAssetRequired",
			"The story opening is paused until a real Unreal vehicle asset is installed and visually checked.");
	}
	return NSLOCTEXT("Reception", "StartFailed", "Enter a character name and try again.");
}

void AEvergreenReceptionGameMode::StartOpeningSequence()
{
	if (!ArrivalVehicle) return;
	if (APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
		Controller && Controller->PlayerCameraManager)
	{
		Controller->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, 1.4f, FLinearColor::Black, false, true);
	}
	ULevelSequence* Sequence = LoadObject<ULevelSequence>(nullptr,
		TEXT("/Game/Evergreen/Narrative/Sequences/LS_ChapterOneArrival.LS_ChapterOneArrival"));
	if (!Sequence)
	{
		ArrivalVehicle->SetVehicleInputLocked(false);
		WorldPrompt = TEXT("Follow the sign toward Desert Lantern Motel. Park by reception, then press E to exit.");
		UE_LOG(LogTemp, Error, TEXT("Chapter One arrival sequence asset is missing; continuing at the road start."));
		return;
	}
	AActor* RouteActor = FindTaggedActor(this, TEXT("EvergreenOpeningRoute=ChapterOne"));
	OpeningDriveSpline = RouteActor ? RouteActor->FindComponentByClass<USplineComponent>() : nullptr;
	if (!OpeningDriveSpline.IsValid() || OpeningDriveSpline->GetNumberOfSplinePoints() < 2 ||
		OpeningDriveSpline->GetSplineLength() < 100.0f)
	{
		ArrivalVehicle->SetVehicleInputLocked(false);
		WorldPrompt = TEXT("The opening route is unavailable. Drive the forest road toward Desert Lantern Motel.");
		UE_LOG(LogTemp, Error, TEXT("Chapter One cinematic route spline is missing or incomplete."));
		return;
	}
	OpeningVehicleRouteDistance = 0.0f;
	OpeningVehicleRouteSpeed = 0.0f;
	OpeningRadioElapsedSeconds = 0.0f;
	bOpeningVehicleRouteActive = true;
	const FVector RouteStart = OpeningDriveSpline->GetLocationAtDistanceAlongSpline(0.0f, ESplineCoordinateSpace::World);
	const FVector RouteStartDirection = OpeningDriveSpline->GetDirectionAtDistanceAlongSpline(0.0f, ESplineCoordinateSpace::World);
	ArrivalVehicle->SetCinematicRoadPose(RouteStart, RouteStartDirection);
	if (!ArrivalVehicle->SetSeatedDriverVisible(true))
		UE_LOG(LogTemp, Error, TEXT("Ellie's assembled seated driver could not initialize."));
	FMovieSceneSequencePlaybackSettings Settings;
	Settings.bDisableCameraCuts = false;
	ALevelSequenceActor* CreatedSequenceActor = nullptr;
	OpeningSequencePlayer = ULevelSequencePlayer::CreateLevelSequencePlayer(
		GetWorld(), Sequence, Settings, CreatedSequenceActor);
	OpeningSequenceActor = CreatedSequenceActor;
	if (!OpeningSequencePlayer)
	{
		bOpeningVehicleRouteActive = false;
		ArrivalVehicle->SetVehicleInputLocked(false);
		return;
	}
	OpeningSequencePlayer->OnFinished.AddDynamic(this, &AEvergreenReceptionGameMode::OnOpeningSequenceFinished);
	OpeningSequencePlayer->SetDisableCameraCuts(false);
	ArrivalVehicle->SetVehicleInputLocked(true);
	OpeningCameras.Reset(5);
	for (int32 CameraNumber = 1; CameraNumber <= 5; ++CameraNumber)
	{
		const FString CameraTag = FString::Printf(TEXT("EvergreenOpeningCamera=%02d"), CameraNumber);
		OpeningCameras.Add(FindTaggedActor(this, CameraTag));
		if (!OpeningCameras.Last())
		{
			UE_LOG(LogTemp, Warning, TEXT("Opening camera tag not found: %s"), *CameraTag);
		}
	}
	// All moving shots are exterior views of the imported sedan.
	for (int32 CameraIndex = 1; CameraIndex <= 3; ++CameraIndex)
	{
		if (OpeningCameras.IsValidIndex(CameraIndex) && IsValid(OpeningCameras[CameraIndex]))
		{
			OpeningCameras[CameraIndex]->AttachToActor(ArrivalVehicle, FAttachmentTransformRules::KeepWorldTransform);
		}
	}
	if (Hud)
	{
		Hud->SetVisibility(ESlateVisibility::HitTestInvisible);
		Hud->SetOpeningCinematicMode(true);
	}
	if (USoundBase* Radio = LoadObject<USoundBase>(nullptr, TEXT("/Game/Evergreen/Narrative/Audio/SW_RadioBroadcast.SW_RadioBroadcast")))
	{
		OpeningRadioAudio = UGameplayStatics::SpawnSound2D(this, Radio, 0.85f);
 GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->RegisterVoice(OpeningRadioAudio,EMotelAudioChannel::Dialogue,.85f);
	}
	if (USoundBase* Ambience = LoadObject<USoundBase>(nullptr, TEXT("/Game/Evergreen/Narrative/Audio/SW_OpeningVehicleAmbience.SW_OpeningVehicleAmbience")))
	{
		OpeningAmbienceAudio = UGameplayStatics::SpawnSound2D(this, Ambience, 0.7f);
 GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->RegisterVoice(OpeningAmbienceAudio,EMotelAudioChannel::Environment,.7f);
	}
	OpeningSequencePlayer->Play();
	UpdateOpeningCinematicCamera();
	UE_LOG(LogTemp, Display, TEXT("Chapter One forest road Level Sequence started."));
}

void AEvergreenReceptionGameMode::UpdateOpeningVehicleRoute(float DeltaSeconds)
{
	if (!bOpeningVehicleRouteActive || !ArrivalVehicle || !OpeningDriveSpline.IsValid())
	{
		return;
	}

	const float RouteLength = OpeningDriveSpline->GetSplineLength();
	const float Remaining = FMath::Max(0.0f, RouteLength - OpeningVehicleRouteDistance);
	constexpr float MaxSpeed = 950.0f;       // about 34 km/h through this wooded route
	constexpr float Acceleration = 350.0f;   // cm/s^2
	constexpr float Braking = 500.0f;        // cm/s^2
	const float BrakingSpeed = FMath::Sqrt(2.0f * Braking * Remaining);
	const float ApproachSpeed = Remaining < 3200.0f ? 300.0f : MaxSpeed;
	const float TargetSpeed = FMath::Min(ApproachSpeed, BrakingSpeed);
	const float SpeedChange = TargetSpeed < OpeningVehicleRouteSpeed ? Braking : Acceleration;
	OpeningVehicleRouteSpeed = FMath::FInterpConstantTo(OpeningVehicleRouteSpeed, TargetSpeed,
		DeltaSeconds, SpeedChange);
	OpeningVehicleRouteDistance = FMath::Min(RouteLength,
		OpeningVehicleRouteDistance + OpeningVehicleRouteSpeed * DeltaSeconds);

	const FVector Location = OpeningDriveSpline->GetLocationAtDistanceAlongSpline(
		OpeningVehicleRouteDistance, ESplineCoordinateSpace::World);
	const FVector Direction = OpeningDriveSpline->GetDirectionAtDistanceAlongSpline(
		OpeningVehicleRouteDistance, ESplineCoordinateSpace::World);
	ArrivalVehicle->SetCinematicRoadPose(Location, Direction);
	const FVector Ahead = OpeningDriveSpline->GetDirectionAtDistanceAlongSpline(
		FMath::Min(RouteLength, OpeningVehicleRouteDistance + 280.0f), ESplineCoordinateSpace::World);
	ArrivalVehicle->UpdateCinematicWheels(OpeningVehicleRouteDistance,
		FMath::Clamp(FMath::FindDeltaAngleDegrees(Direction.Rotation().Yaw, Ahead.Rotation().Yaw), -28.0f, 28.0f));

	if (OpeningVehicleRouteDistance >= RouteLength - 1.0f)
	{
		StopOpeningVehicleRouteAtEnd();
	}
}

void AEvergreenReceptionGameMode::StopOpeningVehicleRouteAtEnd()
{
	if (!ArrivalVehicle || !OpeningDriveSpline.IsValid())
	{
		bOpeningVehicleRouteActive = false;
		OpeningVehicleRouteSpeed = 0.0f;
		return;
	}
	OpeningVehicleRouteDistance = OpeningDriveSpline->GetSplineLength();
	const FVector Location = OpeningDriveSpline->GetLocationAtDistanceAlongSpline(
		OpeningVehicleRouteDistance, ESplineCoordinateSpace::World);
	const FVector Direction = OpeningDriveSpline->GetDirectionAtDistanceAlongSpline(
		OpeningVehicleRouteDistance, ESplineCoordinateSpace::World);
	ArrivalVehicle->SetCinematicRoadPose(Location, Direction);
	OpeningVehicleRouteSpeed = 0.0f;
	bOpeningVehicleRouteActive = false;
}

void AEvergreenReceptionGameMode::UpdateOpeningCinematicCamera()
{
	if (bOpeningVehicleRouteActive && ArrivalVehicle)
	{
		const FVector Target = ArrivalVehicle->GetActorLocation() + FVector(0, 0, 70);
		for (AActor* Camera : OpeningCameras)
		{
			if (IsValid(Camera)) Camera->SetActorRotation((Target - Camera->GetActorLocation()).Rotation());
		}
	}
	if (!OpeningRadioAudio || !OpeningRadioAudio->IsPlaying())
	{
		if (OpeningSubtitleIndex != INDEX_NONE)
		{
			OpeningSubtitleIndex = INDEX_NONE;
			if (Hud) Hud->SetCinematicSubtitle(FText::GetEmpty());
		}
		return;
	}
	const double Seconds = OpeningRadioElapsedSeconds - RadioLeadInSeconds;
	if (Seconds < 0.0) return;
	static const TCHAR* Captions[] = {
		TEXT("Good morning, Evergreen County."),
		TEXT("It's a quiet morning out there, with clear skies expected through most of the afternoon."),
		TEXT("In local news, representatives from Vale Development are expected to meet with county officials later this week to discuss the proposed redevelopment project."),
		TEXT("The company estimates that the project could bring hundreds of jobs back to the region."),
		TEXT("Not everyone, however, is convinced that redevelopment is the answer."),
		TEXT("For a town that has spent the better part of thirty years trying to recover, the question remains whether this time will be any different.")
	};
	int32 CaptionIndex = INDEX_NONE;
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(RadioCaptionEndSeconds); ++Index)
	{
		if (Seconds < RadioCaptionEndSeconds[Index]) { CaptionIndex = Index; break; }
	}
	if (CaptionIndex != OpeningSubtitleIndex)
	{
		OpeningSubtitleIndex = CaptionIndex;
		if (Hud) Hud->SetCinematicSubtitle(CaptionIndex == INDEX_NONE
			? FText::GetEmpty() : FText::FromString(Captions[CaptionIndex]));
	}
	// LS_ChapterOneArrival owns its camera cuts; gameplay code only drives its
	// subtitles while the sequence is playing.
}

void AEvergreenReceptionGameMode::OnOpeningSequenceFinished()
{
	if (!bWaitingForMotelParking || !ArrivalVehicle) return;
	StopOpeningVehicleRouteAtEnd();
	ArrivalVehicle->SetSeatedDriverVisible(false);
	ArrivalVehicle->SetVehicleInputLocked(true);
	ArrivalVehicle->SetActorHiddenInGame(false);
	for (AActor* Camera : OpeningCameras)
	{
		if (IsValid(Camera)) Camera->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	}
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (!Controller) return;
	// The marked space is beside reception. Spawn on the clear parking apron,
	// facing Walter, with the existing player class, camera, and input mapping.
	const FVector SpawnLocation(1250.0f, -40.0f, 90.0f);
	const FVector WalterLocation = IsValid(WalterActor) ? WalterActor->GetActorLocation() : FVector(924, 158, 90);
	FRotator FacingWalter = (WalterLocation - SpawnLocation).Rotation();
	FacingWalter.Pitch = FacingWalter.Roll = 0.0f;
	RestartPlayerAtTransform(Controller, FTransform(FacingWalter, SpawnLocation));
	AEvergreenPlayerCharacter* Player = Cast<AEvergreenPlayerCharacter>(Controller->GetPawn());
	if (!Player)
	{
		UE_LOG(LogTemp, Error, TEXT("Chapter One could not spawn the selected gameplay character at motel arrival."));
		return;
	}
	Player->ApplyReceptionCameraDistance(340.0f);
	Player->SetDesignatedVehicle(ArrivalVehicle);
	ArrivalVehicle->SetPreviousDriver(Player);
	Controller->ResetIgnoreMoveInput();
	Controller->ResetIgnoreLookInput();
	Controller->SetInputMode(FInputModeGameOnly());
	Controller->SetShowMouseCursor(false);
	Controller->SetControlRotation(FRotator(-10.0f, FacingWalter.Yaw, 0.0f));
	Controller->SetViewTargetWithBlend(Player, 0.6f);
	bWaitingForMotelParking = false;
	bHasParkedAtMotel = true;
 if(WalterActor)WalterActor->SetNarrativeActive(true);
 GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->SetOpening(false);
	if (UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>())
	{
		if (UEvergreenCampaignSave* Save = Business->GetCampaignState()) Save->bChapterOneMotelArrivalComplete = true;
		Business->SaveCampaign();
	}
	if (OpeningRadioAudio) OpeningRadioAudio->FadeOut(0.6f, 0.0f);
	if (OpeningAmbienceAudio) OpeningAmbienceAudio->FadeOut(1.0f, 0.0f);
	if (OpeningMusicAudio) OpeningMusicAudio->FadeOut(1.5f, 0.0f);
	WorldPrompt = TEXT("Find Walter outside reception. Approach him and press E to talk.");
	OpeningCameras.Reset();
	if (Hud)
	{
		Hud->SetOpeningCinematicMode(false);
		Hud->SetCinematicSubtitle(FText::GetEmpty());
		Hud->SetVisibility(ESlateVisibility::HitTestInvisible);
		Hud->RefreshIntroduction(true);
	}
	OpeningSubtitleIndex = INDEX_NONE;
	UE_LOG(LogTemp, Display, TEXT("Chapter One parked the City Sample sedan at %s; spawned player %s at %s facing Walter."),
		*ArrivalVehicle->GetActorLocation().ToCompactString(), *GetNameSafe(Player), *Player->GetActorLocation().ToCompactString());
}

void AEvergreenReceptionGameMode::SkipOpeningSequence()
{
	if (!OpeningSequencePlayer || !OpeningSequencePlayer->IsPlaying()) return;
	OpeningSequencePlayer->Stop();
	// Skipping places the car at the same authored parking endpoint as normal
	// playback so the player can step out and continue the tutorial safely.
	StopOpeningVehicleRouteAtEnd();
	OnOpeningSequenceFinished();
}

void AEvergreenReceptionGameMode::NotifyVehicleExited(AEvergreenPocVehiclePawn* Vehicle)
{
	if (!bWaitingForMotelParking || !Vehicle) return;
	// The old fallback ended beside the roadside sign (2667,-334), outside the
	// motel parking apron. Use the authored arrival target inside the apron;
	// retain a matching fallback so a missing editor marker cannot strand the
	// opening objective.
	const FVector Goal = ArrivalMarker.IsValid() ? ArrivalMarker->GetActorLocation() : FVector(1450, 220, 74);
	const bool bAtParking = FVector::DistSquared2D(Vehicle->GetActorLocation(), Goal) <= FMath::Square(600.0f);
	const float VehicleSpeed = Vehicle->GetVehicleMovementComponent()
		? FMath::Abs(Vehicle->GetVehicleMovementComponent()->GetForwardSpeed())
		: Vehicle->GetVelocity().Size2D();
	const bool bStopped = VehicleSpeed <= 135.0f;
	UE_LOG(LogTemp, Display, TEXT("Motel arrival validation: vehicle=%s goal=%s distance=%.1f speed=%.1f inParking=%s stopped=%s"),
		*Vehicle->GetActorLocation().ToCompactString(), *Goal.ToCompactString(),
		FVector::Dist2D(Vehicle->GetActorLocation(), Goal), VehicleSpeed,
		bAtParking ? TEXT("true") : TEXT("false"), bStopped ? TEXT("true") : TEXT("false"));
	if (bAtParking && bStopped)
	{
		bWaitingForMotelParking = false;
		bHasParkedAtMotel = true;
		if (IsValid(WalterActor))
		{
			if (AEvergreenPlayerCharacter* Player = Cast<AEvergreenPlayerCharacter>(
				UGameplayStatics::GetPlayerCharacter(this, 0)))
			{
				FRotator FacingWalter = (WalterActor->GetActorLocation() - Player->GetActorLocation()).Rotation();
				FacingWalter.Pitch = 0.0f;
				FacingWalter.Roll = 0.0f;
				Player->SetActorRotation(FacingWalter);
				if (APlayerController* Controller = Cast<APlayerController>(Player->GetController()))
				{
					Controller->SetControlRotation(FRotator(-10.0f, FacingWalter.Yaw, 0.0f));
				}
			}
		}
		if (UEvergreenCampaignSave* Save = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState())
		{
			Save->bChapterOneMotelArrivalComplete = true;
			GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
		}
		WorldPrompt = TEXT("You are back. Find Walter waiting outside reception.");
		if (Hud) Hud->RefreshIntroduction(true);
	}
	else
	{
		WorldPrompt = TEXT("Follow the motel sign to the parking area, slow down, then exit the sedan.");
		if (Hud) Hud->RefreshIntroduction(false);
	}
}

void AEvergreenReceptionGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
 UpdateNarrativePopulation(DeltaSeconds);
	if (bCustomerCarArriving && TutorialGuestVehicle)
	{
		CustomerArrivalSeconds += DeltaSeconds;
		const float T = FMath::Clamp(CustomerArrivalSeconds / 7.f, 0.f, 1.f);
		const float U = 1.f - T;
		const FVector A(2450, 400, 74), B(2450, -740, 74), C(2200, -740, 74), D(1650, -740, 74);
		const FVector Position = U*U*U*A + 3*U*U*T*B + 3*U*T*T*C + T*T*T*D;
		const FVector Direction = (3*U*U*(B-A) + 6*U*T*(C-B) + 3*T*T*(D-C)).GetSafeNormal();
		CustomerWheelTravel += FVector::Dist(Position, LastCustomerCarPosition);
		LastCustomerCarPosition = Position;
		TutorialGuestVehicle->SetCinematicRoadPose(Position, Direction);
		TutorialGuestVehicle->UpdateCinematicWheels(CustomerWheelTravel, FMath::Sin(T*PI)*18.f);
		if (T >= 1.f)
		{
			bCustomerCarArriving = false;
			ReleaseParkedCustomer();
		}
	}
 if(bCustomerCarDeparting && TutorialGuestVehicle)
 {
  CustomerArrivalSeconds+=DeltaSeconds;const float T=FMath::Clamp(CustomerArrivalSeconds/10.f,0.f,1.f),U=1-T;
  const FVector A(1650,-740,74),B(2450,-740,74),C(2450,1600,74),D(5000,1600,74);
  FVector Position=U*U*U*A+3*U*U*T*B+3*U*T*T*C+T*T*T*D;
  FVector Direction=(3*U*U*(B-A)+6*U*T*(C-B)+3*T*T*(D-C)).GetSafeNormal();
  if(T>=1){Position=D+FVector((CustomerArrivalSeconds-10)*900,0,0);Direction=FVector::ForwardVector;}
  CustomerWheelTravel+=FVector::Dist(Position,LastCustomerCarPosition);LastCustomerCarPosition=Position;
  TutorialGuestVehicle->SetCinematicRoadPose(Position,Direction);TutorialGuestVehicle->UpdateCinematicWheels(CustomerWheelTravel,FMath::Sin(T*PI)*15);
  if(T>=1)
  {
   FVector View;FRotator Facing;auto* PC=UGameplayStatics::GetPlayerController(this,0);if(PC)PC->GetPlayerViewPoint(View,Facing);
   FHitResult Hit;FCollisionQueryParams Params;Params.AddIgnoredActor(TutorialGuestVehicle);
   const bool bVehicleOccluded=GetWorld()->LineTraceSingleByChannel(Hit,View,Position,ECC_Visibility,Params) && Hit.Distance<FVector::Dist(View,Position)-300;
   if(!PC || FVector::DotProduct((Position-View).GetSafeNormal(),Facing.Vector())<.2f || bVehicleOccluded || FVector::Dist(View,Position)>60000)CompleteCustomerDeparture();
  }
 }

	if (OpeningSequencePlayer && OpeningSequencePlayer->IsPlaying())
	{
		UpdateOpeningVehicleRoute(DeltaSeconds);
	}
	if (OpeningRadioAudio && OpeningRadioAudio->IsPlaying())
	{
		OpeningRadioElapsedSeconds += DeltaSeconds;
	}
	UpdateOpeningCinematicCamera();
	AdvanceEmployeeTasks();
 AdvanceIndependentOperations();
	if (TutorialGuest && TutorialGuest->HasReachedDestination() && !bGuestRouteHandled)
	{
		bGuestRouteHandled = true;
		OnGuestReachedRouteEnd();
	}
}

void AEvergreenReceptionGameMode::ObservePlayer(const AEvergreenPlayerCharacter* Player, const FVector& Position,
	const FRotator& ViewRotation)
{
	if (!bEnteredReception || !Player->GetController()) return;
 if(auto* Region=AEvergreenRegionManager::Find(GetWorld())){const FString Prompt=Region->InteractionPrompt(Position);if(!Prompt.IsEmpty()){WorldPrompt=Prompt;return;}}
	if (!bEveningWeatherStarted && Introduction == EReceptionIntroduction::Complete && Position.X < 780 && Position.Y > -340)
	{
		bEveningWeatherStarted = true;
 GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState()->bEveningAtMotel=true;
		GetWorld()->SpawnActor<AEvergreenMotelWeather>();
 GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->SetEvening(true);
	}
	if (IsValid(WalterActor) && !WalterActor->IsHidden() && !IsShowingSophieChoice())
	{
		const UEvergreenCampaignSave* Save = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();
		if (Save && (Save->ChapterOneStage == 0 || Save->ChapterOneStage == 1) &&
			FVector::DistSquared(Position, WalterActor->GetActorLocation()) < FMath::Square(250.0f))
		{
			WorldPrompt = Save->ChapterOneStage == 0 ? TEXT("E  Talk with Walter Bennett") : TEXT("E  Listen to Walter's introduction");
			return;
		}
	}
	if (const UEvergreenCampaignSave* Save = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState())
	{
		if (Save->bClaireCallCompleted && Save->ChapterOneStage == 3 && RecordMarker.IsValid() &&
			FVector::DistSquared(Position, RecordMarker->GetActorLocation()) < FMath::Square(145.0f))
		{
			WorldPrompt = TEXT("E  Inspect the previous owner's ledger");
			return;
		}
		if (Save->ChapterOneStage == 4 && IsValid(SophieActor) && !SophieActor->IsHidden() &&
			FVector::DistSquared(Position, SophieActor->GetActorLocation()) < FMath::Square(240.0f))
		{
			WorldPrompt = TEXT("E  Speak with Sophie Reed");
			return;
		}
	}
	const UEvergreenCampaignSave* StorySave = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();
	if (Introduction == EReceptionIntroduction::Welcome && StorySave && StorySave->ChapterOneStage >= 2)
	{
		if (bObserveInitialPose)
		{
			DistanceWalked += FVector::Dist2D(LastPosition, Position);
			CameraDegrees += FMath::Abs(FMath::FindDeltaAngleDegrees(LastView.Yaw, ViewRotation.Yaw)) +
				FMath::Abs(FMath::FindDeltaAngleDegrees(LastView.Pitch, ViewRotation.Pitch));
			if (DistanceWalked >= 57.0f && CameraDegrees >= 10.0f)
			{
				SetIntroduction(EReceptionIntroduction::Computer);
			}
		}
		LastPosition = Position;
		LastView = ViewRotation;
		bObserveInitialPose = true;
	}
 if(Introduction==EReceptionIntroduction::WalterFarewell && WalterActor && FVector::Dist2D(Position,WalterActor->GetActorLocation())<240){WorldPrompt=TEXT("E  Speak with Walter before he leaves");return;}
 if(Introduction==EReceptionIntroduction::CleanRoom && TutorialRoomDoor.IsValid() && FVector::Dist2D(Position,TutorialRoomDoor->GetActorLocation())<210){WorldPrompt=bManualCleaningActive?TEXT("Cleaning room…"):TEXT("E  Clean room using the stocked cart");return;}
 const auto* Ops=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();
 if(Ops->CarriedRequestId.IsValid())for(const auto& Q:Ops->GuestRequests)if(Q.Id==Ops->CarriedRequestId){WorldPrompt=TEXT("Deliver requested ")+Q.Service.ToString()+TEXT(" to ")+Q.GuestName+TEXT(" · E at their room");break;}
 if(Ops->SupplyDeliveries.ContainsByPredicate([](const FMotelSupplyDelivery& D){return !D.bReceived;}) && FVector::Dist2D(Position,FVector(1240,440,90))<180){WorldPrompt=TEXT("E  Receive housekeeping delivery");return;}

	if (!WorldPrompt.IsEmpty() || IsDeskOpen()) return;
	if (IsInDeskRange(Player) && Position.Y < -155.0f)
	{
		WorldPrompt = TEXT("E  Open front desk computer");
		return;
	}
	if (SupplyMarker.IsValid() && FVector::DistSquared(Position, SupplyMarker->GetActorLocation()) < FMath::Square(RoomInteractionDistance))
	{
		WorldPrompt = Introduction == EReceptionIntroduction::GetCleaningKit
			? TEXT("E  Open linen and supplies") : TEXT("E  Check housekeeping stock");
		return;
	}
	if (Introduction == EReceptionIntroduction::CleanRoom)
	{
		FBusinessPersistentRecord Motel;
		const bool bCleaning = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->FindBusiness(MotelId, Motel) &&
			Motel.Rooms.ContainsByPredicate([this](const FBusinessRoomPersistentRecord& Room)
			{
				return Room.RoomId == TutorialRoomId && Room.Status == EBusinessRoomStatus::CleaningInProgress;
			});
		const AActor* Marker = bCleaning ? RoomResetMarker.Get() : RoomCleaningMarker.Get();
		if (Marker && FVector::DistSquared(Position, Marker->GetActorLocation()) < FMath::Square(RoomInteractionDistance))
		{
			WorldPrompt = bCleaning ? TEXT("E  Finish room turnover") : TEXT("E  Begin room turnover");
		}
	}
}

bool AEvergreenReceptionGameMode::IsInDeskRange(const AEvergreenPlayerCharacter* Player) const
{
	return Player && DeskMarker.IsValid() && FVector::DistSquared(Player->GetActorLocation(), DeskMarker->GetActorLocation()) <=
		FMath::Square(DeskInteractionDistance);
}

bool AEvergreenReceptionGameMode::TryOpenDesk(AEvergreenPlayerCharacter* Player)
{
	APlayerController* Controller = Player ? Cast<APlayerController>(Player->GetController()) : nullptr;
	const UEvergreenCampaignSave* StorySave = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();
	if (!Controller || IsDeskOpen() || !StorySave || StorySave->ChapterOneStage < 2) return false;
	const bool bNearDesk = IsInDeskRange(Player) && Player->GetActorLocation().Y < -155.0f;
	const bool bNearSupplies = SupplyMarker.IsValid() &&
		FVector::DistSquared(Player->GetActorLocation(), SupplyMarker->GetActorLocation()) < FMath::Square(RoomInteractionDistance);
	if (!bNearDesk && !bNearSupplies) return false;
	if (bNearDesk && Introduction == EReceptionIntroduction::Computer)
	{
		SetIntroduction(EReceptionIntroduction::HireBellhop);
	}
	Desk = CreateWidget<UEvergreenReceptionWidget>(Controller, UEvergreenReceptionWidget::StaticClass());
	Desk->Configure(this, bNearDesk ? EReceptionWidgetPage::Desk : EReceptionWidgetPage::Supplies);
	Desk->AddToViewport(25);
	Desk->SetKeyboardFocus();
	FInputModeUIOnly Input;
	Input.SetWidgetToFocus(Desk->TakeWidget());
	Controller->SetInputMode(Input);
	Controller->SetShowMouseCursor(true);
	Player->ClearMovementInput();
	if (Hud) Hud->SetVisibility(ESlateVisibility::Collapsed);
	return true;
}

bool AEvergreenReceptionGameMode::TryNarrativeInteraction(AEvergreenPlayerCharacter* Player)
{
	if (!Player || !bEnteredReception || ChapterDialogue || IsDeskOpen()) return false;
 if(auto* Region=AEvergreenRegionManager::Find(GetWorld());Region && Region->TryInteract(Player))return true;
	const UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	const UEvergreenCampaignSave* Save = Business ? Business->GetCampaignState() : nullptr;
	if (!Save) return false;
 if(Introduction==EReceptionIntroduction::WalterFarewell && IsValid(WalterActor) && !WalterActor->IsHidden() && FVector::Dist2D(Player->GetActorLocation(),WalterActor->GetActorLocation())<240){WalterDialogueStep=30;OpenChapterDialogue();return true;}

	if ((Save->ChapterOneStage == 0 || Save->ChapterOneStage == 1) &&
		(Save->ChapterOneStage == 1 || bHasParkedAtMotel) && IsValid(WalterActor) && !WalterActor->IsHidden() &&
		FVector::DistSquared(Player->GetActorLocation(), WalterActor->GetActorLocation()) <= FMath::Square(250.0f))
	{
		WalterDialogueStep = Save->ChapterOneStage == 0 ? 0 : 5;
		OpenChapterDialogue();
		return true;
	}
	if (Save->bClaireCallCompleted && Save->ChapterOneStage == 3 && RecordMarker.IsValid() &&
		FVector::DistSquared(Player->GetActorLocation(), RecordMarker->GetActorLocation()) <= FMath::Square(145.0f))
	{
		DiscoverPreviousOwnerRecord();
		return true;
	}
	if (false && Save->bRoomSevenRequested && !Save->bRoomSevenDiscussedWithWalter && IsValid(WalterActor) && !WalterActor->IsHidden() &&
		FVector::DistSquared(Player->GetActorLocation(), WalterActor->GetActorLocation()) < FMath::Square(250.f))
	{
		WalterDialogueStep = 20;
		OpenChapterDialogue();
		return true;
	}
	if (Save->ChapterOneStage == 4 && IsValid(SophieActor) && !SophieActor->IsHidden() &&
		FVector::DistSquared(Player->GetActorLocation(), SophieActor->GetActorLocation()) <= FMath::Square(240.0f))
	{
		bShowingSophieChoice = true;
		OpenChapterDialogue(true);
		return true;
	}
	return false;
}

void AEvergreenReceptionGameMode::OpenChapterDialogue(bool bSophieChoice)
{
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (!Controller) return;
	bShowingSophieChoice = bSophieChoice;
	ChapterDialogue = CreateWidget<UEvergreenReceptionWidget>(Controller, UEvergreenReceptionWidget::StaticClass());
	if (!ChapterDialogue) return;
	ChapterDialogue->Configure(this, EReceptionWidgetPage::ChapterDialogue);
	ChapterDialogue->AddToViewport(35);
	ChapterDialogue->SetKeyboardFocus();
	FInputModeUIOnly Input;
	Input.SetWidgetToFocus(ChapterDialogue->TakeWidget());
	Controller->SetInputMode(Input);
	Controller->SetShowMouseCursor(true);
	if (APawn* Pawn = Controller->GetPawn())
	{
		if (AEvergreenPlayerCharacter* Player = Cast<AEvergreenPlayerCharacter>(Pawn)) Player->ClearMovementInput();
	}
	if (Hud) Hud->SetVisibility(ESlateVisibility::Collapsed);
 if(WalterActor){WalterActor->PauseRoute(true);WalterActor->SetAttentionTarget(Controller->GetPawn());}
	PlayCurrentNarrativeLine();
}

void AEvergreenReceptionGameMode::CloseChapterDialogue()
{
	if (!ChapterDialogue) return;
 if(WalterActor){WalterActor->PauseRoute(false);WalterActor->SetAttentionTarget(nullptr);}
	APlayerController* Controller = ChapterDialogue->GetOwningPlayer();
	ChapterDialogue->RemoveFromParent();
	ChapterDialogue = nullptr;
	bShowingSophieChoice = false;
	if (Controller)
	{
		if (APawn* Pawn = Controller->GetPawn()) Controller->SetViewTargetWithBlend(Pawn, 0.35f);
		Controller->SetInputMode(FInputModeGameOnly());
		Controller->SetShowMouseCursor(false);
	}
	if (ConversationCamera)
	{
		ConversationCamera->Destroy();
		ConversationCamera = nullptr;
	}
	if (Hud) Hud->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void AEvergreenReceptionGameMode::AdvanceChapterDialogue()
{
	if (!ChapterDialogue || bShowingSophieChoice) return;
 if(WalterDialogueStep>=30 && WalterDialogueStep<=37)
 {
  if(IsNarrativeSpeaking())return;
  if(WalterDialogueStep<37){++WalterDialogueStep;PlayCurrentNarrativeLine();ChapterDialogue->RefreshChapterDialogue();}
  else{auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=B->GetCampaignState();S->bFinalWalterConversationComplete=true;S->bWalterBoxConversationComplete=true;S->ChapterOneStage=4;S->WalterScheduleState=0;CloseChapterDialogue();SetIntroduction(EReceptionIntroduction::Complete);B->SaveCampaign();}

  return;
 }

	if (WalterDialogueStep >= 20 && WalterDialogueStep <= 23)
	{
		if (NarrativeVoiceAudio && NarrativeVoiceAudio->IsPlaying()) return;
		if (WalterDialogueStep == 23)
		{
			auto* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
			Business->GetCampaignState()->bRoomSevenDiscussedWithWalter = true;
			Business->SaveCampaign();
			CloseChapterDialogue();
		}
		else { ++WalterDialogueStep; PlayCurrentNarrativeLine(); ChapterDialogue->RefreshChapterDialogue(); }
		return;
	}
	if (WalterDialogueStep == -1 || WalterDialogueStep == -2)
	{
		WalterDialogueStep = 0;
		CloseChapterDialogue();
		return;
	}
	if (bShowingWalterResponseChoices)
	{
		return;
	}
	if (WalterDialogueStep >= 10 && WalterDialogueStep <= 13)
	{
		WalterDialogueStep = 3;
		PlayCurrentNarrativeLine();
		ChapterDialogue->RefreshChapterDialogue();
		return;
	}
	if (WalterDialogueStep == 2)
	{
		bShowingWalterResponseChoices = true;
		ChapterDialogue->RefreshChapterDialogue();
		return;
	}
	if (WalterDialogueStep < 4 || WalterDialogueStep == 5 || WalterDialogueStep == 6)
	{
		++WalterDialogueStep;
		PlayCurrentNarrativeLine();
		ChapterDialogue->RefreshChapterDialogue();
		return;
	}
	if (WalterDialogueStep == 4)
	{
		CompleteWalterHandover();
	}
	else if (WalterDialogueStep == 7)
	{
		if (UEvergreenCampaignSave* Save = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState())
		{
			Save->ChapterOneStage = 2;
			Save->bTutorialActive = true;
			GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
		}
		CloseChapterDialogue();
		SetIntroduction(EReceptionIntroduction::Welcome);
		WorldPrompt = TEXT("Chapter One — The Inheritance. Explore reception, then use the front desk computer.");
	}
}

void AEvergreenReceptionGameMode::SelectWalterResponse(int32 Choice)
{
	if (!ChapterDialogue || !bShowingWalterResponseChoices || Choice < 0 || Choice > 3) return;
	WalterDialogueChoice = Choice;
	bShowingWalterResponseChoices = false;
	WalterDialogueStep = 10 + Choice;
	if (UEvergreenCampaignSave* Save = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState())
	{
		Save->WalterPlayerResponse = Choice;
		GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
	}
	PlayCurrentNarrativeLine();
	ChapterDialogue->RefreshChapterDialogue();
}

void AEvergreenReceptionGameMode::CompleteWalterHandover()
{
	UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	UEvergreenCampaignSave* Save = Business ? Business->GetCampaignState() : nullptr;
	if (Save && !Save->bWalterHandoverComplete)
	{
		Save->bWalterHandoverComplete = true;
		Save->ChapterOneStage = 1;
		Business->SaveCampaign();
		if (AEvergreenPlayerCharacter* Player = Cast<AEvergreenPlayerCharacter>(UGameplayStatics::GetPlayerCharacter(this, 0)))
		{
			FVector HandoverPoint = Player->GetActorLocation() + Player->GetActorForwardVector() * 70.0f + FVector(0, 0, 62.0f);
			InheritedKeyring = GetWorld()->SpawnActor<AEvergreenMotelKeyring>(HandoverPoint, FRotator::ZeroRotator);
			if (InheritedKeyring) InheritedKeyring->GiveTo(Player->GetMesh());
		}
	}
	CloseChapterDialogue();
	if (WalterActor)
	{
		WalterActor->SetGuestName(FText::FromString(TEXT("Walter Bennett  ·  Motel maintenance")));
		TArray<FEvergreenGuestStop> Route;
		// The clear opening is centred at y=160; y=100 is the hinge/mullion.
		Route.Add({FVector(875, 160, 90), nullptr});
		Route.Add({FVector(820, 160, 90), ReceptionDoor.Get()});
		Route.Add({FVector(730, 160, 90), ReceptionDoor.Get()});
		Route.Add({FVector(680, 160, 90), nullptr});
		Route.Add({FVector(570, 100, 90), nullptr});
		Route.Add({FVector(455, -175, 90), nullptr});
		WalterActor->WalkRoute(MoveTemp(Route));
	}
	WorldPrompt = TEXT("Follow Walter through the reception entrance.");
	if (Hud) Hud->RefreshIntroduction(true);
}

void AEvergreenReceptionGameMode::DiscoverPreviousOwnerRecord()
{
	if (UEvergreenCampaignSave* Save = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState())
	{
		Save->bPreviousOwnerRecordFound = true;
 Save->DiscoveredDocuments={TEXT("MotelPhotograph"),TEXT("HandwrittenDates"),TEXT("UnfamiliarLedger"),TEXT("RoomSevenReference")};
		Save->bUnfinishedBusinessActive = true;
 Save->bTutorialActive=false;Save->bTutorialCompleted=true;
 GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->AccentClue();
		Save->ChapterOneStage = 4;
		GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
	}
	WalterDialogueStep = -2;
	OpenChapterDialogue();
	if (RecordMarker.IsValid())
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0);
		const FVector Target = RecordMarker->GetActorLocation() + FVector(0,0,10);
		ConversationCamera = GetWorld()->SpawnActor<ACameraActor>(Target + FVector(65,95,90),
			(FVector(-65,-95,-90)).Rotation());
		if (PC && ConversationCamera) PC->SetViewTargetWithBlend(ConversationCamera, .7f);
		GetWorldTimerManager().SetTimer(ArrivalConversationTimer, this,
			&AEvergreenReceptionGameMode::AdvanceChapterDialogue, 6.f, false);
	}
}

bool AEvergreenReceptionGameMode::ChooseSophieAccommodation(int32 Choice)
{
	if (!ChapterDialogue || !bShowingSophieChoice || Choice < 0 || Choice > 4) return false;
	UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	FGuid SophieReservation;
	FGuid SophieEmployee;
	if (!Business || !Business->CreateSophieStay(Choice, SophieReservation, SophieEmployee))
	{
		return false;
	}
	if (UEvergreenCampaignSave* Save = Business->GetCampaignState()) Save->ChapterOneStage = 5;
	if (SophieActor)
	{
		if (Choice == 3)
		{
			TArray<FEvergreenGuestStop> Route;
			Route.Add({FVector(590, 34, 90), nullptr});
			Route.Add({FVector(680, 160, 90), ReceptionDoor.Get()});
			Route.Add({FVector(840, 160, 90), nullptr});
			Route.Add({FVector(1240, 160, 90), nullptr});
	Route.Add({FVector(1240, -590, 90), nullptr});
	Route.Add({FVector(1650, -590, 90), nullptr});
			SophieActor->WalkRoute(MoveTemp(Route));
		}
		else
		{
			TArray<FEvergreenGuestStop> Route;
			Route.Add({FVector(590, 34, 90), nullptr});
			Route.Add({FVector(680, 160, 90), ReceptionDoor.Get()});
			Route.Add({FVector(840, 160, 90), nullptr});
			Route.Add({FVector(862, -200, 90), nullptr});
			Route.Add({FVector(862, -620, 90), nullptr});
			Route.Add({FVector(862, -2224, 90), nullptr});
			Route.Add({FVector(680, -2224, 90), FindDoorById(TEXT("Guest_room_104_door"))});
			SophieActor->WalkRoute(MoveTemp(Route));
		}
	}
	CloseChapterDialogue();
	BeginTutorialAfterSophie();
	return true;
}

void AEvergreenReceptionGameMode::BeginTutorialAfterSophie()
{
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=B->GetCampaignState();
 S->ChapterOneStage=5;S->bTutorialActive=false;S->bTutorialCompleted=true;SetIntroduction(EReceptionIntroduction::Complete);WorldPrompt=TEXT("The motel is yours to manage. Continue operations or explore at your own pace.");B->SaveCampaign();
}

FText AEvergreenReceptionGameMode::GetChapterTitle() const
{
	if (WalterDialogueStep == -1) return NSLOCTEXT("ChapterOne", "RoadTitle", "The road home");
	if (WalterDialogueStep == -2) return NSLOCTEXT("ChapterOne", "RecordTitle", "Unfinished Business");
	if (bShowingSophieChoice) return NSLOCTEXT("ChapterOne", "SophieTitle", "Sophie Reed");
	if (WalterDialogueStep ==33 || WalterDialogueStep==36 || WalterDialogueStep ==31 || WalterDialogueStep == 20 || WalterDialogueStep == 22 || WalterDialogueStep == 1 || WalterDialogueStep == 6 || (WalterDialogueStep >= 10 && WalterDialogueStep <= 13)) return NSLOCTEXT("ChapterOne", "ProtagonistTitle", "You");
	return NSLOCTEXT("ChapterOne", "WalterTitle", "Walter Bennett");
}

FText AEvergreenReceptionGameMode::GetChapterText() const
{
	if (WalterDialogueStep == -1)
	{
		return NSLOCTEXT("ChapterOne", "RoadRadio", "Morning light slips through the pines as you follow the old road back toward Evergreen. The local station reports that Vale Development will meet with county officials this week. They promise hundreds of jobs; callers wonder what the town will lose. An unopened envelope and a family photograph rest on the passenger seat. The weathered Desert Lantern sign appears through the trees.");
	}
	if (WalterDialogueStep == -2)
	{
		return NSLOCTEXT("ChapterOne", "LedgerClue", "An old photograph of the motel. A handwritten list of dates. An unfamiliar financial ledger. Room 7 appears again and again.\n\nRoom 7.\nThe dates don’t match.\nAsk Walter what he remembers.");
	}
	if (bShowingSophieChoice)
	{
		return NSLOCTEXT("ChapterOne", "SophieLine", "They told me I could stay until I got back on my feet. I didn't think I'd have to explain everything to someone new. I'm willing to work the desk and help with rooms if we can work something out.");
	}
	switch (WalterDialogueStep)
	{
	case 0: return NSLOCTEXT("ChapterOne", "WalterGreeting", "Well, I'll be damned. You look just like them, you know.");
	case 1: return NSLOCTEXT("ChapterOne", "PlayerFamilyQuestion", "Did you know my family?");
	case 2: return NSLOCTEXT("ChapterOne", "WalterHistory", "Everyone around here did. Some better than others. I'm Walter. Used to look after this place—repairs, plumbing, whatever needed doing. I wasn't sure you'd come. Figured you'd just sell it.");
	case 10: return NSLOCTEXT("ChapterOne", "PlayerResponseHome", "I wanted to see it for myself.");
	case 11: return NSLOCTEXT("ChapterOne", "PlayerResponseUndecided", "I haven't decided what I'm going to do with it.");
	case 12: return NSLOCTEXT("ChapterOne", "PlayerResponseSell", "Selling it might still be the plan.");
	case 13: return NSLOCTEXT("ChapterOne", "PlayerResponseFamily", "What can you tell me about my family?");
	case 3:
		switch (WalterDialogueChoice)
		{
		case 0: return NSLOCTEXT("ChapterOne", "WalterResponseHome", "I'm glad you did. This place deserves at least that much.");
		case 1: return NSLOCTEXT("ChapterOne", "WalterResponseUndecided", "Fair enough. You've got a lot to think about.");
		case 2: return NSLOCTEXT("ChapterOne", "WalterResponseSell", "Can't say I'd blame you. Just make sure you know what you're selling.");
		default: return NSLOCTEXT("ChapterOne", "WalterResponseFamily", "That's a conversation for another day, I reckon. There's quite a bit to tell.");
		}
	case 4: return NSLOCTEXT("ChapterOne", "WalterHandover", "Reception, the office, storage. These keys open what still works. It's not much, but it's yours now. Come on. I'll show you around before the first guests get here.");
	case 5: return NSLOCTEXT("ChapterOne", "WalterInside", "Most of the business runs through that old computer. Reservations, rooms, expenses. It's not pretty, but it works. There should be a couple of guests coming in today. The rooms are ready, so at least you've got one less thing to worry about. You'll want somebody to help with the luggage. Take a look at the computer. I'll be around if you need me.");
	case 6: return NSLOCTEXT("ChapterOne", "PlayerDifferentQuestion", "Walter? What was it like here before?");
	case 30: return FText::FromString(TEXT("Not a bad first day. Better than some of the ones we've had around here."));
case 31: return FText::FromString(TEXT("I'm starting to understand why they needed help running this place."));
case 32: return FText::FromString(TEXT("It's a lot for one person. Don't make the mistake of trying to do everything yourself."));
case 33: return FText::FromString(TEXT("Are you planning on sticking around?"));
case 34: return FText::FromString(TEXT("I'll be around. I've spent half my life working here. Hard habit to break."));
case 35: return FText::FromString(TEXT("Before I head out, there's someone you should meet. Sophie Reed. She's been staying here for a while."));
case 36: return FText::FromString(TEXT("One of the guests?"));
case 37: return FText::FromString(TEXT("Sort of. Your relative had an arrangement with her. I'll let her explain it herself."));
case 20: return FText::FromString(TEXT("Someone asked specifically for Room 7 earlier."));
	case 21: return FText::FromString(TEXT("Did they give you a name?"));
	case 22: return FText::FromString(TEXT("Why?"));
	case 23: return FText::FromString(TEXT("No reason. Just wondering if it was someone I knew."));
	case 7: return NSLOCTEXT("ChapterOne", "WalterDifferentReply", "Different. Very different.");
	default: return FText::GetEmpty();
	}
}

FText AEvergreenReceptionGameMode::GetChapterActionText() const
{
	if (WalterDialogueStep == -1) return NSLOCTEXT("ChapterOne", "PullIn", "Pull into the Desert Lantern");
	if (WalterDialogueStep == -2) return NSLOCTEXT("ChapterOne", "CloseLedger", "Close the ledger");
	if (WalterDialogueStep == 2) return NSLOCTEXT("ChapterOne", "HearResponses", "Choose a response");
	if (WalterDialogueStep == 4) return NSLOCTEXT("ChapterOne", "TakeKeys", "Accept the motel keys");
	if (WalterDialogueStep == 7) return NSLOCTEXT("ChapterOne", "BeginTutorial", "Begin the motel tutorial");
	return NSLOCTEXT("ChapterOne", "ContinueWalter", "Continue");
}

void AEvergreenReceptionGameMode::PlayCurrentNarrativeLine()
{
	FString Clip;
	FString Speaker = TEXT("Walter");
	if (WalterDialogueStep == -2) return; // The handwritten note is read silently.
	else if (bShowingSophieChoice) { Clip = TEXT("Sophie_introduction"); Speaker = TEXT("Sophie"); }
	else
	{
		switch (WalterDialogueStep)
		{
		case 30: Clip=TEXT("Walter_first_day");break;
case 31: Clip=TEXT("Ellie_understand_help");Speaker=TEXT("Protagonist");break;
case 32: Clip=TEXT("Walter_one_person");break;
case 33: Clip=TEXT("Ellie_sticking_around");Speaker=TEXT("Protagonist");break;
case 34: Clip=TEXT("Walter_habit");break;
case 35: Clip=TEXT("Walter_meet_sophie");break;
case 36: Clip=TEXT("Ellie_one_guest");Speaker=TEXT("Protagonist");break;
case 37: Clip=TEXT("Walter_arrangement");break;
case 20: Clip = TEXT("Ellie_room7_earlier"); Speaker = TEXT("Protagonist"); break;
		case 21: Clip = TEXT("Walter_name"); break;
		case 22: Clip = TEXT("Ellie_why"); Speaker = TEXT("Protagonist"); break;
		case 23: Clip = TEXT("Walter_wondering"); break;
		case 0: Clip = TEXT("Walter_greeting"); break;
		case 1: Clip = TEXT("Protagonist_family_question"); Speaker = TEXT("Protagonist"); break;
		case 2: Clip = TEXT("Walter_family_history"); break;
		case 3: Clip = FString::Printf(TEXT("Walter_response_%d"), FMath::Clamp(WalterDialogueChoice, 0, 3)); break;
		case 10: case 11: case 12: case 13:
			Clip = FString::Printf(TEXT("Protagonist_response_%d"), WalterDialogueStep - 10); Speaker = TEXT("Protagonist"); break;
		case 4: Clip = TEXT("Walter_handover"); break;
		case 5: Clip = TEXT("Walter_reception_intro"); break;
		case 6: Clip = TEXT("Protagonist_different_question"); Speaker = TEXT("Protagonist"); break;
		case 7: Clip = TEXT("Walter_different_reply"); break;
		default: break;
		}
	}
	if (Clip.IsEmpty()) return;
	SetConversationShot(Speaker == TEXT("Protagonist"));
	if (Speaker == TEXT("Protagonist"))
	{
		if (auto* Player = Cast<AEvergreenPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) Player->AnimateSpeech(Clip);
	}
	else if (WalterActor) WalterActor->AnimateSpeech(Clip);
	const FString AssetPath = FString::Printf(TEXT("/Game/Evergreen/Narrative/Audio/SW_%s.SW_%s"), *Clip, *Clip);
	if (NarrativeVoiceAudio) NarrativeVoiceAudio->Stop();
	if (USoundBase* Voice = LoadObject<USoundBase>(nullptr, *AssetPath))
	{
		NarrativeVoiceAudio = GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->Play(Clip,EMotelAudioChannel::Dialogue);
	}
}

void AEvergreenReceptionGameMode::AdvanceArrivalConversation()
{
	struct FLine { const TCHAR* Clip; const TCHAR* Text; bool bPlayer; float Pause; };
	static const FLine First[] = {
		{TEXT("Maya_new_owner"), TEXT("Maya: You're the new owner?"), false, .30f},
		{TEXT("Ellie_obvious"), TEXT("You: That obvious?"), true, .25f},
		{TEXT("Maya_stayed"), TEXT("Maya: I've stayed here a few times. Didn't expect to see someone different behind the counter."), false, .35f},
		{TEXT("Ellie_not_bad"), TEXT("You: Hopefully that's not a bad thing."), true, .25f},
		{TEXT("Maya_strange"), TEXT("Maya: No. Just strange, that's all."), false, 1.5f},
		{TEXT("Maya_open"), TEXT("Maya: Glad someone's keeping the place open."), false, .4f}
	};
 static const FLine Second[]={{TEXT("Adrian_arrival"),TEXT("Adrian: Hi. I have a reservation under Adrian Cole."),false,.4f}};

	const FLine* Lines = TutorialGuestNumber == 1 ? First : Second;
	const int32 Count = TutorialGuestNumber == 1 ? UE_ARRAY_COUNT(First) : UE_ARRAY_COUNT(Second);
	if (!TutorialGuest || ArrivalConversationLine >= Count)
	{
		bArrivalConversationActive = false;
		
		if (Hud) Hud->SetCinematicSubtitle(FText::GetEmpty());
		return;
	}
	const FLine& Line = Lines[ArrivalConversationLine++];
	const FString Path = FString::Printf(TEXT("/Game/Evergreen/Narrative/Audio/SW_%s.SW_%s"), Line.Clip, Line.Clip);
	USoundBase* Sound = LoadObject<USoundBase>(nullptr, *Path);
	if (Hud) Hud->SetCinematicSubtitle(FText::FromString(Line.Text));
	if (Line.bPlayer)
	{
		if (Sound) GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->Play(Line.Clip,EMotelAudioChannel::Dialogue,.85f);
		if (auto* Player = Cast<AEvergreenPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0))) Player->AnimateSpeech(Line.Clip);
	}
	else TutorialGuest->Speak(Line.Clip);
	if (AEvergreenPlayerCharacter* Player = Cast<AEvergreenPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		const FVector Direction = Player->GetActorLocation() - TutorialGuest->GetActorLocation();
		TutorialGuest->SetActorRotation(FRotator(0, Direction.Rotation().Yaw, 0));
	}
	GetWorldTimerManager().SetTimer(ArrivalConversationTimer, this,
		&AEvergreenReceptionGameMode::AdvanceArrivalConversation,
		(Sound ? Sound->GetDuration() : 3.f) + Line.Pause, false);
}

void AEvergreenReceptionGameMode::PlayGuestLine(const FString& ClipName, const FText& Subtitle)
{
	if (!TutorialGuest) return;
	UAudioComponent* Voice = TutorialGuest->Speak(TutorialGuestNumber==2 && ClipName.StartsWith(TEXT("Guest_"))?ClipName.Replace(TEXT("Guest_"),TEXT("Adrian_")):ClipName);
	if (!Voice) return;
	if (Hud) Hud->SetCinematicSubtitle(Subtitle);
	const float Duration = Voice->GetSound() ? Voice->GetSound()->GetDuration() : 4.0f;
	GetWorldTimerManager().SetTimer(GuestSpeechSubtitleTimer, [this]()
	{
		if (Hud) Hud->SetCinematicSubtitle(FText::GetEmpty());
	}, FMath::Max(1.0f, Duration), false);
}

void AEvergreenReceptionGameMode::SetConversationShot(bool bPlayerShot)
{
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	AEvergreenPlayerCharacter* Player = Cast<AEvergreenPlayerCharacter>(Controller ? Controller->GetPawn() : nullptr);
	AActor* Partner = bShowingSophieChoice ? SophieActor.Get() : WalterActor.Get();
	if (!Controller || !Player || !IsValid(Partner)) return;
	if (!ConversationCamera)
	{
		ConversationCamera = GetWorld()->SpawnActor<ACameraActor>();
	}
	if (!ConversationCamera) return;
	const FVector Walter = Partner->GetActorLocation();
	const FVector Protagonist = Player->GetActorLocation();
	const FVector Across = (Protagonist - Walter).GetSafeNormal2D();
	const FVector Target = bPlayerShot ? Protagonist + FVector(0, 0, 86) : Walter + FVector(0, 0, 100);
	const FVector Base = bPlayerShot ? Walter : Protagonist;
	const FVector Position = Base + (bPlayerShot ? Across : -Across) * 235.0f + FVector(0, 0, 108);
	ConversationCamera->SetActorLocationAndRotation(Position, (Target - Position).Rotation());
	Partner->SetActorRotation(FRotator(0, (Protagonist - Walter).Rotation().Yaw, 0));
	Controller->SetViewTargetWithBlend(ConversationCamera, 0.38f, EViewTargetBlendFunction::VTBlend_Cubic);
}

AActor* AEvergreenReceptionGameMode::FindActorByLabel(const FString& Label) const
{
	const FName RuntimeTag(*FString::Printf(TEXT("EvergreenActorLabel=%s"), *Label));
	for (TActorIterator<AActor> It(GetWorld()); It; ++It)
	{
		if (!IsValid(*It)) continue;
		if ((*It)->ActorHasTag(RuntimeTag)) return *It;
#if WITH_EDITOR
		if ((*It)->GetActorLabel() == Label) return *It;
#endif
	}
	return nullptr;
}

bool AEvergreenReceptionGameMode::TryServiceRoom(AEvergreenPlayerCharacter* Player)
{
 if(TryDeliverRequest(Player))return true;
 if(!Player || Introduction!=EReceptionIntroduction::CleanRoom || !bHasCleaningKit || bManualCleaningActive || IsDeskOpen() || !CartActor.IsValid() || CartActor->GetAttachParentActor()!=Player)return false;
 AActor* Door=FindDoorById(FString::Printf(TEXT("Guest_room_%s_door"),*RoomNumber(TutorialRoomId)));
 if(!Door || FVector::Dist2D(Player->GetActorLocation(),Door->GetActorLocation()+FVector(-86,51,90))>150 || FMath::Abs(Player->GetActorLocation().Z-Door->GetActorLocation().Z-90)>50)return false;
 auto* Business=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
 if(!Business->BeginManualTurnover(MotelId,TutorialRoomId))return false;
 bManualCleaningActive=true;ManualCleanReadyAt=GetWorld()->GetTimeSeconds()+4.5f;
 CartActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
 Player->SetCleaningAnimation(true);if(auto* PC=Cast<APlayerController>(Player->GetController()))PC->SetIgnoreMoveInput(true);
 WorldPrompt=TEXT("Cleaning room and replacing linen…");return true;
}

bool AEvergreenReceptionGameMode::CloseDesk()
{
	if (!IsDeskOpen()) return false;
	APlayerController* Controller = Desk->GetOwningPlayer();
	Desk->RemoveFromParent();
	Desk = nullptr;
	Controller->SetInputMode(FInputModeGameOnly());
	Controller->SetShowMouseCursor(false);
	if (Hud) Hud->SetVisibility(ESlateVisibility::HitTestInvisible);
	return true;
}

bool AEvergreenReceptionGameMode::IsDeskOpen() const
{
	return Desk && Desk->IsInViewport();
}

bool AEvergreenReceptionGameMode::WaitForGuest()
{
	if (Introduction != EReceptionIntroduction::Upcoming || TutorialGuest || !IsDeskOpen() || !TutorialReservationId.IsValid()) return false;
	UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	FReservationPersistentRecord Reservation;
	if (!Business->GetReservation(TutorialReservationId, Reservation) ||
		!Business->AdvanceCampaignTime(Reservation.ArrivalMinute - Business->GetCampaignState()->CurrentGameMinute))
	{
		return false;
	}
	SpawnArrival();
	CloseDesk();
	SetIntroduction(EReceptionIntroduction::GuestApproaching);
	return IsValid(TutorialGuestVehicle);
}

bool AEvergreenReceptionGameMode::BeginCheckIn()
{
 if(TutorialGuestNumber>2 && !GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState()->bClaireCallCompleted)return false;
	if (Introduction != EReceptionIntroduction::ReadyForCheckIn || bArrivalConversationActive || !IsDeskOpen() || !TutorialGuest || !TutorialGuest->HasReachedDestination())
		return false;
	SetIntroduction(EReceptionIntroduction::AssignRoom);
	RefreshOpenDesk();
	return true;
}

bool AEvergreenReceptionGameMode::AssignGuestRoom(FName RoomId)
{
	if (Introduction != EReceptionIntroduction::AssignRoom || !IsDeskOpen()) return false;
	UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	if (!Business->AssignDeskRoom(TutorialReservationId, RoomId)) return false;
	TutorialRoomId = RoomId;
 if(TutorialGuestNumber==1)FirstGuestRoomId=RoomId;else SecondGuestRoomId=RoomId;
	TutorialRoomDoor = FindDoorById(FString::Printf(TEXT("Guest_room_%s_door"), *RoomNumber(RoomId)));
	SetIntroduction(EReceptionIntroduction::ConfirmCheckIn);
	RefreshOpenDesk();
	return true;
}

bool AEvergreenReceptionGameMode::ConfirmGuestCheckIn()
{
 if(TutorialGuestNumber>2 && !GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState()->bClaireCallCompleted)return false;
	if (Introduction != EReceptionIntroduction::ConfirmCheckIn || !IsDeskOpen() || !BellhopActor || !FirstLuggage || !BellhopEmployeeId.IsValid() ||
		!GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->CheckInReservation(TutorialReservationId))
	{
		return false;
	}
 if(TutorialGuestNumber<=2){auto* S=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();S->IntroGuestCheckIns=FMath::Min(2,S->IntroGuestCheckIns+1);}
	SetIntroduction(EReceptionIntroduction::GuestGoingToRoom);
	PlayGuestLine(TEXT("Guest_checkin_thanks"), FText::FromString(TEXT("Guest: Thank you. It's been a long drive. I'll follow you over.")));
	bGuestReachedRoom = false;
	RouteGuestToRoom();
	if (BellhopActor && BellhopEmployeeId.IsValid() && FirstLuggage)
	{
		bLuggageDelivered = false;
		bTutorialGuestCheckedIn = true;
		if (auto* Bag = Cast<AEvergreenMotelLuggage>(FirstLuggage)) Bag->SetDestinationRoom(TutorialRoomId);
		if (BellhopTaskPhase == 4)
		{ BellhopTaskPhase = 2; RouteBellhopToRoom(); }
		else if (BellhopTaskPhase == 0) { BellhopTaskPhase = 1; RouteBellhopToVehicle(); }
		bBellhopRouteHandled = false;
		SetEmployeeTask(BellhopEmployeeId, FName(TEXT("collect_guest_luggage")));
	}
	CloseDesk();
	return true;
}

bool AEvergreenReceptionGameMode::AdvanceGuestStay()
{
	if (Introduction != EReceptionIntroduction::GuestStaying || !IsDeskOpen()) return false;
 if(TutorialGuestNumber==1 && !GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState()->bPersonalRequestCompleted){WorldPrompt=TEXT("Deliver the guest’s towels before advancing the stay.");return false;}
	UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	FReservationPersistentRecord Reservation;
	if (!Business->GetReservation(TutorialReservationId, Reservation) ||
		!Business->AdvanceCampaignTime(Reservation.DepartureMinute - Business->GetCampaignState()->CurrentGameMinute))
	{
		return false;
	}
	SetIntroduction(EReceptionIntroduction::GuestReturning);
	RouteGuestBackToReception();
	CloseDesk();
	return true;
}

bool AEvergreenReceptionGameMode::ProcessGuestCheckout()
{
	if (Introduction != EReceptionIntroduction::Checkout || !IsDeskOpen() ||
		!GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->CheckOutReservation(TutorialReservationId))
	{
		return false;
	}
 if(TutorialGuestNumber<=2){auto* S=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();S->IntroGuestCheckOuts=FMath::Min(2,S->IntroGuestCheckOuts+1);}
	bGuestDeparting = true;
	SetIntroduction(TutorialGuestNumber == 1 ? EReceptionIntroduction::Upcoming : TutorialGuestNumber==2?EReceptionIntroduction::GetCleaningKit:EReceptionIntroduction::Complete);
 if(TutorialGuestNumber>2 && HousekeeperActor && HousekeeperTaskPhase==0 && ServiceWorker!=HousekeeperActor)
 {auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();if(B->AssignEmployeeToRoom(HousekeeperEmployeeId,TutorialRoomId)){HousekeeperRoomId=TutorialRoomId;HousekeeperTaskPhase=1;RouteHousekeeperToStorage();}}
 if(TutorialGuestNumber==2){SecondGuestRoomId=TutorialRoomId;TutorialRoomId=FirstGuestRoomId;TutorialRoomDoor=FindDoorById(FString::Printf(TEXT("Guest_room_%s_door"),*RoomNumber(TutorialRoomId)));}
	PlayGuestLine(TEXT("Guest_departure"), FText::FromString(TEXT("Guest: Thank you for everything. Have a good day.")));
	RouteGuestOutside();
	RefreshOpenDesk();
	return true;
}

bool AEvergreenReceptionGameMode::HireBellhop(int32 Applicant)
{
 if(Applicant<0 || Applicant>1)return false;
	if (Introduction != EReceptionIntroduction::HireBellhop || !IsDeskOpen()) return false;
	UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	if (!Business || !Business->HireEmployee(MotelId, FName(TEXT("bellhop")),
		FText::FromString(Applicant==1?TEXT("Jordan Brooks"):TEXT("Elliot Ward")), Applicant==1?88.:80., BellhopEmployeeId))
	{
		return false;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	BellhopActor = GetWorld()->SpawnActor<AEvergreenMotelGuest>(FVector(1240, 440, 90), FRotator(0, 90, 0), SpawnParameters);
	if (!BellhopActor)
	{
		Business->SetEmployeeTaskState(BellhopEmployeeId, NAME_None);
		return false;
	}
	BellhopActor->SetGuestName(FText::FromString(Applicant==1?TEXT("Jordan Brooks  ·  Bellhop"):TEXT("Elliot Ward  ·  Bellhop")));
 for(auto& E:Business->GetCampaignState()->Employees)if(E.EmployeeId==BellhopEmployeeId){E.SkillLevel=Applicant==1?3:2;E.Personality=Applicant==1?TEXT("Quiet, methodical"):TEXT("Friendly, unhurried");E.AppearanceAsset=BellhopActor->GetCharacterVisualActor()->GetClass()->GetPathName();E.VoiceId=Applicant==1?TEXT("Jordan"):TEXT("Elliot");}
 BellhopActor->WaitForUnobservedEntry();
 BellhopActor->WalkRoute({{FVector(1240,160,90),nullptr},{FVector(840,160,90),nullptr},{FVector(680,160,90),ReceptionDoor.Get()},{FVector(590,34,90),nullptr},{FVector(590,-176,90),nullptr}});
	SetIntroduction(EReceptionIntroduction::Upcoming);
	const int64 Now = Business->GetCampaignState()->CurrentGameMinute;
	if (!Business->CreateDeskArrival(MotelId, TEXT("Maya Bennett"), Now + 15, Now + 24 * 60, TutorialReservationId))
	{
		RefreshOpenDesk();
		return false;
	}
	RefreshOpenDesk();
	return true;
}

bool AEvergreenReceptionGameMode::HireHousekeeper(int32 Applicant)
{
 if(Applicant<0 || Applicant>1)return false;
	if (Introduction != EReceptionIntroduction::HireHousekeeper || !IsDeskOpen()) return false;
	UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
	if (!Business || !Business->HireEmployee(MotelId, FName(TEXT("housekeeper")),
		FText::FromString(Applicant==1?TEXT("June Parker"):TEXT("Nora Ellis")), Applicant==1?104.:96., HousekeeperEmployeeId) ||
		!Business->AssignEmployeeToRoom(HousekeeperEmployeeId, TutorialRoomId))
	{
		return false;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	HousekeeperActor = GetWorld()->SpawnActor<AEvergreenMotelGuest>(FVector(1240, 440, 90), FRotator(0, 180, 0), SpawnParameters);
	if (!HousekeeperActor)
	{
		return false;
	}
	HousekeeperActor->SetGuestName(FText::FromString(Applicant==1?TEXT("June Parker  ·  Housekeeper"):TEXT("Nora Ellis  ·  Housekeeper")));
 for(auto& E:Business->GetCampaignState()->Employees)if(E.EmployeeId==HousekeeperEmployeeId){E.SkillLevel=Applicant==1?4:3;E.Personality=Applicant==1?TEXT("Reserved, experienced"):TEXT("Practical, attentive");E.AppearanceAsset=HousekeeperActor->GetCharacterVisualActor()->GetClass()->GetPathName();E.VoiceId=Applicant==1?TEXT("June"):TEXT("Nora");}
 HousekeeperActor->WaitForUnobservedEntry();
	HousekeeperRoomId=TutorialRoomId;HousekeeperTaskPhase = 6;
 bHousekeeperRouteHandled=false;SetIntroduction(EReceptionIntroduction::ReviewFinances);
 TArray<FEvergreenGuestStop> Pickup={{FVector(1240,160,90),nullptr}};Pickup.Append(BuildRoomRoute(FirstGuestRoomId,false,false));
 HousekeeperActor->WalkRoute(MoveTemp(Pickup));
	CloseDesk();
	return true;
}

bool AEvergreenReceptionGameMode::TakeCleaningKit()
{
	if ((Introduction != EReceptionIntroduction::GetCleaningKit && !GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState()->bTutorialCompleted) || HousekeeperTaskPhase>0 || ServiceRequestId.IsValid() || !IsDeskOpen() ||
		!GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->StockHousekeepingCart() ||
 !GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->TakeHousekeepingKit())
	{
		return false;
	}
	bHasCleaningKit = true;
 if(CartActor.IsValid())if(auto* Player=Cast<AEvergreenPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this,0)))
 {TArray<USceneComponent*> Parts;CartActor->GetComponents(Parts);for(auto* C:Parts)C->SetMobility(EComponentMobility::Movable);CartActor->SetActorEnableCollision(false);CartActor->AttachToActor(Player,FAttachmentTransformRules::KeepWorldTransform);CartActor->SetActorRelativeLocation(FVector(75,0,-88));CartActor->SetActorRelativeRotation(FRotator(0,90,0));Player->SetPushingCart(CartActor.Get());}
	CloseDesk();
	SetIntroduction(EReceptionIntroduction::CleanRoom);
	return true;
}

void AEvergreenReceptionGameMode::SpawnArrival()
{
	if (TutorialGuest) return;
	UClass* GuestCarClass = LoadClass<AEvergreenPocVehiclePawn>(nullptr,
		TEXT("/Game/CitySampleVehicles/vehicle03_Car/BP_vehicle03_Car.BP_vehicle03_Car_C"));
	if (!GuestCarClass)
	{
		UE_LOG(LogTemp, Error, TEXT("The imported guest vehicle Blueprint is missing; guest arrival cannot start."));
		return;
	}
	const FTransform Parking(FRotator(0, 180, 0), FVector(1650, -740, 0));
	TutorialGuestVehicle = GetWorld()->SpawnActorDeferred<AEvergreenPocVehiclePawn>(GuestCarClass,
		Parking, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!TutorialGuestVehicle) return;
	TutorialGuestVehicle->Tags.Add(TEXT("EvergreenVehicle=Guest"));
	TutorialGuestVehicle->Tags.Add(FName(*FString::Printf(TEXT("EvergreenGuestReservation=%s"), *TutorialReservationId.ToString())));
	TutorialGuestVehicle->FinishSpawning(Parking);
	TutorialGuestVehicle->SetCinematicRoadPose(FVector(1650, -740, 74), FVector(-1, 0, 0));
	bCustomerCarArriving = true;
	CustomerArrivalSeconds = CustomerWheelTravel = 0;
	LastCustomerCarPosition = FVector(2450, 400, 74);
	TutorialGuestVehicle->SetCinematicRoadPose(LastCustomerCarPosition, FVector(0, -1, 0));
 TutorialGuestVehicle->SetSeatedDriverVisible(true,TutorialGuestNumber!=2?EvergreenMotelSample::LoadHannah():EvergreenMotelSample::LoadEllie());
}

void AEvergreenReceptionGameMode::ReleaseParkedCustomer()
{
	if (!TutorialGuestVehicle || TutorialGuest) return;
	TutorialGuestVehicle->SetSeatedDriverVisible(false);
 const FVector Spawn(1650, -590, 90);
	TutorialGuest = GetWorld()->SpawnActor<AEvergreenMotelGuest>(Spawn, FRotator(0, 180, 0));
	if (!TutorialGuest) { TutorialGuestVehicle->Destroy(); TutorialGuestVehicle = nullptr; return; }
	FReservationPersistentRecord Reservation;
	const FString Name = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetReservation(
		TutorialReservationId, Reservation) ? Reservation.GuestName : TEXT("Maya Bennett");
	TutorialGuest->SetGuestName(FText::FromString(Name));
	if (!TutorialGuest->GetCharacterVisualActor())
	{
		UE_LOG(LogTemp, Error, TEXT("The first customer's assembled Hannah visual is missing; no substitute is spawned."));
		TutorialGuest->Destroy(); TutorialGuest = nullptr;
		TutorialGuestVehicle->Destroy(); TutorialGuestVehicle = nullptr;
		return;
	}
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	FirstLuggage = GetWorld()->SpawnActor<AEvergreenMotelLuggage>(FVector(1915, -810, 65), FRotator(0, 15, 0), SpawnParameters);
	if (!FirstLuggage)
	{
		UE_LOG(LogTemp, Error, TEXT("The guest's physical luggage failed to spawn."));
		TutorialGuest->Destroy(); TutorialGuest = nullptr;
		TutorialGuestVehicle->Destroy(); TutorialGuestVehicle = nullptr;
		return;
	}
	GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->RefreshGuestVehiclePresentation();
	UE_LOG(LogTemp, Display, TEXT("Guest arrival: %s, vehicle=%s, luggage=%s at %s"), *Name,
		*GetNameSafe(TutorialGuestVehicle), *GetNameSafe(FirstLuggage), *FirstLuggage->GetActorLocation().ToCompactString());
	if (AEvergreenMotelLuggage* Luggage = Cast<AEvergreenMotelLuggage>(FirstLuggage))
		Luggage->AssignToVehicle(TutorialGuestVehicle, TutorialReservationId, Name);
	auto* Ops=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
 if(Ops->AddGuestRequest(TutorialReservationId,TEXT("luggage"),1))for(auto& Q:Ops->GetCampaignState()->GuestRequests)if(Q.ReservationId==TutorialReservationId && Q.Service==TEXT("luggage")){Q.EmployeeId=BellhopEmployeeId;Q.State=EMotelRequestState::Assigned;}
 RouteGuestToQueue();
	if (BellhopActor && BellhopEmployeeId.IsValid())
	{
		BellhopTaskPhase = 1;
		SetEmployeeTask(BellhopEmployeeId, TEXT("collect_guest_luggage"));
		RouteBellhopToVehicle();
	}
}

void AEvergreenReceptionGameMode::RouteBellhopToVehicle()
{
	if (!BellhopActor || !FirstLuggage || !TutorialGuestVehicle) return;
	TArray<FEvergreenGuestStop> Route;
	if(BellhopActor->GetActorLocation().X<780){
 Route.Add({FVector(590,34,90),nullptr});Route.Add({FVector(680,160,90),ReceptionDoor.Get()});Route.Add({FVector(840,160,90),nullptr});}
 Route.Add({FVector(1240,160,90),nullptr});
	Route.Add({FVector(1240, -590, 90), nullptr});
	Route.Add({FVector(1915, -590, 90), nullptr});
	Route.Add({FVector(FirstLuggage->GetActorLocation().X, FirstLuggage->GetActorLocation().Y + 80, 90), nullptr});
	bBellhopRouteHandled = false;
	BellhopActor->WalkRoute(MoveTemp(Route));
}

void AEvergreenReceptionGameMode::RouteBellhopToRoom()
{
	if (!BellhopActor) return;
	TutorialRoomDoor = FindDoorById(FString::Printf(TEXT("Guest_room_%s_door"), *RoomNumber(TutorialRoomId)));
	TArray<FEvergreenGuestStop> Route;
	const bool bInLobby = BellhopActor->GetActorLocation().X < 780;
	if (!bInLobby)
	{
		Route.Add({FVector(1915, -590, 90), nullptr});
		Route.Add({FVector(1240, -590, 90), nullptr});
		Route.Add({FVector(1240, 160, 90), nullptr});
	}
	Route.Append(BuildRoomRoute(TutorialRoomId, false, bInLobby));
	if (TutorialRoomDoor.IsValid())
	{
		const FVector Door = TutorialRoomDoor->GetActorLocation();
		Route.Add({FVector(650, Door.Y + 51, Door.Z + 90), nullptr});
	}
	bBellhopRouteHandled = false;
	BellhopActor->WalkRoute(MoveTemp(Route));
}

void AEvergreenReceptionGameMode::RouteHousekeeperToStorage()
{
	if (!HousekeeperActor) return;
	AActor* OfficeDoor = FindDoorById(TEXT("Employee_office_door"));
	TArray<FEvergreenGuestStop> Route;
 if(HousekeeperActor->GetActorLocation().Y<-700)
 {Route.Append(BuildRoomRoute(HousekeeperTaskPhase==1?FirstGuestRoomId:HousekeeperRoomId,true,false));}
 else if(HousekeeperActor->GetActorLocation().X>780){Route.Add({FVector(1240,160,90),nullptr});Route.Add({FVector(840,160,90),nullptr});Route.Add({FVector(680,160,90),ReceptionDoor.Get()});}
	Route.Add({FVector(590, 34, 90), nullptr});
	Route.Add({FVector(550, -210, 90), nullptr});
	Route.Add({FVector(550, -361, 90), OfficeDoor});
 Route.Add({FVector(550,-420,90),nullptr});
	Route.Add({FVector(624, -420, 90), nullptr});
	bHousekeeperRouteHandled = false;
	HousekeeperActor->WalkRoute(MoveTemp(Route));
}

void AEvergreenReceptionGameMode::RouteHousekeeperToRoom()
{
 if(!HousekeeperActor)return;
 AActor* HousekeeperDoor=FindDoorById(FString::Printf(TEXT("Guest_room_%s_door"),*RoomNumber(HousekeeperRoomId)));
 TArray<FEvergreenGuestStop> Route={{FVector(550,-420,90),nullptr},{FVector(550,-361,90),FindDoorById(TEXT("Employee_office_door"))}};
 Route.Append(BuildRoomRoute(HousekeeperRoomId,false,true));
 if(IsValid(HousekeeperDoor)){const FVector D=HousekeeperDoor->GetActorLocation();Route.Add({FVector(650,D.Y+102,D.Z+90),nullptr});}
 bHousekeeperRouteHandled=false;HousekeeperActor->WalkRoute(MoveTemp(Route));
}

void AEvergreenReceptionGameMode::SetEmployeeTask(const FGuid& EmployeeId, FName TaskId)
{
	if (EmployeeId.IsValid())
	{
		GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SetEmployeeTaskState(
			EmployeeId, TaskId, TaskId.IsNone() ? NAME_None : EmployeeId==HousekeeperEmployeeId?HousekeeperRoomId:TutorialRoomId);
	}
}

void AEvergreenReceptionGameMode::AdvanceEmployeeTasks()
{
	if (BellhopActor && BellhopTaskPhase > 0 && BellhopActor->HasReachedDestination() && !bBellhopRouteHandled)
	{
		bBellhopRouteHandled = true;
		if (BellhopTaskPhase == 1)
		{
			if (AEvergreenMotelLuggage* Luggage = Cast<AEvergreenMotelLuggage>(FirstLuggage))
			{
				if (!Luggage->AttachToBellhop(BellhopActor->GetMesh()))
				{ bBellhopRouteHandled = false; RouteBellhopToVehicle(); return; }
			}
			BellhopActor->SetCarryingLuggage(true);
 for(auto& Q:GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState()->GuestRequests)if(Q.ReservationId==TutorialReservationId && Q.Service==TEXT("luggage"))Q.bSuppliesCollected=true;
			SetEmployeeTask(BellhopEmployeeId, FName(TEXT("carrying_guest_luggage")));
			if (bTutorialGuestCheckedIn)
			{
				BellhopTaskPhase = 2;
				RouteBellhopToRoom();
			}
			else
			{
				BellhopTaskPhase = 4;
				TArray<FEvergreenGuestStop> Lobby;
				Lobby.Add({FVector(1915, -590, 90), nullptr});
				Lobby.Add({FVector(1240, -590, 90), nullptr});
				Lobby.Add({FVector(1240, 160, 90), nullptr});
				Lobby.Add({FVector(680, 160, 90), ReceptionDoor.Get()});
				Lobby.Add({FVector(590, 34, 90), nullptr});
				Lobby.Add({FVector(590, -150, 90), nullptr});
				BellhopActor->WalkRoute(MoveTemp(Lobby));
				bBellhopRouteHandled = false;
			}
		}
		else if (BellhopTaskPhase == 2)
		{
			if (AEvergreenMotelLuggage* Luggage = Cast<AEvergreenMotelLuggage>(FirstLuggage))
			{
				FVector RoomLocation(580, -997, 0);
				if (const FBusinessPersistentRecord* Dummy = nullptr) { static_cast<void>(Dummy); }
				FBusinessPersistentRecord Motel;
				if (GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->FindBusiness(MotelId, Motel))
				{
					const int32 Index = Motel.Rooms.IndexOfByPredicate([this](const FBusinessRoomPersistentRecord& Room)
						{ return Room.RoomId == TutorialRoomId; });
					if (Index >= 0) RoomLocation.Y = -997.0 - 466.0 * Index;
				}
				if (TutorialRoomDoor.IsValid()) { const FVector D = TutorialRoomDoor->GetActorLocation(); RoomLocation = FVector(630, D.Y + 51, D.Z); }
				if (Luggage->GetReservationId() != TutorialReservationId || Luggage->GetRoomId() != TutorialRoomId ||
					!Luggage->LeaveInRoom(RoomLocation, FRotator(0, 90, 0)))
				{ bBellhopRouteHandled = false; return; }
			}
			BellhopActor->SetCarryingLuggage(false);
			bLuggageDelivered = true;
 auto* Ops=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
 for(auto& Q:Ops->GetCampaignState()->GuestRequests)if(Q.ReservationId==TutorialReservationId && Q.Service==TEXT("luggage")){Q.RoomId=TutorialRoomId;Ops->CompleteGuestRequest(Q.Id,BellhopEmployeeId);break;}
			if (Introduction == EReceptionIntroduction::GuestGoingToRoom && bGuestReachedRoom)
				SetIntroduction(EReceptionIntroduction::GuestStaying);
 CreateStayRequest();
			BellhopTaskPhase = 3;
			SetEmployeeTask(BellhopEmployeeId, FName(TEXT("returning_to_reception")));
			TArray<FEvergreenGuestStop> Route = BuildRoomRoute(TutorialRoomId, true, false);
			Route.Add({FVector(570, -150, 90), nullptr});
			BellhopActor->WalkRoute(MoveTemp(Route));
			bBellhopRouteHandled = false;
		}
		else if (BellhopTaskPhase == 4)
		{
			if (bTutorialGuestCheckedIn)
			{ BellhopTaskPhase = 2; RouteBellhopToRoom(); }
			else bBellhopRouteHandled = false;
		}
		else
		{
			BellhopTaskPhase = 0;
			SetEmployeeTask(BellhopEmployeeId, NAME_None);
		}
	}

	if (!HousekeeperActor || HousekeeperTaskPhase <= 0 || !HousekeeperActor->HasReachedDestination()) return;
	if(HousekeeperTaskPhase==6 && !bHousekeeperRouteHandled)
 {
  if(!CartActor.IsValid() || FVector::Dist2D(HousekeeperActor->GetActorLocation(),CartActor->GetActorLocation())>170)return;
  HousekeeperActor->AttachEquipment(CartActor.Get());HousekeeperTaskPhase=1;RouteHousekeeperToStorage();return;
 }
 if (HousekeeperTaskPhase == 1 && !bHousekeeperRouteHandled)
	{
		bHousekeeperRouteHandled = true;
		if (!CartActor.IsValid()) CartActor = FindActorByLabel(TEXT("Cart loaded with towels and cleaning kit"));
		if (CartActor.IsValid()) HousekeeperActor->AttachEquipment(CartActor.Get());
		SetEmployeeTask(HousekeeperEmployeeId, FName(TEXT("retrieving_cart_and_supplies")));
		HousekeeperTaskPhase = 2;
		RouteHousekeeperToRoom();
		return;
	}
	if (HousekeeperTaskPhase == 2 && !bHousekeeperRouteHandled)
	{
		bHousekeeperRouteHandled = true;
		if (CartActor.IsValid())
		{
			CartActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			
		}
		SetEmployeeTask(HousekeeperEmployeeId, FName(TEXT("cleaning_and_replacing_linen")));
		HousekeeperActor->SetCleaning(true);
		HousekeeperTaskPhase = 3;
		EmployeeActionReadyAt = GetWorld()->GetTimeSeconds() + 4.0;
		return;
	}
	if (HousekeeperTaskPhase == 3 && GetWorld()->GetTimeSeconds() >= EmployeeActionReadyAt)
	{
		if (UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>())
		{
			Business->CompleteEmployeeTask(HousekeeperEmployeeId);
			FBusinessPersistentRecord Property;
			if (!Business->FindBusiness(MotelId, Property) || !Property.Rooms.ContainsByPredicate([this](const FBusinessRoomPersistentRecord& Room)
				{ return Room.RoomId == HousekeeperRoomId && Room.Status == EBusinessRoomStatus::Ready && Room.bReadyForGuest; })) return;
		}
		HousekeeperActor->SetCleaning(false);
		SetEmployeeTask(HousekeeperEmployeeId, FName(TEXT("returning_cart_to_storage")));
		HousekeeperTaskPhase = 4;
		bHousekeeperRouteHandled = false;
		TArray<FEvergreenGuestStop> Pickup;
		AActor* CleanedDoor=FindDoorById(FString::Printf(TEXT("Guest_room_%s_door"),*RoomNumber(HousekeeperRoomId)));
  const float DoorY=CleanedDoor?CleanedDoor->GetActorLocation().Y+51:-826;
		Pickup.Add({CartActor.IsValid()?CartActor->GetActorLocation()+FVector(70,0,88):FVector(680,DoorY,90),nullptr});
		HousekeeperActor->WalkRoute(MoveTemp(Pickup));
		return;
	}
	if (HousekeeperTaskPhase == 4 && !bHousekeeperRouteHandled)
	{
		bHousekeeperRouteHandled = true;
 if(!GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->StockHousekeepingCart()){bHousekeeperRouteHandled=false;return;}
		if (CartActor.IsValid()) HousekeeperActor->AttachEquipment(CartActor.Get());
		HousekeeperTaskPhase = 5;
		RouteHousekeeperToStorage();
		return;
	}
	if (HousekeeperTaskPhase == 5 && !bHousekeeperRouteHandled)
	{
		bHousekeeperRouteHandled = true;
		if (CartActor.IsValid())
		{
			CartActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			
		}
		FBusinessPersistentRecord Property;
		UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
		if (Business->FindBusiness(MotelId, Property))
		{
			const FBusinessRoomPersistentRecord* NextRoom = Property.Rooms.FindByPredicate([](const FBusinessRoomPersistentRecord& Room)
				{ return Room.Status == EBusinessRoomStatus::NeedsCleaning; });
			if (NextRoom && Business->AssignEmployeeToRoom(HousekeeperEmployeeId, NextRoom->RoomId))
			{
				HousekeeperRoomId = NextRoom->RoomId;
				HousekeeperTaskPhase = 1;
				RouteHousekeeperToStorage();
				return;
			}
		}
		SetEmployeeTask(HousekeeperEmployeeId, NAME_None);
		HousekeeperTaskPhase = 0;
		if (UEvergreenCampaignSave* Save = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState())
		{
			if(!Save->bTutorialCompleted)Save->bTutorialActive=true;
			GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
		}
		if(Introduction==EReceptionIntroduction::AutomatedCleaning)SetIntroduction(EReceptionIntroduction::ReviewFinances);
 if(Hud)Hud->RefreshIntroduction(true);
	}
	if (Introduction == EReceptionIntroduction::GuestGoingToRoom && bGuestReachedRoom && bLuggageDelivered)
	{
		SetIntroduction(EReceptionIntroduction::GuestStaying);
 CreateStayRequest();
	}
}

void AEvergreenReceptionGameMode::RouteGuestToQueue()
{
	if (!TutorialGuest) return;
	TArray<FEvergreenGuestStop> Route;
	Route.Add({FVector(1240, -590, 90), nullptr});
	Route.Add({FVector(1240, 160, 90), nullptr});
	Route.Add({FVector(840, 160, 90), nullptr});
	Route.Add({FVector(680, 160, 90), ReceptionDoor.Get()});
	Route.Add({FVector(590, 34, 90), nullptr});
	Route.Add({FVector(520, 14, 90), nullptr});
	bGuestRouteHandled = false;
	TutorialGuest->WalkRoute(MoveTemp(Route));
}

TArray<FEvergreenGuestStop> AEvergreenReceptionGameMode::BuildRoomRoute(FName RoomId, bool bReturnToLobby, bool bFromQueue) const
{
	AActor* Door = FindDoorById(FString::Printf(TEXT("Guest_room_%s_door"), *RoomNumber(RoomId)));
	if (!Door) return {};
	const FVector Hinge = Door->GetActorLocation();
	const float Floor = Hinge.Z + 90;
	const float Y = Hinge.Y + 51;
	TArray<FEvergreenGuestStop> Route;
	if (!bReturnToLobby)
	{
		if (bFromQueue)
		{
			Route.Add({FVector(590, 34, 90), nullptr});
			Route.Add({FVector(680, 160, 90), ReceptionDoor.Get()});
		}
		Route.Add({FVector(862, 160, 90), nullptr});
		Route.Add({FVector(862, -190, 90), nullptr});
		if (Floor > 200)
		{
			Route.Add({FVector(1062, -190, 90), nullptr});
			Route.Add({FVector(1062, -728, Floor), nullptr});
			Route.Add({FVector(862, -728, Floor), nullptr});
		}
		Route.Add({FVector(862, Y, Floor), nullptr});
		Route.Add({FVector(680, Y, Floor), Door});
	}
	else
	{
		Route.Add({FVector(680, Y, Floor), Door});
		Route.Add({FVector(862, Y, Floor), nullptr});
		if (Floor > 200)
		{
			Route.Add({FVector(862, -728, Floor), nullptr});
			Route.Add({FVector(1062, -728, Floor), nullptr});
			Route.Add({FVector(1062, -190, 90), nullptr});
		}
		Route.Add({FVector(862, -190, 90), nullptr});
		Route.Add({FVector(862, 160, 90), nullptr});
		Route.Add({FVector(680, 160, 90), ReceptionDoor.Get()});
		Route.Add({FVector(590, 34, 90), nullptr});
		Route.Add({FVector(520, 14, 90), nullptr});
	}
	return Route;
}

void AEvergreenReceptionGameMode::RouteGuestToRoom()
{
	if (!TutorialGuest) return;
	bGuestRouteHandled = false;
	TutorialGuest->WalkRoute(BuildRoomRoute(TutorialRoomId, false, true));
}

void AEvergreenReceptionGameMode::RouteGuestBackToReception()
{
	if (!TutorialGuest) return;
	bGuestRouteHandled = false;
	TutorialGuest->WalkRoute(BuildRoomRoute(TutorialRoomId, true, false));
}

void AEvergreenReceptionGameMode::RouteGuestOutside()
{
	if (!TutorialGuest) return;
	TArray<FEvergreenGuestStop> Route;
	Route.Add({FVector(590, 34, 90), nullptr});
	Route.Add({FVector(680, 160, 90), ReceptionDoor.Get()});
	Route.Add({FVector(840, 160, 90), nullptr});
	Route.Add({FVector(1240, 160, 90), nullptr});
	Route.Add({FVector(1240, -590, 90), nullptr});
	Route.Add({FVector(1650, -590, 90), nullptr});
	bGuestRouteHandled = false;
	TutorialGuest->WalkRoute(MoveTemp(Route));
}

void AEvergreenReceptionGameMode::OnGuestReachedRouteEnd()
{
	if (bGuestDeparting)
	{
bGuestDeparting=false;bCustomerCarDeparting=true;CustomerArrivalSeconds=0;CustomerWheelTravel=0;
 if(TutorialGuest)TutorialGuest->SetNarrativeActive(false);
 if(TutorialGuestVehicle){LastCustomerCarPosition=TutorialGuestVehicle->GetActorLocation();TutorialGuestVehicle->SetSeatedDriverVisible(true,TutorialGuestNumber!=2?EvergreenMotelSample::LoadHannah():EvergreenMotelSample::LoadEllie());}

		return;
	}
	switch (Introduction)
	{
	case EReceptionIntroduction::GuestApproaching:
		SetIntroduction(EReceptionIntroduction::ReadyForCheckIn);
		if(TutorialGuestNumber<=2){ArrivalConversationLine=0;bArrivalConversationActive=true;AdvanceArrivalConversation();}
		break;
	case EReceptionIntroduction::GuestGoingToRoom:
		bGuestReachedRoom = true;
		if (bLuggageDelivered) SetIntroduction(EReceptionIntroduction::GuestStaying);
 CreateStayRequest();
		break;
	case EReceptionIntroduction::GuestReturning:
		SetIntroduction(EReceptionIntroduction::Checkout);
		PlayGuestLine(TEXT("Guest_checkout_request"), FText::FromString(TEXT("Guest: Good morning. I'm ready to check out, please.")));
		break;
	case EReceptionIntroduction::GetCleaningKit:
		TutorialGuest->Destroy();
		TutorialGuest = nullptr;
		if (TutorialGuestVehicle) { TutorialGuestVehicle->Destroy(); TutorialGuestVehicle = nullptr; }
		if (FirstLuggage) { FirstLuggage->Destroy(); FirstLuggage = nullptr; }
		break;
	default:
		break;
	}
}

void AEvergreenReceptionGameMode::RefreshOpenDesk()
{
	if (Desk) Desk->RefreshDesk();
}

AActor* AEvergreenReceptionGameMode::FindDoorById(const FString& Id) const
{
	return FindTaggedActor(this, FString(TEXT("EvergreenDoorId=")) + Id);
}

void AEvergreenReceptionGameMode::SetWorldPrompt(const FString& Prompt)
{
	WorldPrompt = Prompt;
}

void AEvergreenReceptionGameMode::SetIntroduction(EReceptionIntroduction NewStage)
{
	if (Introduction == NewStage) return;
	Introduction = NewStage;
	GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState()->TutorialStage = static_cast<int32>(NewStage);
	if (Hud) Hud->RefreshIntroduction(true);
	RefreshOpenDesk();
	UE_LOG(LogTemp, Display, TEXT("Motel operations tutorial: %s"), *UEnum::GetValueAsString(NewStage));
 if(!bRestoringCheckpoint)GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
}

FText AEvergreenReceptionGameMode::GetObjectiveTitle() const
{
 return FText::FromString(FEvergreenStoryRules::Title(FEvergreenStoryRules::Mission(GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState())));
}

FText AEvergreenReceptionGameMode::GetInstructions() const
{
 auto* Ops=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();
 if(Ops->bTutorialCompleted)return FText::FromString(FEvergreenStoryRules::Objective(Ops));
 if(Introduction==EReceptionIntroduction::GuestStaying && TutorialGuestNumber==1 && !Ops->bPersonalRequestCompleted)return FText::FromString(TEXT("Maya requested two extra towels. Read the request on the computer, collect them from storage beside reception, then press E at her room to deliver."));
 if(Introduction==EReceptionIntroduction::ReviewFinances)return FText::FromString(TEXT("Open the reception computer and review revenue, wages, supplies, occupancy and net profit."));
 if(Introduction==EReceptionIntroduction::WalterFarewell)return FText::FromString(TEXT("Walter has something to tell you before leaving. Speak with him at reception."));
 if(Introduction==EReceptionIntroduction::HireHousekeeper)return FText::FromString(TEXT("Your first room is ready. Choose a housekeeper at the reception computer and observe the second room turnover."));
 if(Introduction==EReceptionIntroduction::AutomatedCleaning)return FText::FromString(TEXT("The housekeeper will collect the cart, restock it, clean the second room and return the cart to storage."));
 if(Ops->ChapterOneStage==4 && !Ops->bSophieAccommodationChoiceMade)return FText::FromString(TEXT("Walter introduced Sophie. Speak with her outside Room 104. Housekeeping continues in the background."));
 if(Ops->bTutorialCompleted)return FText::FromString(TEXT("Manage reservations, guest services and supplies, or explore the region at your own pace."));

	if (bWaitingForMotelParking)
	{
		return OpeningSequencePlayer && OpeningSequencePlayer->IsPlaying()
			? NSLOCTEXT("ChapterOne", "DriveToMotelCinematicInstructions", "The radio fades as the motel comes into view. Press Esc to skip the cinematic.")
			: NSLOCTEXT("ChapterOne", "DriveToMotelInstructions", "Follow the motel waypoint, park in the marked area, then press E to step out.");
	}
	if (UEvergreenCampaignSave* Save = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState())
	{
		if (Save->bUnfinishedBusinessActive) return FText::FromString(TEXT("Room 7. The dates don’t match. Ask Walter what he remembers. The motel is yours to manage: drive, explore, hire staff or pursue the clue at your own pace."));
		if (Save->ChapterOneStage == 0 && bHasParkedAtMotel) return NSLOCTEXT("ChapterOne", "MeetWalterInstructions", "Walk over to the man waiting beside the reception entrance and press E.");
		if (Save->ChapterOneStage == 1) return NSLOCTEXT("ChapterOne", "FollowWalterInstructions", "Walter has the keys. Follow him through the reception door.");
	}
	if (Introduction == EReceptionIntroduction::CleanRoom)
	{
		const UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
		FBusinessPersistentRecord Motel;
		const bool bCleaning = Business->FindBusiness(MotelId, Motel) && Motel.Rooms.ContainsByPredicate(
			[this](const FBusinessRoomPersistentRecord& Room)
			{ return Room.RoomId == TutorialRoomId && Room.Status == EBusinessRoomStatus::CleaningInProgress; });
		return FText::Format(NSLOCTEXT("Reception", "TurnoverStep", "Room {0}: {1}"),
			FText::FromString(RoomNumber(TutorialRoomId)), bCleaning
				? NSLOCTEXT("Reception", "FinishTurnover", "Finish cleaning the room and replacing linen.")
				: NSLOCTEXT("Reception", "StartTurnover", "Bring the stocked cart into the vacated room and press E once to clean it."));
	}
	if (Introduction == EReceptionIntroduction::Complete)
	{
		return FText::Format(CompleteInstructions, FText::FromString(RoomNumber(TutorialRoomId)));
	}
	switch (Introduction)
	{
	case EReceptionIntroduction::Computer: return ComputerInstructions;
	case EReceptionIntroduction::Upcoming: return UpcomingInstructions;
	case EReceptionIntroduction::GuestApproaching: return ArrivingInstructions;
	case EReceptionIntroduction::ReadyForCheckIn: return NSLOCTEXT("Reception", "GuestReady", "Maya is at reception. Return to the computer and begin check-in.");
	case EReceptionIntroduction::AssignRoom: return NSLOCTEXT("Reception", "AssignRoom", "Choose one of the motel's available rooms for Maya.");
	case EReceptionIntroduction::ConfirmCheckIn: return NSLOCTEXT("Reception", "ConfirmCheckIn", "Confirm check-in. Maya will walk to her assigned room.");
	case EReceptionIntroduction::GuestGoingToRoom: return NSLOCTEXT("Reception", "GuestGoing", "Maya is walking to her room. Follow her or review the motel.");
	case EReceptionIntroduction::GuestStaying: return StayInstructions;
	case EReceptionIntroduction::GuestReturning: return NSLOCTEXT("Reception", "GuestReturning", "Maya is returning to reception for checkout.");
	case EReceptionIntroduction::Checkout: return CheckoutInstructions;
	case EReceptionIntroduction::GetCleaningKit: return NSLOCTEXT("Reception", "GetKit", "Open the linen room beside reception and take a housekeeping kit.");
	default: return WelcomeInstructions;
	}
}


bool AEvergreenReceptionGameMode::IsNarrativeSpeaking() const
{ return NarrativeVoiceAudio && NarrativeVoiceAudio->IsPlaying(); }

void AEvergreenReceptionGameMode::CompleteCustomerDeparture()
{
 bCustomerCarDeparting=false;
		bGuestDeparting = false;
		TutorialGuest->Destroy(); TutorialGuest = nullptr;
		if (TutorialGuestVehicle) { TutorialGuestVehicle->Destroy(); TutorialGuestVehicle = nullptr; }
		// The delivered physical case remains in the guest room while the next
		// reservation gets its own actor and vehicle association.
		SecondLuggage = FirstLuggage; FirstLuggage = nullptr;
		if (TutorialGuestNumber == 1)
		{
			TutorialGuestNumber = 2;
			bTutorialGuestCheckedIn = bGuestReachedRoom = bLuggageDelivered = false;
			UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
			const int64 Now = Business->GetCampaignState()->CurrentGameMinute;
			Business->CreateDeskArrival(MotelId, TEXT("Adrian Cole"), Now + 15, Now + 24 * 60, TutorialReservationId);
			SetIntroduction(EReceptionIntroduction::Upcoming);
			RefreshOpenDesk();
		}
}

void AEvergreenReceptionGameMode::ToggleRegionalMap(){if(auto* Region=AEvergreenRegionManager::Find(GetWorld()))Region->ToggleMap();}

void AEvergreenReceptionGameMode::SetStorySubtitle(const FText& Text, float Duration)
{
 if (Hud) Hud->SetCinematicSubtitle(Text);
 GetWorldTimerManager().SetTimer(GuestSpeechSubtitleTimer, [this]()
 {
  if (Hud) Hud->SetCinematicSubtitle(FText::GetEmpty());
 }, FMath::Max(0.1f, Duration), false);
}
