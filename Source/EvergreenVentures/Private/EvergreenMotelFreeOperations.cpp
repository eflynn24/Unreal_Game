#include "EvergreenReceptionGameMode.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenProofOfConceptWidget.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
namespace {const FName Motel(TEXT("property:RoadsideMotel"));}
bool AEvergreenReceptionGameMode::ScheduleNextGuest()
{
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=B->GetCampaignState();
 if(!S->bClaireCallCompleted || !S->bTutorialCompleted || !IsDeskOpen() || TutorialGuest || TutorialGuestVehicle || bCustomerCarArriving || bCustomerCarDeparting)return false;
 FBusinessPersistentRecord Property;B->FindBusiness(Motel,Property);
 if(!Property.Rooms.ContainsByPredicate([](const FBusinessRoomPersistentRecord& R){return R.Status==EBusinessRoomStatus::Ready;}))return false;
 const int64 Now=S->CurrentGameMinute;
 if(!B->CreateDeskArrival(Motel,TEXT("Maya Bennett"),Now+FMath::Max(5,static_cast<int32>(20.f/FMath::Max(.5f,Property.Reputation/50.f))),Now+1440,TutorialReservationId))return false;
 ++TutorialGuestNumber;TutorialGuestNumber=FMath::Max(3,TutorialGuestNumber);bTutorialGuestCheckedIn=bGuestReachedRoom=bLuggageDelivered=false;
 SetIntroduction(EReceptionIntroduction::Upcoming);return WaitForGuest();
}
bool AEvergreenReceptionGameMode::DelegateNextGuestRequest()
{
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=B->GetCampaignState();
 if((!IsDeskOpen() && !S->bTutorialCompleted) || !S->bPersonalRequestCompleted || ServiceRequestId.IsValid())return false;
 auto* Q=S->GuestRequests.FindByPredicate([](const FMotelGuestRequest& R){return R.State==EMotelRequestState::Pending;});if(!Q)return false;
 AEvergreenMotelGuest* Worker=nullptr;FGuid Employee;
 if(Q->Service==TEXT("maintenance")){Worker=WalterActor;Employee=MaintenanceIdentity;}
 else if(Q->Service==TEXT("luggage") && BellhopTaskPhase==0){Worker=BellhopActor;Employee=BellhopEmployeeId;}
 else if(HousekeeperTaskPhase==0){Worker=HousekeeperActor;Employee=HousekeeperEmployeeId;}
 if(!Worker || Worker->IsHidden() || !Employee.IsValid() || Q->Service==TEXT("luggage"))return false;
 Q->EmployeeId=Employee;Q->State=EMotelRequestState::Assigned;ServiceRequestId=Q->Id;ServiceWorker=Worker;ServicePhase=1;
 TArray<FEvergreenGuestStop> Route;
 if(Worker->GetActorLocation().X>780){Route.Add({FVector(840,160,90),nullptr});Route.Add({FVector(680,160,90),ReceptionDoor.Get()});}
 Route.Add({FVector(590,34,90),nullptr});Route.Add({FVector(550,-210,90),nullptr});Route.Add({FVector(550,-361,90),FindDoorById(TEXT("Employee_office_door"))});Route.Add({FVector(550,-420,90),nullptr});Route.Add({FVector(624,-420,90),nullptr});Worker->WalkRoute(MoveTemp(Route));B->SetEmployeeTaskState(Employee,TEXT("collecting_guest_request_supplies"),Q->RoomId);B->SaveCampaign();RefreshOpenDesk();return true;
}
void AEvergreenReceptionGameMode::AdvanceDelegatedService()
{
 if(!ServiceRequestId.IsValid() || !ServiceWorker.IsValid() || !ServiceWorker->HasReachedDestination())return;
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=B->GetCampaignState();auto* Q=S->GuestRequests.FindByPredicate([this](const FMotelGuestRequest& R){return R.Id==ServiceRequestId;});
 if(!Q){ServiceRequestId.Invalidate();return;}
 if(Q->State==EMotelRequestState::Missed && ServicePhase<3){ServicePhase=3;ServiceWorker->WalkRoute(BuildRoomRoute(Q->RoomId,true,false));return;}
 if(ServicePhase==1)
 {
  if(!Q->bSuppliesCollected)
  {
   if(Q->Service!=TEXT("maintenance") && Q->Service!=TEXT("luggage"))
   {if(S->SupplyStock.FindRef(Q->Service)<Q->Quantity){WorldPrompt=TEXT("A service is waiting for stock. Order supplies at reception.");return;}S->SupplyStock.FindOrAdd(Q->Service)-=Q->Quantity;}
   Q->bSuppliesCollected=true;
  }
  if(ServiceWorker==HousekeeperActor && CartActor.IsValid() && FVector::Dist2D(ServiceWorker->GetActorLocation(),CartActor->GetActorLocation())<170)ServiceWorker->AttachEquipment(CartActor.Get());
  ServicePhase=2;TArray<FEvergreenGuestStop> RoomRoute={{FVector(550,-420,90),nullptr},{FVector(550,-361,90),FindDoorById(TEXT("Employee_office_door"))},{FVector(550,-210,90),nullptr}};RoomRoute.Append(BuildRoomRoute(Q->RoomId,false,true));ServiceWorker->WalkRoute(MoveTemp(RoomRoute));B->SetEmployeeTaskState(Q->EmployeeId,TEXT("delivering_guest_request"),Q->RoomId);B->SaveCampaign();
 }
 else if(ServicePhase==2)
 {
  if(Q->Service==TEXT("maintenance"))
  {if(!bServiceWorking){bServiceWorking=true;ServiceWorkReadyAt=GetWorld()->GetTimeSeconds()+4;ServiceWorker->SetCleaning(true);return;}if(GetWorld()->GetTimeSeconds()<ServiceWorkReadyAt)return;ServiceWorker->SetCleaning(false);bServiceWorking=false;}
  if(!B->CompleteGuestRequest(Q->Id,Q->EmployeeId))return;
  ServicePhase=3;TArray<FEvergreenGuestStop> Route=BuildRoomRoute(Q->RoomId,true,false);
  if(ServiceWorker==HousekeeperActor){Route.Add({FVector(550,-210,90),nullptr});Route.Add({FVector(550,-361,90),FindDoorById(TEXT("Employee_office_door"))});Route.Add({FVector(550,-420,90),nullptr});Route.Add({FVector(624,-420,90),nullptr});}
  else Route.Add({FVector(590,-150,90),nullptr});ServiceWorker->WalkRoute(MoveTemp(Route));B->SetEmployeeTaskState(Q->EmployeeId,TEXT("returning_from_guest_service"));
 }
 else
 {
  if(ServiceWorker==HousekeeperActor && CartActor.IsValid() && CartActor->GetAttachParentActor()==HousekeeperActor)CartActor->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
  B->SetEmployeeTaskState(Q->EmployeeId,NAME_None);ServiceRequestId.Invalidate();ServiceWorker.Reset();ServicePhase=0;B->SaveCampaign();
 }
}
void AEvergreenReceptionGameMode::OpenCountyPortfolio()
{
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();if(!B->GetCampaignState()->bTutorialCompleted)return;
 CloseDesk();auto* PC=UGameplayStatics::GetPlayerController(this,0);if(!PC)return;
 auto* Widget=CreateWidget<UEvergreenProofOfConceptWidget>(PC,UEvergreenProofOfConceptWidget::StaticClass());if(!Widget)return;Widget->Configure(B,Motel);Widget->AddToViewport(35);FInputModeUIOnly Input;Input.SetWidgetToFocus(Widget->TakeWidget());PC->SetInputMode(Input);PC->SetShowMouseCursor(true);
}

