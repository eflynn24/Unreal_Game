#include "EvergreenPlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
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

AEvergreenPlayerCharacter::AEvergreenPlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 88.0f);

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
		Movement->MaxWalkSpeed = WalkSpeed;
		Movement->MaxAcceleration = 1800.0f;
		Movement->BrakingDecelerationWalking = 1800.0f;
		Movement->GroundFriction = 8.0f;
		Movement->bOrientRotationToMovement = true;
		Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
		Movement->bUseControllerDesiredRotation = false;
		Movement->bIgnoreBaseRotation = true;
	}

}

void AEvergreenPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();
	ApplicationDeactivateHandle = FCoreDelegates::ApplicationWillDeactivateDelegate.AddUObject(
		this, &AEvergreenPlayerCharacter::OnApplicationDeactivated);
	ApplicationReactivateHandle = FCoreDelegates::ApplicationHasReactivatedDelegate.AddUObject(
		this, &AEvergreenPlayerCharacter::OnApplicationDeactivated);
	InstallInputMapping();
	ClearMovementInput();
}

void AEvergreenPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	FCoreDelegates::ApplicationWillDeactivateDelegate.Remove(ApplicationDeactivateHandle);
	FCoreDelegates::ApplicationHasReactivatedDelegate.Remove(ApplicationReactivateHandle);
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
	Super::EndPlay(EndPlayReason);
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

	MoveForwardAction->ValueType = EInputActionValueType::Axis1D;
	MoveRightAction->ValueType = EInputActionValueType::Axis1D;
	LookYawAction->ValueType = EInputActionValueType::Axis1D;
	LookPitchAction->ValueType = EInputActionValueType::Axis1D;
	ZoomAction->ValueType = EInputActionValueType::Axis1D;
	CameraOrbitAction->ValueType = EInputActionValueType::Boolean;
	PerspectiveAction->ValueType = EInputActionValueType::Boolean;
	SprintAction->ValueType = EInputActionValueType::Boolean;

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
}

void AEvergreenPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	InstallInputMapping();
	UEnhancedInputComponent* Enhanced = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Enhanced)
	{
		return;
	}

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
}

void AEvergreenPlayerCharacter::MoveForward(const FInputActionValue& Value)
{
	const float Axis = Value.Get<float>();
	if (FMath::Abs(Axis) < InputDeadZone || !Controller)
	{
		return;
	}
	const FRotator Yaw(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::X), Axis);
}

void AEvergreenPlayerCharacter::MoveRight(const FInputActionValue& Value)
{
	const float Axis = Value.Get<float>();
	if (FMath::Abs(Axis) < InputDeadZone || !Controller)
	{
		return;
	}
	const FRotator Yaw(0.0f, Controller->GetControlRotation().Yaw, 0.0f);
	AddMovementInput(FRotationMatrix(Yaw).GetUnitAxis(EAxis::Y), Axis);
}

void AEvergreenPlayerCharacter::LookYaw(const FInputActionValue& Value)
{
	if (bCameraOrbitHeld && FMath::Abs(Value.Get<float>()) > KINDA_SMALL_NUMBER)
	{
		AddControllerYawInput(Value.Get<float>() * CameraSensitivity);
	}
}

void AEvergreenPlayerCharacter::LookPitch(const FInputActionValue& Value)
{
	if (bCameraOrbitHeld && FMath::Abs(Value.Get<float>()) > KINDA_SMALL_NUMBER)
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
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = RunSpeed;
	}
}

void AEvergreenPlayerCharacter::EndSprint(const FInputActionValue& Value)
{
	static_cast<void>(Value);
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->MaxWalkSpeed = WalkSpeed;
	}
}

void AEvergreenPlayerCharacter::ClearMovementInput()
{
	ConsumeMovementInputVector();
	bCameraOrbitHeld = false;
	if (UCharacterMovementComponent* Movement = GetCharacterMovement())
	{
		Movement->StopMovementImmediately();
		Movement->MaxWalkSpeed = WalkSpeed;
	}
}

void AEvergreenPlayerCharacter::OnApplicationDeactivated()
{
	ClearMovementInput();
	bCameraOrbitHeld = false;
}
