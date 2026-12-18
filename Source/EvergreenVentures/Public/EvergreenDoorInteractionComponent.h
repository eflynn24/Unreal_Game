#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/PrimitiveComponent.h"
#include "EvergreenInteractable.h"
#include "EvergreenDoorInteractionComponent.generated.h"

/** Reusable hinged-door interaction. Attach to the pivot actor; the door leaf and its collision stay beneath it. */
UCLASS(Blueprintable, ClassGroup=(Evergreen), meta=(BlueprintSpawnableComponent))
class EVERGREENVENTURES_API UEvergreenDoorInteractionComponent : public UActorComponent, public IEvergreenInteractable
{
	GENERATED_BODY()

public:
	UEvergreenDoorInteractionComponent();
	void OpenForPassage(AActor* Interactor);
	bool IsPassageClear() const { return bIsOpen && !bIsMoving; }

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType,
		FActorComponentTickFunction* ThisTickFunction) override;

	virtual FText GetInteractionPrompt_Implementation(AActor* Interactor) const override;
	virtual bool CanInteract_Implementation(AActor* Interactor) const override;
	virtual void Interact_Implementation(AActor* Interactor) override;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Door", meta=(ClampMin="45.0", ClampMax="150.0"))
	float OpenAngleDegrees = 105.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Door", meta=(ClampMin="45.0", ClampMax="720.0"))
	float RotationSpeedDegreesPerSecond = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Door", meta=(ClampMin="100.0", ClampMax="500.0"))
	float InteractionDistance = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Door")
	bool bReverseSwingFromInteractorSide = true;

private:
	bool WouldOverlapInteractor(const AActor* Interactor, const FRotator& ProposedOwnerRotation) const;
	void SetDoorPawnCollisionIgnored(bool bIgnored);

	struct FPawnCollisionResponse
	{
		TWeakObjectPtr<UPrimitiveComponent> Component;
		ECollisionResponse Response = ECR_Block;
	};
	TArray<FPawnCollisionResponse> OriginalPawnCollisionResponses;

	FRotator ClosedRotation = FRotator::ZeroRotator;
	FRotator TargetRotation = FRotator::ZeroRotator;
	TWeakObjectPtr<AActor> LastInteractor;
	bool bIsOpen = false;
	bool bIsMoving = false;
	bool bIsClosing = false;
};
