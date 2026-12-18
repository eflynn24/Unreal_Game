#include "EvergreenPocVehiclePawn.h"
#include "Components/SpotLightComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "EvergreenMotelAudioSubsystem.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundAttenuation.h"

#include "Camera/CameraComponent.h"
#include "Components/PrimitiveComponent.h"
#include "ChaosVehicleMovementComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/Engine.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenMotelGuest.h"
#include "Animation/AnimSequence.h"
#include "Kismet/KismetSystemLibrary.h"
#include "EvergreenReceptionGameMode.h"
#include "EvergreenBusinessSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "Engine/LocalPlayer.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"

AEvergreenPocVehiclePawn::AEvergreenPocVehiclePawn()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;
}

void AEvergreenPocVehiclePawn::SetVehicleInputLocked(bool bLocked)
{
	bCinematicInputLocked = bLocked;
	SteeringInput = ThrottleAxis = 0.0f;
	bBraking = bLocked;
	UChaosVehicleMovementComponent* Movement = GetVehicleMovementComponent();
	USkeletalMeshComponent* VehicleMesh = GetMesh();
	if (!Movement || !VehicleMesh)
	{
		return;
	}
	Movement->SetThrottleInput(0.0f);
	Movement->SetSteeringInput(0.0f);
	Movement->SetBrakeInput(bLocked ? 1.0f : 0.0f);
	Movement->SetHandbrakeInput(bLocked);
	if (bLocked)
	{
		Movement->Deactivate();
		VehicleMesh->SetAllBodiesSimulatePhysics(false);
		VehicleMesh->SetSimulatePhysics(false);
		SetActorEnableCollision(false);
	}
	else
	{
		for (const auto& Entry : OriginalWheelTransforms)
			if (IsValid(Entry.Key)) Entry.Key->SetRelativeTransform(Entry.Value);
		SetActorEnableCollision(true);
		VehicleMesh->VisibilityBasedAnimTickOption=EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
 VehicleMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
 VehicleMesh->SetUseCCD(true);
 VehicleMesh->SetSimulatePhysics(true);
 Movement->bReverseAsBrake=true;
 Movement->bThrottleAsBrake=true;
 Movement->SetUseAutomaticGears(true);
 Movement->Activate(true);
 Movement->RecreatePhysicsState();
 // Recreating Chaos after a cinematic must also restore the transmission.
 Movement->SetTargetGear(0,true);Movement->SetTargetGear(1,true);
	}
}

void AEvergreenPocVehiclePawn::BeginPlay()
{
	Super::BeginPlay();
 CacheCinematicGeometry();
 if(ActorHasTag(TEXT("EvergreenVehicle=Player")))
 {
  PrepareVehicleLighting();
  GetMesh()->SetNotifyRigidBodyCollision(true);
  GetMesh()->OnComponentHit.AddDynamic(this,&AEvergreenPocVehiclePawn::OnVehicleHit);
 }
 EnginePreviousPosition=GetActorLocation();
 if(auto* Audio=GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>())
 {const FVector P=GetActorLocation();EngineAudio=Audio->Play(TEXT("VehicleEngine"),EMotelAudioChannel::Effects,.35f,&P);if(EngineAudio){EngineAudio->AttachToComponent(GetRootComponent(),FAttachmentTransformRules::KeepWorldTransform);FSoundAttenuationSettings A;A.bAttenuate=true;A.bSpatialize=true;A.AttenuationShapeExtents=FVector(220);A.FalloffDistance=1700;EngineAudio->AdjustAttenuation(A);}}

	CameraBoom = FindComponentByClass<USpringArmComponent>();
 FollowCamera = FindComponentByClass<UCameraComponent>();
 if(CameraBoom){CameraBoom->bEnableCameraLag=true;CameraBoom->CameraLagSpeed=5;CameraBoom->bEnableCameraRotationLag=true;CameraBoom->CameraRotationLagSpeed=7;CameraBoom->bUsePawnControlRotation=true;DesiredCameraDistance=FMath::Clamp(CameraBoom->TargetArmLength,300.f,900.f);}
 if(FollowCamera)FollowCamera->bUsePawnControlRotation=false;
	const bool bPlayerOwnedVehicle = ActorHasTag(FName(TEXT("EvergreenVehicle=Player")));
	if (bPlayerOwnedVehicle)
	{
		bHasProjectVehicleVisual = HasValidatedProjectVehicleVisual();
		SetVehicleInputLocked(true);
		// RestartPlayer can start the film before this level actor receives
		// BeginPlay. Hiding it here made the entire imported car disappear.
		SetActorHiddenInGame(!bHasProjectVehicleVisual);
		if (!bHasProjectVehicleVisual)
		{
			SetActorTickEnabled(false);
			UE_LOG(LogTemp, Error, TEXT("Player vehicle disabled: the imported City Sample sedan is not assigned and validated."));
		}
	}
	else if (ActorHasTag(FName(TEXT("EvergreenVehicle=Guest"))))
	{
		SetVehicleInputLocked(true);
		SetActorHiddenInGame(false);
	}
	else
	{
		SetVehicleInputLocked(true);
		SetActorHiddenInGame(true);
		SetActorTickEnabled(false);
	}
	InstallInputMapping();
}

