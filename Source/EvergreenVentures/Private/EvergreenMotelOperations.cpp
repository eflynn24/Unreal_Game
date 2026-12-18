#include "EvergreenBusinessSubsystem.h"
namespace { const FName Motel(TEXT("property:RoadsideMotel")); }
bool UEvergreenBusinessSubsystem::AddGuestRequest(FGuid ReservationId,FName Service,int32 Quantity)
{
 auto* R=FindMutableReservation(ReservationId);
 if(!R || (R->Status!=EBusinessReservationStatus::CheckedIn && !(Service==TEXT("luggage") && R->Status==EBusinessReservationStatus::Confirmed)) || Quantity<1 || Quantity>4 ||
  (!CampaignState->SupplyStock.Contains(Service) && Service!=TEXT("maintenance") && Service!=TEXT("luggage")))return false;
 if(CampaignState->GuestRequests.ContainsByPredicate([&](const FMotelGuestRequest& Q){return Q.ReservationId==ReservationId && Q.Service==Service;}))return false;
 auto& Q=CampaignState->GuestRequests.AddDefaulted_GetRef();Q.Id=FGuid::NewGuid();Q.ReservationId=ReservationId;Q.RoomId=R->RoomId;Q.GuestName=R->GuestName;Q.Service=Service;Q.Quantity=Quantity;Q.CreatedMinute=CampaignState->CurrentGameMinute;SaveCampaign();return true;
}
bool UEvergreenBusinessSubsystem::CollectGuestRequest(FGuid Id)
{
 auto* Q=CampaignState->GuestRequests.FindByPredicate([Id](const FMotelGuestRequest& R){return R.Id==Id;});
 if(!Q || Q->State!=EMotelRequestState::Pending || CampaignState->CarriedRequestId.IsValid() || CampaignState->SupplyStock.FindRef(Q->Service)<Q->Quantity)return false;
 CampaignState->SupplyStock.FindOrAdd(Q->Service)-=Q->Quantity;Q->State=EMotelRequestState::Collected;CampaignState->CarriedRequestId=Id;SaveCampaign();return true;
}
bool UEvergreenBusinessSubsystem::CompleteGuestRequest(FGuid Id,FGuid EmployeeId)
{
 auto* Q=CampaignState->GuestRequests.FindByPredicate([Id](const FMotelGuestRequest& R){return R.Id==Id;});
 auto* R=Q?FindMutableReservation(Q->ReservationId):nullptr;
 if(!Q || !R || R->Status!=EBusinessReservationStatus::CheckedIn || (Q->State!=EMotelRequestState::Collected && Q->State!=EMotelRequestState::Assigned))return false;
 if(EmployeeId.IsValid() && (Q->EmployeeId!=EmployeeId || !Q->bSuppliesCollected))return false;
 Q->State=EMotelRequestState::Completed;
 if(!EmployeeId.IsValid()){CampaignState->bPersonalRequestCompleted=true;CampaignState->CarriedRequestId.Invalidate();}
 if(auto* B=FindMutableBusiness(R->BusinessId))
 {
  B->GuestSatisfaction=FMath::Min(100.f,B->GuestSatisfaction+8);B->Reputation=FMath::Min(100.f,B->Reputation+2);++B->GuestReviews;
  PostBusinessTransactionInternal(*B,EBusinessAccount::ServiceRevenue,3.,FText::FromString(Q->GuestName+TEXT(" · service tip")));
 }
 SaveCampaign();return true;
}
bool UEvergreenBusinessSubsystem::OrderMotelSupplies(int32 Bundles)
{
 auto* B=FindMutableBusiness(Motel);if(!B || Bundles<1 || Bundles>5 || B->CashOnHand<20*Bundles || CampaignState->SupplyDeliveries.ContainsByPredicate([](const FMotelSupplyDelivery& D){return !D.bReceived;}))return false;
 if(CampaignState->bTutorialActive && B->CashOnHand-20*Bundles<300)return false;
 auto& D=CampaignState->SupplyDeliveries.AddDefaulted_GetRef();D.Id=FGuid::NewGuid();D.Bundles=Bundles;
 PostBusinessTransactionInternal(*B,EBusinessAccount::Supplies,-20.*Bundles,FText::FromString(TEXT("Housekeeping supply delivery")));SaveCampaign();return true;
}
bool UEvergreenBusinessSubsystem::ReceiveMotelSupplies()
{
 bool bAny=false;for(auto& D:CampaignState->SupplyDeliveries)if(!D.bReceived)
 {D.bReceived=true;bAny=true;for(FName Item:{FName(TEXT("towels")),FName(TEXT("linens")),FName(TEXT("toiletries")),FName(TEXT("cleaning"))})CampaignState->SupplyStock.FindOrAdd(Item)+=5*D.Bundles;CampaignState->HousekeepingSupplyKits+=2*D.Bundles;}
 if(bAny)SaveCampaign();return bAny;
}
bool UEvergreenBusinessSubsystem::StockHousekeepingCart()
{
 const TMap<FName,int32> Desired={{TEXT("towels"),4},{TEXT("linens"),2},{TEXT("toiletries"),2},{TEXT("cleaning"),2}};
 for(const auto& Item:Desired)if(CampaignState->SupplyStock.FindRef(Item.Key)<FMath::Max(0,Item.Value-CampaignState->CartStock.FindRef(Item.Key)))return false;
 for(const auto& Item:Desired){const int32 Count=FMath::Max(0,Item.Value-CampaignState->CartStock.FindRef(Item.Key));CampaignState->SupplyStock.FindOrAdd(Item.Key)-=Count;CampaignState->CartStock.FindOrAdd(Item.Key)+=Count;}
 SaveCampaign();return true;
}
bool UEvergreenBusinessSubsystem::ConsumeCartSupplies()
{
 for(const auto& Item:TMap<FName,int32>{{TEXT("towels"),2},{TEXT("linens"),1},{TEXT("toiletries"),1},{TEXT("cleaning"),1}})if(CampaignState->CartStock.FindRef(Item.Key)<Item.Value)return false;
 CampaignState->CartStock.FindOrAdd(TEXT("towels"))-=2;for(FName Item:{FName(TEXT("linens")),FName(TEXT("toiletries")),FName(TEXT("cleaning"))})--CampaignState->CartStock.FindOrAdd(Item);SaveCampaign();return true;
}
FString UEvergreenBusinessSubsystem::GetMotelStockSummary() const
{
 FString Text;for(FName Item:{FName(TEXT("towels")),FName(TEXT("linens")),FName(TEXT("toiletries")),FName(TEXT("cleaning"))})
 {int32 N=CampaignState->SupplyStock.FindRef(Item);Text+=FString::Printf(TEXT("%s: %d%s   "),*Item.ToString(),N,N<3?TEXT(" · LOW STOCK"):TEXT(""));}return Text;
}
FString UEvergreenBusinessSubsystem::GetMotelFinanceReport() const
{
 double Revenue=0,Wages=0,Supplies=0,Operating=0,Tips=0;
 for(const auto& T:CampaignState->Transactions)if(T.BusinessId==Motel)
 {
  if(T.Account==EBusinessAccount::RoomRevenue)Revenue+=T.Amount;
  else if(T.Account==EBusinessAccount::ServiceRevenue)Tips+=T.Amount;
  else if(T.Account==EBusinessAccount::Payroll)Wages-=T.Amount;
  else if(T.Account==EBusinessAccount::Supplies)Supplies-=T.Amount;
  else if(T.Amount<0)Operating-=T.Amount;
 }
 const auto* B=CampaignState->Businesses.FindByPredicate([](const FBusinessPersistentRecord& R){return R.BusinessId==Motel;});
 int32 Occupied=0;if(B)for(const auto& Room:B->Rooms)if(Room.Status==EBusinessRoomStatus::Occupied)++Occupied;
 int32 Used=0;for(const auto& R:CampaignState->Reservations)if(R.BusinessId==Motel && (R.Status==EBusinessReservationStatus::CheckedIn || R.Status==EBusinessReservationStatus::Completed))++Used;
 return FString::Printf(TEXT("Room revenue $%.2f · Tips $%.2f\nEmployee wages $%.2f · Supplies $%.2f · Operating $%.2f\nGuest satisfaction %.0f%% · Occupancy %d / %d\nStays served %d\nNet profit $%.2f · Available funds $%.2f\nReinvest earnings in supplies and staff; property improvements unlock after the tutorial."),Revenue,Tips,Wages,Supplies,Operating,B?B->GuestSatisfaction:0,Occupied,B?B->Rooms.Num():8,Used,Revenue+Tips-Wages-Supplies-Operating,B?B->CashOnHand:0);
}
bool UEvergreenBusinessSubsystem::ReviewMotelFinances()
{
 if(!CampaignState->bManualRoomCleaned || !CampaignState->bPersonalRequestCompleted)return false;
 if(!CampaignState->bOperatingCostsPosted)if(auto* B=FindMutableBusiness(Motel))
 {PostBusinessTransactionInternal(*B,EBusinessAccount::Electricity,-12,FText::FromString(TEXT("Daily motel operating expenses")));CampaignState->bOperatingCostsPosted=true;}
 CampaignState->bDailyReportReviewed=true;SaveCampaign();return true;
}
