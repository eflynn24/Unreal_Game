#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "EvergreenPocVehiclePawn.generated.h"

class UCameraComponent;
class AActor;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UAudioComponent;
class USpotLightComponent;
class UPointLightComponent;
class UMaterialInstanceDynamic;
class UInputComponent;
class UInputMappingContext;
class USkeletalMeshComponent;
class USpringArmComponent;
class AEvergreenPlayerCharacter;
class UChaosVehicleMovementComponent;
class UStaticMeshComponent;
struct FInputActionValue;

UCLASS()
class EVERGREENVENTURES_API AEvergreenPocVehiclePawn : public AWheeledVehiclePawn
{
	GENERATED_BODY()
 friend class FEvergreenOpenWorldJourneyDriver;

public:
	AEvergreenPocVehiclePawn();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void PawnClientRestart() override;
	virtual void UnPossessed() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void SetPreviousDriver(AEvergreenPlayerCharacter* Character);
 void ToggleHeadlights();
 void SetMenuBrake(bool bOn);
 bool AreHeadlightsOn() const {return bHeadlights;}
 float GetCondition() const {return Condition;}
 void RestoreVehicleState(float SavedCondition,bool SavedHeadlights);
	void SetVehicleInputLocked(bool bLocked);
	bool HasValidatedProjectVehicleVisual() const;
	void UpdateCinematicWheels(float DistanceCm, float SteeringDegrees);
	void SetCinematicRoadPose(const FVector& RoadPosition, const FVector& TravelDirection);
	bool SetSeatedDriverVisible(bool bVisible, UClass* CharacterClass=nullptr);
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

protected:
	UPROPERTY(Transient, BlueprintReadOnly, Category="Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(Transient, BlueprintReadOnly, Category="Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

private:
 void OpenAudioSettings();
 void PrepareVehicleLighting();
 void UpdateVehicleLighting();
 UFUNCTION() void OnVehicleHit(UPrimitiveComponent* Component,AActor* Other,UPrimitiveComponent* OtherComponent,FVector Impulse,const FHitResult& Hit);
 UPROPERTY(Transient) TArray<TObjectPtr<USpotLightComponent>> HeadLamps;
 UPROPERTY(Transient) TArray<TObjectPtr<UPointLightComponent>> TailLamps;
 UPROPERTY(Transient) TArray<TObjectPtr<UMaterialInstanceDynamic>> LampMaterials;
 float DesiredCameraDistance=500,Condition=1,LastImpactAt=-10;
 bool bHeadlights=false,bLastBrakeLamp=false,bLastReverseLamp=false,bLampInitialized=false;

 void OpenRegionMap();
 UPROPERTY(Transient) TObjectPtr<UAudioComponent> EngineAudio;
 FVector EnginePreviousPosition=FVector::ZeroVector;
	void CacheCinematicGeometry();
	TMap<UStaticMeshComponent*, FTransform> OriginalWheelTransforms;
	float CinematicForwardYaw = 180.0f;
	float WheelBottomOffset = -32.0f;
	UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> SeatedDriverSource;
	UPROPERTY(Transient) TObjectPtr<AActor> SeatedDriverVisual;
	void CreateInputActions();
	void InstallInputMapping();
	void RemoveInputMapping();
	void ApplyThrottle(const FInputActionValue& Value);
	void ApplySteering(const FInputActionValue& Value);
	void ApplyBrake(const FInputActionValue& Value);
	void LookYaw(const FInputActionValue& Value);
	void LookPitch(const FInputActionValue& Value);
	void ZoomCamera(const FInputActionValue& Value);
	void BeginCameraOrbit(const FInputActionValue& Value);
	void EndCameraOrbit(const FInputActionValue& Value);
	void ExitVehicle(const FInputActionValue& Value);
	void SkipOpening(const FInputActionValue& Value);

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> InputMapping;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ThrottleAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SteeringAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> BrakeAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookYawAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> LookPitchAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ZoomAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> OrbitAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> ExitAction;
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> SkipOpeningAction;

	TWeakObjectPtr<AEvergreenPlayerCharacter> PreviousDriver;
	float SteeringInput = 0.0f;
	float ThrottleAxis = 0.0f;
	bool bBraking = false;
	bool bOrbitHeld = false;
	bool bCinematicInputLocked = false;
	bool bHasProjectVehicleVisual = false;
};