void AEvergreenPocVehiclePawn::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
 if(CameraBoom)CameraBoom->TargetArmLength=FMath::FInterpTo(CameraBoom->TargetArmLength,DesiredCameraDistance,DeltaSeconds,6.f);
 if(bLampInitialized)UpdateVehicleLighting();
 if(IsValid(EngineAudio)){const float Speed=DeltaSeconds>0?FVector::Dist(GetActorLocation(),EnginePreviousPosition)/DeltaSeconds:0;EngineAudio->SetPitchMultiplier(FMath::Clamp(.75f+Speed/1200.f,.75f,1.9f));}EnginePreviousPosition=GetActorLocation();

	static_cast<void>(DeltaSeconds);
	// The sample Blueprint may enable physics in its own startup event.
	// While the film owns the transform, keep Chaos from rotating/falling the
	// body independently of the camera and spline.
	if (bCinematicInputLocked && GetMesh() && GetMesh()->IsSimulatingPhysics())
	{
		GetVehicleMovementComponent()->Deactivate();
		GetMesh()->SetAllBodiesSimulatePhysics(false);
		GetMesh()->SetSimulatePhysics(false);
		SetActorEnableCollision(false);
	}
}


void AEvergreenPocVehiclePawn::PawnClientRestart()
{
	Super::PawnClientRestart();
	CameraBoom = FindComponentByClass<USpringArmComponent>();
	FollowCamera = FindComponentByClass<UCameraComponent>();
	SetActorTickEnabled(true);
	InstallInputMapping();
 if(auto* PC=Cast<APlayerController>(GetController()))PC->SetControlRotation(FRotator(-12,GetActorRotation().Yaw+CinematicForwardYaw,0));
	UE_LOG(LogTemp, Display, TEXT("Vehicle camera ready: arm=%.0f camera=%s"),
		CameraBoom ? CameraBoom->TargetArmLength : 0.0f,
		FollowCamera ? *FollowCamera->GetComponentLocation().ToCompactString() : TEXT("none"));
}

void AEvergreenPocVehiclePawn::UnPossessed()
{
	RemoveInputMapping();
	Super::UnPossessed();
}

void AEvergreenPocVehiclePawn::RemoveInputMapping()
{
	if (InputMapping)
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
		{
			if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
			{
				if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
					ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
				{
					Subsystem->RemoveMappingContext(InputMapping);
				}
			}
		}
	}
}

void AEvergreenPocVehiclePawn::SetPreviousDriver(AEvergreenPlayerCharacter* Character)
{
	PreviousDriver = Character;
}

bool AEvergreenPocVehiclePawn::HasValidatedProjectVehicleVisual() const
{
	if (!ActorHasTag(FName(TEXT("EvergreenVehicleAsset=VisualChecked"))))
	{
		return false;
	}
	const USkeletalMesh* Asset = GetMesh() ? GetMesh()->GetSkeletalMeshAsset() : nullptr;
	return Asset && Asset->GetPathName().StartsWith(
		TEXT("/Game/CitySampleVehicles/vehicle02_Car/Mesh/SKM_vehCar_vehicle02"));
}

