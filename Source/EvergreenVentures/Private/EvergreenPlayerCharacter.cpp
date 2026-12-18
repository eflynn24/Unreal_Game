#include "EvergreenPlayerCharacter.h"
#include "EvergreenMotelAudioSubsystem.h"

#include "Components/SkeletalMeshComponent.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/SkeletalMesh.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenDoorInteractionComponent.h"
#include "EvergreenReceptionGameMode.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenInteractable.h"
#include "EvergreenProofOfConceptWidget.h"
#include "EvergreenPocVehiclePawn.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "InputTriggers.h"
#include "Engine/LocalPlayer.h"
#include "Misc/CoreDelegates.h"
#include "Kismet/GameplayStatics.h"
#include "CollisionQueryParams.h"
#include "UObject/ConstructorHelpers.h"

AEvergreenPlayerCharacter::AEvergreenPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> SampleCharacterMesh(
		TEXT("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> SampleIdleAnimation(
		TEXT("/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Relaxed_Stand_Idle_Loop.M_Relaxed_Stand_Idle_Loop"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> SampleWalkAnimation(
		TEXT("/Game/Characters/UEFN_Mannequin/Animations/Walk/M_Relaxed_Walk_Loop_F.M_Relaxed_Walk_Loop_F"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> SampleRunAnimation(
		TEXT("/Game/Characters/UEFN_Mannequin/Animations/Run/M_Relaxed_Run_Loop_F.M_Relaxed_Run_Loop_F"));
	if (SampleCharacterMesh.Succeeded())
	{
		USkeletalMeshComponent* CharacterMeshComponent = GetMesh();
		CharacterMeshComponent->SetSkeletalMesh(SampleCharacterMesh.Object);
		CharacterMeshComponent->SetRelativeLocation(FVector(0.0f, 0.0f, -88.0f));
		CharacterMeshComponent->SetRelativeRotation(FRotator(0.0f, -90.0f, 0.0f));
		CharacterMeshComponent->SetAnimationMode(EAnimationMode::AnimationSingleNode);
		CharacterMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CharacterMeshComponent->SetGenerateOverlapEvents(false);
		CharacterMeshComponent->SetHiddenInGame(true, true);
		CharacterMeshComponent->SetVisibility(false, true);
		CharacterMeshComponent->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		if (SampleIdleAnimation.Succeeded()) IdleAnimation = SampleIdleAnimation.Object;
		if (SampleWalkAnimation.Succeeded()) WalkAnimation = SampleWalkAnimation.Object;
		if (SampleRunAnimation.Succeeded()) RunAnimation = SampleRunAnimation.Object;
	}
	else
	{
		UE_LOG(LogTemp, Error, TEXT("Game Animation Sample UEFN mannequin failed to load: %s"),
			TEXT("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin"));
	}

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->TargetArmLength = 340.0f;
	CameraBoom->SocketOffset = FVector(0.0f, 0.0f, 58.0f);
	CameraBoom->bUsePawnControlRotation = true;
	CameraBoom->bDoCollisionTest = true;
	CameraBoom->ProbeSize = 12.0f;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 14.0f;
	CameraBoom->bEnableCameraRotationLag = true;
	CameraBoom->CameraRotationLagSpeed = 18.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
	bUseControllerRotationYaw = false;

	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->SetMovementMode(MOVE_Walking);
		Movement->MaxWalkSpeed = WalkSpeed;
		Movement->MaxAcceleration = 1100.0f;
		Movement->BrakingDecelerationWalking = 1500.0f;
		Movement->GroundFriction = 8.0f;
		Movement->bOrientRotationToMovement = true;
		Movement->RotationRate = FRotator(0.0f, 360.0f, 0.0f);
		Movement->bUseControllerDesiredRotation = false;
		Movement->bIgnoreBaseRotation = true;
		Movement->JumpZVelocity = 420.0f;
		Movement->AirControl = 0.35f;
	}
	JumpMaxCount = 1;

}

void AEvergreenPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	UseMotelSampleCharacter();
	ApplicationDeactivateHandle = FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(
		this, &AEvergreenPlayerCharacter::OnApplicationDeactivated);
	ApplicationReactivateHandle = FCoreDelegates::ApplicationHasReactivatedDelegate.AddUObject(
		this, &AEvergreenPlayerCharacter::OnApplicationDeactivated);
	InstallInputMapping();
	InstallImportedDoorInteractions();
	InstallImportedVehicleTarget();
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UEvergreenBusinessSubsystem* BusinessSubsystem =
			GameInstance->GetSubsystem<UEvergreenBusinessSubsystem>())
		{
			BusinessSubsystem->RefreshGuestVehiclePresentation();
		}
	}
	ClearMovementInput();
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		PlayerController->SetIgnoreMoveInput(false);
		PlayerController->SetIgnoreLookInput(false);
		PlayerController->SetShowMouseCursor(false);
		PlayerController->SetInputMode(FInputModeGameOnly());
	}
	USkeletalMeshComponent* CharacterMeshComponent = GetMesh();
	UE_LOG(LogTemp, Display,
		TEXT("Evergreen player ready: class=%s controller=%s mesh=%s idle=%s movement=%s capsule=(%.0f, %.0f) location=%s"),
		*GetClass()->GetPathName(),
		GetController() ? *GetController()->GetClass()->GetName() : TEXT("none"),
		CharacterMeshComponent && CharacterMeshComponent->GetSkeletalMeshAsset()
			? *CharacterMeshComponent->GetSkeletalMeshAsset()->GetPathName() : TEXT("none"),
		IdleAnimation ? *IdleAnimation->GetPathName() : TEXT("none"),
		GetCharacterMovement() ? *UEnum::GetValueAsString(GetCharacterMovement()->MovementMode) : TEXT("none"),
		GetCapsuleComponent()->GetUnscaledCapsuleRadius(), GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight(),
		*GetActorLocation().ToCompactString());

	if (!IdleAnimation || !WalkAnimation || !RunAnimation)
	{
		UE_LOG(LogTemp, Error, TEXT("Evergreen mannequin locomotion is incomplete (idle=%s walk=%s run=%s)"),
			IdleAnimation ? TEXT("loaded") : TEXT("missing"),
			WalkAnimation ? TEXT("loaded") : TEXT("missing"),
			RunAnimation ? TEXT("loaded") : TEXT("missing"));
	}
	UpdateLocomotionAnimation();
}

