#pragma once

#include "GameFramework/Character.h"
#include "EvergreenMotelGuest.generated.h"

class ATargetPoint;
class UAnimSequence;
class UBlendSpace;
class UAudioComponent;
class USkeletalMeshComponent;
class UTextRenderComponent;
class UEvergreenDoorInteractionComponent;

struct FEvergreenGuestStop
{
	FVector Location;
	TWeakObjectPtr<AActor> Door;
};

UCLASS()
class EVERGREENVENTURES_API AEvergreenMotelGuest : public ACharacter
{
	GENERATED_BODY()

public:
	AEvergreenMotelGuest();
	virtual void Tick(float DeltaSeconds) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	void WalkRoute(TArray<FEvergreenGuestStop> Route);
 void SetDinerSeated(bool bSeated);
 void SetNarrativeActive(bool bActive);
 void WaitForUnobservedEntry();
 void PauseRoute(bool bPause) { bRoutePaused=bPause; }
 void SetAttentionTarget(AActor* Actor) { AttentionTarget=Actor; }
 bool IsWaitingForEntry() const {return bWaitingEntry;}
 bool IsCarrying() const { return bCarrying; }
 bool IsCleaning() const { return bCleaning; }
 FText GetGuestName() const;
 TArray<FEvergreenGuestStop> GetRemainingRoute() const;

	void SetGuestName(const FText& Name);
	void AttachEquipment(AActor* Equipment, const FName Socket = NAME_None);
	UAudioComponent* Speak(const FString& ClipName);
	void AnimateSpeech(const FString& ClipName);
	void SetCarryingLuggage(bool bCarry);
	void SetCleaning(bool bClean);
 void SetPushingCart(bool bPush);
	bool HasReachedDestination() const { return !bRouteFailed && !Stops.IsValidIndex(NextStop); }
	AActor* GetCharacterVisualActor() const { return NativeCharacterVisual.Get(); }

private:
 FVector FootstepPosition=FVector::ZeroVector;
 float FootstepDistance=0;
	void RebuildLocalPath();
 FText PersistentName;
	TArray<FVector> LocalPath;
	int32 LocalPathIndex = 0;
	FVector ProgressPosition = FVector::ZeroVector;
	float NoProgressSeconds = 0;
	float RepathDelay = 0;
	FTimerHandle FacialTimer;
	TArray<FEvergreenGuestStop> Stops;
	int32 NextStop = 0;
	bool bRouteFailed = false;
 bool bDinerSeated=false;
 bool bRoutePaused=false,bWaitingEntry=false,bNarrativeActive=true;
 TWeakObjectPtr<AActor> AttentionTarget;
	TWeakObjectPtr<AActor> PushedEquipment;
 bool bPushing=false,bPushWalking=false;
 UPROPERTY() TObjectPtr<UAnimSequence> PushIdle;
 UPROPERTY() TObjectPtr<UAnimSequence> PushWalk;
 bool bCarrying = false, bCarryWalking = false, bCleaning = false;
	UPROPERTY() TObjectPtr<UAnimSequence> CarryIdle;
	UPROPERTY() TObjectPtr<UAnimSequence> CarryWalk;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UTextRenderComponent> GuestLabel;
	UPROPERTY() TObjectPtr<UAnimSequence> Idle;
	UPROPERTY() TObjectPtr<UAnimSequence> Walk;
	UPROPERTY() TObjectPtr<UBlendSpace> LocomotionBlendSpace;
	UPROPERTY(Transient) TObjectPtr<AActor> NativeCharacterVisual;
	UPROPERTY(Transient) TObjectPtr<UAudioComponent> SpeechAudio;
};

namespace EvergreenMotelSample
{
	void PlayFacialPerformance(AActor* Visual, const FString& Clip, FTimerHandle& Timer);
	USkeletalMesh* LoadDriverMesh();
	UAnimSequence* LoadMotion(const TCHAR* Name);
UClass* LoadEllie();
UClass* LoadWalter();
UClass* LoadHannah();
UClass* LoadKellan();
UClass* LoadMetaHumanRetargetAnimBP();
bool PrepareMetaHumanForParentRetarget(AActor* CharacterVisual, USkeletalMeshComponent* SourceMesh);
}