void AEvergreenPocVehiclePawn::UpdateCinematicWheels(float DistanceCm, float SteeringDegrees)
{
	CacheCinematicGeometry();
	for (const auto& Entry : OriginalWheelTransforms)
	{
		UStaticMeshComponent* Part = Entry.Key;
		if (!IsValid(Part) || !Part->GetStaticMesh()) continue;
		const FTransform& Original = Entry.Value;
		const FBoxSphereBounds LocalBounds = Part->GetStaticMesh()->GetBounds();
		const FVector Extents = LocalBounds.BoxExtent * Part->GetComponentScale().GetAbs();
		const int32 AxleIndex = Extents.X < Extents.Y && Extents.X < Extents.Z ? 0 : Extents.Y < Extents.Z ? 1 : 2;
		FVector Axle = FVector::ZeroVector; Axle[AxleIndex] = 1;
		const float Radius = FMath::Max(10.0, FMath::Max(Extents[(AxleIndex + 1) % 3], Extents[(AxleIndex + 2) % 3]));
		const FVector TravelForward = FRotator(0, CinematicForwardYaw, 0).Vector();
		const FVector ActorAxle = Part->GetRelativeTransform().TransformVectorNoScale(Axle);
		const float Sign = FVector::DotProduct(ActorAxle, FVector::CrossProduct(FVector::UpVector, TravelForward)) >= 0 ? 1 : -1;
		const FQuat Spin(Axle, FMath::Fmod(Sign * DistanceCm / Radius, 2.0f * PI));
		const FQuat Steering(FVector::UpVector, FMath::DegreesToRadians(
			Part->GetName().Contains(TEXT("Front")) ? SteeringDegrees : 0.0f));
		const FQuat Rotation = Steering * Original.GetRotation() * Spin;
		// City Sample wheels use offset mesh origins. Preserve the tire centre
		// while spinning, instead of orbiting the whole wheel around that origin.
		const FVector Pivot = LocalBounds.Origin * Original.GetScale3D();
		const FVector Hub = Original.GetTranslation() + Original.GetRotation().RotateVector(Pivot);
		Part->SetRelativeLocationAndRotation(Hub - Rotation.RotateVector(Pivot), Rotation);
	}
}

void AEvergreenPocVehiclePawn::CacheCinematicGeometry()
{
	if (!OriginalWheelTransforms.IsEmpty()) return;
	TArray<UStaticMeshComponent*> Parts;
	GetComponents(Parts);
	FVector Front = FVector::ZeroVector, Rear = FVector::ZeroVector;
	int32 FrontCount = 0, RearCount = 0;
	double Lowest = TNumericLimits<double>::Max();
	for (UStaticMeshComponent* Part : Parts)
	{
		if (!Part || !Part->GetStaticMesh() || !Part->GetName().StartsWith(TEXT("SM_Wheel_"))) continue;
		OriginalWheelTransforms.Add(Part, Part->GetRelativeTransform());
		const FBoxSphereBounds Bounds = Part->CalcBounds(Part->GetComponentTransform());
		const FVector LocalHub = GetActorTransform().InverseTransformPosition(Bounds.Origin);
		if (Part->GetName().Contains(TEXT("Front"))) { Front += LocalHub; ++FrontCount; }
		else { Rear += LocalHub; ++RearCount; }
		Lowest = FMath::Min(Lowest, Bounds.Origin.Z - Bounds.BoxExtent.Z);
	}
	if (FrontCount && RearCount)
	{
		CinematicForwardYaw = (Front / FrontCount - Rear / RearCount).Rotation().Yaw;
		WheelBottomOffset = Lowest - GetActorLocation().Z;
		UE_LOG(LogTemp, Display, TEXT("Imported car calibration: forwardYaw=%.1f tireBottomOffset=%.1f wheels=%d"),
			CinematicForwardYaw, WheelBottomOffset, OriginalWheelTransforms.Num());
	}
}

