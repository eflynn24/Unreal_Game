#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Engine/GameInstance.h"
#include "EvergreenBusinessSubsystem.h"
#include "Kismet/GameplayStatics.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FChapterOneBackgroundRules,"Evergreen.ChapterOne.BackgroundServicesAndChoices",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FChapterOneBackgroundRules::RunTest(const FString&)
{
 auto* GI=NewObject<UGameInstance>();auto* B=NewObject<UEvergreenBusinessSubsystem>(GI);B->BeginReceptionPreview();auto* S=B->GetCampaignState();S->bManualRoomCleaned=S->bPersonalRequestCompleted=true;
 FEmployeePersistentRecord Employee;Employee.EmployeeId=FGuid::NewGuid();Employee.RoleId=TEXT("housekeeper");Employee.CurrentTaskId=TEXT("clean_room");Employee.AssignedRoomId=TEXT("room_02");S->Employees.Add(Employee);
 TestTrue(TEXT("An active cleaning job does not block reviewing finances"),B->ReviewMotelFinances());
 TestEqual(TEXT("Reviewing finances does not complete the cleaner's job"),S->Employees[0].CurrentTaskId,FName(TEXT("clean_room")));
 for(int32 Choice=0;Choice<5;++Choice)
 {
  B->BeginReceptionPreview();FGuid Reservation,Worker;B->CreateSophieStay(Choice,Reservation,Worker);S=B->GetCampaignState();
  TestTrue(TEXT("Every decision is recorded"),S->bSophieAccommodationChoiceMade);TestEqual(TEXT("Selected outcome persists"),S->SophieAccommodationChoice,Choice);
  TArray<uint8> Bytes;UGameplayStatics::SaveGameToMemory(S,Bytes);auto* Loaded=Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
  if(!TestNotNull(TEXT("Sophie state reloads"),Loaded))return false;
  TestEqual(TEXT("Relationship survives reload"),Loaded->SophieTrust,S->SophieTrust);
  TestEqual(TEXT("Repayment agreement survives reload"),Loaded->SophieRepaymentPerDay,Choice==4?20.:0.);
  if(Choice==1)TestTrue(TEXT("Employment is actually created"),Worker.IsValid());
  if(Choice==3)TestFalse(TEXT("Departure creates no accommodation reservation"),Reservation.IsValid());
 }
 return true;
}
#endif
