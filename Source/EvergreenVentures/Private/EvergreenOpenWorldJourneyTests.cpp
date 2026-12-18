#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "EvergreenOpenWorldJourneyDriver.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "Settings/LevelEditorPlaySettings.h"
namespace
{
class FPostTutorialJourney : public IAutomationLatentCommand
{
public:
 explicit FPostTutorialJourney(FAutomationTestBase& T,bool DinerOnly=false,bool DriveOnly=false):Test(T),Driver(T,DinerOnly,DriveOnly),bDinerOnly(DinerOnly),bDriveOnly(DriveOnly){}
 bool Update() override
 {
  UWorld* W=GEditor->PlayWorld;auto* M=W?W->GetAuthGameMode<AEvergreenReceptionGameMode>():nullptr;auto* PC=W?W->GetFirstPlayerController():nullptr;
  if(!M || !PC)return false;
  if(!Started)
  {
   auto* B=W->GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();B->BeginReceptionPreview();auto* S=B->GetCampaignState();S->bTutorialActive=false;S->bTutorialCompleted=true;S->bWalterHandoverComplete=true;S->bFinalWalterConversationComplete=true;S->bChapterOneMotelArrivalComplete=true;S->ChapterOneStage=4;S->bPreviousOwnerRecordFound=true;S->IntroGuestCheckIns=2;S->IntroGuestCheckOuts=2;
   if(bDriveOnly){S->bSophieAccommodationChoiceMade=true;S->bClaireCallCompleted=true;S->ClairePhoneState=3;S->ChapterOneStage=5;S->Story.bEnvelopeReceived=true;S->bSpokeWithWalterAboutDiner=true;S->RegionalWaypoint=TEXT("diner");}
   if(bDinerOnly)
   {
    S->bSophieAccommodationChoiceMade=true;S->bClaireCallCompleted=true;S->ClairePhoneState=3;S->ChapterOneStage=5;
    S->Story.bEnvelopeReceived=true;S->bSpokeWithWalterAboutDiner=true;S->Story.bDroveIntoTown=true;S->RegionalWaypoint=TEXT("diner");
    B->RecordPlayerTransform(FVector(108000,-67300,90),FRotator(0,-90,0));
   }
   else B->RecordPlayerTransform(bDriveOnly?FVector(1070,160,90):FVector(862,-2000,90),FRotator(0,-90,0));if(!M->StartReception(PC,TEXT("Ellie"))){Test.AddError(TEXT("Post-tutorial fixture could not start"));return true;}
   Started=true;Test.AddInfo(bDinerOnly?TEXT("Diner fixture starts outside the entrance after the envelope; entry, characters, choices and persistence use gameplay."):bDriveOnly?TEXT("Vehicle fixture starts after the envelope at the motel, with the original car in its authored parking position."):TEXT("Fixture starts immediately before the real Sophie decision; all subsequent milestone actions use gameplay."));return false;
  }
  return Driver.Update(W);
 }
private:FAutomationTestBase& Test;FEvergreenOpenWorldJourneyDriver Driver;bool Started=false,bDinerOnly=false,bDriveOnly=false;
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenPostTutorialJourney,"Evergreen.Journey.PostTutorialToDiner",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenPostTutorialJourney::RunTest(const FString&)
{
 ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
 FRequestPlaySessionParams Params;Params.EditorPlaySettings=DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(),GetTransientPackage());Params.EditorPlaySettings->AddToRoot();Params.EditorPlaySettings->EnableGameSound=true;Params.EditorPlaySettings->NewWindowWidth=1280;Params.EditorPlaySettings->NewWindowHeight=720;
 ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));ADD_LATENT_AUTOMATION_COMMAND(FPostTutorialJourney(*this));ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
#endif

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenDinerIntroduction,"Evergreen.Journey.DinerIntroduction",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenDinerIntroduction::RunTest(const FString&)
{
 ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
 FRequestPlaySessionParams Params;Params.EditorPlaySettings=DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(),GetTransientPackage());Params.EditorPlaySettings->AddToRoot();Params.EditorPlaySettings->EnableGameSound=true;Params.EditorPlaySettings->NewWindowWidth=1280;Params.EditorPlaySettings->NewWindowHeight=720;
 ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));ADD_LATENT_AUTOMATION_COMMAND(FPostTutorialJourney(*this,true));ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
#endif

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenVehicleDeparture,"Evergreen.Journey.VehicleDeparture",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenVehicleDeparture::RunTest(const FString&)
{
 ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
 FRequestPlaySessionParams Params;Params.EditorPlaySettings=DuplicateObject<ULevelEditorPlaySettings>(GetDefault<ULevelEditorPlaySettings>(),GetTransientPackage());Params.EditorPlaySettings->AddToRoot();Params.EditorPlaySettings->EnableGameSound=true;Params.EditorPlaySettings->NewWindowWidth=1280;Params.EditorPlaySettings->NewWindowHeight=720;
 ADD_LATENT_AUTOMATION_COMMAND(FStartPIEForAutomationCommand(Params));ADD_LATENT_AUTOMATION_COMMAND(FPostTutorialJourney(*this,false,true));ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
#endif
