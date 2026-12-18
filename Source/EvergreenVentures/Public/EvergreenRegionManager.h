#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EvergreenRegionManager.generated.h"

class UEvergreenRegionWidget;
class UAudioComponent;
class UHierarchicalInstancedStaticMeshComponent;
class AEvergreenMotelGuest;
class AEvergreenPlayerCharacter;
class ACameraActor;
class UEvergreenCampaignSave;
class AEvergreenPocVehiclePawn;

USTRUCT(BlueprintType)
struct FRegionalRoad
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere) FName Id;
 UPROPERTY(EditAnywhere) TArray<FVector> Points;
 UPROPERTY(EditAnywhere) float Width=720;
};

USTRUCT(BlueprintType)
struct FRegionalDestination
{
 GENERATED_BODY()
 UPROPERTY(EditAnywhere) FName Id;
 UPROPERTY(EditAnywhere) FString Name;
 UPROPERTY(EditAnywhere) FVector Location=FVector::ZeroVector;
 UPROPERTY(EditAnywhere) FVector Parking=FVector::ZeroVector;
 UPROPERTY(EditAnywhere) int32 Opens=360;
 UPROPERTY(EditAnywhere) int32 Closes=1320;
};

// The same authored road graph drives the world mesh, regional map and routing.
UCLASS()
class EVERGREENVENTURES_API AEvergreenRegionManager : public AActor
{
 GENERATED_BODY()
public:
 AEvergreenRegionManager();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 static AEvergreenRegionManager* Find(const UWorld* World);
 UPROPERTY(EditAnywhere) TArray<FRegionalRoad> Roads;
 UPROPERTY(EditAnywhere) TArray<FRegionalDestination> Destinations;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UHierarchicalInstancedStaticMeshComponent> Forest;
 UPROPERTY(EditAnywhere) FVector Telephone=FVector(360,-110,126);
 void ToggleMap();
 void CloseInterface();
 bool HasInterface() const {return Panel!=nullptr;}
 bool IsTalking() const {return DialogueId!=NAME_None;}
 AEvergreenMotelGuest* GetEvelyn() const {return Evelyn.Get();}
 AEvergreenMotelGuest* GetClaire() const {return Claire.Get();}
 AEvergreenMotelGuest* GetDinerCustomer() const {return DinerCustomer.Get();}
 bool IsChoosing() const;
 bool IsSpeaking() const;
 void ContinueDialogue();
 void ChooseResponse(int32 Choice);
 bool TryInteract(AEvergreenPlayerCharacter* Player);
 FString InteractionPrompt(const FVector& Player) const;
 FString DialogueSpeaker() const;
 FString DialogueText() const;
 TArray<FString> ChoiceOptions() const;
 FString ChoiceStateSignature() const;
 FString JournalText() const;
 FString NavigationText() const;
 void SelectDestination(FName Id);
 const FRegionalDestination* Destination(FName Id) const;
 const TArray<FVector>& GetRoute() const {return CurrentRoute;}
 TArray<FVector> FindRoadRoute(const FVector& Start,const FVector& Finish) const;
 static bool IsOpenAt(const FRegionalDestination& Place,int64 Minute);
 static void CompleteClaireCall(UEvergreenCampaignSave* Save);
 static bool ShouldRing(const UEvergreenCampaignSave* Save);
 static void ApplyEvelynTopic(UEvergreenCampaignSave* Save,int32 Topic);
 static void ApplyClaireQuestion(UEvergreenCampaignSave* Save,int32 Question);
 static void ApplyClaireStance(UEvergreenCampaignSave* Save,int32 Stance);
 static void ApplyDinerDecision(UEvergreenCampaignSave* Save,int32 Decision);
 static void ApplyClaireFollowUpDecision(UEvergreenCampaignSave* Save,int32 Decision);
 static void ApplyArchiveInspection(UEvergreenCampaignSave* Save);
 static void ApplyWalterFollowup(UEvergreenCampaignSave* Save);
private:
 UEvergreenCampaignSave* State() const;
 void StartDialogue(FName Id);
 void PlayLine();
 void FinishDialogue();
 void RefreshPopulation();
 void EnsureDinerProps(const FRegionalDestination& Diner);
 void UpdateCamera();
 void UpdateDinerStaging();
 void RefreshStoryWorld();
 void UpdateStoryArrival(float DeltaSeconds);
 FName StoryActionAt(const FVector& Player,FVector& Aim) const;
 FString StoryInteractionPrompt(const FVector& Player) const;
 bool TryStoryInteraction(AEvergreenPlayerCharacter* Player);
 FName StoryChoiceTopic() const;
 TArray<FString> StoryMenuOptions() const;
 bool HandleStoryChoice(int32 Choice);
 void FinishStoryDialogue(FName Finished);
 void ApplyStoryEconomy();
 void StartStoryResult(const FString& Text);
 UPROPERTY(Transient) TMap<FName,TObjectPtr<AActor>> StoryProps;
 UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> Adrian;
 UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> DinerManager;
 UPROPERTY(Transient) TObjectPtr<AEvergreenPocVehiclePawn> AdrianVehicle;
 FString StoryFeedback;
 UPROPERTY() TArray<TObjectPtr<AEvergreenMotelGuest>> DinerRegulars;
 bool bClaireApproachStarted=false,bClaireReturningToBooth=false;
 float DinerSeatX=-580;
 float AdrianCarDistance=0;
 void SeatPlayerAtBooth(bool bSeat);
 UPROPERTY(Transient) TObjectPtr<UEvergreenRegionWidget> Panel;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> Voice;
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> Ring;
 UPROPERTY(Transient) TObjectPtr<ACameraActor> Camera;
 UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> Evelyn;
 UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> Claire;
 UPROPERTY(Transient) TObjectPtr<AEvergreenMotelGuest> DinerCustomer;
 UPROPERTY(Transient) TObjectPtr<AActor> DinerNotebookProp;
 UPROPERTY(Transient) TObjectPtr<AActor> DinerFolderProp;
 UPROPERTY(Transient) TObjectPtr<AActor> DinerClaireCoffeeProp;
 UPROPERTY(Transient) TObjectPtr<AActor> DinerTableCoffeeProp1;
 UPROPERTY(Transient) TObjectPtr<AActor> DinerTableCoffeeProp2;
 TArray<FVector> CurrentRoute;
 FName DialogueId;
 int32 Line=0;
 float SaveAt=0,PopulationAt=0,RingAt=0,RouteAt=0,ClockSeconds=0,EvelynWorkAt=0;
 int32 EvelynWorkPhase=0;
 FVector LastRoutePosition=FVector(UE_BIG_NUMBER);
 FVector PreDinerSeatLocation=FVector::ZeroVector;
 FRotator PreDinerSeatRotation=FRotator::ZeroRotator;
 bool bFreeRoamInitialized=false;
 bool bPlayerWasInsideDiner=false;
 bool bDinerSeatedForClaire=false;
 bool bEvelynReturnContext=false;
 bool bEvelynServingTable=false;
};
