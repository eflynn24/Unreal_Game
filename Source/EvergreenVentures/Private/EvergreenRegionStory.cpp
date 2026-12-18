#include "EvergreenRegionManager.h"
#include "EvergreenStoryRules.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenReceptionGameMode.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenPocVehiclePawn.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

namespace
{
 const FName MotelId(TEXT("property:RoadsideMotel"));
 const FName DinerId(TEXT("business:EvelynsDiner"));
 const FName WarehouseId(TEXT("business:NorthwoodWarehouse"));
 double MotelCash(UEvergreenBusinessSubsystem* B)
 {
  FBusinessPersistentRecord Record;
  return B && B->FindBusiness(MotelId,Record)?Record.CashOnHand:0;
 }
 FString ActionLabel(FName A)
 {
  static const TMap<FName,FString> Labels={
   {TEXT("story_envelope"),TEXT("Speak with Walter about the envelope")},
   {TEXT("story_registration"),TEXT("Read Daniel Ward's registration")},
   {TEXT("story_maintenance"),TEXT("Unlock storage and read the Room 107 log")},
   {TEXT("story_storage_locked"),TEXT("Inspect the locked storage cabinet")},
   {TEXT("story_payments"),TEXT("Examine the historical Room 107 payments")},
   {TEXT("story_walter_room"),TEXT("Question Walter about Room 107")},
   {TEXT("story_adrian_offer"),TEXT("Meet Adrian Vale and hear his proposal")},
   {TEXT("story_connection"),TEXT("Compare the payments with Vale's proposal")},
   {TEXT("story_revelation"),TEXT("Decide what to do with the financial connection")},
   {TEXT("story_reveal_claire"),TEXT("Share the financial connection with Claire")},
   {TEXT("story_reveal_walter"),TEXT("Confront Walter with the financial records")},
   {TEXT("story_reveal_adrian"),TEXT("Use the financial records in negotiations")},
   {TEXT("story_evelyn_future"),TEXT("Discuss Evelyn's acquisition offer")},
   {TEXT("story_interviews"),TEXT("Read Daniel's industrial interview register")},
   {TEXT("story_walter_interview"),TEXT("Compare the employee list with Daniel's interviews")},
   {TEXT("story_walter_admission"),TEXT("Ask Walter about the original investigation")},
   {TEXT("story_investors"),TEXT("Discuss investors and commercial properties with Adrian")},
   {TEXT("story_noah"),TEXT("Talk with Noah about leaving town")},
   {TEXT("story_noah_regular"),TEXT("Talk with Noah")},
   {TEXT("story_confidentiality"),TEXT("Read the previous owner's private remittances")},
   {TEXT("story_article"),TEXT("Discuss Claire's article and the evidence")},
   {TEXT("story_article_adrian"),TEXT("Negotiate privately with Adrian about the article")},
   {TEXT("story_stronger_evidence"),TEXT("Read the corroborating worker letters")},
   {TEXT("story_owner_testimony"),TEXT("Read the previous owner's final statement")},
   {TEXT("story_private_evelyn"),TEXT("Speak with Evelyn after closing")},
   {TEXT("story_clear_tables"),TEXT("Clear the tables for Evelyn")},
   {TEXT("story_warehouse"),TEXT("Review the commercial property offer")},
   {TEXT("story_rest"),TEXT("Rest until morning; motel operations continue")},
   {TEXT("story_locked_facility"),TEXT("Inspect the locked industrial gate")},
   {TEXT("story_facility"),TEXT("Enter the former industrial facility")},
   {TEXT("story_locked_property"),TEXT("Inspect the private property records")},
   {TEXT("story_property"),TEXT("Use the inherited authorization to inspect the property")}
  };
  const auto* Label=Labels.Find(A);return Label?*Label:FString();
 }
}

