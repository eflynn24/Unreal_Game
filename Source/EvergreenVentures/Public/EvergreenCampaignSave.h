#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "EvergreenBusinessTypes.h"
#include "EvergreenMotelOperationsTypes.h"
#include "EvergreenStoryTypes.h"
#include "EvergreenCampaignSave.generated.h"

UCLASS(BlueprintType)
class EVERGREENVENTURES_API UEvergreenCampaignSave : public USaveGame
{
	GENERATED_BODY()

public:
 UPROPERTY(SaveGame) FEvergreenStoryProgress Story;
 UPROPERTY(SaveGame) int32 IntroGuestCheckIns=0;
 UPROPERTY(SaveGame) int32 IntroGuestCheckOuts=0;
 UPROPERTY(SaveGame) TMap<FName,int32> SupplyStock={{TEXT("towels"),16},{TEXT("linens"),8},{TEXT("toiletries"),12},{TEXT("cleaning"),8}};
 UPROPERTY(SaveGame) TMap<FName,int32> CartStock;
 UPROPERTY(SaveGame) TArray<FMotelGuestRequest> GuestRequests;
 UPROPERTY(SaveGame) TArray<FMotelSupplyDelivery> SupplyDeliveries;
 UPROPERTY(SaveGame) FGuid CarriedRequestId;
 UPROPERTY(SaveGame) bool bManualRoomCleaned=false;
 UPROPERTY(SaveGame) bool bPersonalRequestCompleted=false;
 UPROPERTY(SaveGame) bool bDailyReportReviewed=false;
 UPROPERTY(SaveGame) bool bOperatingCostsPosted=false;
 UPROPERTY(SaveGame) bool bWalterBoxConversationComplete=false;
 UPROPERTY(SaveGame) TArray<FName> DiscoveredDocuments;
 UPROPERTY(SaveGame) FMotelTutorialCheckpoint MotelCheckpoint;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	int32 SchemaVersion = 7;

	UPROPERTY(SaveGame) bool bRoomSevenRequested = false;
	UPROPERTY(SaveGame) bool bUnfinishedBusinessActive = false;
	UPROPERTY(SaveGame) bool bRoomSevenDiscussedWithWalter = false;
	UPROPERTY(SaveGame) bool bHasSavedProtagonistCar = false;
 UPROPERTY(SaveGame) bool bPlayerWasDriving=false;
 UPROPERTY(SaveGame) bool bFinalWalterConversationComplete=false;
 UPROPERTY(SaveGame) bool bClaireCallCompleted=false;
 UPROPERTY(SaveGame) uint8 ClairePhoneState=0;
 UPROPERTY(SaveGame) FName ClairePhoneConversation;
 UPROPERTY(SaveGame) int32 ClairePhoneLine=0;
 UPROPERTY(SaveGame) FName ActiveWorldConversation;
 UPROPERTY(SaveGame) int32 WorldConversationLine=0;
 UPROPERTY(SaveGame) int32 ClaireResponse=INDEX_NONE;
 UPROPERTY(SaveGame) int32 ClaireTrust=0;
 UPROPERTY(SaveGame) bool bMetClaireAtDiner=false;
 UPROPERTY(SaveGame) bool bMetEvelyn=false;
 UPROPERTY(SaveGame) bool bDinerEnteredOnce=false;
 UPROPERTY(SaveGame) bool bSpokeEvelynAtCounter=false;
 UPROPERTY(SaveGame) uint8 EvelynTopicsAskedMask=0;
 UPROPERTY(SaveGame) uint8 ClaireQuestionsAskedMask=0;
 UPROPERTY(SaveGame) int32 ClaireStance=INDEX_NONE;
 UPROPERTY(SaveGame) int32 DinerDecision=INDEX_NONE;
 UPROPERTY(SaveGame) int32 ClaireFollowUpDecision=INDEX_NONE;
 UPROPERTY(SaveGame) bool bReturnedToMotelAfterDiner=false;
 UPROPERTY(SaveGame) bool bEmilyCarterReferenceFound=false;
 UPROPERTY(SaveGame) bool bSpokeWithWalterAboutDiner=false;
 UPROPERTY(SaveGame) bool bAskedEvelynTownHistory=false;
 UPROPERTY(SaveGame) bool bWalterDinerFollowupUnlocked=false;
 UPROPERTY(SaveGame) bool bInvestigationDeferred=false;
 UPROPERTY(SaveGame) float IndependentPlaySeconds=0;
 UPROPERTY(SaveGame) int32 FreeRoamTransactionBaseline=INDEX_NONE;
 UPROPERTY(SaveGame) bool bCompletedIndependentOperation=false;
 UPROPERTY(SaveGame) int64 NextIndependentArrivalMinute=-1;
 UPROPERTY(SaveGame) int32 IndependentArrivalCount=0;
 UPROPERTY(SaveGame) FName RegionalWaypoint;
 UPROPERTY(SaveGame) TArray<FName> VisitedTownLocations;
 UPROPERTY(SaveGame) float ProtagonistCarCondition=1.f;
 UPROPERTY(SaveGame) bool bProtagonistHeadlights=false;
 UPROPERTY(SaveGame) int32 SophieTrust=0;
 UPROPERTY(SaveGame) double SophieOutstandingBalance=130.;
 UPROPERTY(SaveGame) double SophieRepaymentPerDay=0.;
 UPROPERTY(SaveGame) bool bEveningAtMotel=false;
 UPROPERTY(SaveGame) int32 WalterScheduleState=0;
 UPROPERTY(SaveGame) int32 WalterDepartureDay=-1;
	UPROPERTY(SaveGame) FTransform SavedProtagonistCarTransform = FTransform::Identity;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	int32 TutorialStage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	bool bTutorialActive = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	bool bTutorialCompleted = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Narrative")
	int32 ChapterOneStage = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Narrative")
	bool bChapterOneMotelArrivalComplete = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Narrative")
	int32 WalterPlayerResponse = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Narrative")
	bool bWalterHandoverComplete = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Narrative")
	bool bPreviousOwnerRecordFound = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Narrative")
	bool bSophieAccommodationChoiceMade = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Narrative")
	int32 SophieAccommodationChoice = INDEX_NONE;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Narrative")
	FGuid SophieEmployeeId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Narrative")
	FGuid SophieReservationId;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	int64 CurrentGameMinute = 420;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Player")
	bool bHasSavedPlayerTransform = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Player")
	FVector SavedPlayerLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Player")
	FRotator SavedPlayerRotation = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Player")
	FString PlayerCharacterName = TEXT("Caretaker");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Player")
	FName PlayerAppearancePreset = FName(TEXT("UEFN_Mannequin"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	double PlayerFunds = 0.0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign|Inventory")
	int32 HousekeepingSupplyKits = 2;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FBusinessPersistentRecord> Businesses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FEmployeePersistentRecord> Employees;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FReservationPersistentRecord> Reservations;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FVehiclePersistentRecord> Vehicles;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FIncidentPersistentRecord> Incidents;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, SaveGame, Category="Campaign")
	TArray<FBusinessTransactionRecord> Transactions;
};