void AEvergreenPocVehiclePawn::SetCinematicRoadPose(const FVector& RoadPosition, const FVector& TravelDirection)
{
	CacheCinematicGeometry();
	FHitResult Ground;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(OpeningCarGround), false, this);
	const bool bGround = GetWorld()->LineTraceSingleByChannel(Ground,
		RoadPosition + FVector(0, 0, 250), RoadPosition - FVector(0, 0, 300), ECC_Visibility, Params);
	FVector Position = RoadPosition;
	Position.Z = (bGround ? Ground.ImpactPoint.Z : RoadPosition.Z - 74.0f) - WheelBottomOffset + 0.5f;
	FRotator Heading = TravelDirection.Rotation();
	Heading.Yaw -= CinematicForwardYaw;
	Heading.Roll = 0.0f;
	SetActorLocationAndRotation(Position, Heading, false, nullptr, ETeleportType::TeleportPhysics);
	SetActorHiddenInGame(false);
}

bool AEvergreenPocVehiclePawn::SetSeatedDriverVisible(bool bVisible,UClass* CharacterClass)
{
	if (!bVisible)
	{
		if (IsValid(SeatedDriverVisual)) SeatedDriverVisual->Destroy();
		SeatedDriverVisual = nullptr;
		if (SeatedDriverSource) SeatedDriverSource->DestroyComponent();
		SeatedDriverSource = nullptr;
		return true;
	}
	if (IsValid(SeatedDriverVisual)) return true;
 CacheCinematicGeometry();
	UAnimSequence* Seated = LoadObject<UAnimSequence>(nullptr,
		TEXT("/Game/Evergreen/Characters/Animation/AN_EllieSeatedDriver.AN_EllieSeatedDriver"));
	UClass* Ellie = CharacterClass?CharacterClass:EvergreenMotelSample::LoadEllie();
	if (!Seated || !Ellie) return false;
	SeatedDriverSource = NewObject<USkeletalMeshComponent>(this, TEXT("SeatedDriverAnimationSource"));
	AddInstanceComponent(SeatedDriverSource);
	SeatedDriverSource->SetupAttachment(GetRootComponent());
	SeatedDriverSource->SetSkeletalMesh(EvergreenMotelSample::LoadDriverMesh());
	const FRotator CarForward(0, CinematicForwardYaw, 0);
	SeatedDriverSource->SetRelativeLocation(CarForward.RotateVector(FVector(22, -38, 0)));
	SeatedDriverSource->SetRelativeRotation(FRotator(0, CinematicForwardYaw - 90.0f, 0));
	SeatedDriverSource->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SeatedDriverSource->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	SeatedDriverSource->RegisterComponent();
	SeatedDriverSource->PlayAnimation(Seated, true);
	SeatedDriverSource->SetVisibility(false, false);
	SeatedDriverSource->SetHiddenInGame(true, false);
	FActorSpawnParameters Spawn;
	Spawn.Owner = this;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	SeatedDriverVisual = GetWorld()->SpawnActor<AActor>(Ellie, SeatedDriverSource->GetComponentTransform(), Spawn);
	if (!SeatedDriverVisual) return false;
	SeatedDriverVisual->SetActorEnableCollision(false);
	SeatedDriverVisual->AttachToComponent(SeatedDriverSource, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	if (!EvergreenMotelSample::PrepareMetaHumanForParentRetarget(SeatedDriverVisual, SeatedDriverSource))
	{
		SetSeatedDriverVisible(false);
		return false;
	}
	return true;
}

void AEvergreenPocVehiclePawn::EndPlay(const EEndPlayReason::Type Reason)
{
	SetSeatedDriverVisible(false);
	Super::EndPlay(Reason);
}

void AEvergreenPocVehiclePawn::CreateInputActions()
{
	InputMapping = NewObject<UInputMappingContext>(this, TEXT("EvergreenVehicleContext"));
	ThrottleAction = NewObject<UInputAction>(this, TEXT("VehicleThrottle"));
	SteeringAction = NewObject<UInputAction>(this, TEXT("VehicleSteering"));
	BrakeAction = NewObject<UInputAction>(this, TEXT("VehicleBrake"));
	LookYawAction = NewObject<UInputAction>(this, TEXT("VehicleCameraYaw"));
	LookPitchAction = NewObject<UInputAction>(this, TEXT("VehicleCameraPitch"));
	ZoomAction = NewObject<UInputAction>(this, TEXT("VehicleCameraZoom"));
	OrbitAction = NewObject<UInputAction>(this, TEXT("VehicleCameraOrbit"));
	ExitAction = NewObject<UInputAction>(this, TEXT("ExitVehicle"));
	SkipOpeningAction = NewObject<UInputAction>(this, TEXT("SkipOpeningSequence"));
	for (UInputAction* Action : {ThrottleAction.Get(), SteeringAction.Get(), LookYawAction.Get(),
		LookPitchAction.Get(), ZoomAction.Get()})
	{
		Action->ValueType = EInputActionValueType::Axis1D;
	}
	BrakeAction->ValueType = EInputActionValueType::Boolean;
	OrbitAction->ValueType = EInputActionValueType::Boolean;
	ExitAction->ValueType = EInputActionValueType::Boolean;
	SkipOpeningAction->ValueType = EInputActionValueType::Boolean;
	InputMapping->MapKey(ThrottleAction, EKeys::W);
	FEnhancedActionKeyMapping& Reverse = InputMapping->MapKey(ThrottleAction, EKeys::S);
	Reverse.Modifiers.Add(NewObject<UInputModifierNegate>(InputMapping));
	InputMapping->MapKey(SteeringAction, EKeys::D);
	FEnhancedActionKeyMapping& Left = InputMapping->MapKey(SteeringAction, EKeys::A);
	Left.Modifiers.Add(NewObject<UInputModifierNegate>(InputMapping));
	InputMapping->MapKey(BrakeAction, EKeys::SpaceBar);
	InputMapping->MapKey(LookYawAction, EKeys::MouseX);
	InputMapping->MapKey(LookPitchAction, EKeys::MouseY);
	InputMapping->MapKey(ZoomAction, EKeys::MouseWheelAxis);
	InputMapping->MapKey(OrbitAction, EKeys::RightMouseButton);
	InputMapping->MapKey(ExitAction, EKeys::E);
	InputMapping->MapKey(SkipOpeningAction, EKeys::Escape);
}

void AEvergreenPocVehiclePawn::InstallInputMapping()
{
	if (!InputMapping) CreateInputActions();
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer) : nullptr;
	if (Subsystem) Subsystem->AddMappingContext(InputMapping, 1);
}