FName AEvergreenRegionManager::StoryChoiceTopic() const
{
 if(DialogueId==TEXT("diner_request"))return TEXT("claire_request");
 if(DialogueId==TEXT("story_adrian_offer"))return TEXT("adrian_offer");
 if(DialogueId==TEXT("story_revelation"))return TEXT("revelation");
 if(DialogueId==TEXT("story_evelyn_future"))return TEXT("evelyn_future");
 if(DialogueId==TEXT("story_investors"))return TEXT("investors");
 if(DialogueId==TEXT("story_noah"))return TEXT("noah");
 if(DialogueId==TEXT("story_article"))return TEXT("article");
 return NAME_None;
}

TArray<FString> AEvergreenRegionManager::StoryMenuOptions() const
{
 const auto* S=State();if(!S)return {};
 const FName Topic=StoryChoiceTopic();
 if(!Topic.IsNone() && !S->Story.ResolvedDecisions.Contains(Topic))return FEvergreenStoryRules::Choices(S,Topic);
 if(DialogueId==TEXT("story_food"))return {TEXT("Coffee - $3"),TEXT("Pie and coffee - $8"),TEXT("Hot meal - $12"),TEXT("Maybe later.")};
 if(DialogueId==TEXT("story_rest"))return {TEXT("Rest until 08:00; staff and bookings continue during the night."),TEXT("Keep working.")};
 if(DialogueId==TEXT("story_warehouse"))return S->Story.bWarehousePurchased?TArray<FString>{TEXT("Return to business.")}:TArray<FString>{TEXT("Purchase the warehouse for $2,000."),TEXT("Keep the offer for another time.")};
 return {};
}

void AEvergreenRegionManager::StartStoryResult(const FString& Text)
{
 if(Voice)Voice->Stop();StoryFeedback=Text;DialogueId=TEXT("story_result");Line=0;
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
 B->GetCampaignState()->ActiveWorldConversation=NAME_None;B->GetCampaignState()->WorldConversationLine=0;B->SaveCampaign();
}

