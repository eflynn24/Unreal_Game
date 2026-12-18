#include "EvergreenReceptionGameMode.h"
#include "EvergreenSupplyParcel.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenMotelAudioSubsystem.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenReceptionWidget.h"
#include "EvergreenMotelLuggage.h"
#include "EvergreenPocVehiclePawn.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Components/SceneComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundBase.h"

void AEvergreenReceptionGameMode::ToggleAudioSettings()
{
 auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC)return;
 if(AudioSettings)
 {
  AudioSettings->RemoveFromParent();AudioSettings=nullptr;
  if(bEnteredReception){PC->SetInputMode(FInputModeGameOnly());PC->SetShowMouseCursor(false);}
  else if(Menu){FInputModeUIOnly Input;Input.SetWidgetToFocus(Menu->TakeWidget());PC->SetInputMode(Input);PC->SetShowMouseCursor(true);}
  return;
 }
 if(ChapterDialogue || IsDeskOpen())return;
 AudioSettings=CreateWidget<UEvergreenReceptionWidget>(PC,UEvergreenReceptionWidget::StaticClass());AudioSettings->Configure(this,EReceptionWidgetPage::Audio);AudioSettings->AddToViewport(50);AudioSettings->SetKeyboardFocus();
 FInputModeUIOnly Input;Input.SetWidgetToFocus(AudioSettings->TakeWidget());PC->SetInputMode(Input);PC->SetShowMouseCursor(true);
 if(auto* Player=Cast<AEvergreenPlayerCharacter>(PC->GetPawn()))Player->ClearMovementInput();
}
bool AEvergreenReceptionGameMode::CollectRequestSupplies()
{
 auto* Player=UGameplayStatics::GetPlayerPawn(this,0);auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
 if(!Player || !SupplyMarker.IsValid() || FVector::Dist2D(Player->GetActorLocation(),SupplyMarker->GetActorLocation())>180)return false;
 for(const auto& Q:B->GetCampaignState()->GuestRequests)if(Q.State==EMotelRequestState::Pending)
 {const FGuid Id=Q.Id;if(B->CollectGuestRequest(Id)){CloseDesk();WorldPrompt=TEXT("Take the requested supplies to the guest’s room. Press E to deliver.");return true;}break;}
 return false;
}
bool AEvergreenReceptionGameMode::OrderSupplies()
{
 if(!IsDeskOpen())return false;bool bOk=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->OrderMotelSupplies();RefreshOpenDesk();return bOk;
}
bool AEvergreenReceptionGameMode::TryDeliverRequest(AEvergreenPlayerCharacter* Player)
{
 if(!Player || IsDeskOpen())return false;auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=B->GetCampaignState();
 // Deliveries are received at the service parking bay; stock is never credited by a timer.
 if(FVector::Dist2D(Player->GetActorLocation(),FVector(1240,440,90))<150 && B->ReceiveMotelSupplies()){if(SupplyParcel){SupplyParcel->Destroy();SupplyParcel=nullptr;}WorldPrompt=TEXT("Supply delivery received into storage.");return true;}
 if(!S->CarriedRequestId.IsValid())return false;
 for(const auto& Q:S->GuestRequests)if(Q.Id==S->CarriedRequestId)
 {
  FString N=Q.RoomId.ToString();int32 Index=FCString::Atoi(*N.Right(2));FString Number=FString::FromInt(Index<=4?100+Index:196+Index);
  AActor* Door=FindDoorById(TEXT("Guest_room_")+Number+TEXT("_door"));
  if(!Door || FVector::Dist2D(Player->GetActorLocation(),Door->GetActorLocation()+FVector(-86,51,90))>145 || FMath::Abs(Player->GetActorLocation().Z-Door->GetActorLocation().Z-90)>50)return false;
  const FGuid Id=Q.Id;if(!B->CompleteGuestRequest(Id))return false;
  WorldPrompt=TEXT("Supplies delivered. Guest satisfaction and service tip recorded.");if(Hud)Hud->RefreshIntroduction(true);return true;
 }
 return false;
}
void AEvergreenReceptionGameMode::CompleteManualCleaning()
{
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* Player=Cast<AEvergreenPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this,0));
 if(!bManualCleaningActive || !Player)return;
 if(!B->ConsumeCartSupplies() || !B->FinishManualTurnover(FName(TEXT("property:RoadsideMotel")),TutorialRoomId))return;
 bManualCleaningActive=false;bHasCleaningKit=false;Player->SetCleaningAnimation(false);if(auto* PC=Cast<APlayerController>(Player->GetController()))PC->ResetIgnoreMoveInput();
 B->GetCampaignState()->bManualRoomCleaned=true;
 if(!B->GetCampaignState()->bTutorialCompleted)TutorialRoomId=SecondGuestRoomId;int32 I=FCString::Atoi(*TutorialRoomId.ToString().Right(2));TutorialRoomDoor=FindDoorById(FString::Printf(TEXT("Guest_room_%d_door"),I<=4?100+I:196+I));
 // Return the cart physically before assigning the cleaner; the hired cleaner
 // first visits this cart, then wheels it back to storage for restocking.
 SetIntroduction(B->GetCampaignState()->bTutorialCompleted?EReceptionIntroduction::Complete:EReceptionIntroduction::HireHousekeeper);WorldPrompt=TEXT("First room ready. Return to the computer to hire a housekeeper for the second room.");B->SaveCampaign();
}
bool AEvergreenReceptionGameMode::ReviewDailyFinances()
{
 if(Introduction!=EReceptionIntroduction::ReviewFinances || !IsDeskOpen())return false;
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();if(!B->ReviewMotelFinances())return false;
 SetIntroduction(EReceptionIntroduction::WalterFarewell);WalterRoutinePhase=0;WalterRoutineAt=BIG_NUMBER;
 if(WalterActor)
 {
  TArray<FEvergreenGuestStop> Route;
  if(WalterActor->GetActorLocation().X>780){Route.Add({FVector(840,160,90),nullptr});Route.Add({FVector(680,160,90),ReceptionDoor.Get()});}
  Route.Add({FVector(590,34,90),nullptr});Route.Add({FVector(480,-145,90),nullptr});WalterActor->WalkRoute(MoveTemp(Route));
 }
 RefreshOpenDesk();return true;
}
void AEvergreenReceptionGameMode::UpdateNarrativePopulation(float DeltaSeconds)
{
 if(!bEnteredReception)return;auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=B->GetCampaignState();const float Now=GetWorld()->GetTimeSeconds();
 if(S->SupplyDeliveries.ContainsByPredicate([](const FMotelSupplyDelivery& D){return !D.bReceived;}) && !IsValid(SupplyParcel))SupplyParcel=GetWorld()->SpawnActor<AEvergreenSupplyParcel>(FVector(1300,440,0),FRotator(0,180,0));
 AdvanceDelegatedService();
 if(bManualCleaningActive && Now>=ManualCleanReadyAt)CompleteManualCleaning();
 // Sophie belongs to her later story encounter, never to the opening drive.
 if(S->ChapterOneStage>=4 && !S->bSophieAccommodationChoiceMade && !SophieActor)
 {
  SophieActor=GetWorld()->SpawnActor<AEvergreenMotelGuest>(FVector(862,-2224,90),FRotator(0,180,0));
  if(SophieActor){SophieActor->SetGuestName(FText::FromString(TEXT("Sophie Reed  ·  Long-term guest")));SophieActor->WaitForUnobservedEntry();SophieActor->WalkRoute({{FVector(862,-2224,90),nullptr}});}
 }
 if(S->bTutorialActive && !S->bFinalWalterConversationComplete && WalterActor && (WalterActor->IsHidden() || S->WalterScheduleState!=0))
 {S->WalterScheduleState=0;WalterActor->WaitForUnobservedEntry();WalterActor->WalkRoute({{FVector(1240,160,90),nullptr},{FVector(840,160,90),nullptr},{FVector(680,160,90),ReceptionDoor.Get()},{FVector(590,34,90),nullptr},{FVector(480,-145,90),nullptr}});}
 if(S->WalterScheduleState==1 && (!S->bTutorialCompleted || (S->Story.bWalterQuestioned && S->CurrentGameMinute<S->Story.AdrianArrivalMinute)) && WalterActor && WalterActor->HasReachedDestination())
 {
  FVector View;FRotator Facing;auto* PC=UGameplayStatics::GetPlayerController(this,0);if(PC)PC->GetPlayerViewPoint(View,Facing);
  FHitResult Hit;FCollisionQueryParams Params;Params.AddIgnoredActor(WalterActor);
  const bool Occluded=GetWorld()->LineTraceSingleByChannel(Hit,View,WalterActor->GetActorLocation(),ECC_Visibility,Params) && Hit.Distance<FVector::Dist(View,WalterActor->GetActorLocation())-100;
  if(!PC || FVector::DotProduct((WalterActor->GetActorLocation()-View).GetSafeNormal(),Facing.Vector())<.2f || Occluded){WalterActor->SetNarrativeActive(false);S->WalterScheduleState=2;B->SaveCampaign();}
 }
 if(S->WalterScheduleState==2 && S->CurrentGameMinute/1440>S->WalterDepartureDay && WalterActor)
 {S->WalterScheduleState=0;WalterActor->WaitForUnobservedEntry();WalterActor->WalkRoute({{FVector(1240,160,90),nullptr},{FVector(840,160,90),nullptr},{FVector(680,160,90),ReceptionDoor.Get()},{FVector(590,34,90),nullptr},{FVector(455,-175,90),nullptr}});}
 const bool AwaitingEnvelope=S->bTutorialCompleted && S->bSophieAccommodationChoiceMade && !S->Story.bEnvelopeReceived;
 if(AwaitingEnvelope && WalterActor && ServiceWorker!=WalterActor && !ChapterDialogue)
 {
  if(WalterActor->IsHidden()){S->WalterScheduleState=0;WalterActor->WaitForUnobservedEntry();}
  if(WalterActor->HasReachedDestination() && FVector::Dist2D(WalterActor->GetActorLocation(),FVector(1180,160,90))>60)
  {
   if(WalterActor->GetActorLocation().X<775)WalterActor->WalkRoute({{FVector(590,34,90),nullptr},{FVector(680,160,90),ReceptionDoor.Get()},{FVector(840,160,90),nullptr},{FVector(1180,160,90),nullptr}});
   else WalterActor->WalkRoute({{FVector(1180,160,90),nullptr}});
  }
 }
 if(!AwaitingEnvelope && S->WalterScheduleState==0 && ServiceWorker!=WalterActor && S->ChapterOneStage>=2 && Introduction!=EReceptionIntroduction::WalterFarewell && !ChapterDialogue && WalterActor && WalterActor->HasReachedDestination() && Now>WalterRoutineAt)
 {
  if(WalterRoutineAt==0){WalterRoutineAt=Now+22;return;}
  if(WalterRoutinePhase==0)
  {WalterActor->WalkRoute({{FVector(590,34,90),nullptr},{FVector(680,160,90),ReceptionDoor.Get()},{FVector(924,160,90),nullptr},{FVector(924,20,90),nullptr}});WalterRoutinePhase=1;WalterRoutineAt=Now+50;}
  else
  {WalterActor->WalkRoute({{FVector(924,160,90),nullptr},{FVector(680,160,90),ReceptionDoor.Get()},{FVector(590,34,90),nullptr},{FVector(455,-175,90),nullptr}});WalterRoutinePhase=0;WalterRoutineAt=Now+60;}
 }
 if(Now>CheckpointAt && S->bChapterOneMotelArrivalComplete){CheckpointAt=Now+5;CaptureTutorialState();B->SaveCampaign();}
}