void AEvergreenPlayerCharacter::UseMotelSampleCharacter()
{
	USkeletalMeshComponent* AnimationDriver = GetMesh();
	if (AnimationDriver)
	{
		AnimationDriver->SetVisibility(false, false);
		AnimationDriver->SetHiddenInGame(true, false);
	}
	if (IsValid(NativeCharacterVisual))
	{
		NativeCharacterVisual->Destroy();
		NativeCharacterVisual = nullptr;
	}

	USkeletalMesh* Driver = EvergreenMotelSample::LoadDriverMesh();
	UAnimSequence* Idle = EvergreenMotelSample::LoadMotion(TEXT("Idle"));
	UAnimSequence* Walk = EvergreenMotelSample::LoadMotion(TEXT("Walk"));
	UAnimSequence* Run = EvergreenMotelSample::LoadMotion(TEXT("Run"));
	if (!AnimationDriver || !Driver || !Idle || !Walk || !Run)
	{
		UE_LOG(LogTemp, Error, TEXT("The existing animation driver or motel locomotion assets are missing; the legacy visual remains hidden."));
		return;
	}
	AnimationDriver->EmptyOverrideMaterials();
	AnimationDriver->SetSkeletalMesh(Driver);
	AnimationDriver->SetRelativeLocation(FVector(0, 0, -88));
	AnimationDriver->SetRelativeRotation(FRotator(0, -90, 0));
	AnimationDriver->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	AnimationDriver->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	IdleAnimation = Idle;
	WalkAnimation = Walk;
	RunAnimation = Run;
	ActiveLocomotionAnimation = nullptr;
	LocomotionBlendSpace = LoadObject<UBlendSpace>(nullptr,
		TEXT("/Game/Evergreen/Characters/Animation/BS_MotelLocomotion.BS_MotelLocomotion"));

	UClass* EllieClass = EvergreenMotelSample::LoadEllie();
	if (!EllieClass)
	{
		UE_LOG(LogTemp, Error, TEXT("The assembled Ellie MetaHuman Blueprint failed to load; the placeholder animation mesh remains hidden."));
		return;
	}

	FTransform VisualTransform(AnimationDriver->GetComponentQuat(), AnimationDriver->GetComponentLocation(), GetActorScale3D());
	FActorSpawnParameters Parameters;
	Parameters.Owner = this;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	NativeCharacterVisual = GetWorld()->SpawnActor<AActor>(EllieClass, VisualTransform, Parameters);
	if (!NativeCharacterVisual)
	{
		UE_LOG(LogTemp, Error, TEXT("The assembled Ellie MetaHuman actor failed to spawn; the placeholder animation mesh remains hidden."));
		return;
	}

	NativeCharacterVisual->SetActorEnableCollision(false);
	NativeCharacterVisual->SetActorHiddenInGame(false);
	NativeCharacterVisual->AttachToComponent(AnimationDriver, FAttachmentTransformRules::KeepWorldTransform);
	if (!EvergreenMotelSample::PrepareMetaHumanForParentRetarget(NativeCharacterVisual, AnimationDriver))
	{
		NativeCharacterVisual->Destroy();
		NativeCharacterVisual = nullptr;
		UE_LOG(LogTemp, Error, TEXT("Ellie's assembled MetaHuman body failed to initialize for runtime retargeting."));
		return;
	}

	AnimationDriver->SetVisibility(false, false);
	AnimationDriver->SetHiddenInGame(true, false);
	SetMetaHumanVisualHidden(false);
	UE_LOG(LogTemp, Display, TEXT("Player visual uses assembled MetaHuman Ellie (%s) with Game Animation Sample runtime retargeting."),
		*NativeCharacterVisual->GetClass()->GetPathName());
}

void AEvergreenPlayerCharacter::SetMetaHumanVisualHidden(bool bShouldHide)
{
	if (IsValid(NativeCharacterVisual))
	{
		NativeCharacterVisual->SetActorHiddenInGame(bShouldHide);
	}
}

void AEvergreenPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(NativeCharacterVisual))
	{
		NativeCharacterVisual->Destroy();
	}
	if (GetGameInstance())
	{
		if (UEvergreenBusinessSubsystem* BusinessSubsystem =
			GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>())
		{
			BusinessSubsystem->RecordPlayerTransform(GetActorLocation(), GetActorRotation());
			BusinessSubsystem->SaveCampaign();
		}
	}
	FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(ApplicationDeactivateHandle);
	FCoreDelegates::ApplicationHasReactivatedDelegate.Remove(ApplicationReactivateHandle);
	RemoveInputMapping();
	Super::EndPlay(EndPlayReason);
}

void AEvergreenPlayerCharacter::UnPossessed()
{
	RemoveInputMapping();
	Super::UnPossessed();
}