bool AEvergreenRegionManager::HandleStoryChoice(int32 C)
{
 auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();auto* S=State();if(!S)return false;
 const auto Options=StoryMenuOptions();if(Options.IsEmpty())return false;
 if(!Options.IsValidIndex(C))return true;
 StoryFeedback.Reset();
 if(DialogueId==TEXT("story_rest"))
 {
  if(C==0)
  {
   const int64 Morning=(S->CurrentGameMinute/1440+1)*1440+480;
   B->AdvanceCampaignTime(Morning-S->CurrentGameMinute);
   RefreshStoryWorld();StartStoryResult(TEXT("Morning at the Desert Lantern. Your employees and existing bookings continued through the night."));
  }
  else FinishDialogue();return true;
 }
 if(DialogueId==TEXT("story_food"))
 {
  if(C==3){FinishDialogue();return true;}
  const double Prices[]={3,8,12};
  if(MotelCash(B)<Prices[C]){StoryFeedback=TEXT("There is not enough money in the motel's available funds.");return true;}
  if(!B->PostBusinessTransaction(MotelId,EBusinessAccount::Supplies,-Prices[C],FText::FromString(TEXT("Meal at Evelyn's Diner"))))return true;
  ++S->Story.MealsOrdered;S->Story.EvelynBalance+=Prices[C];
  if(IsValid(DinerTableCoffeeProp1))DinerTableCoffeeProp1->SetActorHiddenInGame(false);
  StartStoryResult(C==0?TEXT("Evelyn brings a fresh cup of coffee. The radio plays quietly behind the counter."):TEXT("Evelyn brings your order to the table. You take a moment to eat and listen to the diner around you."));return true;
 }
 if(DialogueId==TEXT("story_warehouse"))
 {
  if(C!=0 || S->Story.bWarehousePurchased){FinishDialogue();return true;}
  if(!S->Story.bCommercialPropertiesAvailable || MotelCash(B)<2000){StoryFeedback=TEXT("This purchase needs $2,000 in available motel funds. Return when the business can afford it.");return true;}
  if(!B->PostBusinessTransaction(MotelId,EBusinessAccount::Financing,-2000,FText::FromString(TEXT("Northwood warehouse acquisition"))))return true;
  FBusinessPersistentRecord Business;Business.BusinessId=WarehouseId;Business.DisplayName=FText::FromString(TEXT("Northwood Warehouse"));Business.Category=EBusinessCategory::Warehouse;Business.Ownership=EBusinessOwnershipStatus::Owned;Business.bLayoutImplemented=true;
  if(const auto* D=Destination(TEXT("commercial"))){Business.WorldLocation=D->Location;Business.EntranceLocation=D->Parking;}
  B->RegisterBusiness(Business);S->Story.bWarehousePurchased=true;S->Story.LastWarehouseAccountingDay=S->CurrentGameMinute/1440;
  StartStoryResult(TEXT("The warehouse is now part of your business portfolio. Daily operating proceeds are recorded in its accounts and transferred to the motel after any agreed Vale profit share."));return true;
 }
 const FName Topic=StoryChoiceTopic();if(Topic.IsNone())return false;
 FString Reason;
 if(!FEvergreenStoryRules::CanChoose(S,Topic,C,MotelCash(B),Reason)){StoryFeedback=Reason;return true;}
 if(Topic==TEXT("claire_request") && C==1){DialogueId=TEXT("story_claire_question");Line=0;PlayLine();return true;}
 if(!B->ApplyStoryDecision(Topic,C,Reason)){StoryFeedback=Reason;return true;}
 if(Topic==TEXT("claire_request"))
 {
  S->bUnfinishedBusinessActive=C!=3;S->RegionalWaypoint=TEXT("motel");
  const FString Replies[]={TEXT("Claire gives you her contact information. 'Just be careful who you ask about him. People around here have very selective memories.'"),TEXT(""),TEXT("Claire agrees to share the property information she can verify. She gives you her contact details and warns you to be careful who you ask about Daniel."),TEXT("Claire accepts your refusal and leaves her contact information. You can continue managing the motel or investigate independently."),TEXT("You promise to look, while deciding to keep any discoveries private. Claire leaves her contact information; your actual disclosures remain your choice.")};
  StartStoryResult(Replies[C]);
 }
 else if(Topic==TEXT("revelation"))
 {
  S->RegionalWaypoint=C==0?FName(TEXT("diner")):FName(TEXT("motel"));
  StartStoryResult(C==2?TEXT("You keep the evidence in your own notebook. Chapter One ends with the question unresolved: did Daniel uncover the town's past, or something still happening? Evelyn's acquisition offer opens the next chapter."):TEXT("Your intention is recorded. Speak to the person you selected to act on the discovery; the evidence remains yours until that conversation."));
 }
 else if(Topic==TEXT("evelyn_future"))
 {
  S->RegionalWaypoint=TEXT("sheriff");RefreshStoryWorld();
  StartStoryResult(FString::Printf(TEXT("The diner decision is recorded. Your share: %.0f%%. Evelyn's balance: $%.0f. %s Her work schedule and future willingness to help now reflect your decision. The public industrial interview register offers another lead on Daniel."),S->Story.DinerEquity*100,S->Story.EvelynBalance,FEvergreenStoryRules::DinerEmploysEvelyn(S)?TEXT("Evelyn remains at the diner."):TEXT("Evelyn has lost her role at the diner and returns to her home.")));
 }
 else if(Topic==TEXT("article"))
 {
  if(C==3 && !S->Story.bStrongerEvidenceFound)StartStoryResult(TEXT("Claire holds the article. The worker correspondence at the sheriff's public records desk may provide independent corroboration. You have not committed to publication."));
  else if(C==1)StartStoryResult(TEXT("You arrange to speak privately with Adrian. Meet him at the motel before the article decision is resolved."));
  else StartStoryResult(FString::Printf(TEXT("Your article decision is recorded. Claire's trust is now %d. Commercial confidence is %d%%, affecting the warehouse's operating proceeds. The previous owner's final correspondence remains to be examined."),S->ClaireTrust,S->Story.CommercialConfidence));
 }
 else if(Topic==TEXT("adrian_offer"))StartStoryResult(C==0?TEXT("Vale's $1,500 financing is posted to the motel account, with a 15% claim on future commercial profits. His written proposal names Northwood Property Holdings. Compare it with the Room 107 statements."):TEXT("You retain the written proposal without accepting financing. Northwood Property Holdings appears among the redevelopment interests. Compare it with the motel records."));
 else if(Topic==TEXT("investors"))StartStoryResult(TEXT("Your investor decision is recorded. Adrian's commercial property prospectus is available for review. The profit share, if any, applies to future warehouse proceeds; existing motel room revenue stays in its own accounts."));
 else if(Topic==TEXT("noah"))StartStoryResult(C==0?TEXT("Noah appreciates being heard. For now, he keeps his place in the town's daily life."):C==1?TEXT("You support Noah's decision to leave. He begins preparing for the journey rather than being talked out of it."):TEXT("Your $75 contribution is recorded. Noah can choose his next step without owing you a promise to stay."));
 B->SaveCampaign();return true;
}