void AEvergreenPocVehiclePawn::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
 PlayerInputComponent->BindKey(EKeys::H,IE_Pressed,this,&AEvergreenPocVehiclePawn::ToggleHeadlights);
 PlayerInputComponent->BindKey(EKeys::F10,IE_Pressed,this,&AEvergreenPocVehiclePawn::OpenAudioSettings);
 PlayerInputComponent->BindKey(EKeys::M,IE_Pressed,this,&AEvergreenPocVehiclePawn::OpenRegionMap);
 PlayerInputComponent->BindKey(EKeys::J,IE_Pressed,this,&AEvergreenPocVehiclePawn::OpenRegionMap);
	InstallInputMapping();
	UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Enhanced) return;
	Enhanced->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AEvergreenPocVehiclePawn::ApplyThrottle);
	Enhanced->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &AEvergreenPocVehiclePawn::ApplyThrottle);
	Enhanced->BindAction(ThrottleAction, ETriggerEvent::Canceled, this, &AEvergreenPocVehiclePawn::ApplyThrottle);
	Enhanced->BindAction(SteeringAction, ETriggerEvent::Triggered, this, &AEvergreenPocVehiclePawn::ApplySteering);
	Enhanced->BindAction(SteeringAction, ETriggerEvent::Completed, this, &AEvergreenPocVehiclePawn::ApplySteering);
	Enhanced->BindAction(BrakeAction, ETriggerEvent::Started, this, &AEvergreenPocVehiclePawn::ApplyBrake);
	Enhanced->BindAction(BrakeAction, ETriggerEvent::Completed, this, &AEvergreenPocVehiclePawn::ApplyBrake);
	Enhanced->BindAction(BrakeAction, ETriggerEvent::Canceled, this, &AEvergreenPocVehiclePawn::ApplyBrake);
	Enhanced->BindAction(LookYawAction, ETriggerEvent::Triggered, this, &AEvergreenPocVehiclePawn::LookYaw);
	Enhanced->BindAction(LookPitchAction, ETriggerEvent::Triggered, this, &AEvergreenPocVehiclePawn::LookPitch);
	Enhanced->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AEvergreenPocVehiclePawn::ZoomCamera);
	Enhanced->BindAction(OrbitAction, ETriggerEvent::Started, this, &AEvergreenPocVehiclePawn::BeginCameraOrbit);
	Enhanced->BindAction(OrbitAction, ETriggerEvent::Completed, this, &AEvergreenPocVehiclePawn::EndCameraOrbit);
	Enhanced->BindAction(OrbitAction, ETriggerEvent::Canceled, this, &AEvergreenPocVehiclePawn::EndCameraOrbit);
	Enhanced->BindAction(ExitAction, ETriggerEvent::Started, this, &AEvergreenPocVehiclePawn::ExitVehicle);
	Enhanced->BindAction(SkipOpeningAction, ETriggerEvent::Started, this, &AEvergreenPocVehiclePawn::SkipOpening);
}

