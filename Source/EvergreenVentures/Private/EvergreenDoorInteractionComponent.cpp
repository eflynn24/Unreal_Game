#include "EvergreenDoorInteractionComponent.h"
#include "EvergreenMotelAudioSubsystem.h"
#include "Engine/World.h"
#include "Engine/GameInstance.h"

#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/Engine.h"
#include "GameFramework/Actor.h"

UEvergreenDoorInteractionComponent::UEvergreenDoorInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void UEvergreenDoorInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	if (const AActor* Owner = GetOwner())
	{
		ClosedRotation = Owner->GetActorRotation();
		TargetRotation = ClosedRotation;
	}
}

void UEvergreenDoorInteractionComponent::TickComponent(float DeltaTime, ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	AActor* Owner = GetOwner();
	if (!Owner || !bIsMoving)
	{
		SetComponentTickEnabled(false);
		return;
	}

	const FRotator CurrentRotation = Owner->GetActorRotation();
	const FRotator NextRotation = FMath::RInterpConstantTo(
		CurrentRotation, TargetRotation, DeltaTime, RotationSpeedDegreesPerSecond);
	if (bIsClosing && WouldOverlapInteractor(LastInteractor.Get(), NextRotation))
	{
		// Keep the leaf open if closing it would sweep through the player. Opening
		// deliberately ignores the player capsule so a close approach cannot leave
		// the door wedged halfway across the room entrance.
		TargetRotation = CurrentRotation;
		bIsMoving = false;
		bIsOpen = true;
		bIsClosing = false;
		SetDoorPawnCollisionIgnored(true);
		SetComponentTickEnabled(false);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 2.0f, FColor::White,
				TEXT("Move clear of the doorway before closing the door."));
		}
		return;
	}

	Owner->SetActorRotation(NextRotation, ETeleportType::TeleportPhysics);
	if (NextRotation.Equals(TargetRotation, 0.5f))
	{
		Owner->SetActorRotation(TargetRotation, ETeleportType::TeleportPhysics);
		UE_LOG(LogTemp, Display, TEXT("Evergreen door %s %s"), *Owner->GetActorNameOrLabel(),
			bIsClosing ? TEXT("closed") : TEXT("opened"));
		bIsMoving = false;
		if (bIsClosing)
		{
			SetDoorPawnCollisionIgnored(false);
		}
		else
		{
			SetDoorPawnCollisionIgnored(true);
		}
		bIsClosing = false;
		SetComponentTickEnabled(false);
	}
}

void UEvergreenDoorInteractionComponent::SetDoorPawnCollisionIgnored(bool bIgnored)
{
	AActor* Owner = GetOwner();
	if (!Owner)
	{
		return;
	}

	TArray<AActor*> DoorParts;
	DoorParts.Add(Owner);
	Owner->GetAttachedActors(DoorParts, false, true);
	for (AActor* DoorPart : DoorParts)
	{
		if (!IsValid(DoorPart))
		{
			continue;
		}
		TArray<UPrimitiveComponent*> Primitives;
		DoorPart->GetComponents<UPrimitiveComponent>(Primitives);
		for (UPrimitiveComponent* Primitive : Primitives)
		{
			if (!IsValid(Primitive) || !Primitive->IsQueryCollisionEnabled())
			{
				continue;
			}
			if (bIgnored)
			{
				const bool bAlreadyCached = OriginalPawnCollisionResponses.ContainsByPredicate(
					[Primitive](const FPawnCollisionResponse& Entry)
					{
						return Entry.Component.Get() == Primitive;
					});
				if (!bAlreadyCached)
				{
					FPawnCollisionResponse& Entry = OriginalPawnCollisionResponses.AddDefaulted_GetRef();
					Entry.Component = Primitive;
					Entry.Response = Primitive->GetCollisionResponseToChannel(ECC_Pawn);
				}
				Primitive->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
			}
			else
			{
				const int32 ResponseIndex = OriginalPawnCollisionResponses.IndexOfByPredicate(
					[Primitive](const FPawnCollisionResponse& Entry)
					{
						return Entry.Component.Get() == Primitive;
					});
				if (ResponseIndex != INDEX_NONE)
				{
					Primitive->SetCollisionResponseToChannel(ECC_Pawn,
						OriginalPawnCollisionResponses[ResponseIndex].Response);
					OriginalPawnCollisionResponses.RemoveAtSwap(ResponseIndex);
				}
			}
		}
	}
}