FName AEvergreenRegionManager::StoryActionAt(const FVector& P,FVector& Aim) const
{
 const auto* S=State();const auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();if(!S || !M || !S->bTutorialCompleted)return NAME_None;
 const auto& Q=S->Story;
 auto Near=[&](AActor* A,float R=195.f){if(!IsValid(A) || A->IsHidden())return false;Aim=A->GetActorLocation();return FVector::Dist(P,Aim)<R;};
 if(Near(M->GetWalterActor(),235))
 {
  if(S->bClaireCallCompleted && !Q.bEnvelopeReceived)return TEXT("story_envelope");
  if(Q.bRegistrationFound && Q.bMaintenanceFound && Q.bPaymentsFound && !Q.bWalterQuestioned)return TEXT("story_walter_room");
  if(Q.RevelationPlan==1 && !Q.bRevelationResolved)return TEXT("story_reveal_walter");
  if(Q.bWalterInterviewLinked && !Q.bWalterAdmission)return TEXT("story_walter_admission");
 }
 if(Near(Adrian,235))
 {
  if(Q.AdrianOffer==INDEX_NONE)return TEXT("story_adrian_offer");
  if(Q.RevelationPlan==3 && !Q.bRevelationResolved)return TEXT("story_reveal_adrian");
  if(Q.bArticleNegotiationPending)return TEXT("story_article_adrian");
  if(Q.bWalterInterviewLinked && Q.InvestorDecision==INDEX_NONE)return TEXT("story_investors");
  if(Q.bCommercialPropertiesAvailable)return TEXT("story_warehouse");
 }
 if(Near(M->GetRecordMarker(),155))
 {
  if(Q.ClaireRequest!=INDEX_NONE && !Q.bRegistrationFound)return TEXT("story_registration");
  if(Q.AdrianOffer!=INDEX_NONE && Q.bWalterQuestioned && !Q.bPaymentConnectionFound)return TEXT("story_connection");
  if(Q.bPaymentConnectionFound && Q.RevelationPlan==INDEX_NONE)return TEXT("story_revelation");
  if(Q.bWalterInterviewLinked && !Q.bConfidentialityPaymentsFound)return TEXT("story_confidentiality");
  if(FEvergreenStoryRules::Mission(S)==EEvergreenStoryMission::Testimony)return TEXT("story_owner_testimony");
 }
 if(Near(StoryProps.FindRef(TEXT("storage"))))return Q.bRegistrationFound && Q.bEnvelopeReceived && !Q.bMaintenanceFound?FName(TEXT("story_maintenance")):!Q.bEnvelopeReceived?FName(TEXT("story_storage_locked")):NAME_None;
 if(Q.bRegistrationFound && !Q.bPaymentsFound && Near(StoryProps.FindRef(TEXT("payments")),155))return TEXT("story_payments");
 if(Near(StoryProps.FindRef(TEXT("public_records")),180))
 {
  if(Q.DinerOutcome!=INDEX_NONE && !Q.bInterviewListFound)return TEXT("story_interviews");
  if(Q.bInterviewListFound && !Q.bWalterInterviewLinked)return TEXT("story_walter_interview");
  if(Q.bArticleRequested && !Q.bStrongerEvidenceFound)return TEXT("story_stronger_evidence");
 }
 if(Q.bEvelynHelpAccepted && !Q.bEvelynHelpedWithShift && Near(DinerTableCoffeeProp2,165))return TEXT("story_clear_tables");
 if(Near(Evelyn,235))
 {
  if(Q.bRevelationResolved && Q.DinerOutcome==INDEX_NONE)return TEXT("story_evelyn_future");
  const auto* D=Destination(TEXT("diner"));
  if(Q.bEvelynAfterHoursInvitation && !Q.bEvelynPrivateConversation && D && !IsOpenAt(*D,S->CurrentGameMinute))return TEXT("story_private_evelyn");
 }
 if(Near(Claire,235))
 {
  if(Q.RevelationPlan==0 && !Q.bRevelationResolved)return TEXT("story_reveal_claire");
  if(FEvergreenStoryRules::Mission(S)==EEvergreenStoryMission::Article)return TEXT("story_article");
  if(Q.ClaireRequest==INDEX_NONE && Q.bEnvelopeShown)return TEXT("diner");
 }
 if(Near(DinerCustomer,220))return Q.bWalterInterviewLinked && Q.NoahDecision==INDEX_NONE?FName(TEXT("story_noah")):FName(TEXT("story_noah_regular"));
 if(Near(StoryProps.FindRef(TEXT("rest")),140))return TEXT("story_rest");
 if(Near(StoryProps.FindRef(TEXT("facility_records")),175))return Q.bIndustrialFacilityAccessible?FName(TEXT("story_facility")):FName(TEXT("story_locked_facility"));
 if(Near(StoryProps.FindRef(TEXT("property_records")),175))return Q.bProminentPropertiesAccessible?FName(TEXT("story_property")):FName(TEXT("story_locked_property"));
 return NAME_None;
}