void AEvergreenPocVehiclePawn::SkipOpening(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	if (AEvergreenReceptionGameMode* Mode = GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>())
	{
		Mode->SkipOpeningSequence();
	}
}

void AEvergreenPocVehiclePawn::ApplyThrottle(const FInputActionValue& Value)
{
	if (bCinematicInputLocked) return;
	if (UChaosVehicleMovementComponent* Movement = GetVehicleMovementComponent())
	{
		ThrottleAxis = Value.Get<float>();
		// City Sample enables Chaos's reverse-as-brake behavior. Negative
		// throttle alone never requests reverse: S must feed its brake axis.
		Movement->SetThrottleInput(bBraking?0.f:FMath::Max(0.f, ThrottleAxis));
		Movement->SetBrakeInput(bBraking ? 1.f : FMath::Max(0.f, -ThrottleAxis));
	}
}

void AEvergreenPocVehiclePawn::ApplySteering(const FInputActionValue& Value)
{
	if (bCinematicInputLocked) return;
	SteeringInput = Value.Get<float>();
	if (UChaosVehicleMovementComponent* Movement = GetVehicleMovementComponent())
	{
		Movement->SetSteeringInput(SteeringInput);
	}
}

void AEvergreenPocVehiclePawn::ApplyBrake(const FInputActionValue& Value)
{
	if (bCinematicInputLocked) return;
	bBraking = Value.Get<bool>();
	if (UChaosVehicleMovementComponent* Movement = GetVehicleMovementComponent())
	{
  // Space is a brake, never a request to accelerate in reverse.
  Movement->bReverseAsBrake=!bBraking;
  Movement->SetThrottleInput(bBraking?0.f:FMath::Max(0.f,ThrottleAxis));
		Movement->SetBrakeInput(bBraking ? 1.f : FMath::Max(0.f, -ThrottleAxis));
		Movement->SetHandbrakeInput(bBraking);
	}
}

void AEvergreenPocVehiclePawn::LookYaw(const FInputActionValue& Value)
{
	if (bOrbitHeld) AddControllerYawInput(Value.Get<float>());
}

void AEvergreenPocVehiclePawn::LookPitch(const FInputActionValue& Value)
{
	if (bOrbitHeld) AddControllerPitchInput(Value.Get<float>());
}

void AEvergreenPocVehiclePawn::ZoomCamera(const FInputActionValue& Value)
{
	if(CameraBoom)DesiredCameraDistance=FMath::Clamp(DesiredCameraDistance-Value.Get<float>()*60.f,260.f,950.f);
}

void AEvergreenPocVehiclePawn::BeginCameraOrbit(const FInputActionValue& Value)
{
	bOrbitHeld = Value.Get<bool>();
}

void AEvergreenPocVehiclePawn::EndCameraOrbit(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	bOrbitHeld = false;
}

