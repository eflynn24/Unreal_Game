#pragma once

#include "GameFramework/Actor.h"
#include "EvergreenMotelKeyring.generated.h"

UCLASS()
class EVERGREENVENTURES_API AEvergreenMotelKeyring : public AActor
{
	GENERATED_BODY()

public:
	AEvergreenMotelKeyring();
	void GiveTo(class USkeletalMeshComponent* RecipientMesh);

private:
	UPROPERTY(VisibleAnywhere) TObjectPtr<class USceneComponent> Root;
};
