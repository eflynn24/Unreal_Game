#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EvergreenDinerDoor.generated.h"
class UStaticMeshComponent;
class UEvergreenDoorInteractionComponent;
/** Hinged diner doors use the same tested interaction as motel room doors. */
UCLASS()
class EVERGREENVENTURES_API AEvergreenDinerDoor : public AActor
{
 GENERATED_BODY()
public:
 AEvergreenDinerDoor();
 UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Leaf;
 UPROPERTY(VisibleAnywhere) TObjectPtr<UEvergreenDoorInteractionComponent> Interaction;
};
