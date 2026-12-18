#include "EvergreenGameMode.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenPlayerCharacter.h"
#include "Engine/World.h"
#include "GameFramework/PlayerStart.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AEvergreenGameMode::AEvergreenGameMode()
{
	DefaultPawnClass = AEvergreenPlayerCharacter::StaticClass();
	static ConstructorHelpers::FClassFinder<AEvergreenPlayerCharacter> PlayableCharacterBlueprint(
		TEXT("/Game/Evergreen/Characters/BP_EvergreenPlayerCharacter"));
	if (PlayableCharacterBlueprint.Succeeded())
	{
		DefaultPawnClass = PlayableCharacterBlueprint.Class;
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("Playable character Blueprint was not found; using the C++ character class."));
	}
}

AActor* AEvergreenGameMode::ChoosePlayerStart_Implementation(AController* Player)
{
	TArray<AActor*> Starts;
	UGameplayStatics::GetAllActorsOfClass(this, APlayerStart::StaticClass(), Starts);
	const FName ReceptionTag(TEXT("EvergreenSpawn=Reception"));
	for (AActor* Start : Starts)
	{
		if (Start && Start->Tags.Contains(ReceptionTag))
		{
			return Start;
		}
	}
	UE_LOG(LogTemp, Error, TEXT("Dedicated Evergreen reception PlayerStart is missing; using engine fallback."));
	return Super::ChoosePlayerStart_Implementation(Player);
}

void AEvergreenGameMode::RestartPlayer(AController* NewPlayer)
{
	if (UGameInstance* GameInstance = GetGameInstance())
	{
		if (UEvergreenBusinessSubsystem* BusinessSubsystem = GameInstance->GetSubsystem<UEvergreenBusinessSubsystem>())
		{
			FTransform SavedPlayerTransform;
			if (BusinessSubsystem->GetSavedPlayerTransform(SavedPlayerTransform))
			{
				if (APlayerController* PlayerController = Cast<APlayerController>(NewPlayer))
				{
					if (!PlayerCanRestart(PlayerController))
					{
						return;
					}
				}
				UE_LOG(LogTemp, Display, TEXT("Continuing at saved player location %s"),
					*SavedPlayerTransform.GetLocation().ToCompactString());
				RestartPlayerAtTransform(NewPlayer, SavedPlayerTransform);
				if (NewPlayer && NewPlayer->GetPawn())
				{
					return;
				}
				UE_LOG(LogTemp, Warning, TEXT("Saved player spawn was blocked; falling back to reception start."));
			}
		}
	}
	Super::RestartPlayer(NewPlayer);
}
