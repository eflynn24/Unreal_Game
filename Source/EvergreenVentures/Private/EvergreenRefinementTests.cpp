#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenDoorInteractionComponent.h"
#include "EvergreenMotelAudioSubsystem.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenMotelLuggage.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenPocVehiclePawn.h"
#include "EvergreenReceptionGameMode.h"
#include "EvergreenRegionManager.h"
#include "EvergreenOpenWorldJourneyDriver.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "UnrealClient.h"
#include "Kismet/GameplayStatics.h"
#include "Settings/LevelEditorPlaySettings.h"
#include "Misc/App.h"
#include "Camera/CameraActor.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "ChaosVehicleMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"

namespace
{
class FRefinementTutorial : public IAutomationLatentCommand
{
public:
 explicit FRefinementTutorial(FAutomationTestBase& InTest,bool bInQuick=false,bool bInCarOnly=false,bool bInWorld=false):bQuick(bInQuick),bCarOnly(bInCarOnly),bWorld(bInWorld),Test(InTest){}
 bool Update() override
 {
  UWorld* World=GEditor->PlayWorld;
  auto* Mode=World ? World->GetAuthGameMode<AEvergreenReceptionGameMode>() : nullptr;
  auto* PC=World ? World->GetFirstPlayerController() : nullptr;
  const double Now=FPlatformTime::Seconds();
  if(!Mode || !PC) return Now-Started>20 ? Fail(TEXT("PIE failed to start")) : false;
  auto* Business=World->GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
  auto* Player=Cast<AEvergreenPlayerCharacter>(PC->GetPawn());
  if(!(bWorld && Step==20) && Now-StepStarted>150) return Fail(FString::Printf(TEXT("Stage %d timed out; player=%s Walter=%s bellhop=%s guest=%s cleaner=%s"),Step,
   Player?*Player->GetActorLocation().ToCompactString():TEXT("none"),
   Mode->GetWalterActor()?*Mode->GetWalterActor()->GetActorLocation().ToCompactString():TEXT("none"),
   Mode->GetBellhopActor()?*Mode->GetBellhopActor()->GetActorLocation().ToCompactString():TEXT("none"),
   Mode->GetTutorialGuest()?*Mode->GetTutorialGuest()->GetActorLocation().ToCompactString():TEXT("none"),
 Mode->GetHousekeeperActor()?*Mode->GetHousekeeperActor()->GetActorLocation().ToCompactString():TEXT("none")));
  if(Now-LastDebugAt>10){LastDebugAt=Now;UE_LOG(LogTemp,Display,TEXT("REFINEMENT stage=%d player=%s guest=%s cleaner=%s"),Step,Player?*Player->GetActorLocation().ToCompactString():TEXT("none"),Mode->GetTutorialGuest()?*Mode->GetTutorialGuest()->GetActorLocation().ToCompactString():TEXT("none"),Mode->GetHousekeeperActor()?*Mode->GetHousekeeperActor()->GetActorLocation().ToCompactString():TEXT("none"));}
  if(Step==6 || Step==7 || Step==12)
  {
   AActor* Subject=Step==7?static_cast<AActor*>(Mode->GetBellhopActor()):Step==12?static_cast<AActor*>(Mode->GetHousekeeperActor()):static_cast<AActor*>(Mode->GetTutorialGuest());
   if(Subject && !Subject->IsHidden())
   {
    if(!Observer.IsValid())Observer=World->SpawnActor<ACameraActor>();
    const FVector Target=Subject->GetActorLocation()+FVector(0,0,30);
    const FVector Offset=FVector(350,240,230);
    Observer->SetActorLocationAndRotation(Target+Offset,(-Offset).Rotation());
    PC->SetViewTarget(Observer.Get());
   }else if(Player)PC->SetViewTarget(Player);
  }
  if(auto* Bag=Cast<AEvergreenMotelLuggage>(Mode->GetTutorialLuggage()); Bag && Bag->GetLuggageState()==EEvergreenLuggageState::Carried) SawCarry=true;
  switch(Step)
  {
   case 0:
    Business->BeginReceptionPreview(); // Isolate the regression from the user's saved campaign.
 if(bQuick || bCarOnly){auto* S=Business->GetCampaignState();S->bChapterOneMotelArrivalComplete=true;S->bWalterHandoverComplete=true;S->ChapterOneStage=2;Business->RecordPlayerTransform(FVector(625,34,90),FRotator(0,-90,0));}
    if(!Mode->StartReception(PC,TEXT("Ellie")))return Fail(TEXT("Fresh opening did not start"));
    if(bCarOnly){Step=13;StepStarted=Now;return false;}
 if(bQuick){Step=5;StepStarted=Now;return false;}
 Test.TestNull(TEXT("The exterior opening has no standing gameplay pawn in the car"),PC->GetPawn());
    Next();return false;
   case 1:
    if(!Player)return false; // Play the complete existing opening without skipping.
    Test.TestTrue(TEXT("The full opening returns normal control"),Business->GetCampaignState()->bChapterOneMotelArrivalComplete);
    Next();return false;
   case 2:
    if(!Player || !Mode->GetWalterActor())return Fail(TEXT("Player or Walter missing"));
    if(FVector::Dist2D(Player->GetActorLocation(),Mode->GetWalterActor()->GetActorLocation())>210)
    { Walk(Player,PC,Mode->GetWalterActor()->GetActorLocation()); return false; }
    Player->GetCharacterMovement()->StopMovementImmediately();
    if(!Talking){if(!Mode->TryNarrativeInteraction(Player))return Fail(TEXT("Walter interaction failed"));Talking=true;}
    if(Mode->IsNarrativeSpeaking() || Now-LastDialogue<.6)return false;
    LastDialogue=Now;
    if(Mode->IsShowingWalterResponseChoices())Mode->SelectWalterResponse(0);else Mode->AdvanceChapterDialogue();
    if(Business->GetCampaignState()->bWalterHandoverComplete){Talking=false;Next();}
    return false;
   case 3:
   {
    auto* Walter=Mode->GetWalterActor();
    if(!Walter)return Fail(TEXT("Walter disappeared during the handover"));
    if(FVector::Dist2D(Player->GetActorLocation(),Walter->GetActorLocation())>125)Walk(Player,PC,Walter->GetActorLocation());
    if(!Walter->HasReachedDestination())return false;
    Test.TestTrue(TEXT("Walter physically passes the reception door"),Walter->GetActorLocation().X<600);
    if(FVector::Dist2D(Player->GetActorLocation(),Walter->GetActorLocation())>210)return false;
    Player->GetCharacterMovement()->StopMovementImmediately();
    if(!Mode->TryNarrativeInteraction(Player))return Fail(TEXT("The inside reception conversation did not open"));
    Next();return false;
   }
   case 4:
    if(Mode->IsNarrativeSpeaking() || Now-LastDialogue<.6)return false;
    LastDialogue=Now;
    Mode->AdvanceChapterDialogue();
    if(Business->GetCampaignState()->ChapterOneStage<2)return false;
    Test.TestTrue(TEXT("Handover transitions into the existing tutorial"),Business->GetCampaignState()->bTutorialActive);
    Next();return false;
   case 5:
   {
    if(!Mode->GetDeskMarker())return Fail(TEXT("Front desk marker missing"));
    const FVector Goal=Mode->GetDeskMarker()->GetActorLocation()+FVector(98,-14,-22);
    if(FVector::Dist2D(Player->GetActorLocation(),Goal)>25){Walk(Player,PC,Goal);return false;}
    Player->GetCharacterMovement()->StopMovementImmediately();
    if(Mode->GetIntroduction()!=EReceptionIntroduction::Computer)
    {PC->SetControlRotation(PC->GetControlRotation()+FRotator(0,20,0));return false;}
    if(!Mode->TryOpenDesk(Player) || !Mode->HireBellhop())return Fail(TEXT("The actual workstation could not hire a bellhop"));
    auto* Bellhop=Mode->GetBellhopActor();
    Test.TestTrue(TEXT("The bellhop has an assembled human visual"),Bellhop && Bellhop->GetCharacterVisualActor());
    if(!Mode->WaitForGuest())return Fail(TEXT("Scheduled guest arrival failed"));
    auto* Car=Mode->GetTutorialGuestVehicle();auto* Bag=Cast<AEvergreenMotelLuggage>(Mode->GetTutorialLuggage());auto* Guest=Mode->GetTutorialGuest();
    Test.TestTrue(TEXT("A real imported guest vehicle is visible before check-in"),Car && !Car->IsHidden() && Car->GetClass()->GetPathName().Contains(TEXT("CitySampleVehicles")));


    BagStart=Bag?Bag->GetActorLocation():FVector::ZeroVector;
    Capture(TEXT("GuestHannahCarAndLuggage"));Next();return false;
   }
   case 6:
   {
    if(Mode->IsArrivalConversationPlaying())return false;
    if(CheckInPhase==0)
    {
     if(Mode->GetIntroduction()!=EReceptionIntroduction::ReadyForCheckIn)return false;
     PC->SetViewTarget(Player);
     if(!Mode->TryOpenDesk(Player) || !Mode->BeginCheckIn())return Fail(TEXT("Guest check-in could not open"));
     CheckInPhase=1;PhaseStarted=Now;return false;
    }
    if(Now-PhaseStarted<1.5)return false;
    if(CheckInPhase==1)
    {
     FBusinessPersistentRecord Motel;Business->FindBusiness(TEXT("property:RoadsideMotel"),Motel);
     const auto* Room=Motel.Rooms.FindByPredicate([](const FBusinessRoomPersistentRecord& R){return R.Status==EBusinessRoomStatus::Ready;});
     if(!Room || !Mode->AssignGuestRoom(Room->RoomId))return Fail(TEXT("No ready room could be assigned"));
     CheckInPhase=2;PhaseStarted=Now;return false;
    }
    if(!Mode->ConfirmGuestCheckIn())return Fail(TEXT("Actual reservation check-in failed"));
    Next();return false;
   }
   case 7:
   {
    auto* Bag=Cast<AEvergreenMotelLuggage>(Mode->GetTutorialLuggage());
    if(!Bag)return Fail(TEXT("Guest luggage disappeared during the bellhop job"));
    if(Bag->GetLuggageState()!=EEvergreenLuggageState::Delivered || Mode->GetIntroduction()!=EReceptionIntroduction::GuestStaying)return false;
    Test.TestTrue(TEXT("Bellhop carries the reservation's physical case"),SawCarry);
    Test.TestEqual(TEXT("Bag reservation matches check-in"),Bag->GetReservationId(),Mode->GetTutorialReservationId());
    Test.TestEqual(TEXT("Bag room matches actual assignment"),Bag->GetRoomId(),Mode->GetTutorialRoomId());
    Next();return false;
   }
   case 8:
    if(Stays==0 && !Business->GetCampaignState()->bPersonalRequestCompleted){Step=30;StepStarted=Now;return false;}
    if(FVector::Dist2D(Player->GetActorLocation(),Mode->GetDeskMarker()->GetActorLocation())>100){Walk(Player,PC,Mode->GetDeskMarker()->GetActorLocation()+FVector(98,-14,-22));return false;}
    if(!Mode->TryOpenDesk(Player) || !Mode->AdvanceGuestStay())return Fail(TEXT("Could not advance the checked-in guest stay"));
    Next();return false;
   case 9:
    if(Mode->GetIntroduction()!=EReceptionIntroduction::Checkout)return false;
    if(!Mode->TryOpenDesk(Player) || !Mode->ProcessGuestCheckout())return Fail(TEXT("Checkout did not complete through the desk"));
    Mode->CloseDesk();++Stays;
    if(Stays==1){Next();return false;}
    Step=11;StepStarted=Now;return false;
   case 10:
    if(Mode->GetTutorialGuest())return false;
    if(!Mode->TryOpenDesk(Player) || !Mode->WaitForGuest())return Fail(TEXT("Second reservation did not arrive"));
    CheckInPhase=0;SawCarry=false;Step=6;StepStarted=Now;return false;
   case 11:
 Step=33;StepStarted=Now;return false;
   case 12:
    if(Mode->GetIntroduction()!=EReceptionIntroduction::ReviewFinances)return false;
    {FBusinessPersistentRecord Motel;Business->FindBusiness(TEXT("property:RoadsideMotel"),Motel);
     const auto* Room=Motel.Rooms.FindByPredicate([&](const FBusinessRoomPersistentRecord& R){return R.RoomId==Mode->GetTutorialRoomId();});
     Test.TestTrue(TEXT("Background housekeeping leaves room unavailable until actual completion"),Room && (Room->Status==EBusinessRoomStatus::CleaningInProgress || Room->Status==EBusinessRoomStatus::Ready));
     Test.TestTrue(TEXT("Player manually cleaned the first room"),Business->GetCampaignState()->bManualRoomCleaned);}
    Test.TestTrue(TEXT("Both reservations checked out"),Stays==2);PC->SetViewTarget(Player);
    if(!DidMidLoad){if(!ReloadCheckpoint(Mode,Business))return Fail(TEXT("Mid-tutorial save/load failed"));DidMidLoad=true;return false;}
    if(FVector::Dist2D(Player->GetActorLocation(),Mode->GetDeskMarker()->GetActorLocation())>100){Walk(Player,PC,Mode->GetDeskMarker()->GetActorLocation()+FVector(98,-14,-22));return false;}
    if(!Mode->IsDeskOpen()){if(!Mode->TryOpenDesk(Player))return false;PhaseStarted=Now;return false;}
    if(Now-PhaseStarted<3)return false;
    if(!Mode->ReviewDailyFinances())return Fail(TEXT("The daily report could not be reviewed"));Mode->CloseDesk();Step=37;StepStarted=Now;return false;
   case 13:
   {
    AEvergreenPocVehiclePawn* Car=nullptr;for(TActorIterator<AEvergreenPocVehiclePawn> It(World);It;++It)if(It->ActorHasTag(TEXT("EvergreenVehicle=Player")))Car=*It;
    if(!Car)return Fail(TEXT("Personal vehicle missing"));const FVector Goal=Car->GetActorLocation()+Car->GetActorRightVector()*190+FVector(0,0,90);
    if(FVector::Dist2D(Player->GetActorLocation(),Goal)>35){Walk(Player,PC,Goal);return false;}
    PC->SetControlRotation((Car->GetActorLocation()-Player->GetActorLocation()).Rotation());
    Player->ClearMovementInput();
    PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.));Next();return false;
   }
   case 14:
    PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.));
    if(auto* Car=Cast<AEvergreenPocVehiclePawn>(PC->GetPawn()))
    {DrivenCar=Car;CarStart=Car->GetActorLocation();PC->InputKey(FInputKeyParams(EKeys::W,IE_Pressed,1.));Next();}
    else if(Now-StepStarted>3)return Fail(TEXT("The opening car could not be entered in normal gameplay"));
    return false;
   case 15:
    if(Now-StepStarted<2)return false;
    if(DrivenCar.IsValid()){auto* M=DrivenCar->GetVehicleMovementComponent();UE_LOG(LogTemp,Display,TEXT("CAR_FORWARD from=%s to=%s throttle=%.2f brake=%.2f hand=%d gear=%d speed=%.1f active=%d sim=%d"),*CarStart.ToCompactString(),*DrivenCar->GetActorLocation().ToCompactString(),M->GetThrottleInput(),M->GetBrakeInput(),M->GetHandbrakeInput(),M->GetCurrentGear(),M->GetForwardSpeed(),M->IsActive(),DrivenCar->GetMesh()->IsSimulatingPhysics());}
    PC->InputKey(FInputKeyParams(EKeys::W,IE_Released,0.));
    Test.TestTrue(TEXT("The original car accelerates forward"),DrivenCar.IsValid() && FVector::DotProduct(DrivenCar->GetActorLocation()-CarStart,DrivenCar->GetActorForwardVector())>100);
    PC->InputKey(FInputKeyParams(EKeys::SpaceBar,IE_Pressed,1.));Next();return false;
   case 16:
    if(Now-StepStarted<2)return false;
    PC->InputKey(FInputKeyParams(EKeys::SpaceBar,IE_Released,0.));
    PC->InputKey(FInputKeyParams(EKeys::S,IE_Pressed,1.));CarStart=DrivenCar->GetActorLocation();Next();return false;
   case 17:
    if(Now-StepStarted<2)return false;
    PC->InputKey(FInputKeyParams(EKeys::S,IE_Released,0.));
    Test.TestTrue(TEXT("S reverses the same car"),FVector::DotProduct(DrivenCar->GetActorLocation()-CarStart,DrivenCar->GetActorForwardVector()) < -50);
    PC->InputKey(FInputKeyParams(EKeys::SpaceBar,IE_Pressed,1.));Next();return false;
   case 18:
    if(Now-StepStarted<2)return false;
    PC->InputKey(FInputKeyParams(EKeys::SpaceBar,IE_Released,0.));
    PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.));CarStart=DrivenCar->GetActorLocation();Next();return false;
   case 19:
    PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.));
    if(!Player)return false;
    Test.TestTrue(TEXT("Exiting restores normal character movement"),Player->GetCharacterMovement()->MovementMode==MOVE_Walking);
    Test.TestTrue(TEXT("Car stays where it was parked"),FVector::Dist(DrivenCar->GetActorLocation(),CarStart)<30);
 if(bCarOnly)return true;
    Next();return false;
   case 20:
    if(bWorld){if(!Journey)Journey=MakeUnique<FEvergreenOpenWorldJourneyDriver>(Test);return Journey->Update(World);}
    Test.TestTrue(TEXT("Sophie decision unlocks independent operations without requiring a clue"),Business->GetCampaignState()->bTutorialCompleted && !Business->GetCampaignState()->bTutorialActive);
    if(!ReloadCheckpoint(Mode,Business))return Fail(TEXT("Post-tutorial save/load failed"));
    Test.AddInfo(TEXT("Full opening, two physical guest stays, luggage ownership, personal service, manual cleaning, background employee cleaning, finances, final Walter, Sophie decision and same-car controls completed. Chapter One journey has a separate test."));
    return true;
   case 40:
    if(!Mode->GetSophieActor())return false;
    if(FVector::Dist2D(Player->GetActorLocation(),Mode->GetSophieActor()->GetActorLocation())>200){Walk(Player,PC,Mode->GetSophieActor()->GetActorLocation());return false;}
    Player->ClearMovementInput();if(!Mode->TryNarrativeInteraction(Player))return false;Next();return false;
   case 41:
    if(Mode->IsNarrativeSpeaking())return false;
    if(!Mode->ChooseSophieAccommodation(0))return Fail(TEXT("Sophie choice failed"));
    Test.TestTrue(TEXT("Sophie choice completes the tutorial"),Business->GetCampaignState()->bTutorialCompleted);Step=13;StepStarted=Now;return false;
   case 30:
    PC->SetViewTarget(Player);
    if(FVector::Dist2D(Player->GetActorLocation(),FVector(625,-415,90))>40){Walk(Player,PC,FVector(625,-415,90));return false;}
    Player->ClearMovementInput();if(!Mode->TryOpenDesk(Player))return Fail(FString::Printf(TEXT("Storage could not open; player=%s marker=%s stage=%d desk=%d"),*Player->GetActorLocation().ToCompactString(),Mode->GetSupplyMarker()?*Mode->GetSupplyMarker()->GetActorLocation().ToCompactString():TEXT("none"),Business->GetCampaignState()->ChapterOneStage,Mode->IsDeskOpen()));
 if(!Mode->CollectRequestSupplies())return Fail(FString::Printf(TEXT("Towels could not be collected; requests=%d stock=%d carried=%s"),Business->GetCampaignState()->GuestRequests.Num(),Business->GetCampaignState()->SupplyStock.FindRef(TEXT("towels")),*Business->GetCampaignState()->CarriedRequestId.ToString()));Next();return false;
   case 31:
    if(FVector::Dist2D(Player->GetActorLocation(),FVector(680,-826,90))>65){Walk(Player,PC,FVector(680,-826,90));return false;}
    Player->ClearMovementInput();if(!Mode->TryServiceRoom(Player))return Fail(TEXT("Physical delivery to the requesting guest's room failed"));
    Test.TestTrue(TEXT("Personal request changes saved satisfaction and tip records"),Business->GetCampaignState()->bPersonalRequestCompleted);
    Step=8;StepStarted=Now;return false;
   case 33:
    PC->SetViewTarget(Player);
    if(FVector::Dist2D(Player->GetActorLocation(),FVector(625,-415,90))>40){Walk(Player,PC,FVector(625,-415,90));return false;}
    Player->ClearMovementInput();if(!Mode->TryOpenDesk(Player) || !Mode->TakeCleaningKit())return Fail(TEXT("The player could not restock and retrieve the cart"));Next();return false;
   case 34:
    if(FVector::Dist2D(Player->GetActorLocation(),FVector(680,-826,90))>65){Walk(Player,PC,FVector(680,-826,90));return false;}
    Player->ClearMovementInput();if(!Mode->TryServiceRoom(Player))return Fail(TEXT("Single-interaction cleaning could not start in the actual vacated room"));Next();return false;
   case 35:
    if(Mode->GetIntroduction()!=EReceptionIntroduction::HireHousekeeper)return false;
    Test.TestTrue(TEXT("Manual cleaning finishes before hiring housekeeping"),Business->GetCampaignState()->bManualRoomCleaned);Next();return false;
   case 36:
    if(FVector::Dist2D(Player->GetActorLocation(),Mode->GetDeskMarker()->GetActorLocation())>100){Walk(Player,PC,Mode->GetDeskMarker()->GetActorLocation()+FVector(98,-14,-22));return false;}
    Player->ClearMovementInput();if(!Mode->TryOpenDesk(Player) || !Mode->HireHousekeeper())return Fail(TEXT("Housekeeper hiring failed after manual turnover"));Step=12;StepStarted=Now;return false;
   case 37:
    if(!Mode->GetWalterActor() || !Mode->GetWalterActor()->HasReachedDestination())return false;
    if(FVector::Dist2D(Player->GetActorLocation(),Mode->GetWalterActor()->GetActorLocation())>205){Walk(Player,PC,Mode->GetWalterActor()->GetActorLocation());return false;}
    Player->ClearMovementInput();if(!Mode->TryNarrativeInteraction(Player))return Fail(TEXT("Walter's end-of-day conversation failed"));Next();return false;
   case 38:
    if(Mode->IsNarrativeSpeaking() || Now-LastDialogue<.6)return false;
    LastDialogue=Now;Mode->AdvanceChapterDialogue();
    if(Business->GetCampaignState()->bFinalWalterConversationComplete){Step=40;StepStarted=Now;}
    return false;

  }
  return false;
 }