FString AEvergreenRegionManager::StoryInteractionPrompt(const FVector& Player) const
{
 FVector Aim;const FName Action=StoryActionAt(Player,Aim);if(Action.IsNone())return FString();
 const FString Label=Action==TEXT("diner")?TEXT("Speak with Claire about Daniel Ward"):ActionLabel(Action);
 return Label.IsEmpty()?FString():TEXT("E  ")+Label;
}

bool AEvergreenRegionManager::TryStoryInteraction(AEvergreenPlayerCharacter* Player)
{
 FVector Aim;const FName Action=StoryActionAt(Player->GetActorLocation(),Aim);if(Action.IsNone())return false;
 FCollisionQueryParams Q;Q.AddIgnoredActor(Player);if(Adrian)Q.AddIgnoredActor(Adrian);if(Evelyn)Q.AddIgnoredActor(Evelyn);if(Claire)Q.AddIgnoredActor(Claire);if(DinerCustomer)Q.AddIgnoredActor(DinerCustomer);
 if(auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();M && M->GetWalterActor())Q.AddIgnoredActor(M->GetWalterActor());
 FHitResult Hit;const FVector Start=Player->GetActorLocation()+FVector(0,0,35);
 if(GetWorld()->LineTraceSingleByChannel(Hit,Start,Aim+FVector(0,0,35),ECC_Visibility,Q) && Hit.Distance<FVector::Dist(Start,Aim+FVector(0,0,35))-80)return false;
 if(Action==TEXT("story_article"))FEvergreenStoryRules::Record(State(),TEXT("article_request"));
 StoryFeedback.Reset();StartDialogue(Action);return true;
}