bool UEvergreenDoorInteractionComponent::WouldOverlapInteractor(
	const AActor* Interactor, const FRotator& ProposedOwnerRotation) const
{
	AActor* Owner = GetOwner();
	if (!Owner || !IsValid(Interactor))
	{
		return false;
	}

	UCapsuleComponent* InteractorCapsule = Interactor->FindComponentByClass<UCapsuleComponent>();
	if (!InteractorCapsule || !InteractorCapsule->IsQueryCollisionEnabled())
	{
		return false;
	}

	const FTransform CurrentOwnerTransform = Owner->GetActorTransform();
	FTransform ProposedOwnerTransform = CurrentOwnerTransform;
	ProposedOwnerTransform.SetRotation(ProposedOwnerRotation.Quaternion());
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(EvergreenDoorPawnClearance), false, Interactor);

	TArray<AActor*> DoorParts;
	DoorParts.Add(Owner);
	Owner->GetAttachedActors(DoorParts, false, true);
	for (const AActor* DoorPart : DoorParts)
	{
		if (!IsValid(DoorPart))
		{
			continue;
		}

		TArray<UPrimitiveComponent*> PrimitiveComponents;
		DoorPart->GetComponents<UPrimitiveComponent>(PrimitiveComponents);
		for (UPrimitiveComponent* DoorPrimitive : PrimitiveComponents)
		{
			if (!IsValid(DoorPrimitive) || !DoorPrimitive->IsQueryCollisionEnabled())
			{
				continue;
			}

			const FTransform RelativeToHinge =
				DoorPrimitive->GetComponentTransform().GetRelativeTransform(CurrentOwnerTransform);
			const FTransform ProposedDoorTransform = RelativeToHinge * ProposedOwnerTransform;
			if (InteractorCapsule->ComponentOverlapComponent(DoorPrimitive,
				ProposedDoorTransform.GetLocation(), ProposedDoorTransform.GetRotation(), QueryParams))
			{
				return true;
			}
		}
	}
	return false;
}

FText UEvergreenDoorInteractionComponent::GetInteractionPrompt_Implementation(AActor* Interactor) const
{
	static_cast<void>(Interactor);
	return bIsOpen
		? FText::FromString(TEXT("E  Close door"))
		: FText::FromString(TEXT("E  Open door"));
}

bool UEvergreenDoorInteractionComponent::CanInteract_Implementation(AActor* Interactor) const
{
	const AActor* Owner = GetOwner();
	return Owner && Interactor && !bIsMoving &&
		FVector::DistSquared(Owner->GetActorLocation(), Interactor->GetActorLocation()) <=
		FMath::Square(InteractionDistance);
}

void UEvergreenDoorInteractionComponent::Interact_Implementation(AActor* Interactor)
{
	AActor* Owner = GetOwner();
	if (!Owner || !IEvergreenInteractable::Execute_CanInteract(this, Interactor))
	{
		return;
	}
	LastInteractor = Interactor;
 const FVector P=Owner->GetActorLocation()+FVector(0,0,90);if(auto* GI=GetWorld()->GetGameInstance())GI->GetSubsystem<UEvergreenMotelAudioSubsystem>()->Play(TEXT("DoorLatch"),EMotelAudioChannel::Effects,.65f,&P);

	if (bIsOpen)
	{
		bIsClosing = true;
		TargetRotation = ClosedRotation;
		bIsOpen = false;
	}
	else
	{
		bIsClosing = false;
		float SwingSign = 1.0f;
		if (bReverseSwingFromInteractorSide && Interactor)
		{
			const FVector ToInteractor = (Interactor->GetActorLocation() - Owner->GetActorLocation()).GetSafeNormal2D();
			const float Side = FVector::DotProduct(Owner->GetActorForwardVector(), ToInteractor);
			SwingSign = Side >= 0.0f ? -1.0f : 1.0f;
		}
		TargetRotation = ClosedRotation;
		TargetRotation.Yaw = FRotator::NormalizeAxis(ClosedRotation.Yaw + SwingSign * OpenAngleDegrees);
		bIsOpen = true;
		SetDoorPawnCollisionIgnored(true);
	}

	bIsMoving = true;
	SetComponentTickEnabled(true);
}

void UEvergreenDoorInteractionComponent::OpenForPassage(AActor* Interactor)
{
	if (!bIsOpen && !bIsMoving)
	{
		Interact_Implementation(Interactor);
	}
}
