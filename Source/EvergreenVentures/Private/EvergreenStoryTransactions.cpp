#include "EvergreenBusinessSubsystem.h"
#include "EvergreenStoryRules.h"

bool UEvergreenBusinessSubsystem::ApplyStoryDecision(FName Topic,int32 Choice,FString& FailureReason)
{
 const FName MotelId(TEXT("property:RoadsideMotel"));
 FBusinessPersistentRecord* Motel=FindMutableBusiness(MotelId);
 if(!Motel){FailureReason=TEXT("The motel account is unavailable.");return false;}
 if(!FEvergreenStoryRules::CanChoose(CampaignState,Topic,Choice,Motel->CashOnHand,FailureReason))return false;
 const FText Description=FText::FromString(FEvergreenStoryRules::Title(FEvergreenStoryRules::Mission(CampaignState)));
 const double Amount=FEvergreenStoryRules::CashEffect(Topic,Choice);
 // The state change and its ledger entry are saved together. Replaying a
 // conversation cannot charge a one-off choice or pay financing twice.
 if(!FEvergreenStoryRules::Choose(CampaignState,Topic,Choice))return false;
 if(!FMath::IsNearlyZero(Amount))PostBusinessTransactionInternal(*Motel,EBusinessAccount::Financing,Amount,
  Description);
 if(Topic==TEXT("evelyn_future") && CampaignState->Story.DinerEquity>0)
 {
  FBusinessPersistentRecord Diner;Diner.BusinessId=TEXT("business:EvelynsDiner");Diner.DisplayName=FText::FromString(TEXT("Evelyn's Diner"));Diner.Category=EBusinessCategory::Restaurant;Diner.Ownership=EBusinessOwnershipStatus::Owned;Diner.bLayoutImplemented=true;Diner.CashOnHand=200;Diner.WorldLocation=FVector(108000,-67800,0);
  CampaignState->Businesses.Add(Diner);
 }
 SaveCampaign();return true;
}
