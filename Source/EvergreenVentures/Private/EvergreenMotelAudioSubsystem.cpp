#include "EvergreenMotelAudioSubsystem.h"
#include "EvergreenBusinessSubsystem.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"

float UEvergreenMotelAudioSubsystem::GetVolume(EMotelAudioChannel Channel) const
{
 const auto* P=GetDefault<UEvergreenAudioPreferences>();
 switch(Channel){case EMotelAudioChannel::Music:return P->Music;case EMotelAudioChannel::Dialogue:return P->Dialogue;case EMotelAudioChannel::Environment:return P->Environment;default:return P->Effects;}
}
void UEvergreenMotelAudioSubsystem::SetVolume(EMotelAudioChannel Channel,float Value)
{
 auto* P=GetMutableDefault<UEvergreenAudioPreferences>();Value=FMath::Clamp(Value,0.f,1.f);
 switch(Channel){case EMotelAudioChannel::Music:P->Music=Value;break;case EMotelAudioChannel::Dialogue:P->Dialogue=Value;break;case EMotelAudioChannel::Environment:P->Environment=Value;break;default:P->Effects=Value;}
 P->SaveConfig();
}
void UEvergreenMotelAudioSubsystem::RegisterVoice(UAudioComponent* Component,EMotelAudioChannel Channel,float Base)
{
 if(!Component)return;
 if(Voices.ContainsByPredicate([Component](const FMotelAudioVoice& V){return V.Component==Component;}))return;
 FMotelAudioVoice& V=Voices.AddDefaulted_GetRef();V.Component=Component;V.Channel=Channel;V.Base=Base;
 V.Gain=Base*GetVolume(Channel);Component->SetVolumeMultiplier(V.Gain);
}
UAudioComponent* UEvergreenMotelAudioSubsystem::Play(const FString& Clip,EMotelAudioChannel Channel,float Base,const FVector* Position)
{
 const FString Path=FString::Printf(TEXT("/Game/Evergreen/Narrative/Audio/SW_%s.SW_%s"),*Clip,*Clip);
 auto* Sound=LoadObject<USoundBase>(nullptr,*Path);if(!Sound)return nullptr;
 UAudioComponent* C=Position?UGameplayStatics::SpawnSoundAtLocation(this,Sound,*Position,FRotator::ZeroRotator,0.f):UGameplayStatics::SpawnSound2D(this,Sound,0.f);
 if(C && Position)
 {
  FSoundAttenuationSettings A;A.bAttenuate=true;A.bSpatialize=true;A.AttenuationShapeExtents=FVector(140);A.FalloffDistance=750;
  A.bEnableOcclusion=true;A.OcclusionTraceChannel=ECC_Visibility;A.OcclusionVolumeAttenuation=.25f;A.OcclusionLowPassFilterFrequency=1600;A.OcclusionInterpolationTime=.8f;
  C->AdjustAttenuation(A);
 }
 RegisterVoice(C,Channel,Base);return C;
}
void UEvergreenMotelAudioSubsystem::StartMotel(bool bOpening)
{
 if(ActiveWorld==GetWorld() && Voices.Num()){bOpeningDrive=bOpening;return;}
 if(ActiveWorld.IsValid() && ActiveWorld!=GetWorld())Deinitialize();ActiveWorld=GetWorld();bOpeningDrive=bOpening;
 const FVector Radio(382,-112,128);
 const FVector DinerCounter(108410,-68850,140);
 struct FBed{const TCHAR* Name;EMotelAudioChannel Channel;float Volume;const FVector* Position;};
 const FBed Beds[]={{TEXT("MotelFolkRadio"),EMotelAudioChannel::Music,.24f,nullptr},{TEXT("ReceptionPiano"),EMotelAudioChannel::Music,.24f,&Radio},{TEXT("DinerMusic"),EMotelAudioChannel::Music,.18f,&DinerCounter},{TEXT("EveningUnderscore"),EMotelAudioChannel::Music,.10f,nullptr},{TEXT("LateNightUnderscore"),EMotelAudioChannel::Music,.07f,nullptr},{TEXT("ForestDay"),EMotelAudioChannel::Environment,.65f,nullptr},{TEXT("ForestNight"),EMotelAudioChannel::Environment,.7f,nullptr},{TEXT("GuestRoomTone"),EMotelAudioChannel::Environment,.5f,nullptr},{TEXT("EveningRain"),EMotelAudioChannel::Environment,.2f,nullptr}};
 for(const auto& B:Beds)if(auto* C=Play(B.Name,B.Channel,B.Volume,B.Position))
 {
  C->bAutoDestroy=false;
  for(auto& V:Voices)if(V.Component==C){V.Bed=B.Name;V.Gain=0;C->SetVolumeMultiplier(0);}
 }
}
void UEvergreenMotelAudioSubsystem::AccentClue(){Play(TEXT("LedgerClue"),EMotelAudioChannel::Music,.35f);}
void UEvergreenMotelAudioSubsystem::Deinitialize()
{
 for(auto& V:Voices)if(IsValid(V.Component)){V.Component->Stop();V.Component->DestroyComponent();}
 Voices.Reset();ActiveWorld.Reset();
}
void UEvergreenMotelAudioSubsystem::Tick(float Dt)
{
 UWorld* World=GetWorld();if(!World || !World->IsGameWorld())return;
 bool bSpeaking=bStoryFocus;
 for(auto& V:Voices){V.PlayedFor+=Dt;if(V.Channel==EMotelAudioChannel::Dialogue && IsValid(V.Component) && V.Component->IsPlaying() && (!V.Component->GetSound()->GetName().Contains(TEXT("RadioBroadcast")) || V.PlayedFor>6.f))bSpeaking=true;}
 DialogueHold=bSpeaking?.65f:FMath::Max(0.f,DialogueHold-Dt);
 DialogueDuck=FMath::FInterpTo(DialogueDuck,DialogueHold>0?.2f:1.f,Dt,DialogueHold>0?6.f:1.2f);
 FVector Location=FVector::ZeroVector;FRotator Rotation=FRotator::ZeroRotator;
 if(auto* PC=UGameplayStatics::GetPlayerController(this,0))PC->GetPlayerViewPoint(Location,Rotation);
 const int64 Clock=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState()->CurrentGameMinute%1440;
 const bool bLateNight=bEvening && (Clock>=1320 || Clock<300);
 const bool bRoom=Location.X<780 && Location.X>100 && Location.Y<-700 && Location.Y>-2600;
 const bool bInterior=(Location.X<780 && Location.X>100 && Location.Y<55 && Location.Y>-2600) || (Location.X>107200 && Location.X<108800 && Location.Y<-67800 && Location.Y>-69900);
 const bool bNearDiner=FVector::Dist2D(Location,FVector(108000,-68400,0))<1600;
 Indoor=FMath::FInterpTo(Indoor,bInterior?1.f:0.f,Dt,1.2f);
 for(int32 I=Voices.Num()-1;I>=0;--I)
 {
  auto& V=Voices[I];if(!IsValid(V.Component)){Voices.RemoveAtSwap(I);continue;}
  float Weight=1;
  if(V.Bed==TEXT("MotelFolkRadio"))Weight=bOpeningDrive?1.f:0.f;
  else if(V.Bed==TEXT("ReceptionPiano"))Weight=bOpeningDrive?0.f:bEvening?.55f:1.f;
  else if(V.Bed==TEXT("DinerMusic"))Weight=!bOpeningDrive && bNearDiner?1.f:0.f;
  else if(V.Bed==TEXT("EveningUnderscore"))Weight=!bOpeningDrive && bEvening && !bLateNight && !bRoom?1.f:0.f;
  else if(V.Bed==TEXT("LateNightUnderscore"))Weight=!bOpeningDrive && bLateNight && !bRoom?1.f:0.f;
  else if(V.Bed==TEXT("ForestDay"))Weight=!bOpeningDrive && !bEvening?FMath::Lerp(1.f,.15f,Indoor):0;
  else if(V.Bed==TEXT("ForestNight"))Weight=!bOpeningDrive && bEvening?FMath::Lerp(1.f,.1f,Indoor):0;
  else if(V.Bed==TEXT("GuestRoomTone"))Weight=bRoom && !bOpeningDrive?1.f:0.f;
  else if(V.Bed==TEXT("EveningRain"))Weight=bEvening?FMath::Lerp(1.f,.3f,Indoor):0;
  if(V.Channel==EMotelAudioChannel::Music)Weight*=DialogueDuck;
  if(V.Channel==EMotelAudioChannel::Environment && DialogueHold>0)Weight*=.6f;
  float Target=V.Base*GetVolume(V.Channel)*Weight;
  V.Gain=FMath::FInterpTo(V.Gain,Target,Dt,V.Bed.IsNone()?8.f:.65f);
  V.Component->SetVolumeMultiplier(V.Gain);
  if(V.Bed.IsNone() && !V.Component->IsPlaying())Voices.RemoveAtSwap(I);
 }
}