void AEvergreenRegionManager::FinishStoryDialogue(FName D)
{
 auto* S=State();if(!S)return;auto& Q=S->Story;
 static const TMap<FName,FName> Events={
  {TEXT("story_envelope"),TEXT("envelope")},{TEXT("story_registration"),TEXT("registration")},
  {TEXT("story_maintenance"),TEXT("maintenance")},{TEXT("story_payments"),TEXT("payments")},
  {TEXT("story_walter_room"),TEXT("question_walter")},{TEXT("story_connection"),TEXT("payment_connection")},
  {TEXT("story_reveal_claire"),TEXT("resolve_revelation")},{TEXT("story_reveal_walter"),TEXT("resolve_revelation")},{TEXT("story_reveal_adrian"),TEXT("resolve_revelation")},
  {TEXT("story_show_envelope"),TEXT("show_envelope")},{TEXT("story_interviews"),TEXT("industrial_interviews")},
  {TEXT("story_walter_interview"),TEXT("walter_interview")},{TEXT("story_walter_admission"),TEXT("walter_admission")},
  {TEXT("story_confidentiality"),TEXT("confidentiality_payments")},{TEXT("story_stronger_evidence"),TEXT("stronger_evidence")},
  {TEXT("story_owner_testimony"),TEXT("owner_testimony")},{TEXT("story_clear_tables"),TEXT("help_evelyn")}
 };
 if(const FName* Event=Events.Find(D))FEvergreenStoryRules::Record(S,*Event);
 if(D==TEXT("story_walter_room"))
 {
  S->WalterScheduleState=1;S->WalterDepartureDay=S->CurrentGameMinute/1440;
  if(auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();M && M->GetWalterActor())
   M->GetWalterActor()->WalkRoute({{FVector(1240,160,90),nullptr},{FVector(1800,700,90),nullptr}});
 }
 if(D==TEXT("story_show_envelope")){S->bSpokeEvelynAtCounter=true;S->bMetEvelyn=true;}
 if(D==TEXT("story_private_evelyn")){Q.bEvelynPrivateConversation=true;Q.EvelynTrust+=2;}
 if(D==TEXT("story_help"))Q.bEvelynHelpAccepted=true;
 if(D==TEXT("story_clear_tables")){if(IsValid(DinerTableCoffeeProp2))DinerTableCoffeeProp2->SetActorHiddenInGame(true);}
 if(D==TEXT("story_reveal_adrian"))Q.AdrianInfluence+=2;
 if(D==TEXT("story_article_adrian") && Q.bArticleNegotiationPending)FEvergreenStoryRules::Choose(S,TEXT("article"),1);
 GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
}

void AEvergreenRegionManager::ApplyStoryEconomy()
{
 auto* S=State();auto& Q=S->Story;auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();
 const int64 Day=S->CurrentGameMinute/1440;
 if(Q.DinerOutcome!=INDEX_NONE && Q.LastDinerAccountingDay<Day)
 {
  const int64 Days=Q.LastDinerAccountingDay<0?0:Day-Q.LastDinerAccountingDay;Q.LastDinerAccountingDay=Day;
  if(Q.DinerOutcome==0)Q.EvelynBalance+=60*Days;
  else if(Q.DinerOutcome==1)Q.EvelynBalance+=30*Days;
  else if(Q.DinerOutcome==2)Q.EvelynBalance+=75*Days;
  else Q.EvelynBalance-=15*Days;
  if(Q.DinerEquity>0 && Days>0)
  {
   const double Profit=90.*Days;
   const double Dividend=Profit*Q.DinerEquity;
   B->PostBusinessTransaction(DinerId,EBusinessAccount::ServiceRevenue,Profit,FText::FromString(TEXT("Diner daily net operating proceeds, after staff and supplies")));
   B->PostBusinessTransaction(DinerId,EBusinessAccount::Financing,-Dividend,FText::FromString(TEXT("Owner dividend transfer")));
   B->PostBusinessTransaction(MotelId,EBusinessAccount::Financing,Dividend,FText::FromString(TEXT("Evelyn's Diner dividend")));
  }
  B->SaveCampaign();
 }
 if(Q.bWarehousePurchased && Q.LastWarehouseAccountingDay<Day)
 {
  const int64 Days=Q.LastWarehouseAccountingDay<0?0:Day-Q.LastWarehouseAccountingDay;Q.LastWarehouseAccountingDay=Day;
  const double Proceeds=80.*Days*Q.CommercialConfidence/100.;const double Share=Proceeds*Q.ValeProfitShare;
  if(Proceeds>0)
  {
   B->PostBusinessTransaction(WarehouseId,EBusinessAccount::ServiceRevenue,Proceeds,FText::FromString(TEXT("Warehouse net operating proceeds")));
   if(Share>0)B->PostBusinessTransaction(WarehouseId,EBusinessAccount::Financing,-Share,FText::FromString(TEXT("Agreed Vale investor profit share")));
   B->PostBusinessTransaction(WarehouseId,EBusinessAccount::Financing,-(Proceeds-Share),FText::FromString(TEXT("Owner proceeds transfer")));
   B->PostBusinessTransaction(MotelId,EBusinessAccount::Financing,Proceeds-Share,FText::FromString(TEXT("Warehouse proceeds after investor share")));
  }
  B->SaveCampaign();
 }
}

