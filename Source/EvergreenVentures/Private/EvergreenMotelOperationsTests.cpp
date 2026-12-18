#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "Engine/GameInstance.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenMotelGuest.h"
#include "Kismet/GameplayStatics.h"
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenMotelOperationsInvariant,"Evergreen.Operations.InventoryAndFinance",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenMotelOperationsInvariant::RunTest(const FString& Parameters)
{
 auto* GI=NewObject<UGameInstance>();auto* B=NewObject<UEvergreenBusinessSubsystem>(GI);B->BeginReceptionPreview();auto* S=B->GetCampaignState();const FName Motel(TEXT("property:RoadsideMotel"));FGuid Reservation;
 TestTrue(TEXT("Create a real stay for service work"),B->CreateDeskArrival(Motel,TEXT("Service Guest"),S->CurrentGameMinute,S->CurrentGameMinute+1440,Reservation));
 TestTrue(TEXT("Assign the ready room"),B->AssignDeskRoom(Reservation,TEXT("room_01")));TestTrue(TEXT("Check in before service"),B->CheckInReservation(Reservation));
 TestTrue(TEXT("Queue a named reservation-linked request"),B->AddGuestRequest(Reservation,TEXT("towels"),2));
 TestFalse(TEXT("The same request cannot be duplicated"),B->AddGuestRequest(Reservation,TEXT("towels"),2));
 const auto Id=S->GuestRequests[0].Id;const int32 Before=S->SupplyStock.FindRef(TEXT("towels"));
 TestFalse(TEXT("Undelivered requests cannot reward the guest"),B->CompleteGuestRequest(Id));TestTrue(TEXT("Collecting reserves actual towels"),B->CollectGuestRequest(Id));
 TestEqual(TEXT("The requested quantity leaves stock"),S->SupplyStock.FindRef(TEXT("towels")),Before-2);TestFalse(TEXT("A request cannot consume stock twice"),B->CollectGuestRequest(Id));
 TestTrue(TEXT("A physical delivery can complete the collected request"),B->CompleteGuestRequest(Id));TestFalse(TEXT("Tips and satisfaction cannot be awarded twice"),B->CompleteGuestRequest(Id));
 TestTrue(TEXT("Order a paid supply bundle"),B->OrderMotelSupplies());const int32 OrderedStock=S->SupplyStock.FindRef(TEXT("towels"));
 TestEqual(TEXT("An unreceived order adds no stock"),OrderedStock,Before-2);TestTrue(TEXT("Receiving credits the paid delivery"),B->ReceiveMotelSupplies());TestFalse(TEXT("A delivery cannot be received twice"),B->ReceiveMotelSupplies());
 TestTrue(TEXT("The cart can be stocked"),B->StockHousekeepingCart());TestTrue(TEXT("One room consumes its cart supplies"),B->ConsumeCartSupplies());
 S->CartStock.Empty();TestFalse(TEXT("An empty cart cannot clean another room"),B->ConsumeCartSupplies());
 const int32 Cleaning=S->SupplyStock.FindRef(TEXT("cleaning"));S->SupplyStock.FindOrAdd(TEXT("linens"))=0;
 TestFalse(TEXT("Missing linen blocks restock without consuming other stock"),B->StockHousekeepingCart());TestEqual(TEXT("Failed restocking is atomic"),S->SupplyStock.FindRef(TEXT("cleaning")),Cleaning);
 TArray<uint8> Bytes;TestTrue(TEXT("All operations data serializes"),UGameplayStatics::SaveGameToMemory(S,Bytes));auto* L=Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));
 TestNotNull(TEXT("Operations snapshot reloads"),L);if(L){TestEqual(TEXT("Request identity survives"),L->GuestRequests[0].Id,Id);TestEqual(TEXT("Stock survives"),L->SupplyStock.FindRef(TEXT("towels")),S->SupplyStock.FindRef(TEXT("towels")));TestEqual(TEXT("Transaction history survives"),L->Transactions.Num(),S->Transactions.Num());}
 return true;
}
namespace
{
class FWalkStair : public IAutomationLatentCommand
{
public:
 explicit FWalkStair(FAutomationTestBase& T):Test(T){}
 bool Update() override
 {
  UWorld* W=GEditor->PlayWorld;if(!W)return false;
  if(!Npc.IsValid()){Npc=W->SpawnActor<AEvergreenMotelGuest>(FVector(1062,-190,90),FRotator::ZeroRotator);Npc->WalkRoute({{FVector(1062,-728,404),nullptr},{FVector(862,-850,404),nullptr}});Started=FPlatformTime::Seconds();return false;}
  if(Npc->HasReachedDestination()){Test.TestTrue(TEXT("NPC actually climbs to the upper guest gallery"),Npc->GetActorLocation().Z>370);Npc->Destroy();return true;}
  if(FPlatformTime::Seconds()-Started>35){Test.AddError(FString(TEXT("Stair traversal obstructed at "))+Npc->GetActorLocation().ToCompactString());Npc->Destroy();return true;}return false;
 }
private:FAutomationTestBase& Test;TWeakObjectPtr<AEvergreenMotelGuest> Npc;double Started=0;
};
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenMotelStairs,"Evergreen.Operations.PhysicalStairTraversal",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenMotelStairs::RunTest(const FString& Parameters)
{
 ADD_LATENT_AUTOMATION_COMMAND(FEditorLoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel")));
 ADD_LATENT_AUTOMATION_COMMAND(FStartPIECommand(false));ADD_LATENT_AUTOMATION_COMMAND(FWalkStair(*this));ADD_LATENT_AUTOMATION_COMMAND(FEndPlayMapCommand());return true;
}
#endif
