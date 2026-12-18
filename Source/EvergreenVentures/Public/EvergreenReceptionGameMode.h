#pragma once

#include "EvergreenGameMode.h"
#include "EvergreenBusinessTypes.h"
#include "EvergreenMotelGuest.h"
#include "TimerManager.h"
#include "EvergreenReceptionGameMode.generated.h"

class AEvergreenPlayerCharacter;
class AEvergreenPocVehiclePawn;
class AEvergreenMotelKeyring;
class UEvergreenReceptionWidget;
class ULevelSequencePlayer;
class ALevelSequenceActor;
class UAudioComponent;
class ACameraActor;
class USplineComponent;

UENUM()
enum class EReceptionIntroduction : uint8
{
	Welcome,
	Computer,
	HireBellhop,
	Upcoming,
	GuestApproaching,
	ReadyForCheckIn,
	AssignRoom,
	ConfirmCheckIn,
	GuestGoingToRoom,
	GuestStaying,
	GuestReturning,
	Checkout,
	GetCleaningKit,
	CleanRoom,
	HireHousekeeper,
	SecondUpcoming,
	SecondGuestApproaching,
	SecondReadyForCheckIn,
	SecondAssignRoom,
	SecondConfirmCheckIn,
	SecondGuestGoingToRoom,
	SecondGuestStaying,
	SecondGuestReturning,
	SecondCheckout,
	AutomatedCleaning,
	Complete,
 ReviewFinances,
 WalterFarewell
};

UCLASS(Blueprintable)
class EVERGREENVENTURES_API AEvergreenReceptionGameMode : public AEvergreenGameMode
{
	GENERATED_BODY()

public:
	AEvergreenReceptionGameMode();
	virtual void InitGame(const FString& MapName, const FString& Options, FString& ErrorMessage) override;
	virtual void RestartPlayer(AController* NewPlayer) override;
	virtual void Tick(float DeltaSeconds) override;

	bool StartReception(APlayerController* Controller, const FString& Name);
	FText GetStartFailureMessage() const;
	void ObservePlayer(const AEvergreenPlayerCharacter* Player, const FVector& Position, const FRotator& ViewRotation);
	bool TryOpenDesk(AEvergreenPlayerCharacter* Player);
	bool TryNarrativeInteraction(AEvergreenPlayerCharacter* Player);
	void NotifyVehicleExited(AEvergreenPocVehiclePawn* Vehicle);
	void SkipOpeningSequence();
 void SetStorySubtitle(const FText& Text, float Duration);
	bool IsWaitingForMotelParking() const { return bWaitingForMotelParking; }
	void SelectWalterResponse(int32 Choice);
	bool TryServiceRoom(AEvergreenPlayerCharacter* Player);
	bool CloseDesk();
	bool IsDeskOpen() const;
	bool IsNarrativeSpeaking() const;
	bool IsArrivalConversationPlaying() const { return bArrivalConversationActive; }
	bool WaitForGuest();
	bool BeginCheckIn();
	bool AssignGuestRoom(FName RoomId);
	bool ConfirmGuestCheckIn();
	bool AdvanceGuestStay();
	bool ProcessGuestCheckout();
	bool TakeCleaningKit();
 bool CollectRequestSupplies();
 bool OrderSupplies();
 bool ScheduleNextGuest();
 void ToggleRegionalMap();
 bool HasStartedReception() const {return bEnteredReception;}
 bool IsConversationOpen() const {return ChapterDialogue!=nullptr;}
 bool DelegateNextGuestRequest();
 void OpenCountyPortfolio();
 bool ReviewDailyFinances();
 void ToggleAudioSettings();
 void CaptureTutorialState();
 void RestoreTutorialState();
 AActor* GetSupplyMarker() const { return SupplyMarker.Get(); }
 AActor* GetCartActor() const { return CartActor.Get(); }
 FName GetFirstRoomId() const { return FirstGuestRoomId; }

	bool HireBellhop(int32 Applicant=0);
	bool HireHousekeeper(int32 Applicant=0);
	void AdvanceChapterDialogue();
	void CloseChapterDialogue();
	bool ChooseSophieAccommodation(int32 Choice);
	FText GetChapterTitle() const;
	FText GetChapterText() const;
	FText GetChapterActionText() const;
	bool IsShowingSophieChoice() const { return bShowingSophieChoice; }
	bool IsShowingWalterResponseChoices() const { return bShowingWalterResponseChoices; }
	void SetWorldPrompt(const FString& Prompt);

	UPROPERTY(EditDefaultsOnly, Category="Reception|Interaction", meta=(ClampMin="60", ClampMax="350"))
	float DeskInteractionDistance = 155.0f;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Interaction", meta=(ClampMin="60", ClampMax="220"))
	float RoomInteractionDistance = 125.0f;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Camera", meta=(ClampMin="90", ClampMax="450"))
	float StartingCameraDistance = 210.0f;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText WelcomeTitle;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText WelcomeInstructions;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText ComputerTitle;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText ComputerInstructions;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText UpcomingTitle;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText UpcomingInstructions;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText ArrivingTitle;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText ArrivingInstructions;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText CheckInTitle;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText CheckInInstructions;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText StayTitle;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText StayInstructions;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText CheckoutTitle;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText CheckoutInstructions;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText CleaningTitle;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText CleaningInstructions;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText CompleteTitle;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Tutorial")
	FText CompleteInstructions;