void AEvergreenPocVehiclePawn::ExitVehicle(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	AEvergreenPlayerCharacter* Character = PreviousDriver.Get();
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!Character || !PlayerController) return;
	UChaosVehicleMovementComponent* Movement = GetVehicleMovementComponent();
	if (AEvergreenReceptionGameMode* Mode = GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();
		Mode && Mode->IsWaitingForMotelParking() && Movement && FMath::Abs(Movement->GetForwardSpeed()) > 135.0f)
	{
		if (GEngine) GEngine->AddOnScreenDebugMessage(-1, 2.5f, FColor::Yellow,
			TEXT("Slow down and park at the motel before getting out."));
		return;
	}
	if (Movement)
	{
		Movement->SetThrottleInput(0.0f);
		Movement->SetBrakeInput(1.0f);
		Movement->SetHandbrakeInput(true);
	}
	if (Movement && FMath::Abs(Movement->GetForwardSpeed()) > 80.0f) return;
	const FRotator ForwardRotation(0, GetActorRotation().Yaw + CinematicForwardYaw, 0);
	const FVector Side = ForwardRotation.RotateVector(FVector::RightVector);
	const FVector Forward = ForwardRotation.Vector();
	const FVector Offsets[] = {-Side * 190, Side * 190, -Forward * 300, Forward * 300};
	FVector ExitLocation;
	bool bClearExit = false;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(VehicleExit), false, this);
	Params.AddIgnoredActor(Character);
	for (const FVector& Offset : Offsets)
	{
		const FVector Candidate = GetActorLocation() + Offset;
		FHitResult Floor;
		if (!GetWorld()->LineTraceSingleByChannel(Floor, Candidate + FVector(0, 0, 150),
			Candidate - FVector(0, 0, 300), ECC_Visibility, Params) || Floor.ImpactNormal.Z < .69f) continue;
		ExitLocation = Floor.ImpactPoint + FVector(0, 0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 3);
		if (!GetWorld()->OverlapBlockingTestByChannel(ExitLocation, FQuat::Identity, ECC_Pawn,
			FCollisionShape::MakeCapsule(Character->GetCapsuleComponent()->GetScaledCapsuleRadius(),
			Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight()), Params))
		{ bClearExit = true; break; }
	}
	if (!bClearExit) return; // Keep the driver seated until a doorway is accessible.
	Character->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	Character->SetActorLocation(ExitLocation);
	Character->SetActorHiddenInGame(false);
	Character->SetMetaHumanVisualHidden(false);
	SetSeatedDriverVisible(false);
	Character->SetActorEnableCollision(true);
	Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Character->ClearMovementInput();

	RemoveInputMapping();
	PlayerController->Possess(Character);
	PlayerController->SetControlRotation(FRotator(-10.0f, Character->GetActorRotation().Yaw, 0.0f));
	Character->SetDesignatedVehicle(this);
	if (UEvergreenBusinessSubsystem* Business = GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>())
	{
		Business->GetCampaignState()->bHasSavedProtagonistCar = true;
		Business->GetCampaignState()->SavedProtagonistCarTransform = GetActorTransform();
		Business->SaveCampaign();
	}
	if (AEvergreenReceptionGameMode* Mode = GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>())
	{
		Mode->NotifyVehicleExited(this);
	}
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::White, TEXT("Exited the motel sedan.  WASD drives; Space brakes; E enters or exits."));
	}
}

void AEvergreenPocVehiclePawn::OpenAudioSettings(){if(auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>())M->ToggleAudioSettings();}

void AEvergreenPocVehiclePawn::OpenRegionMap(){if(auto* Mode=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>())Mode->ToggleRegionalMap();}

