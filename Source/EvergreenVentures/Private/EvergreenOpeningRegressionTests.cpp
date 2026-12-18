#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "EngineUtils.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenMotelLuggage.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenPocVehiclePawn.h"
#include "EvergreenReceptionGameMode.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "UnrealClient.h"

namespace
{
class FOpeningServiceRegression : public IAutomationLatentCommand
{
public:
 explicit FOpeningServiceRegression(FAutomationTestBase& InTest):Test(InTest){}
 bool Update() override
 {
  UWorld* World=GEditor->PlayWorld;
  auto* Mode=World ? World->GetAuthGameMode<AEvergreenReceptionGameMode>() : nullptr;
  auto* PC=World ? World->GetFirstPlayerController() : nullptr;
  const double Now=FPlatformTime::Seconds();
  if(!Mode || !PC) return Now-Started>20 ? Fail(TEXT("PIE failed to start")) : false;
  auto* Business=World->GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
  auto* Player=Cast<AEvergreenPlayerCharacter>(PC->GetPawn());
  if(Now-StepStarted>65) return Fail(FString::Printf(TEXT("Stage %d timed out; player=%s Walter=%s bellhop=%s guest=%s"),Step,
   Player?*Player->GetActorLocation().ToCompactString():TEXT("none"),
   Mode->GetWalterActor()?*Mode->GetWalterActor()->GetActorLocation().ToCompactString():TEXT("none"),
   Mode->GetBellhopActor()?*Mode->GetBellhopActor()->GetActorLocation().ToCompactString():TEXT("none"),
   Mode->GetTutorialGuest()?*Mode->GetTutorialGuest()->GetActorLocation().ToCompactString():TEXT("none")));
  switch(Step)
  {
   case 0:
    Business->BeginReceptionPreview(); // Isolate the regression from the user's saved campaign.
    if(!Mode->StartReception(PC,TEXT("Opening regression")))return Fail(TEXT("Fresh opening did not start"));
    Test.TestNull(TEXT("The exterior opening has no standing gameplay pawn in the car"),PC->GetPawn());
    Next();return false;
   case 1:
    if(Now-StepStarted<2)return false;
    Mode->SkipOpeningSequence(); // The test below covers passage and service, not a full cinematic playthrough.
    if(!Cast<AEvergreenPlayerCharacter>(PC->GetPawn()))return Fail(TEXT("Arrival did not create the gameplay player"));
    Next();return false;
   case 2:
    if(!Player || !Mode->GetWalterActor())return Fail(TEXT("Player or Walter missing"));
    if(FVector::Dist2D(Player->GetActorLocation(),Mode->GetWalterActor()->GetActorLocation())>210)
    { Walk(Player,PC,Mode->GetWalterActor()->GetActorLocation()); return false; }
    Player->GetCharacterMovement()->StopMovementImmediately();
    if(!Talking){if(!Mode->TryNarrativeInteraction(Player))return Fail(TEXT("Walter interaction failed"));Talking=true;}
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
    Mode->AdvanceChapterDialogue();
    if(Business->GetCampaignState()->ChapterOneStage<2)return false;
    Test.TestTrue(TEXT("Handover transitions into the existing tutorial"),Business->GetCampaignState()->bTutorialActive);
    Next();return false;
   case 5:
   {
    if(!Mode->GetDeskMarker())return Fail(TEXT("Front desk marker missing"));
    const FVector Goal=Mode->GetDeskMarker()->GetActorLocation();
    if(FVector::Dist2D(Player->GetActorLocation(),Goal)>100){Walk(Player,PC,Goal);return false;}
    Player->GetCharacterMovement()->StopMovementImmediately();
    if(Mode->GetIntroduction()!=EReceptionIntroduction::Computer)
    {PC->SetControlRotation(PC->GetControlRotation()+FRotator(0,20,0));return false;}
    if(!Mode->TryOpenDesk(Player) || !Mode->HireBellhop())return Fail(TEXT("The actual workstation could not hire a bellhop"));
    auto* Bellhop=Mode->GetBellhopActor();
    Test.TestTrue(TEXT("The bellhop has an assembled human visual"),Bellhop && Bellhop->GetCharacterVisualActor());
    if(!Mode->WaitForGuest())return Fail(TEXT("Scheduled guest arrival failed"));
    auto* Car=Mode->GetTutorialGuestVehicle();auto* Bag=Mode->GetTutorialLuggage();auto* Guest=Mode->GetTutorialGuest();
    Test.TestTrue(TEXT("A real imported guest vehicle is visible before check-in"),Car && !Car->IsHidden() && Car->GetClass()->GetPathName().Contains(TEXT("CitySampleVehicles")));


    BagStart=Bag?Bag->GetActorLocation():FVector::ZeroVector;
    Capture(TEXT("GuestHannahCarAndLuggage"));Next();return false;
   }
   case 6:
    if(Mode->GetIntroduction()!=EReceptionIntroduction::ReadyForCheckIn || Mode->IsArrivalConversationPlaying())return false;
    if(!Mode->TryOpenDesk(Player) || !Mode->BeginCheckIn())return Fail(TEXT("Guest check-in UI could not open"));
    {FBusinessPersistentRecord Motel;Business->FindBusiness(TEXT("property:RoadsideMotel"),Motel);
     const auto* Room=Motel.Rooms.FindByPredicate([](const FBusinessRoomPersistentRecord& R){return R.Status==EBusinessRoomStatus::Ready;});
     if(!Room || !Mode->AssignGuestRoom(Room->RoomId) || !Mode->ConfirmGuestCheckIn())return Fail(TEXT("Could not check the guest into an initially ready room"));}
    Next();return false;
   case 7:
   {
    auto* Bag=Mode->GetTutorialLuggage();
    if(!Bag)return Fail(TEXT("Guest luggage disappeared during the bellhop job"));
    if(Bag->IsActorTickEnabled())SawCarry=true;
    if(Bag->IsActorTickEnabled() || FVector::Dist2D(Bag->GetActorLocation(),BagStart)<1000)return false;
    Test.TestTrue(TEXT("The bellhop physically carries the luggage before delivery"),SawCarry);
    Test.TestTrue(TEXT("Luggage reaches the assigned room"),Bag->GetActorLocation().X<700 && Bag->GetActorLocation().Y<-700);
    Capture(TEXT("BellhopLuggageDelivered"));
    Test.AddInfo(TEXT("Fresh preview passed: Walter doorway, inside dialogue, tutorial desk, Hannah, guest car, pickup and luggage delivery."));
    return true;
   }
  }
  return false;
 }
private:
 void Walk(AEvergreenPlayerCharacter* Player,APlayerController* PC,const FVector& Goal)
 {const FVector Direction=(Goal-Player->GetActorLocation()).GetSafeNormal2D();PC->SetControlRotation(FRotator(-10,Direction.Rotation().Yaw,0));Player->AddMovementInput(Direction,1,true);}
 void Next(){++Step;StepStarted=FPlatformTime::Seconds();}
 bool Fail(const FString& Message){Test.AddError(Message);return true;}
 void Capture(const FString& Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("OpeningRegression")/(Name+TEXT(".png")),true,false);}
 FAutomationTestBase& Test;int32 Step=0;double Started=FPlatformTime::Seconds(),StepStarted=Started;
 bool Talking=false,SawCarry=false;FVector BagStart=FVector::ZeroVector;
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenOpeningServiceRegression,"Evergreen.Opening.WalterAndBellhop",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenOpeningServiceRegression::RunTest(const FString& Parameters)
{
 ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
 ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));
 ADD_LATENT_AUTOMATION_COMMAND(FOpeningServiceRegression(*this));
 ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());
 return true;
}
#endif
