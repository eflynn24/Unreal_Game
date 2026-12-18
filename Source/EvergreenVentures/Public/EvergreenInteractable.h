#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "EvergreenInteractable.generated.h"

UINTERFACE(BlueprintType)
class EVERGREENVENTURES_API UEvergreenInteractable : public UInterface
{
	GENERATED_BODY()
};

/** Shared interaction contract for doors, desks, vehicles, carts, and future gameplay objects. */
class EVERGREENVENTURES_API IEvergreenInteractable
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	FText GetInteractionPrompt(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	bool CanInteract(AActor* Interactor) const;

	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category="Interaction")
	void Interact(AActor* Interactor);
};