void AEvergreenPocVehiclePawn::PrepareVehicleLighting()
{
 TArray<UMeshComponent*> Meshes;GetComponents(Meshes);
 for(auto* Part:Meshes)for(int32 I=0;I<Part->GetNumMaterials();++I)
 {
  auto* M=Part->GetMaterial(I);float Amount;
  if(M && M->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Headlight Amt LE")),Amount))
   if(auto* D=Part->CreateDynamicMaterialInstance(I))LampMaterials.Add(D);
 }
 const FRotator Heading(0,CinematicForwardYaw,0);
 for(float Side:{-1.f,1.f})
 {
  auto* Lamp=NewObject<USpotLightComponent>(this);AddInstanceComponent(Lamp);Lamp->SetupAttachment(GetRootComponent());Lamp->SetRelativeLocation(Heading.RotateVector(FVector(218,Side*68,69)));Lamp->SetRelativeRotation(Heading+FRotator(-6,0,0));Lamp->SetIntensityUnits(ELightUnits::Lumens);Lamp->SetIntensity(1800);Lamp->SetAttenuationRadius(4500);Lamp->SetInnerConeAngle(18);Lamp->SetOuterConeAngle(32);Lamp->SetLightColor(FLinearColor(1.f,.88f,.68f));Lamp->SetCastShadows(false);Lamp->RegisterComponent();HeadLamps.Add(Lamp);
  for(int32 Type=0;Type<2;++Type){auto* Tail=NewObject<UPointLightComponent>(this);AddInstanceComponent(Tail);Tail->SetupAttachment(GetRootComponent());Tail->SetRelativeLocation(Heading.RotateVector(FVector(-228,Side*(Type?50:78),65)));Tail->SetAttenuationRadius(Type?400:240);Tail->SetLightColor(Type?FLinearColor::White:FLinearColor(1,0,0));Tail->SetCastShadows(false);Tail->RegisterComponent();TailLamps.Add(Tail);}
 }
 bLampInitialized=true;UpdateVehicleLighting();
}
void AEvergreenPocVehiclePawn::UpdateVehicleLighting()
{
 auto* Move=GetVehicleMovementComponent();const bool Brake=Move && (Move->GetBrakeInput()>.05f || Move->GetHandbrakeInput());const bool Reverse=Move && Move->GetCurrentGear()<0;
 for(const auto& Lamp:HeadLamps)if(Lamp)Lamp->SetVisibility(bHeadlights);
 for(int32 I=0;I<TailLamps.Num();++I)if(TailLamps[I]){TailLamps[I]->SetVisibility(I%2?Reverse:(Brake || bHeadlights));TailLamps[I]->SetIntensity(I%2?100.f:Brake?65.f:8.f);}
 for(const auto& M:LampMaterials)if(M){M->SetScalarParameterValue(TEXT("Headlight Amt LE"),bHeadlights?1.f:0.f);M->SetScalarParameterValue(TEXT("Headlight Off Pct LE"),bHeadlights?0.f:1.f);M->SetScalarParameterValue(TEXT("Brake Amt LE"),Brake?1.f:0.f);M->SetScalarParameterValue(TEXT("Reverse Amt LE"),Reverse?1.f:0.f);}
 bLastBrakeLamp=Brake;bLastReverseLamp=Reverse;
}
void AEvergreenPocVehiclePawn::ToggleHeadlights()
{
 bHeadlights=!bHeadlights;UpdateVehicleLighting();
 if(auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()){B->GetCampaignState()->bProtagonistHeadlights=bHeadlights;B->SaveCampaign();}
}
void AEvergreenPocVehiclePawn::RestoreVehicleState(float SavedCondition,bool SavedHeadlights)
{Condition=FMath::Clamp(SavedCondition,0.f,1.f);bHeadlights=SavedHeadlights;if(bLampInitialized)UpdateVehicleLighting();}
void AEvergreenPocVehiclePawn::OnVehicleHit(UPrimitiveComponent* Component,AActor* Other,UPrimitiveComponent* OtherComponent,FVector Impulse,const FHitResult& Hit)
{
 if(bCinematicInputLocked || !Other || Other==this || FMath::Abs(Hit.ImpactNormal.Z)>.5f || Impulse.Size()<180000 || GetWorld()->GetTimeSeconds()-LastImpactAt<1.f)return;
 LastImpactAt=GetWorld()->GetTimeSeconds();Condition=FMath::Max(0.f,Condition-FMath::Clamp(static_cast<float>(Impulse.Size()/8000000.),.005f,.15f));
 if(auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()){B->GetCampaignState()->ProtagonistCarCondition=Condition;B->SaveCampaign();}
}

void AEvergreenPocVehiclePawn::SetMenuBrake(bool bOn)
{ThrottleAxis=SteeringInput=0;bBraking=bOn;if(auto* M=GetVehicleMovementComponent()){M->bReverseAsBrake=!bOn;M->SetThrottleInput(0);M->SetSteeringInput(0);M->SetBrakeInput(bOn?1.f:0.f);M->SetHandbrakeInput(bOn);}}