	UPROPERTY(EditDefaultsOnly, Category="Reception|Interface")
	FVector2D MinimapOffset = FVector2D(24, 24);

	UPROPERTY(EditDefaultsOnly, Category="Reception|Interface")
	FVector2D ObjectiveOffset = FVector2D(24, 165);

	UPROPERTY(EditDefaultsOnly, Category="Reception|Interface", meta=(ClampMin="260", ClampMax="550"))
	float ObjectiveWidth = 326;

	FText GetObjectiveTitle() const;
	FText GetInstructions() const;
	AActor* GetRecordMarker() const { return RecordMarker.Get(); }
	AActor* GetDeskMarker() const { return DeskMarker.Get(); }
	AActor* GetArrivalMarker() const { return ArrivalMarker.Get(); }
	const FString& GetWorldPrompt() const { return WorldPrompt; }
	EReceptionIntroduction GetIntroduction() const { return Introduction; }
	FName GetTutorialRoomId() const { return TutorialRoomId; }
	FGuid GetTutorialReservationId() const { return TutorialReservationId; }
	AEvergreenMotelGuest* GetTutorialGuest() const { return TutorialGuest.Get(); }
	AEvergreenMotelGuest* GetBellhopActor() const { return BellhopActor.Get(); }
	AEvergreenMotelGuest* GetHousekeeperActor() const { return HousekeeperActor.Get(); }
	AEvergreenMotelGuest* GetWalterActor() const { return WalterActor.Get(); }
 AEvergreenMotelGuest* GetSophieActor() const {return SophieActor.Get();}
	AEvergreenPocVehiclePawn* GetTutorialGuestVehicle() const { return TutorialGuestVehicle.Get(); }
	AActor* GetTutorialLuggage() const { return FirstLuggage.Get(); }

private:
 void UpdateNarrativePopulation(float DeltaSeconds);
 void CompleteManualCleaning();
 void CreateStayRequest();
 void AdvanceDelegatedService();
 void AdvanceIndependentOperations();
 FName HousekeeperRoomId;
 FGuid ServiceRequestId;
 FGuid MaintenanceIdentity=FGuid(0,0,0,7);
 TWeakObjectPtr<AEvergreenMotelGuest> ServiceWorker;
 int32 ServicePhase=0;
 bool bServiceWorking=false;float ServiceWorkReadyAt=0;
 void CompleteCustomerDeparture();
 bool TryDeliverRequest(AEvergreenPlayerCharacter* Player);
 float WalterRoutineAt=0,CheckpointAt=0;
 int32 WalterRoutinePhase=0;
 bool bManualCleaningActive=false,bRestoringCheckpoint=false,bCustomerCarDeparting=false;
 float ManualCleanReadyAt=0;
 FName FirstGuestRoomId=TEXT("room_01"),SecondGuestRoomId=TEXT("room_02");
 UPROPERTY(Transient) TObjectPtr<UEvergreenReceptionWidget> AudioSettings;
 UPROPERTY(Transient) TObjectPtr<AActor> SupplyParcel;
	void SetIntroduction(EReceptionIntroduction NewStage);
	void SpawnArrival();
	void ReleaseParkedCustomer();
	bool bCustomerCarArriving = false;
	float CustomerArrivalSeconds = 0;
	float CustomerWheelTravel = 0;
	FVector LastCustomerCarPosition = FVector::ZeroVector;
	void AdvanceArrivalConversation();
	FTimerHandle ArrivalConversationTimer;
	int32 ArrivalConversationLine = 0;
	bool bArrivalConversationActive = false;
	bool bGuestDeparting = false;
	bool bEveningWeatherStarted = false;
	void RouteGuestToQueue();
	void RouteGuestToRoom();
	void RouteGuestBackToReception();
	void RouteGuestOutside();
	void OnGuestReachedRouteEnd();
	void CreateTutorialArrival(const FString& GuestName);
	void RouteBellhopToVehicle();
	void RouteBellhopToLobby();
	void RouteBellhopToRoom();
	void RouteWorkerToStorage(AEvergreenMotelGuest* Worker);
	void RouteHousekeeperToRoom();
	void AdvanceEmployeeTasks();
	void AttachTutorialLuggage();
	void DeliverTutorialLuggage();
	void StartAutomaticHousekeeping();
	void SpawnDirtyLinen(FName RoomId);
	void RemoveDirtyLinen(FName RoomId);
	void SetEmployeeTask(const FGuid& EmployeeId, FName TaskId);
	void OpenChapterDialogue(bool bSophieChoice = false);
	void CompleteWalterHandover();
	void PlayCurrentNarrativeLine();
	void PlayGuestLine(const FString& ClipName, const FText& Subtitle);
	void SetConversationShot(bool bPlayerShot);
	void DiscoverPreviousOwnerRecord();
	void BeginTutorialAfterSophie();
	void RouteHousekeeperToStorage();
	void StartOpeningSequence();
	void UpdateOpeningCinematicCamera();
	void UpdateOpeningVehicleRoute(float DeltaSeconds);
	void StopOpeningVehicleRouteAtEnd();
	UFUNCTION() void OnOpeningSequenceFinished();
	AActor* FindActorByLabel(const FString& Label) const;
	TArray<FEvergreenGuestStop> BuildRoomRoute(FName RoomId, bool bReturnToLobby, bool bFromQueue) const;
	void RefreshOpenDesk();
	bool IsInDeskRange(const AEvergreenPlayerCharacter* Player) const;
	AActor* FindDoorById(const FString& Id) const;

