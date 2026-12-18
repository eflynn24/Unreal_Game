#include "EvergreenReceptionGameMode.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenMotelLuggage.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenPocVehiclePawn.h"
#include "EvergreenReceptionWidget.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "Camera/PlayerCameraManager.h"
namespace
{
 FMotelNpcCheckpoint CaptureNpc(AEvergreenMotelGuest* Npc)
 {
  FMotelNpcCheckpoint C;if(!IsValid(Npc))return C;C.bPresent=true;C.bActive=!Npc->IsHidden();C.bWaitingEntry=Npc->IsWaitingForEntry();C.Name=Npc->GetGuestName().ToString();C.Transform=Npc->GetActorTransform();C.bCarrying=Npc->IsCarrying();C.bCleaning=Npc->IsCleaning();
  for(const auto& Stop:Npc->GetRemainingRoute())
  {
   C.Stops.Add(Stop.Location);FString DoorId;
   if(auto* Door=Stop.Door.Get())for(const auto& Tag:Door->Tags)if(Tag.ToString().StartsWith(TEXT("EvergreenDoorId=")))DoorId=Tag.ToString().Mid(16);
   C.Doors.Add(DoorId);
  }
  return C;
 }
}
void AEvergreenReceptionGameMode::CaptureTutorialState()
{
 if(!bEnteredReception || bRestoringCheckpoint)return;auto* S=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState();if(!S || !S->bChapterOneMotelArrivalComplete)return;
 auto& C=S->MotelCheckpoint;C.bValid=true;S->TutorialStage=static_cast<int32>(Introduction);C.GuestNumber=TutorialGuestNumber;C.ReservationId=TutorialReservationId;C.RoomId=TutorialRoomId;C.FirstRoomId=FirstGuestRoomId;C.SecondRoomId=SecondGuestRoomId;C.CleanerRoomId=HousekeeperRoomId;C.BellhopId=BellhopEmployeeId;C.HousekeeperId=HousekeeperEmployeeId;
 C.Walter=CaptureNpc(WalterActor);C.Guest=CaptureNpc(TutorialGuest);C.Bellhop=CaptureNpc(BellhopActor);C.Housekeeper=CaptureNpc(HousekeeperActor);C.Sophie=CaptureNpc(SophieActor);
 C.bHasGuestVehicle=IsValid(TutorialGuestVehicle);if(C.bHasGuestVehicle)C.GuestVehicle=TutorialGuestVehicle->GetActorTransform();
 C.bHasBag=IsValid(FirstLuggage);if(auto* Bag=Cast<AEvergreenMotelLuggage>(FirstLuggage)){C.BagTransform=Bag->GetActorTransform();C.BagState=static_cast<uint8>(Bag->GetLuggageState());}
 C.BellhopPhase=BellhopTaskPhase;C.CleanerPhase=HousekeeperTaskPhase;C.bCheckedIn=bTutorialGuestCheckedIn;C.bGuestAtRoom=bGuestReachedRoom;C.bBagDelivered=bLuggageDelivered;C.bDeparting=bGuestDeparting;C.bHasKit=bHasCleaningKit;C.bManualCleaning=bManualCleaningActive;C.bCarArriving=bCustomerCarArriving;C.bCarDeparting=bCustomerCarDeparting;C.ArrivalSeconds=CustomerArrivalSeconds;
 C.ServiceRequestId=ServiceRequestId;C.ServicePhase=ServicePhase;C.ServiceWorker=ServiceWorker==HousekeeperActor?1:ServiceWorker==BellhopActor?2:ServiceWorker==WalterActor?3:0;
 C.bHasCart=CartActor.IsValid();C.CartCarrier=0;if(C.bHasCart){C.CartTransform=CartActor->GetActorTransform();if(CartActor->GetAttachParentActor()==HousekeeperActor)C.CartCarrier=2;else if(CartActor->GetAttachParentActor()==UGameplayStatics::GetPlayerPawn(this,0))C.CartCarrier=1;}
 C.DialogueStep=WalterDialogueStep;C.bDialogueOpen=IsValid(ChapterDialogue);C.bResponseChoices=bShowingWalterResponseChoices;C.bSophieChoice=bShowingSophieChoice;C.ArrivalLine=ArrivalConversationLine;C.bArrivalConversation=bArrivalConversationActive;
}
void AEvergreenReceptionGameMode::RestoreTutorialState()
{
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=B->GetCampaignState();if(!S || !S->MotelCheckpoint.bValid)return;
 const FMotelTutorialCheckpoint C=S->MotelCheckpoint;bRestoringCheckpoint=true;
 CloseDesk();if(ChapterDialogue)CloseChapterDialogue();
 auto RestoreNpc=[this](AEvergreenMotelGuest* Existing,const FMotelNpcCheckpoint& N)->AEvergreenMotelGuest*
 {
  if(IsValid(Existing))Existing->Destroy();if(!N.bPresent)return nullptr;
  FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* A=GetWorld()->SpawnActor<AEvergreenMotelGuest>(AEvergreenMotelGuest::StaticClass(),N.Transform,P);if(!A)return nullptr;
  A->SetGuestName(FText::FromString(N.Name));TArray<FEvergreenGuestStop> Route;
  for(int32 I=0;I<N.Stops.Num();++I)Route.Add({N.Stops[I],N.Doors.IsValidIndex(I) && !N.Doors[I].IsEmpty()?FindDoorById(N.Doors[I]):nullptr});
  if(!Route.IsEmpty())A->WalkRoute(MoveTemp(Route));A->SetCarryingLuggage(N.bCarrying);A->SetCleaning(N.bCleaning);A->SetNarrativeActive(N.bActive);if(N.bWaitingEntry)A->WaitForUnobservedEntry();return A;
 };
 WalterActor=RestoreNpc(WalterActor,C.Walter);TutorialGuest=RestoreNpc(TutorialGuest,C.Guest);BellhopActor=RestoreNpc(BellhopActor,C.Bellhop);HousekeeperActor=RestoreNpc(HousekeeperActor,C.Housekeeper);SophieActor=RestoreNpc(SophieActor,C.Sophie);
 TutorialGuestNumber=C.GuestNumber;TutorialReservationId=C.ReservationId;TutorialRoomId=C.RoomId;FirstGuestRoomId=C.FirstRoomId;SecondGuestRoomId=C.SecondRoomId;HousekeeperRoomId=C.CleanerRoomId.IsNone()?C.RoomId:C.CleanerRoomId;BellhopEmployeeId=C.BellhopId;HousekeeperEmployeeId=C.HousekeeperId;
 int32 I=FCString::Atoi(*TutorialRoomId.ToString().Right(2));TutorialRoomDoor=FindDoorById(FString::Printf(TEXT("Guest_room_%d_door"),I<=4?100+I:196+I));
 if(TutorialGuestVehicle)TutorialGuestVehicle->Destroy();TutorialGuestVehicle=nullptr;
 if(C.bHasGuestVehicle)
 {
  if(auto* Class=LoadClass<AEvergreenPocVehiclePawn>(nullptr,TEXT("/Game/CitySampleVehicles/vehicle03_Car/BP_vehicle03_Car.BP_vehicle03_Car_C")))
  {
   FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
   TutorialGuestVehicle=GetWorld()->SpawnActor<AEvergreenPocVehiclePawn>(Class,C.GuestVehicle,P);
   if(TutorialGuestVehicle){TutorialGuestVehicle->Tags.Add(TEXT("EvergreenVehicle=Guest"));TutorialGuestVehicle->Tags.Add(FName(*FString::Printf(TEXT("EvergreenGuestReservation=%s"),*TutorialReservationId.ToString())));TutorialGuestVehicle->SetCinematicRoadPose(C.GuestVehicle.GetLocation(),C.GuestVehicle.GetRotation().GetForwardVector());}
  }
 }
 if(FirstLuggage)FirstLuggage->Destroy();FirstLuggage=nullptr;
 if(C.bHasBag)
 {
  auto* Bag=GetWorld()->SpawnActor<AEvergreenMotelLuggage>(C.BagTransform.GetLocation(),C.BagTransform.Rotator());FirstLuggage=Bag;
  FReservationPersistentRecord R;B->GetReservation(TutorialReservationId,R);
  if(Bag)Bag->RestoreCheckpoint(TutorialGuestVehicle,TutorialReservationId,R.GuestName,TutorialRoomId,static_cast<EEvergreenLuggageState>(C.BagState),BellhopActor?BellhopActor->GetMesh():nullptr);
 }
 BellhopTaskPhase=C.BellhopPhase;HousekeeperTaskPhase=C.CleanerPhase;bTutorialGuestCheckedIn=C.bCheckedIn;bGuestReachedRoom=C.bGuestAtRoom;bLuggageDelivered=C.bBagDelivered;bGuestDeparting=C.bDeparting;bHasCleaningKit=C.bHasKit;bCustomerCarArriving=C.bCarArriving;bCustomerCarDeparting=C.bCarDeparting;CustomerArrivalSeconds=C.ArrivalSeconds;CustomerWheelTravel=0;if(TutorialGuestVehicle)LastCustomerCarPosition=TutorialGuestVehicle->GetActorLocation();
 bGuestRouteHandled=bBellhopRouteHandled=bHousekeeperRouteHandled=false;EmployeeActionReadyAt=GetWorld()->GetTimeSeconds()+4;
 if(CartActor.IsValid() && C.bHasCart)
 {
  CartActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);CartActor->SetActorTransform(C.CartTransform);
  if(C.CartCarrier==2 && HousekeeperActor)HousekeeperActor->AttachEquipment(CartActor.Get());
  if(C.CartCarrier==1)if(auto* Player=Cast<AEvergreenPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this,0))){CartActor->AttachToActor(Player,FAttachmentTransformRules::KeepWorldTransform);Player->SetPushingCart(CartActor.Get());}
 }
 bManualCleaningActive=C.bManualCleaning;ManualCleanReadyAt=GetWorld()->GetTimeSeconds()+4.5f;
 if(bManualCleaningActive)if(auto* Player=Cast<AEvergreenPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this,0))){Player->SetCleaningAnimation(true);if(auto* PC=Cast<APlayerController>(Player->GetController()))PC->SetIgnoreMoveInput(true);}
 ServiceRequestId=C.ServiceRequestId;ServicePhase=C.ServicePhase;ServiceWorker=C.ServiceWorker==1?HousekeeperActor.Get():C.ServiceWorker==2?BellhopActor.Get():C.ServiceWorker==3?WalterActor.Get():nullptr;
 Introduction=static_cast<EReceptionIntroduction>(S->TutorialStage);WalterDialogueStep=C.DialogueStep;ArrivalConversationLine=C.ArrivalLine;bArrivalConversationActive=C.bArrivalConversation;
 bShowingWalterResponseChoices=C.bResponseChoices;
 if(C.bDialogueOpen)OpenChapterDialogue(C.bSophieChoice);
 if(C.bArrivalConversation && TutorialGuest)AdvanceArrivalConversation();
 if(auto* PC=UGameplayStatics::GetPlayerController(this,0))if(PC->PlayerCameraManager)PC->PlayerCameraManager->StartCameraFade(1,0,1,FLinearColor::Black,false,true);
 bRestoringCheckpoint=false;if(Hud)Hud->RefreshIntroduction(true);
}