void AEvergreenPlayerCharacter::RemoveInputMapping()
{
	if (DesktopInputContext)
	{
		if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
		{
			if (ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer())
			{
				if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
					ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer))
				{
					Subsystem->RemoveMappingContext(DesktopInputContext);
				}
			}
		}
	}
}

void AEvergreenPlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	InstallInputMapping();
	ClearMovementInput();
}

void AEvergreenPlayerCharacter::CreateDesktopInputActions()
{
	DesktopInputContext = NewObject<UInputMappingContext>(this, TEXT("EvergreenDesktopContext"));
	MoveForwardAction = NewObject<UInputAction>(this, TEXT("MoveForward"));
	MoveRightAction = NewObject<UInputAction>(this, TEXT("MoveRight"));
	LookYawAction = NewObject<UInputAction>(this, TEXT("LookYaw"));
	LookPitchAction = NewObject<UInputAction>(this, TEXT("LookPitch"));
	ZoomAction = NewObject<UInputAction>(this, TEXT("ZoomCamera"));
	CameraOrbitAction = NewObject<UInputAction>(this, TEXT("CameraOrbit"));
	PerspectiveAction = NewObject<UInputAction>(this, TEXT("TogglePerspective"));
	SprintAction = NewObject<UInputAction>(this, TEXT("Sprint"));
	InteractAction = NewObject<UInputAction>(this, TEXT("Interact"));
	CloseInteractionAction = NewObject<UInputAction>(this, TEXT("CloseInteraction"));
	JumpAction = NewObject<UInputAction>(this, TEXT("Jump"));

	MoveForwardAction->ValueType = EInputActionValueType::Axis1D;
	MoveRightAction->ValueType = EInputActionValueType::Axis1D;
	LookYawAction->ValueType = EInputActionValueType::Axis1D;
	LookPitchAction->ValueType = EInputActionValueType::Axis1D;
	ZoomAction->ValueType = EInputActionValueType::Axis1D;
	CameraOrbitAction->ValueType = EInputActionValueType::Boolean;
	PerspectiveAction->ValueType = EInputActionValueType::Boolean;
	SprintAction->ValueType = EInputActionValueType::Boolean;
	InteractAction->ValueType = EInputActionValueType::Boolean;
	CloseInteractionAction->ValueType = EInputActionValueType::Boolean;
	JumpAction->ValueType = EInputActionValueType::Boolean;
	CloseInteractionAction->bTriggerWhenPaused = true;

	DesktopInputContext->MapKey(MoveForwardAction, EKeys::W);
	FEnhancedActionKeyMapping& Backward = DesktopInputContext->MapKey(MoveForwardAction, EKeys::S);
	Backward.Modifiers.Add(NewObject<UInputModifierNegate>(DesktopInputContext));
	DesktopInputContext->MapKey(MoveRightAction, EKeys::D);
	FEnhancedActionKeyMapping& Left = DesktopInputContext->MapKey(MoveRightAction, EKeys::A);
	Left.Modifiers.Add(NewObject<UInputModifierNegate>(DesktopInputContext));
	DesktopInputContext->MapKey(LookYawAction, EKeys::MouseX);
	DesktopInputContext->MapKey(LookPitchAction, EKeys::MouseY);
	DesktopInputContext->MapKey(ZoomAction, EKeys::MouseWheelAxis);
	DesktopInputContext->MapKey(CameraOrbitAction, EKeys::RightMouseButton);
	DesktopInputContext->MapKey(PerspectiveAction, EKeys::V);
	DesktopInputContext->MapKey(SprintAction, EKeys::LeftShift);
	DesktopInputContext->MapKey(InteractAction, EKeys::E);
	DesktopInputContext->MapKey(CloseInteractionAction, EKeys::Escape);
	DesktopInputContext->MapKey(JumpAction, EKeys::SpaceBar);
}

void AEvergreenPlayerCharacter::InstallInputMapping()
{
	if (!DesktopInputContext)
	{
		CreateDesktopInputActions();
	}
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	UEnhancedInputLocalPlayerSubsystem* Subsystem = LocalPlayer
		? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer) : nullptr;
	if (Subsystem)
	{
		Subsystem->AddMappingContext(DesktopInputContext, 0);
	}
	else
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Could not install Evergreen Enhanced Input mapping: controller=%s localPlayer=%s"),
			*GetNameSafe(PlayerController), *GetNameSafe(LocalPlayer));
	}
}

void AEvergreenPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
 PlayerInputComponent->BindKey(EKeys::F10,IE_Pressed,this,&AEvergreenPlayerCharacter::OpenAudioSettings);
 PlayerInputComponent->BindKey(EKeys::M,IE_Pressed,this,&AEvergreenPlayerCharacter::OpenRegionMap);
 PlayerInputComponent->BindKey(EKeys::J,IE_Pressed,this,&AEvergreenPlayerCharacter::OpenRegionMap);
	InstallInputMapping();
	UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Enhanced)
	{
		UE_LOG(LogTemp, Error, TEXT("Evergreen player requires EnhancedInputComponent; received %s"),
			*GetNameSafe(PlayerInputComponent));
		return;
	}
	UE_LOG(LogTemp, Display, TEXT("Evergreen Enhanced Input actions bound for %s"), *GetNameSafe(this));

	Enhanced->BindAction(MoveForwardAction, ETriggerEvent::Triggered, this, &AEvergreenPlayerCharacter::MoveForward);
	Enhanced->BindAction(MoveRightAction, ETriggerEvent::Triggered, this, &AEvergreenPlayerCharacter::MoveRight);
	Enhanced->BindAction(LookYawAction, ETriggerEvent::Triggered, this, &AEvergreenPlayerCharacter::LookYaw);
	Enhanced->BindAction(LookPitchAction, ETriggerEvent::Triggered, this, &AEvergreenPlayerCharacter::LookPitch);
	Enhanced->BindAction(ZoomAction, ETriggerEvent::Triggered, this, &AEvergreenPlayerCharacter::ZoomCamera);
	Enhanced->BindAction(CameraOrbitAction, ETriggerEvent::Started, this, &AEvergreenPlayerCharacter::BeginCameraOrbit);
	Enhanced->BindAction(CameraOrbitAction, ETriggerEvent::Completed, this, &AEvergreenPlayerCharacter::EndCameraOrbit);
	Enhanced->BindAction(CameraOrbitAction, ETriggerEvent::Canceled, this, &AEvergreenPlayerCharacter::EndCameraOrbit);
	Enhanced->BindAction(PerspectiveAction, ETriggerEvent::Started, this, &AEvergreenPlayerCharacter::TogglePerspective);
	Enhanced->BindAction(SprintAction, ETriggerEvent::Started, this, &AEvergreenPlayerCharacter::BeginSprint);
	Enhanced->BindAction(SprintAction, ETriggerEvent::Completed, this, &AEvergreenPlayerCharacter::EndSprint);
	Enhanced->BindAction(SprintAction, ETriggerEvent::Canceled, this, &AEvergreenPlayerCharacter::EndSprint);
	Enhanced->BindAction(InteractAction, ETriggerEvent::Started, this, &AEvergreenPlayerCharacter::Interact);
	Enhanced->BindAction(CloseInteractionAction, ETriggerEvent::Started, this, &AEvergreenPlayerCharacter::CloseInteraction);
	Enhanced->BindAction(JumpAction, ETriggerEvent::Started, this, &AEvergreenPlayerCharacter::BeginJump);
	Enhanced->BindAction(JumpAction, ETriggerEvent::Completed, this, &AEvergreenPlayerCharacter::EndJump);
	Enhanced->BindAction(JumpAction, ETriggerEvent::Canceled, this, &AEvergreenPlayerCharacter::EndJump);
}

void AEvergreenPlayerCharacter::Tick(float DeltaSeconds)
{
	static_cast<void>(DeltaSeconds);
	Super::Tick(DeltaSeconds);
 if(NativeCharacterVisual && FollowCamera)
 {
  const auto* PC=Cast<APlayerController>(GetController());const bool bOwnView=PC && PC->GetViewTarget()==this;
  const bool bHideFromOwner=bOwnView && (bFirstPerson || FVector::Dist(FollowCamera->GetComponentLocation(),GetActorLocation())<100);
  TArray<UPrimitiveComponent*> Parts;NativeCharacterVisual->GetComponents(Parts);for(auto* Part:Parts)Part->SetOwnerNoSee(bHideFromOwner);
 }

 const float Travel=FVector::Dist2D(GetActorLocation(),FootstepPosition);FootstepPosition=GetActorLocation();
 if(Travel<50 && GetVelocity().Size2D()>35 && GetCharacterMovement()->IsMovingOnGround() && !IsHidden())
 {FootstepDistance+=Travel;if(FootstepDistance>85){FootstepDistance=0;const FVector P=GetActorLocation()-FVector(0,0,80);GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->Play(TEXT("Footstep"),EMotelAudioChannel::Effects,.7f,&P);}}

	if (!bLoggedCameraDiagnostics)
	{
		bLoggedCameraDiagnostics = true;
		TArray<AActor*> OverlappingActors;
		GetCapsuleComponent()->GetOverlappingActors(OverlappingActors);
		UE_LOG(LogTemp, Display,
			TEXT("Evergreen camera diagnostic: actor=%s control=%s boomLength=%.1f boom=%s camera=%s capsuleOverlapActors=%d"),
			*GetActorLocation().ToCompactString(),
			*GetControlRotation().ToCompactString(),
			CameraBoom ? CameraBoom->TargetArmLength : -1.0f,
			CameraBoom ? *CameraBoom->GetComponentLocation().ToCompactString() : TEXT("none"),
			FollowCamera ? *FollowCamera->GetComponentLocation().ToCompactString() : TEXT("none"),
			OverlappingActors.Num());
	}
	UpdateLocomotionAnimation();
	UpdateInteractionTarget();
	if (AEvergreenReceptionGameMode* Reception = Cast<AEvergreenReceptionGameMode>(GetWorld()->GetAuthGameMode()))
	{
		if (Controller)
		{
			Reception->ObservePlayer(this, GetActorLocation(), Controller->GetControlRotation());
		}
	}
}

void AEvergreenPlayerCharacter::InstallImportedDoorInteractions()
{
	TArray<AActor*> DoorHinges;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName(TEXT("EvergreenInteractable=Door")), DoorHinges);
	for (AActor* Hinge : DoorHinges)
	{
		if (!IsValid(Hinge) || Hinge->FindComponentByClass<UEvergreenDoorInteractionComponent>())
		{
			if (IsValid(Hinge))
			{
				if (UEvergreenDoorInteractionComponent* Existing =
					Hinge->FindComponentByClass<UEvergreenDoorInteractionComponent>())
				{
					ImportedDoorInteractables.Add(Existing);
				}
			}
			continue;
		}

		UEvergreenDoorInteractionComponent* DoorInteraction =
			NewObject<UEvergreenDoorInteractionComponent>(Hinge, TEXT("EvergreenDoorInteraction"));
		if (DoorInteraction)
		{
			Hinge->AddInstanceComponent(DoorInteraction);
			DoorInteraction->RegisterComponent();
			ImportedDoorInteractables.Add(DoorInteraction);
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Installed reusable door interactions on %d imported hinge actors"),
		ImportedDoorInteractables.Num());
}