private:
 void Walk(AEvergreenPlayerCharacter* Player,APlayerController* PC,const FVector& Goal)
 {
  for(TActorIterator<AActor> It(Player->GetWorld());It;++It)if(FVector::Dist2D(It->GetActorLocation(),Player->GetActorLocation())<190)
   if(auto* Door=It->FindComponentByClass<UEvergreenDoorInteractionComponent>())Door->OpenForPassage(Player);
  if(WalkPoints.IsEmpty() || FVector::DistSquared2D(Goal,WalkGoal)>FMath::Square(80.f))
  {
   WalkPoints.Reset();WalkIndex=0;WalkGoal=Goal;const FVector Here=Player->GetActorLocation();
   const bool StartRoom=Here.Y<-700 && Here.X<1000,EndRoom=Goal.Y<-700 && Goal.X<1000;
   const bool StartOffice=Here.X<780 && Here.Y<-340 && Here.Y>-700;
   if(StartRoom)
   {
    AActor* Door=nullptr;float Best=MAX_flt;
    for(TActorIterator<AActor> It(Player->GetWorld());It;++It)for(const auto& Tag:It->Tags)if(Tag.ToString().StartsWith(TEXT("EvergreenDoorId=Guest_room_")) && FMath::Abs(It->GetActorLocation().Z+90-Here.Z)<55)
    {float D=FVector::Dist2D(Here,It->GetActorLocation());if(D<Best){Best=D;Door=*It;}}
    const float Y=Door?Door->GetActorLocation().Y+51:Here.Y;
    WalkPoints.Append({FVector(680,Y,90),FVector(862,Y,90),FVector(862,-190,90),FVector(862,160,90),FVector(680,160,90),FVector(590,34,90)});
   }
   else if(StartOffice)WalkPoints.Append({FVector(550,-420,90),FVector(550,-361,90),FVector(550,-210,90),FVector(590,34,90)});
   if(EndRoom)WalkPoints.Append({FVector(590,34,90),FVector(680,160,90),FVector(862,160,90),FVector(862,-190,90),FVector(862,Goal.Y,90)});
   else if(Goal.X>1000 && Here.X<780)WalkPoints.Append({FVector(590,34,90),FVector(680,160,90),FVector(862,160,90)});
   else if(Goal.X<780 && Goal.Y>-700 && Here.X>780 && !StartRoom)WalkPoints.Append({FVector(840,160,90),FVector(680,160,90),FVector(590,34,90)});
   if(Goal.X<780 && Goal.Y<-340 && Goal.Y>-700)WalkPoints.Append({FVector(550,-210,90),FVector(550,-361,90),FVector(550,-420,90)});
   WalkPoints.Add(Goal);
  }
  while(WalkPoints.IsValidIndex(WalkIndex) && FVector::Dist2D(Player->GetActorLocation(),WalkPoints[WalkIndex])<12)++WalkIndex;
  FVector Target=WalkPoints.IsValidIndex(WalkIndex)?WalkPoints[WalkIndex]:Goal;
  // Follow each doorway/aisle segment through navigation; no pawn transforms
  // or objective flags are changed by the regression driver.
  if(auto* Nav=UNavigationSystemV1::FindPathToLocationSynchronously(Player,Player->GetActorLocation()-FVector(0,0,88),Target-FVector(0,0,88),Player);Nav && Nav->IsValid() && !Nav->IsPartial())
   for(int32 I=1;I<Nav->PathPoints.Num();++I)if(FVector::Dist2D(Player->GetActorLocation(),Nav->PathPoints[I])>8){Target=Nav->PathPoints[I];break;}
  const FVector Direction=(Target-Player->GetActorLocation()).GetSafeNormal2D();
  PC->SetControlRotation(FRotator(-10,Direction.Rotation().Yaw,0));Player->AddMovementInput(Direction,1,true);
 }
 void Next(){++Step;StepStarted=FPlatformTime::Seconds();}
 bool Fail(const FString& Message){Test.AddError(Message);return true;}
 void Capture(const FString& Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("OpeningRegression")/(Name+TEXT(".png")),true,false);}
 bool ReloadCheckpoint(AEvergreenReceptionGameMode* Mode,UEvergreenBusinessSubsystem* Business)
 {
  Mode->CaptureTutorialState();Business->SaveCampaign();auto* S=Business->GetCampaignState();const FGuid Bellhop=S->MotelCheckpoint.BellhopId;const int32 Requests=S->GuestRequests.Num();const double Funds=S->Businesses[0].CashOnHand;
  const FString Slot=TEXT("EvergreenRefinement_TemporaryValidation");
  if(!UGameplayStatics::SaveGameToSlot(S,Slot,0))return false;
  auto* Loaded=Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromSlot(Slot,0));UGameplayStatics::DeleteGameInSlot(Slot,0);if(!Loaded)return false;
  Business->RestoreReceptionPreviewSnapshot(Loaded);Mode->RestoreTutorialState();
  Test.TestEqual(TEXT("Employee identity survives a real disk round trip"),Business->GetCampaignState()->MotelCheckpoint.BellhopId,Bellhop);
  Test.TestEqual(TEXT("Guest requests survive disk save/load"),Business->GetCampaignState()->GuestRequests.Num(),Requests);
  Test.TestEqual(TEXT("Finances survive disk save/load"),Business->GetCampaignState()->Businesses[0].CashOnHand,Funds);return true;
 }
 TUniquePtr<FEvergreenOpenWorldJourneyDriver> Journey;
 bool DidMidLoad=false,bQuick=false,bCarOnly=false,bWorld=false;double LastDebugAt=0;
 TArray<FVector> WalkPoints;int32 WalkIndex=0;FVector WalkGoal=FVector::ZeroVector;
 FAutomationTestBase& Test;int32 Step=0;double Started=FPlatformTime::Seconds(),StepStarted=Started;
 TWeakObjectPtr<ACameraActor> Observer;TWeakObjectPtr<AEvergreenPocVehiclePawn> DrivenCar;FVector CarStart;
 int32 Stays=0,CheckInPhase=0;double LastDialogue=0,PhaseStarted=0;
 bool Talking=false,SawCarry=false;FVector BagStart=FVector::ZeroVector;
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenRefinementTutorial,"Evergreen.Refinement.FreshTutorial",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenRefinementTutorial::RunTest(const FString& Parameters)
{
 ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
 FApp::SetUnfocusedVolumeMultiplier(1.f);
 FRequestPlaySessionParams Params;
 Params.EditorPlaySettings=DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(),GetTransientPackage());
 Params.EditorPlaySettings->AddToRoot();
 Params.EditorPlaySettings->EnableGameSound=true;
 Params.EditorPlaySettings->NewWindowWidth=1280;
 Params.EditorPlaySettings->NewWindowHeight=720;
 ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));
 ADD_LATENT_AUTOMATION_COMMAND(FRefinementTutorial(*this));
 ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
 return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenCompleteWorldJourney,"Evergreen.Acceptance.MotelToDiner",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenCompleteWorldJourney::RunTest(const FString& Parameters)
{
 ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
 FApp::SetUnfocusedVolumeMultiplier(1.f);FRequestPlaySessionParams Params;
 Params.EditorPlaySettings=DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(),GetTransientPackage());Params.EditorPlaySettings->AddToRoot();Params.EditorPlaySettings->EnableGameSound=true;Params.EditorPlaySettings->NewWindowWidth=1280;Params.EditorPlaySettings->NewWindowHeight=720;
 ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));ADD_LATENT_AUTOMATION_COMMAND(FRefinementTutorial(*this,false,false,true));ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenOperationsQuick,"Evergreen.Operations.QuickWorkflow",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenOperationsQuick::RunTest(const FString& Parameters)
{
 ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
 ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
 ADD_LATENT_AUTOMATION_COMMAND(FRefinementTutorial(*this,true));
 ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenVehicleControls,"Evergreen.Operations.CarControls",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenVehicleControls::RunTest(const FString& Parameters)
{
 ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
 ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));ADD_LATENT_AUTOMATION_COMMAND(FRefinementTutorial(*this,false,true));ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenRefinementPersistence,"Evergreen.Refinement.Persistence",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenRefinementPersistence::RunTest(const FString& Parameters)
{
 auto* Save=NewObject<UEvergreenCampaignSave>();
 Save->bHasSavedProtagonistCar=true;
 Save->SavedProtagonistCarTransform=FTransform(FRotator(0,137,0),FVector(2127,-1634,32));
 Save->bRoomSevenRequested=true;Save->bUnfinishedBusinessActive=true;
 Save->PlayerCharacterName=TEXT("Ellie");
 TArray<uint8> Bytes;
 if(!TestTrue(TEXT("Campaign serializes without touching the user's save slot"),UGameplayStatics::SaveGameToMemory(Save,Bytes)))return false;
 auto* Loaded=Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 if(!TestNotNull(TEXT("Campaign reloads"),Loaded))return false;
 TestTrue(TEXT("The same car position and heading survive save/load"),Loaded->bHasSavedProtagonistCar && Loaded->SavedProtagonistCarTransform.Equals(Save->SavedProtagonistCarTransform));
 TestTrue(TEXT("Room 7 remains an unresolved objective after load"),Loaded->bRoomSevenRequested && Loaded->bUnfinishedBusinessActive && !Loaded->bRoomSevenDiscussedWithWalter);
 TestEqual(TEXT("Protagonist identity survives save/load"),Loaded->PlayerCharacterName,Save->PlayerCharacterName);
 return true;
}
#endif
