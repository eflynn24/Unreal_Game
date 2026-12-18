#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "EvergreenGameMode.generated.h"

UCLASS()
class EVERGREENVENTURES_API AEvergreenGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AEvergreenGameMode();
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void RestartPlayer(AController* NewPlayer) override;
};