void AEvergreenPlayerCharacter::InstallImportedVehicleTarget()
{
	TArray<AActor*> TaggedVehicles;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName(TEXT("EvergreenVehicle=Player")), TaggedVehicles);
	PlayerVehicleTarget.Reset();
	for (AActor* Actor : TaggedVehicles)
	{
		if (AEvergreenPocVehiclePawn* Vehicle = Cast<AEvergreenPocVehiclePawn>(Actor))
		{
			PlayerVehicleTarget = Vehicle;
			break;
		}
	}
	UE_LOG(LogTemp, Display, TEXT("Evergreen player vehicle: %s"),
		PlayerVehicleTarget.IsValid() ? *PlayerVehicleTarget->GetName() : TEXT("not tagged in the motel map"));
}

UObject* AEvergreenPlayerCharacter::FindInteractableInHierarchy(AActor* Actor) const
{
	for (AActor* CurrentActor = Actor; CurrentActor; CurrentActor = CurrentActor->GetAttachParentActor())
	{
		TArray<UActorComponent*> Components;
		CurrentActor->GetComponents(Components);
		for (UActorComponent* Component : Components)
		{
			if (IsValid(Component) && Component->GetClass()->ImplementsInterface(UEvergreenInteractable::StaticClass()))
			{
				return Component;
			}
		}
	}
	return nullptr;
}

void AEvergreenPlayerCharacter::UpdateInteractionTarget()
{
	if (IsHidden() || !IsPlayerControlled())
	{
		CurrentInteractable.Reset();
		CurrentVehicleTarget.Reset();
		if (GEngine) GEngine->RemoveOnScreenDebugMessage(381942);
		return;
	}

	AEvergreenReceptionGameMode* Reception = Cast<AEvergreenReceptionGameMode>(GetWorld()->GetAuthGameMode());
	if (Reception)
	{
		Reception->SetWorldPrompt(FString());
	}

	if ((FrontDeskWidget && FrontDeskWidget->IsInViewport()) || !FollowCamera || !GetWorld())
	{
		CurrentInteractable.Reset();
		CurrentVehicleTarget.Reset();
		if (GEngine) GEngine->RemoveOnScreenDebugMessage(381942);
		return;
	}
	CurrentVehicleTarget.Reset();

	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EvergreenDoorInteraction), true, this);
	// Use the character's head/chest as the interaction origin. Starting from the
	// camera makes the third-person boom consume most of the 3.5m reach and leaves
	// the player standing at a door without a prompt.
	const FVector Start = GetActorLocation() + FVector(0.0f, 0.0f, 62.0f);
	const FVector ViewDirection = FollowCamera->GetForwardVector().GetSafeNormal();
	const FVector End = Start + ViewDirection * 500.0f;
	UObject* Candidate = nullptr;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, QueryParams))
	{
		Candidate = FindInteractableInHierarchy(Hit.GetActor());
	}

	if (!Candidate || !IEvergreenInteractable::Execute_CanInteract(Candidate, this))
	{
		// Imported Unity frames sometimes intercept the center camera ray. Keep a
		// small cached set of nearby doors and accept the closest one the player
		// is facing. This works from either side without scanning every level actor
		// every frame or allowing interaction through a wall at a distance.
		float BestScore = TNumericLimits<float>::Max();
		float BestDistance = 0.0f;
		AActor* BestDoorOwner = nullptr;
		UObject* BestDoor = nullptr;
		for (const TWeakObjectPtr<UObject>& WeakDoor : ImportedDoorInteractables)
		{
			UObject* Door = WeakDoor.Get();
			if (!IsValid(Door) || !Door->GetClass()->ImplementsInterface(UEvergreenInteractable::StaticClass()) ||
				!IEvergreenInteractable::Execute_CanInteract(Door, this))
			{
				continue;
			}

			AActor* DoorOwner = Door->GetTypedOuter<AActor>();
			if (!DoorOwner)
			{
				continue;
			}
			const FVector ToDoor = DoorOwner->GetActorLocation() - GetActorLocation();
			const float Distance = ToDoor.Size();
			if (Distance <= KINDA_SMALL_NUMBER)
			{
				continue;
			}
			const float Facing = FVector::DotProduct(ViewDirection, ToDoor / Distance);
			if (Facing < 0.1f)
			{
				continue;
			}

			const float Score = Distance + (1.0f - Facing) * 80.0f;
			if (Score < BestScore)
			{
				BestScore = Score;
				BestDistance = Distance;
				BestDoorOwner = DoorOwner;
				BestDoor = Door;
			}
		}

		// At most one extra trace per frame: reject doors behind walls while
		// allowing the imported frame/leaf to count as a clear line of sight.
		if (BestDoor && BestDoorOwner)
		{
			FHitResult DoorVisibilityHit;
			const FVector DoorAimPoint = BestDoorOwner->GetActorLocation() + FVector(0.0f, 0.0f, 62.0f);
			if (!GetWorld()->LineTraceSingleByChannel(DoorVisibilityHit, Start,
				DoorAimPoint, ECC_Visibility, QueryParams))
			{
				Candidate = BestDoor;
			}
			else
			{
				UObject* HitInteractable = FindInteractableInHierarchy(DoorVisibilityHit.GetActor());
				const float RemainingToDoor = FVector::Distance(Start, DoorAimPoint) - DoorVisibilityHit.Distance;
				if (HitInteractable == BestDoor || RemainingToDoor <= 85.0f || BestDistance <= 140.0f)
				{
					Candidate = BestDoor;
				}
			}
		}
	}

	if (Candidate && IEvergreenInteractable::Execute_CanInteract(Candidate, this))
	{
		CurrentInteractable = Candidate;
		const FString Prompt = IEvergreenInteractable::Execute_GetInteractionPrompt(Candidate, this).ToString();
		if (Reception)
		{
			Reception->SetWorldPrompt(Prompt);
		}
		else if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(381942, 0.0f, FColor(238, 242, 232), Prompt);
		}
		return;
	}

	if (PlayerVehicleTarget.IsValid())
	{
		const FVector ToVehicle = PlayerVehicleTarget->GetActorLocation() - GetActorLocation();
		const float Distance = ToVehicle.Size();
		const float Facing = Distance > KINDA_SMALL_NUMBER
			? FVector::DotProduct(FollowCamera->GetForwardVector(),
				(PlayerVehicleTarget->GetActorLocation() - FollowCamera->GetComponentLocation()).GetSafeNormal())
			: -1.0f;
		if (Distance <= 440.0f && Facing > -0.05f)
		{
			CurrentVehicleTarget = PlayerVehicleTarget;
			CurrentInteractable.Reset();
			if (GEngine)
			{
				GEngine->AddOnScreenDebugMessage(381942, 0.0f, FColor(238, 242, 232),
					TEXT("E  Drive your sedan"));
			}
			return;
		}
	}

	if (!CurrentVehicleTarget.IsValid())
	{
		CurrentInteractable.Reset();
		if (GEngine) GEngine->RemoveOnScreenDebugMessage(381942);
	}
}