void AEvergreenReceptionGameMode::CreateStayRequest()
{
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
 if(TutorialGuestNumber==2)return;
 const FName Services[]={TEXT("towels"),TEXT("toiletries"),TEXT("linens"),TEXT("maintenance")};
 const FName Service=TutorialGuestNumber==1?Services[0]:Services[(TutorialGuestNumber-2)%4];
 if(!B->AddGuestRequest(TutorialReservationId,Service,Service==TEXT("towels") || Service==TEXT("toiletries")?2:1))return;
 if(Service!=TEXT("towels")){WorldPrompt=TEXT("A new guest request is on the reception computer.");return;}
 auto* Audio=GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>();auto* Voice=Audio->Play(TEXT("Maya_towels"),EMotelAudioChannel::Dialogue,.85f);
 if(Hud)Hud->SetCinematicSubtitle(FText::FromString(TEXT("Maya: Sorry to bother you. Would you happen to have another couple of towels?")));
 FTimerHandle Timer;
 GetWorldTimerManager().SetTimer(Timer,[this]()
 {
  if(WalterActor)WalterActor->Speak(TEXT("Walter_supplies"));
  if(Hud)Hud->SetCinematicSubtitle(FText::FromString(TEXT("Walter: There should be some in the storage room. You’ll want to keep an eye on how much we have left, too.")));
  FTimerHandle End;GetWorldTimerManager().SetTimer(End,[this](){if(Hud)Hud->SetCinematicSubtitle(FText::GetEmpty());},6.f,false);
 },Voice && Voice->GetSound()?Voice->GetSound()->GetDuration()+.4f:4.f,false);
}
