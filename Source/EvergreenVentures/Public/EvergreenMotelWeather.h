#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "EvergreenMotelWeather.generated.h"
class UInstancedStaticMeshComponent;
class ULightComponent;
/** Lightweight exterior rain and the first evening's gradual lighting change. */
UCLASS()
class EVERGREENVENTURES_API AEvergreenMotelWeather : public AActor
{
 GENERATED_BODY()
public:
 AEvergreenMotelWeather();
 virtual void BeginPlay() override;
 void RestoreEvening() {Elapsed=18.f;}
 virtual void Tick(float DeltaSeconds) override;
private:
 UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> Rain;
 UPROPERTY() TArray<TObjectPtr<ULightComponent>> DayLights;
 TArray<float> DayIntensities;
 TArray<FVector> Drops;
 float Elapsed=0;
};