void AEvergreenPlayerCharacter::MoveForward(const FInputActionValue& Value)
{
	if (FrontDeskWidget && FrontDeskWidget->IsInViewport()) return;
	const float Axis = Value.Get<float>();
	if (FMath::Abs(Axis) < InputDeadZone || !Controller)
	{
		return;
	}
	UE_LOG(LogTemp, VeryVerbose, TEXT("MoveForward axis=%.3f controller=%s mode=%s"), Axis,
		*GetNameSafe(Controller), GetCharacterMovement()
			? *UEnum::GetValueAsString(GetCharacterMovement()->MovementMode) : TEXT("none"));
	const FRotator Yaw(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Axis);
}

void AEvergreenPlayerCharacter::MoveRight(const FInputActionValue& Value)
{
	if (FrontDeskWidget && FrontDeskWidget->IsInViewport()) return;
	const float Axis = Value.Get<float>();
	if (FMath::Abs(Axis) < InputDeadZone || !Controller)
	{
		return;
	}
	const FRotator Yaw(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis);
}

void AEvergreenPlayerCharacter::Interact(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	if (FrontDeskWidget && FrontDeskWidget->IsInViewport())
	{
		return;
	}
	UpdateInteractionTarget();
	if (AEvergreenReceptionGameMode* Mode = GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>())
	{
		if (Mode->TryNarrativeInteraction(this))
		{
			return;
		}
		if (Mode->TryServiceRoom(this))
		{
			return;
		}
	}
	if (AEvergreenPocVehiclePawn* Vehicle = CurrentVehicleTarget.Get())
	{
		EnterVehicle(Vehicle);
		return;
	}
	if (UObject* Interactable = CurrentInteractable.Get())
	{
		if (IEvergreenInteractable::Execute_CanInteract(Interactable, this))
		{
			IEvergreenInteractable::Execute_Interact(Interactable, this);
		}
		return;
	}
	if (AEvergreenReceptionGameMode* Reception = Cast<AEvergreenReceptionGameMode>(GetWorld()->GetAuthGameMode()))
	{
		Reception->TryOpenDesk(this);
		return;
	}
	TArray<AActor*> Markers;
	UGameplayStatics::GetAllActorsWithTag(GetWorld(), FName(TEXT("EvergreenInteractable=FrontDesk")), Markers);
	AActor* Nearest = nullptr;
	float NearestDistance = 350.0f;
	for (AActor* Marker : Markers)
	{
		const float Distance = FVector::Dist(GetActorLocation(), Marker->GetActorLocation());
		if (Distance < NearestDistance)
		{
			NearestDistance = Distance;
			Nearest = Marker;
		}
	}
	if (Nearest)
	{
		OpenFrontDesk();
		return;
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::White, TEXT("Move near the reception computer, a door or sedan and press E."));
	}
}

bool AEvergreenPlayerCharacter::EnterVehicle(AEvergreenPocVehiclePawn* Vehicle)
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!IsValid(Vehicle) || !PlayerController ||
		FVector::DistSquared(GetActorLocation(), Vehicle->GetActorLocation()) > FMath::Square(440.0f))
	{
		return false;
	}
	UE_LOG(LogTemp, Display, TEXT("Entering player vehicle %s at distance %.1f cm"),
		*GetNameSafe(Vehicle), FVector::Distance(GetActorLocation(), Vehicle->GetActorLocation()));
	if(PushedCart.IsValid() && PushedCart->GetAttachParentActor()==this){PushedCart->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);PushedCart.Reset();}
 Vehicle->SetPreviousDriver(this);
	Vehicle->SetVehicleInputLocked(false);
	SetActorHiddenInGame(true);
	SetMetaHumanVisualHidden(true);
	SetActorEnableCollision(false);
	ClearMovementInput();
	GetCharacterMovement()->DisableMovement();
	RemoveInputMapping();
	Vehicle->SetSeatedDriverVisible(true);
	PlayerController->Possess(Vehicle);
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::White,
			TEXT("Driving your sedan: W/S accelerate/reverse, A/D steer, Space brake, E exit."));
	}
	return true;
}