void AEvergreenReceptionGameMode::AdvanceIndependentOperations()
{
 if(!bEnteredReception)return;auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=B->GetCampaignState();if(!S || !S->bTutorialCompleted)return;
 if(Introduction==EReceptionIntroduction::GuestStaying && TutorialGuest)
 {
  FReservationPersistentRecord R;if(B->GetReservation(TutorialReservationId,R) && S->CurrentGameMinute>=R.DepartureMinute){SetIntroduction(EReceptionIntroduction::GuestReturning);RouteGuestBackToReception();}
 }
 if(ServicePhase==0 && S->bPersonalRequestCompleted)
 {
  // Delegation uses the same physical supply pickup/delivery workflow as the desk.
  DelegateNextGuestRequest();
 }
 // Give Claire's call priority over the first independent (third) arrival.
 if(!S->bClaireCallCompleted || TutorialGuest || TutorialGuestVehicle || bCustomerCarArriving || bCustomerCarDeparting || ChapterDialogue)return;
 if(S->NextIndependentArrivalMinute<0){S->NextIndependentArrivalMinute=S->CurrentGameMinute+20;B->SaveCampaign();}
 if(S->CurrentGameMinute<S->NextIndependentArrivalMinute)return;
 FBusinessPersistentRecord Property;if(!B->FindBusiness(Motel,Property) || !Property.Rooms.ContainsByPredicate([](const FBusinessRoomPersistentRecord& R){return R.Status==EBusinessRoomStatus::Ready;}))return;
 if(!B->CreateDeskArrival(Motel,TEXT("Maya Bennett"),S->CurrentGameMinute,S->CurrentGameMinute+360,TutorialReservationId))return;
 TutorialGuestNumber=FMath::Max(3,++TutorialGuestNumber);++S->IndependentArrivalCount;
 S->NextIndependentArrivalMinute=S->CurrentGameMinute+60;bTutorialGuestCheckedIn=bGuestReachedRoom=bLuggageDelivered=false;
 SpawnArrival();SetIntroduction(EReceptionIntroduction::GuestApproaching);B->SaveCampaign();
 UE_LOG(LogTemp,Display,TEXT("INDEPENDENT_GUEST_ARRIVAL count=%d reservation=%s"),S->IndependentArrivalCount,*TutorialReservationId.ToString());
}
