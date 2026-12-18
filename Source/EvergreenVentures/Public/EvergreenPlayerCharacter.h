#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EvergreenPlayerCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputComponent;
class UInputMappingContext;
class USpringArmComponent;
class USkeletalMesh;
class UAnimSequence;
class UBlendSpace;
class UEvergreenProofOfConceptWidget;
class UEvergreenDoorInteractionComponent;
class AEvergreenPocVehiclePawn;
struct FInputActionValue;

UCLASS(Blueprintable)
class EVERGREENVENTURES_API AEvergreenPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	void SetDinerSeated(bool bSeated);
 void AnimateSpeech(const FString& ClipName);
	AEvergreenPlayerCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PawnClientRestart() override;
	virtual void UnPossessed() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category="Player|Input")
	void ClearMovementInput();

	void ApplyReceptionCameraDistance(float Distance);
	void SetDesignatedVehicle(AEvergreenPocVehiclePawn* Vehicle);
	void SetMetaHumanVisualHidden(bool bShouldHide);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera", meta=(ClampMin="0.0"))
	float CameraSensitivity = 1.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera", meta=(ClampMin="100.0"))
	float MinimumCameraDistance = 180.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera", meta=(ClampMin="200.0"))
	float MaximumCameraDistance = 650.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Camera", meta=(ClampMin="1.0"))
	float CameraZoomStep = 55.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement", meta=(ClampMin="0.0"))
	float WalkSpeed = 160.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement", meta=(ClampMin="0.0"))
	float RunSpeed = 430.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement", meta=(ClampMin="0.0", ClampMax="1.0"))
	float InputDeadZone = 0.12f;

public:
 void SetCleaningAnimation(bool bCleaning);
 void SetPushingCart(AActor* Cart) {PushedCart=Cart;}
 void OpenAudioSettings();
 void OpenRegionMap();
private:
 FVector FootstepPosition=FVector::ZeroVector;
 float FootstepDistance=0;
 bool bCleaningPerformance=false;
 TWeakObjectPtr<AActor> PushedCart;
 UPROPERTY() TObjectPtr<UAnimSequence> PushIdle;
 UPROPERTY() TObjectPtr<UAnimSequence> PushWalk;
	FTimerHandle FacialSpeechTimer;
	void CreateDesktopInputActions();
	void InstallInputMapping();
	void RemoveInputMapping();
	void MoveForward(const FInputActionValue& Value);
	void MoveRight(const FInputActionValue& Value);
	void LookYaw(const FInputActionValue& Value);
	void LookPitch(const FInputActionValue& Value);
	void ZoomCamera(const FInputActionValue& Value);
	void BeginCameraOrbit(const FInputActionValue& Value);
	void EndCameraOrbit(const FInputActionValue& Value);
	void TogglePerspective(const FInputActionValue& Value);
	void BeginSprint(const FInputActionValue& Value);
	void EndSprint(const FInputActionValue& Value);
	void BeginJump(const FInputActionValue& Value);
	void EndJump(const FInputActionValue& Value);
	void Interact(const FInputActionValue& Value);
	void InstallImportedDoorInteractions();
	void InstallImportedVehicleTarget();
	bool EnterVehicle(AEvergreenPocVehiclePawn* Vehicle);
	void UpdateInteractionTarget();
	UObject* FindInteractableInHierarchy(AActor* Actor) const;
	void CloseInteraction(const FInputActionValue& Value);
	void TogglePause();
	bool bDinerSeated=false;
 void UpdateLocomotionAnimation();
	void UseMotelSampleCharacter();
	UPROPERTY(Transient) TObjectPtr<AActor> NativeCharacterVisual;
	void OpenFrontDesk();
	void OnApplicationDeactivated();

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> DesktopInputContext;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveForwardAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveRightAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookYawAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookPitchAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ZoomAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> CameraOrbitAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> PerspectiveAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SprintAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> InteractAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> CloseInteractionAction;
	UPROPERTY(Transient)
	TObjectPtr<UEvergreenProofOfConceptWidget> FrontDeskWidget;
	TWeakObjectPtr<UObject> CurrentInteractable;
	TWeakObjectPtr<AEvergreenPocVehiclePawn> CurrentVehicleTarget;
	TWeakObjectPtr<AEvergreenPocVehiclePawn> PlayerVehicleTarget;
	TArray<TWeakObjectPtr<UObject>> ImportedDoorInteractables;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> IdleAnimation;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> WalkAnimation;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> RunAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> ActiveLocomotionAnimation;
	UPROPERTY(Transient) TObjectPtr<UBlendSpace> LocomotionBlendSpace;
	FDelegateHandle ApplicationDeactivateHandle;
	FDelegateHandle ApplicationReactivateHandle;
	bool bCameraOrbitHeld = false;
	bool bFirstPerson = false;
	bool bSprinting = false;
	bool bPausedByPlayer = false;
	bool bLoggedCameraDiagnostics = false;
};