void AEvergreenPlayerCharacter::OpenFrontDesk()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	UGameInstance* GameInstance = GetGameInstance();
	UEvergreenBusinessSubsystem* BusinessSubsystem = GameInstance
		? GameInstance->GetSubsystem<UEvergreenBusinessSubsystem>() : nullptr;
	if (!PlayerController || !BusinessSubsystem)
	{
		return;
	}
	if (!FrontDeskWidget)
	{
		FrontDeskWidget = CreateWidget<UEvergreenProofOfConceptWidget>(PlayerController,
			UEvergreenProofOfConceptWidget::StaticClass());
	}
	if (!FrontDeskWidget)
	{
		return;
	}
	FrontDeskWidget->Configure(BusinessSubsystem, FName(TEXT("property:RoadsideMotel")));
	FrontDeskWidget->AddToViewport(20);
	PlayerController->SetShowMouseCursor(true);
	FInputModeGameAndUI InputMode;
	InputMode.SetWidgetToFocus(FrontDeskWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	PlayerController->SetInputMode(InputMode);
	ClearMovementInput();
}

void AEvergreenPlayerCharacter::CloseInteraction(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	if (FrontDeskWidget && FrontDeskWidget->IsInViewport())
	{
		FrontDeskWidget->CloseFromPlayer();
		FrontDeskWidget = nullptr;
		ClearMovementInput();
		return;
	}
	if (AEvergreenReceptionGameMode* Reception = Cast<AEvergreenReceptionGameMode>(GetWorld()->GetAuthGameMode()))
	{
		if (Reception->CloseDesk()) return;
	}
	TogglePause();
}

void AEvergreenPlayerCharacter::TogglePause()
{
	APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!PlayerController || (FrontDeskWidget && FrontDeskWidget->IsInViewport()))
	{
		return;
	}
	bPausedByPlayer = !bPausedByPlayer;
	UGameplayStatics::SetGamePaused(this, bPausedByPlayer);
	PlayerController->SetShowMouseCursor(false);
	PlayerController->SetInputMode(FInputModeGameOnly());
	if (bPausedByPlayer && GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3600.0f, FColor::White,
			TEXT("Paused — press Escape to resume."));
	}
	else if (GEngine)
	{
		GEngine->RemoveOnScreenDebugMessage(-1);
	}
}

void AEvergreenPlayerCharacter::LookYaw(const FInputActionValue& Value)
{
	if ((!FrontDeskWidget || !FrontDeskWidget->IsInViewport()) && FMath::Abs(Value.Get<float>()) > KINDA_SMALL_NUMBER)
	{
		AddControllerYawInput(Value.Get<float>() * CameraSensitivity);
	}
}

void AEvergreenPlayerCharacter::LookPitch(const FInputActionValue& Value)
{
	if ((!FrontDeskWidget || !FrontDeskWidget->IsInViewport()) && FMath::Abs(Value.Get<float>()) > KINDA_SMALL_NUMBER)
	{
		AddControllerPitchInput(Value.Get<float>() * CameraSensitivity);
	}
}

void AEvergreenPlayerCharacter::ZoomCamera(const FInputActionValue& Value)
{
	const float ZoomInput = Value.Get<float>();
	if (FMath::Abs(ZoomInput) <= KINDA_SMALL_NUMBER)
	{
		return;
	}
	if (bFirstPerson && FollowCamera)
	{
		FollowCamera->SetFieldOfView(FMath::Clamp(FollowCamera->FieldOfView - ZoomInput * 2.5f, 60.0f, 100.0f));
	}
	else if (CameraBoom)
	{
		CameraBoom->TargetArmLength = FMath::Clamp(CameraBoom->TargetArmLength -
			ZoomInput * CameraZoomStep, MinimumCameraDistance, MaximumCameraDistance);
	}
}

void AEvergreenPlayerCharacter::BeginCameraOrbit(const FInputActionValue& Value)
{
	bCameraOrbitHeld = Value.Get<bool>();
}

void AEvergreenPlayerCharacter::EndCameraOrbit(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	bCameraOrbitHeld = false;
}

void AEvergreenPlayerCharacter::TogglePerspective(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	bFirstPerson = !bFirstPerson;
	if (CameraBoom)
	{
		CameraBoom->TargetArmLength = bFirstPerson ? 0.0f : 340.0f;
		CameraBoom->SocketOffset = FVector(0.0f, 0.0f, bFirstPerson ? 72.0f : 58.0f);
	}
	if (FollowCamera && !bFirstPerson)
	{
		FollowCamera->SetFieldOfView(90.0f);
	}
}

void AEvergreenPlayerCharacter::BeginSprint(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	bSprinting = true;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = RunSpeed;
	}
}

void AEvergreenPlayerCharacter::EndSprint(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	bSprinting = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = WalkSpeed;
	}
}

void AEvergreenPlayerCharacter::BeginJump(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	if ((!FrontDeskWidget || !FrontDeskWidget->IsInViewport()) && !bPausedByPlayer)
	{
		Jump();
	}
}

void AEvergreenPlayerCharacter::EndJump(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	StopJumping();
}

void AEvergreenPlayerCharacter::ClearMovementInput()
{
	ConsumeMovementInputVector();
	bCameraOrbitHeld = false;
	bSprinting = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->MaxWalkSpeed = WalkSpeed;
	}
	if (APlayerController* PlayerController = Cast<APlayerController>(GetController()))
	{
		PlayerController->SetIgnoreMoveInput(false);
	}
}