	UPROPERTY(Transient) TObjectPtr<UEvergreenReceptionWidget> Menu;
	UPROPERTY(Transient) TObjectPtr<UEvergreenReceptionWidget> Hud;
	UPROPERTY(Transient) TObjectPtr<UEvergreenReceptionWidget> Desk;
	UPROPERTY(Transient) TObjectPtr<UEvergreenReceptionWidget> ChapterDialogue;
	UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> TutorialGuest;
	UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> BellhopActor;
	UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> HousekeeperActor;
	UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> WalterActor;
	UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> SophieActor;
	UPROPERTY(Transient) TObjectPtr<AEvergreenPocVehiclePawn> ArrivalVehicle;
	UPROPERTY(Transient) TObjectPtr<AEvergreenPocVehiclePawn> TutorialGuestVehicle;
	TWeakObjectPtr<USplineComponent> OpeningDriveSpline;
	UPROPERTY(Transient) TObjectPtr<AEvergreenMotelKeyring> InheritedKeyring;
	UPROPERTY(Transient) TObjectPtr<ACameraActor> ConversationCamera;
	UPROPERTY(Transient) TObjectPtr<ALevelSequenceActor> OpeningSequenceActor;
	UPROPERTY(Transient) TObjectPtr<ULevelSequencePlayer> OpeningSequencePlayer;
	UPROPERTY(Transient) TArray<TObjectPtr<AActor>> OpeningCameras;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> NarrativeVoiceAudio;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> OpeningRadioAudio;
	FTimerHandle GuestSpeechSubtitleTimer;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> OpeningAmbienceAudio;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> OpeningMusicAudio;
	UPROPERTY(Transient) TObjectPtr<AActor> FirstLuggage;
	UPROPERTY(Transient) TObjectPtr<AActor> SecondLuggage;
	UPROPERTY(Transient) TObjectPtr<AActor> HousekeepingCart;
	TWeakObjectPtr<AActor> DeskMarker;
	TWeakObjectPtr<AActor> SupplyMarker;
	TWeakObjectPtr<AActor> RoomCleaningMarker;
	TWeakObjectPtr<AActor> RoomResetMarker;
	TWeakObjectPtr<AActor> TutorialRoomDoor;
	TWeakObjectPtr<AActor> ReceptionDoor;
	TWeakObjectPtr<AActor> RecordMarker;
	TWeakObjectPtr<AActor> CartActor;
	TWeakObjectPtr<AActor> ArrivalMarker;
	EReceptionIntroduction Introduction = EReceptionIntroduction::Welcome;
	FName TutorialRoomId = FName(TEXT("room_01"));
	FGuid TutorialReservationId;
	FGuid BellhopEmployeeId;
	FGuid HousekeeperEmployeeId;
	FVector LastPosition = FVector::ZeroVector;
	FRotator LastView = FRotator::ZeroRotator;
	float DistanceWalked = 0.0f;
	float CameraDegrees = 0.0f;
	bool bObserveInitialPose = false;
	bool bEnteredReception = false;
	bool bStartBlockedForVehicleAsset = false;
	bool bHasCleaningKit = false;
	bool bGuestRouteHandled = false;
	bool bBellhopRouteHandled = false;
	bool bHousekeeperRouteHandled = false;
	bool bLuggageReadyForDelivery = false;
	bool bLuggageDelivered = false;
	bool bTutorialGuestCheckedIn = false;
	bool bGuestReachedRoom = false;
	bool bShowingSophieChoice = false;
	bool bHousekeeperTaskCompleted = false;
	bool bWaitingForMotelParking = false;
	bool bHasParkedAtMotel = false;
	bool bOpeningVehicleRouteActive = false;
	float OpeningVehicleRouteDistance = 0.0f;
	float OpeningVehicleRouteSpeed = 0.0f;
	float OpeningRadioElapsedSeconds = 0.0f;
	int32 OpeningSubtitleIndex = INDEX_NONE;
	bool bWalterResponseSelected = false;
	bool bShowingWalterResponseChoices = false;
	int32 TutorialGuestNumber = 1;
	int32 BellhopTaskPhase = 0;
	int32 HousekeeperTaskPhase = 0;
	int32 WalterDialogueStep = 0;
	int32 WalterDialogueChoice = INDEX_NONE;
	double EmployeeActionReadyAt = 0.0;
	FString WorldPrompt;
};
