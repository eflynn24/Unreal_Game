#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EvergreenPlayerCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputComponent;
class UInputMappingContext;
class USpringArmComponent;
struct FInputActionValue;

UCLASS(Blueprintable)
class EVERGREENVENTURES_API AEvergreenPlayerCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEvergreenPlayerCharacter();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UFUNCTION(BlueprintCallable, Category="Player|Input")
	void ClearMovementInput();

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
	float WalkSpeed = 330.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement", meta=(ClampMin="0.0"))
	float RunSpeed = 560.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Movement", meta=(ClampMin="0.0", ClampMax="1.0"))
	float InputDeadZone = 0.12f;

private:
	void CreateDesktopInputActions();
	void InstallInputMapping();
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

	FDelegateHandle ApplicationDeactivateHandle;
	FDelegateHandle ApplicationReactivateHandle;
	bool bCameraOrbitHeld = false;
	bool bFirstPerson = false;
};
