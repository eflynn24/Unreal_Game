#pragma once
#include "Subsystems/GameInstanceSubsystem.h"
#include "Tickable.h"
#include "EvergreenMotelAudioSubsystem.generated.h"
class UAudioComponent;
UENUM() enum class EMotelAudioChannel : uint8 { Music, Dialogue, Environment, Effects };
UCLASS(Config=GameUserSettings)
class EVERGREENVENTURES_API UEvergreenAudioPreferences : public UObject
{
 GENERATED_BODY()
public:
 UPROPERTY(Config) float Music=.65f;
 UPROPERTY(Config) float Dialogue=1.f;
 UPROPERTY(Config) float Environment=.75f;
 UPROPERTY(Config) float Effects=.8f;
};
USTRUCT()
struct FMotelAudioVoice
{
 GENERATED_BODY()
 UPROPERTY() TObjectPtr<UAudioComponent> Component;
 EMotelAudioChannel Channel=EMotelAudioChannel::Effects;
 FName Bed;
 float Base=1, Gain=0, PlayedFor=0;
};
UCLASS()
class EVERGREENVENTURES_API UEvergreenMotelAudioSubsystem : public UGameInstanceSubsystem, public FTickableGameObject
{
 GENERATED_BODY()
public:
 virtual void Deinitialize() override;
 virtual void Tick(float DeltaTime) override;
 virtual TStatId GetStatId() const override { RETURN_QUICK_DECLARE_CYCLE_STAT(UEvergreenMotelAudioSubsystem,STATGROUP_Tickables); }
 virtual bool IsTickable() const override { return !IsTemplate() && Voices.Num()>0; }
 void StartMotel(bool bOpening);
 void SetOpening(bool bValue) { bOpeningDrive=bValue; }
 void SetEvening(bool bValue) { bEvening=bValue; }
 void AccentClue();
 void SetStoryFocus(bool bFocus){bStoryFocus=bFocus;}
 void RegisterVoice(UAudioComponent* Component,EMotelAudioChannel Channel,float Base=1);
 UAudioComponent* Play(const FString& Clip,EMotelAudioChannel Channel,float Base=1,const FVector* Position=nullptr);
 float GetVolume(EMotelAudioChannel Channel) const;
 void SetVolume(EMotelAudioChannel Channel,float Value);
 float GetDialogueDuck() const { return DialogueDuck; }
private:
 UPROPERTY() TArray<FMotelAudioVoice> Voices;
 TWeakObjectPtr<UWorld> ActiveWorld;
 bool bOpeningDrive=false,bEvening=false,bStoryFocus=false;
 float DialogueDuck=1, DialogueHold=0, Indoor=0;
};