void AEvergreenRegionManager::RefreshStoryWorld()
{
 auto* S=State();auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();if(!S || !M || !S->bTutorialCompleted)return;
 auto* PC=GetWorld()->GetFirstPlayerController();if(!PC || !PC->GetPawn())return;
 auto& Q=S->Story;const FVector Player=PC->GetPawn()->GetActorLocation();
 auto Prop=[&](FName Id,const TCHAR* Path,FVector Pos,FVector Scale=FVector(1))
 {
  if(IsValid(StoryProps.FindRef(Id)))return;
  auto* Mesh=LoadObject<UStaticMesh>(nullptr,Path);if(!Mesh)return;
  auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(Pos,FRotator::ZeroRotator);if(!A)return;
  A->GetStaticMeshComponent()->SetMobility(EComponentMobility::Movable);A->GetStaticMeshComponent()->SetStaticMesh(Mesh);A->SetActorScale3D(Scale);A->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);StoryProps.Add(Id,A);
 };
 const FVector Record=M->GetRecordMarker()?M->GetRecordMarker()->GetActorLocation():FVector(280,-400,100);
 Prop(TEXT("payments"),TEXT("/Game/Evergreen/Reception/Meshes/SM_Paperwork.SM_Paperwork"),Record+FVector(-135,0,0));
 Prop(TEXT("storage"),TEXT("/Game/Evergreen/Story/Meshes/SM_ArchiveCabinet.SM_ArchiveCabinet"),FVector(1120,390,0));
 Prop(TEXT("rest"),TEXT("/Game/Evergreen/Reception/Meshes/SM_CoffeeMug.SM_CoffeeMug"),FVector(190,-340,90));
 if(const auto* Office=Destination(TEXT("sheriff")))Prop(TEXT("public_records"),TEXT("/Game/Evergreen/Reception/Meshes/SM_RegistrationLedger.SM_RegistrationLedger"),Office->Location+FVector(110,-300,95));
 if(const auto* Mill=Destination(TEXT("mill")))Prop(TEXT("facility_records"),TEXT("/Game/Evergreen/Reception/Meshes/SM_Paperwork.SM_Paperwork"),Mill->Location+FVector(0,-120,100));
 Prop(TEXT("property_records"),TEXT("/Game/Evergreen/Reception/Meshes/SM_Paperwork.SM_Paperwork"),FVector(96140,-61910,100));
 if(const auto* D=Destination(TEXT("diner"));D && Q.bEnvelopeReceived && PC->GetPawn()->IsA<AEvergreenPocVehiclePawn>() && FVector::Dist2D(Player,D->Parking)<2400)FEvergreenStoryRules::Record(S,TEXT("town_drive"));
 // Room 107 is a historical hold, not an active guest generating modern income.
 for(auto& Business:S->Businesses)if(Business.BusinessId==MotelId)for(auto& Room:Business.Rooms)if(Room.RoomId==FName(TEXT("room_07")) && Room.Status==EBusinessRoomStatus::Ready){Room.Status=EBusinessRoomStatus::OutOfService;Room.bReadyForGuest=false;}
 if(Q.bWalterQuestioned && S->CurrentGameMinute>=Q.AdrianArrivalMinute && Q.AdrianArrivalMinute>=0)
 {
  if(!AdrianVehicle)
  {
   if(UClass* CarClass=LoadClass<AEvergreenPocVehiclePawn>(nullptr,TEXT("/Game/CitySampleVehicles/vehicle03_Car/BP_vehicle03_Car.BP_vehicle03_Car_C")))
   {
    AdrianVehicle=GetWorld()->SpawnActor<AEvergreenPocVehiclePawn>(CarClass,Q.bAdrianArrived?FVector(1960,650,10):FVector(6200,-334,10),FRotator::ZeroRotator);
    if(AdrianVehicle){AdrianVehicle->SetVehicleInputLocked(true);AdrianVehicle->Tags.Add(TEXT("EvergreenStory=AdrianCar"));}
   }
  }
  if(Q.bAdrianArrived && !Adrian)
  {
   FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
   Adrian=GetWorld()->SpawnActor<AEvergreenMotelGuest>(FVector(1900,390,90),FRotator(0,180,0),Params);
   if(Adrian){Adrian->SetGuestName(FText::FromString(TEXT("Adrian Vale  ·  Vale Development")));Adrian->WalkRoute({{FVector(1180,160,90),nullptr}});}
  }
 }
 // Evelyn's outcome changes her actual location, employment and daily finances.
 if(Evelyn && !IsTalking() && !FEvergreenStoryRules::DinerEmploysEvelyn(S))
 {
  const FVector Home(92175,-63700,90);
  if(Evelyn->HasReachedDestination() && FVector::Dist2D(Evelyn->GetActorLocation(),Home)>180)Evelyn->WalkRoute({{Home,nullptr}});
  if(!Destination(TEXT("evelyn_home")))
  {FRegionalDestination HomePlace;HomePlace.Id=TEXT("evelyn_home");HomePlace.Name=TEXT("Evelyn's home");HomePlace.Location=Home;HomePlace.Parking=FVector(92000,-62000,0);HomePlace.Opens=HomePlace.Closes=0;Destinations.Add(HomePlace);}
  if(const auto* D=Destination(TEXT("diner"));D && !DinerManager)
  {
   DinerManager=GetWorld()->SpawnActor<AEvergreenMotelGuest>(D->Location+FVector(420,-1060,90),FRotator(0,90,0));
   if(DinerManager)DinerManager->SetGuestName(FText::FromString(Q.DinerOutcome==4?TEXT("June Parker  ·  Vale diner manager"):TEXT("June Parker  ·  Diner manager")));
  }
 }
 if(Evelyn && Q.bEvelynAfterHoursInvitation && !Q.bEvelynPrivateConversation && FEvergreenStoryRules::EvelynWillHelp(S))
 {
  if(const auto* D=Destination(TEXT("diner"));D && !IsOpenAt(*D,S->CurrentGameMinute) && FVector::Dist2D(Player,D->Location)<2200)
  {Evelyn->SetNarrativeActive(true);if(Evelyn->HasReachedDestination())Evelyn->WalkRoute({{D->Location+FVector(420,-1060,90),nullptr}});}
 }
 if(DinerCustomer && Q.NoahDecision==1 && !IsTalking())
 {
  const FVector Stop(102500,-64400,90);
  if(DinerCustomer->HasReachedDestination() && FVector::Dist2D(DinerCustomer->GetActorLocation(),Stop)>180)DinerCustomer->WalkRoute({{Stop,nullptr}});
 }
 ApplyStoryEconomy();
}

void AEvergreenRegionManager::UpdateStoryArrival(float Dt)
{
 auto* S=State();if(!S || !AdrianVehicle || S->Story.bAdrianArrived)return;
 AdrianCarDistance=FMath::Min(AdrianCarDistance+400.f*Dt,5500.f);
 const float T=AdrianCarDistance/5500.f;
 AdrianVehicle->SetCinematicRoadPose(FMath::Lerp(FVector(6200,-334,10),FVector(1960,650,10),T),FVector(-1,.2,0));
 AdrianVehicle->UpdateCinematicWheels(AdrianCarDistance,0);
 if(T>=1){S->Story.bAdrianArrived=true;GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();}
}