void AEvergreenPlayerCharacter::UpdateLocomotionAnimation()
{
 if(bCleaningPerformance || bDinerSeated)return;
	USkeletalMeshComponent* CharacterMeshComponent = GetMesh();
	if (!CharacterMeshComponent || !CharacterMeshComponent->GetSkeletalMeshAsset() || !IdleAnimation)
	{
		return;
	}

	const float PlanarSpeed = GetVelocity().Size2D();
 if(PushedCart.IsValid() && PushedCart->GetAttachParentActor()==this)
 {
  if(!PushIdle)PushIdle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Evergreen/Characters/Animation/AN_MotelPushCartIdle.AN_MotelPushCartIdle"));
  if(!PushWalk)PushWalk=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Evergreen/Characters/Animation/AN_MotelPushCartWalk.AN_MotelPushCartWalk"));
  UAnimSequence* Motion=PlanarSpeed>10?PushWalk.Get():PushIdle.Get();
  if(Motion && ActiveLocomotionAnimation!=Motion){ActiveLocomotionAnimation=Motion;GetMesh()->PlayAnimation(Motion,true);}
  GetMesh()->GlobalAnimRateScale=PlanarSpeed>10?.85f:1.f;GetCharacterMovement()->MaxWalkSpeed=135;return;
 }
 if(PushedCart.IsValid()){PushedCart.Reset();GetCharacterMovement()->MaxWalkSpeed=bSprinting?RunSpeed:WalkSpeed;ActiveLocomotionAnimation=nullptr;}

	if (LocomotionBlendSpace)
	{
		UAnimSingleNodeInstance* Instance = CharacterMeshComponent->GetSingleNodeInstance();
		if (!Instance || Instance->GetAnimationAsset() != LocomotionBlendSpace)
		{
			CharacterMeshComponent->PlayAnimation(LocomotionBlendSpace, true);
			Instance = CharacterMeshComponent->GetSingleNodeInstance();
		}
		if (Instance) Instance->SetBlendSpacePosition(FVector(FMath::Clamp(PlanarSpeed / RunSpeed * 100.0f, 0.0f, 100.0f), 0, 0));
		CharacterMeshComponent->GlobalAnimRateScale = 1.0f;
		return;
	}
	UAnimSequence* DesiredAnimation = IdleAnimation;
	float PlaybackRate = 1.0f;
	if (GetCharacterMovement() && !GetCharacterMovement()->IsFalling() && PlanarSpeed >= 25.0f)
	{
		const bool bShouldRun = bSprinting || PlanarSpeed > WalkSpeed + 10.0f;
		DesiredAnimation = bShouldRun ? RunAnimation : WalkAnimation;
		if (!DesiredAnimation)
		{
			DesiredAnimation = IdleAnimation;
		}
		const float ReferenceSpeed = bShouldRun ? RunSpeed : WalkSpeed;
		PlaybackRate = FMath::Clamp(PlanarSpeed / FMath::Max(ReferenceSpeed, 1.0f), 0.6f, 1.45f);
	}

	if (!DesiredAnimation)
	{
		return;
	}
	if (ActiveLocomotionAnimation != DesiredAnimation ||
		CharacterMeshComponent->GetAnimationMode() != EAnimationMode::AnimationSingleNode)
	{
		ActiveLocomotionAnimation = DesiredAnimation;
		CharacterMeshComponent->PlayAnimation(DesiredAnimation, true);
	}
	CharacterMeshComponent->GlobalAnimRateScale = PlaybackRate;
}

void AEvergreenPlayerCharacter::OnApplicationDeactivated()
{
	ClearMovementInput();
	bCameraOrbitHeld = false;
}

void AEvergreenPlayerCharacter::ApplyReceptionCameraDistance(float Distance)
{
	CameraBoom->TargetArmLength = Distance;
}

void AEvergreenPlayerCharacter::SetDesignatedVehicle(AEvergreenPocVehiclePawn* Vehicle)
{
	PlayerVehicleTarget = Vehicle;
	CurrentVehicleTarget.Reset();
}

void AEvergreenPlayerCharacter::AnimateSpeech(const FString& ClipName)
{ EvergreenMotelSample::PlayFacialPerformance(NativeCharacterVisual, ClipName, FacialSpeechTimer); }

void AEvergreenPlayerCharacter::OpenAudioSettings(){if(auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>())M->ToggleAudioSettings();}
void AEvergreenPlayerCharacter::SetCleaningAnimation(bool bCleaning)
{
 bCleaningPerformance=bCleaning;
 if(bCleaning){ClearMovementInput();if(auto* A=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Evergreen/Characters/Animation/AN_MotelCleaning.AN_MotelCleaning")))GetMesh()->PlayAnimation(A,true);}
 else{ActiveLocomotionAnimation=nullptr;GetMesh()->PlayAnimation(LocomotionBlendSpace?static_cast<UAnimationAsset*>(LocomotionBlendSpace):IdleAnimation,true);}
}

void AEvergreenPlayerCharacter::OpenRegionMap(){if(auto* Mode=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>())Mode->ToggleRegionalMap();}

void AEvergreenPlayerCharacter::SetDinerSeated(bool bSeat)
{
 bDinerSeated=bSeat;GetCharacterMovement()->StopMovementImmediately();
 GetCapsuleComponent()->SetCollisionEnabled(bSeat?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);
 if(bSeat)
 {
  GetCharacterMovement()->DisableMovement();
  if(auto* Pose=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Evergreen/Characters/Animation/AN_DinerSeated.AN_DinerSeated")))GetMesh()->PlayAnimation(Pose,true);
 }
 else {GetCharacterMovement()->SetMovementMode(MOVE_Walking);ActiveLocomotionAnimation=nullptr;UpdateLocomotionAnimation();}
}
