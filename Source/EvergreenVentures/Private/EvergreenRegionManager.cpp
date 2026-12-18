#include "EvergreenRegionManager.h"
#include "EvergreenStoryRules.h"
#include "EvergreenRegionWidget.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenMotelAudioSubsystem.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenPocVehiclePawn.h"
#include "ChaosVehicleMovementComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenReceptionGameMode.h"
#include "Components/AudioComponent.h"
#include "Components/HierarchicalInstancedStaticMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "EngineUtils.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Sound/SoundAttenuation.h"
#include "EvergreenWorldDialogue.inl"

namespace
{
 bool CanUseWorldStory(const UEvergreenCampaignSave* S,const AEvergreenReceptionGameMode* Mode)
 {
  if(!S || !Mode)return false;
  if(S->bTutorialCompleted)return true;
  return S->bTutorialCompleted;
 }
 bool CanOpenCountyMap(const UEvergreenCampaignSave* S,const AEvergreenReceptionGameMode* Mode)
 {
  if(!S || !Mode)return false;
  if(S->bTutorialCompleted)return true;
  return S->bTutorialCompleted;
 }
}

AEvergreenRegionManager::AEvergreenRegionManager()
{
 PrimaryActorTick.bCanEverTick=true;
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Region"));
 Forest=CreateDefaultSubobject<UHierarchicalInstancedStaticMeshComponent>(TEXT("RegionalForest"));Forest->SetupAttachment(RootComponent);Forest->SetCollisionEnabled(ECollisionEnabled::NoCollision);Forest->SetCanEverAffectNavigation(false);Forest->InstanceStartCullDistance=70000;Forest->InstanceEndCullDistance=100000;
}
AEvergreenRegionManager* AEvergreenRegionManager::Find(const UWorld* World)
{
 if(World)for(TActorIterator<AEvergreenRegionManager> It(World);It;++It)return *It;
 return nullptr;
}
UEvergreenCampaignSave* AEvergreenRegionManager::State() const
{
 return GetGameInstance()?GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->GetCampaignState():nullptr;
}
void AEvergreenRegionManager::BeginPlay(){Super::BeginPlay();}
void AEvergreenRegionManager::EndPlay(const EEndPlayReason::Type Reason)
{
 if(Ring)Ring->Stop();if(Voice)Voice->Stop();if(Panel)Panel->RemoveFromParent();
 Super::EndPlay(Reason);
}
bool AEvergreenRegionManager::IsOpenAt(const FRegionalDestination& Place,int64 Minute)
{
 const int32 Time=(Minute%1440+1440)%1440;
 return Place.Opens==Place.Closes || (Place.Opens<Place.Closes?Time>=Place.Opens && Time<Place.Closes:Time>=Place.Opens || Time<Place.Closes);
}
void AEvergreenRegionManager::CompleteClaireCall(UEvergreenCampaignSave* S)
{
 if(!S || S->bClaireCallCompleted)return;
 S->ClairePhoneConversation=NAME_None;S->ClairePhoneLine=0;
 S->bClaireCallCompleted=true;S->ClairePhoneState=3;S->RegionalWaypoint=TEXT("diner");
}
bool AEvergreenRegionManager::ShouldRing(const UEvergreenCampaignSave* S)
{
 return S && S->bTutorialCompleted && !S->bClaireCallCompleted && S->ClairePhoneState==0 && S->bSophieAccommodationChoiceMade && S->bFinalWalterConversationComplete && S->IntroGuestCheckIns==2 && S->IntroGuestCheckOuts==2;
}
const FRegionalDestination* AEvergreenRegionManager::Destination(FName Id) const
{return Destinations.FindByPredicate([Id](const FRegionalDestination& D){return D.Id==Id;});}

void AEvergreenRegionManager::ApplyEvelynTopic(UEvergreenCampaignSave* S,int32 Topic)
{
 if(!S || Topic<0 || Topic>2)return;
 S->EvelynTopicsAskedMask|=static_cast<uint8>(1<<Topic);
 if(Topic==2)S->bAskedEvelynTownHistory=true;
}
void AEvergreenRegionManager::ApplyClaireQuestion(UEvergreenCampaignSave* S,int32 Question)
{
 if(!S || Question<0 || Question>5)return;
 S->ClaireQuestionsAskedMask|=static_cast<uint8>(1<<Question);
}
void AEvergreenRegionManager::ApplyClaireStance(UEvergreenCampaignSave* S,int32 Stance)
{
 if(!S || Stance<0 || Stance>3)return;
 S->ClaireStance=Stance;
 S->ClaireTrust+=Stance==0?5:Stance==1?2:Stance==2?-1:-3;
}
void AEvergreenRegionManager::ApplyDinerDecision(UEvergreenCampaignSave* S,int32 Decision)
{
 if(!S || Decision<0 || Decision>3)return;
 S->DinerDecision=Decision;
 S->bMetClaireAtDiner=true;
 if(Decision==0)
 {
  S->ClaireTrust+=10;
  S->bUnfinishedBusinessActive=true;
  S->bInvestigationDeferred=false;
  S->RegionalWaypoint=TEXT("motel");
 }
 else if(Decision==1)
 {
  S->bUnfinishedBusinessActive=true;
  S->bInvestigationDeferred=false;
  S->RegionalWaypoint=TEXT("motel");
 }
 else if(Decision==2)
 {
  S->bUnfinishedBusinessActive=true;
  S->bWalterDinerFollowupUnlocked=true;
  S->bInvestigationDeferred=false;
  S->RegionalWaypoint=TEXT("motel");
 }
 else
 {
  S->ClaireTrust-=5;
  S->bInvestigationDeferred=true;
 }
 if(Decision<3)
 {
  S->DiscoveredDocuments.AddUnique(TEXT("claire_contact_note"));
  S->DiscoveredDocuments.AddUnique(TEXT("emily_carter_dates"));
 }
}
void AEvergreenRegionManager::ApplyClaireFollowUpDecision(UEvergreenCampaignSave* S,int32 Decision)
{
 if(!S || Decision<0 || Decision>1)return;
 S->ClaireFollowUpDecision=Decision;
 if(Decision==0)S->ClaireTrust+=10;
}
void AEvergreenRegionManager::ApplyArchiveInspection(UEvergreenCampaignSave* S)
{
 if(!S)return;
 S->bPreviousOwnerRecordFound=true;
 S->bEmilyCarterReferenceFound=true;
 S->bUnfinishedBusinessActive=true;
 S->DiscoveredDocuments.AddUnique(TEXT("archived_guest_records"));
 S->DiscoveredDocuments.AddUnique(TEXT("emily_carter_receipt"));
}
void AEvergreenRegionManager::ApplyWalterFollowup(UEvergreenCampaignSave* S)
{
 if(!S)return;
 S->bSpokeWithWalterAboutDiner=true;
}

void AEvergreenRegionManager::Tick(float Dt)
{
 Super::Tick(Dt);auto* S=State();auto* PC=UGameplayStatics::GetPlayerController(this,0);auto* Mode=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();
 if(!S || !PC || !PC->GetPawn() || !Mode || !Mode->HasStartedReception())return;
 const float Now=GetWorld()->GetTimeSeconds();
 GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->SetStoryFocus(IsTalking() || ((S->ClairePhoneState==1 || S->ClairePhoneState==2) && FVector::Dist2D(PC->GetPawn()->GetActorLocation(),Telephone)<2000));
 const FVector PawnPos=PC->GetPawn()->GetActorLocation();
 const bool bDriving=PC->GetPawn()->IsA<AEvergreenPocVehiclePawn>();
 if(const auto* Diner=Destination(TEXT("diner")))
 {
  const bool bInsideDiner=!bDriving && FMath::Abs(PawnPos.X-Diner->Location.X)<760.f && PawnPos.Y<=Diner->Location.Y-25.f && PawnPos.Y>=Diner->Location.Y-1180.f && PawnPos.Z<320.f;
  if(!bPlayerWasInsideDiner && bInsideDiner && FMath::Abs(PawnPos.X-Diner->Location.X)<260.f && PawnPos.Y>Diner->Location.Y-260.f && (IsOpenAt(*Diner,S->CurrentGameMinute) || (S->bClaireCallCompleted && !S->bMetClaireAtDiner)))
  {
   const FVector BellPos=Diner->Location+FVector(0,0,230);
   GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->Play(TEXT("DinerBell"),EMotelAudioChannel::Effects,.75f,&BellPos);
   if(!S->bDinerEnteredOnce)
   {
    S->bDinerEnteredOnce=true;
    const FVector EvelynPos=Evelyn?Evelyn->GetActorLocation():Diner->Location+FVector(420,-1060,140);

    StartDialogue(TEXT("evelyn"));
    GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
   }
  }
  bPlayerWasInsideDiner=bInsideDiner;
 }
 // Claire begins at her booth and approaches after Evelyn's scene as you leave.
 if(const auto* D=Destination(TEXT("diner"));D && Claire)
 {
  if(S->Story.bEnvelopeShown && !S->bMetClaireAtDiner && !Panel && !bClaireApproachStarted && !bClaireReturningToBooth && FMath::Abs(PawnPos.X-D->Location.X)<210 && PawnPos.Y>D->Location.Y-260 && PawnPos.Y<D->Location.Y+100)
  {
   bClaireApproachStarted=true;Claire->SetDinerSeated(false);
   Claire->WalkRoute({{D->Location+FVector(-350,-455,90),nullptr},{D->Location+FVector(-200,-350,90),nullptr},{D->Location+FVector(0,-330,90),nullptr}});
  }
  if(bClaireApproachStarted && !bClaireReturningToBooth && !Panel && Claire->HasReachedDestination() && FVector::Dist2D(PawnPos,Claire->GetActorLocation())<350)StartDialogue(TEXT("diner"));
  if(bClaireReturningToBooth && Claire->HasReachedDestination())
  {
   Claire->SetActorLocationAndRotation(D->Location+FVector(-580,-455,90),FRotator(0,90,0),false,nullptr,ETeleportType::TeleportPhysics);
   Claire->SetDinerSeated(true);bClaireReturningToBooth=false;bClaireApproachStarted=false;
  }
 }
 if(S->bMetClaireAtDiner && !S->bReturnedToMotelAfterDiner && PawnPos.X<3000.f)
 {
  S->bReturnedToMotelAfterDiner=true;
  GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
 }
 if(S->bTutorialCompleted)
 {
  if(S->FreeRoamTransactionBaseline==INDEX_NONE)S->FreeRoamTransactionBaseline=S->Transactions.Num();
  if(S->Transactions.Num()>S->FreeRoamTransactionBaseline)S->bCompletedIndependentOperation=true;
  if(!Panel && !Mode->IsDeskOpen() && !Mode->IsConversationOpen())S->IndependentPlaySeconds+=Dt;
  if(ShouldRing(S)){S->ClairePhoneState=1;GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();UE_LOG(LogTemp,Display,TEXT("WORLD_CALL_RINGING after Sophie accommodation"));}
 }
 if((S->ClairePhoneState==1 || S->ClairePhoneState==2) && !IsTalking() && Now>=RingAt)
 {
  Ring=GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->Play(TEXT("TelephoneRing"),EMotelAudioChannel::Effects,.7f,&Telephone);
  RingAt=Now+7;
 }
 if(S->bTutorialCompleted || S->bTutorialCompleted)
 {
  // Real time passes gently during open-world navigation. Never fast-forward a stay for a story event.
  if(!Panel && !Mode->IsDeskOpen() && !Mode->IsConversationOpen())ClockSeconds+=Dt;
  if(ClockSeconds>=5){const int32 Minutes=FMath::FloorToInt(ClockSeconds/5);ClockSeconds-=Minutes*5;GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->AdvanceCampaignTime(Minutes);}
  for(const auto& Place:Destinations)if(FVector::Dist2D(PawnPos,Place.Location)<2200)S->VisitedTownLocations.AddUnique(Place.Id);
 }
 UpdateStoryArrival(Dt);
 if(Now>=PopulationAt){PopulationAt=Now+3;RefreshPopulation();RefreshStoryWorld();}
 if(Now>=RouteAt && (S->bTutorialCompleted || S->bTutorialCompleted))
 {
  RouteAt=Now+2;
  if(const auto* Place=Destination(S->RegionalWaypoint))CurrentRoute=FindRoadRoute(PawnPos,Place->Parking);
  else CurrentRoute.Reset();
 }
 if(Now>=SaveAt && S->bTutorialCompleted){SaveAt=Now+30;GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();}
}

void AEvergreenRegionManager::EnsureDinerProps(const FRegionalDestination& Diner)
{
 auto SpawnProp=[this](TObjectPtr<AActor>& Slot,const TCHAR* MeshPath,const FVector& Pos,const FRotator& Rot,const FVector& Scale)
 {
  if(IsValid(Slot))return;
  UStaticMesh* Mesh=LoadObject<UStaticMesh>(nullptr,MeshPath);if(!Mesh)return;
  FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  auto* Actor=GetWorld()->SpawnActor<AStaticMeshActor>(Pos,Rot,P);if(!Actor)return;
  auto* Comp=Actor->GetStaticMeshComponent();
  Comp->SetMobility(EComponentMobility::Movable);
  Comp->SetStaticMesh(Mesh);
  Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Actor->SetActorScale3D(Scale);
  Slot=Actor;
 };
 const FVector BoothCenter=Diner.Location+FVector(-580,-350,84);
 SpawnProp(DinerNotebookProp,TEXT("/Game/Evergreen/Reception/Meshes/SM_RegistrationLedger.SM_RegistrationLedger"),BoothCenter+FVector(-15,-22,0),FRotator(0,18,0),FVector(.65f,.65f,.65f));
 SpawnProp(DinerFolderProp,TEXT("/Game/Evergreen/Reception/Meshes/SM_Paperwork.SM_Paperwork"),BoothCenter+FVector(15,-10,1),FRotator(0,-12,0),FVector(.75f,.75f,.75f));
 SpawnProp(DinerClaireCoffeeProp,TEXT("/Game/Evergreen/Reception/Meshes/SM_CoffeeMug.SM_CoffeeMug"),BoothCenter+FVector(28,-38,0),FRotator(0,30,0),FVector(1.f));
 SpawnProp(DinerTableCoffeeProp1,TEXT("/Game/Evergreen/Reception/Meshes/SM_CoffeeMug.SM_CoffeeMug"),BoothCenter+FVector(-25,-34,0),FRotator(0,15,0),FVector(1.f));
 SpawnProp(DinerTableCoffeeProp2,TEXT("/Game/Evergreen/Reception/Meshes/SM_CoffeeMug.SM_CoffeeMug"),BoothCenter+FVector(-22,36,0),FRotator(0,-25,0),FVector(1.f));
 auto* S=State();
 const bool bCoffeesServed=S && (S->bMetClaireAtDiner || (S->Story.bEvelynHelpAccepted && !S->Story.bEvelynHelpedWithShift));
 if(IsValid(DinerTableCoffeeProp1) && !IsTalking())DinerTableCoffeeProp1->SetActorHiddenInGame(!bCoffeesServed);
 if(IsValid(DinerTableCoffeeProp2) && !IsTalking())DinerTableCoffeeProp2->SetActorHiddenInGame(!bCoffeesServed);
 if(IsValid(DinerFolderProp) && !IsTalking())DinerFolderProp->SetActorHiddenInGame(bCoffeesServed);
}

void AEvergreenRegionManager::RefreshPopulation()
{
 auto* S=State();if(!S)return;
 const auto* D=Destination(TEXT("diner"));if(!D)return;
 const auto* Mode=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();
 // Named residents exist on their work schedule, independent of the quest.
 const bool Open=(IsOpenAt(*D,S->CurrentGameMinute) || (S->bClaireCallCompleted && !S->bMetClaireAtDiner)) && !(S->Story.DinerOutcome==5 && S->Story.EvelynBalance < -1000);
 auto Ensure=[this](TObjectPtr<AEvergreenMotelGuest>& Person,const TCHAR* Name,FVector Position,FRotator Rot)
 {
  if(Person)return;FActorSpawnParameters P;P.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
  Person=GetWorld()->SpawnActor<AEvergreenMotelGuest>(Position,Rot,P);
  if(Person){Person->SetGuestName(FText::FromString(Name));Person->WaitForUnobservedEntry();}
 };
 Ensure(Evelyn,TEXT("Evelyn Mercer  ·  Diner owner"),D->Location+FVector(420,-1060,90),FRotator(0,90,0));
 Ensure(DinerCustomer,TEXT("Noah  ·  Local resident"),D->Location+FVector(-580,-925,90),FRotator(0,90,0));
 if(DinerRegulars.IsEmpty())
 {
  for(const auto& Spot:TArray<FVector>{FVector(580,-925,90),FVector(580,-715,90)})
  {
   FActorSpawnParameters Params;Params.SpawnCollisionHandlingOverride=ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
   auto* Regular=GetWorld()->SpawnActor<AEvergreenMotelGuest>(D->Location+Spot,FRotator(0,Spot.Y< -800?90:-90,0),Params);
   if(Regular){Regular->SetGuestName(FText::FromString(Spot.Y< -800?TEXT("Maya Bennett  ·  Diner regular"):TEXT("Jordan Brooks  ·  Diner regular")));Regular->SetDinerSeated(true);DinerRegulars.Add(Regular);}
  }
 }
 for(const auto& Regular:DinerRegulars)if(Regular)Regular->SetNarrativeActive(Open);
 EnsureDinerProps(*D);
 if(DinerCustomer)
 {
  if(Open){DinerCustomer->SetNarrativeActive(true);DinerCustomer->SetDinerSeated(true);}
  else if(!Open && !DinerCustomer->IsHidden())DinerCustomer->SetNarrativeActive(false);
 }
 if(Evelyn && !IsTalking() && !bEvelynServingTable && FEvergreenStoryRules::DinerEmploysEvelyn(S))
 {
  if(Open && S->bMetClaireAtDiner && !Evelyn->IsHidden() && Evelyn->HasReachedDestination() && GetWorld()->GetTimeSeconds()>EvelynWorkAt)
  {
   const FVector Work[]={{420,-1060,90},{520,-1060,90},{420,-1060,90},{350,-1040,90}};
   Evelyn->WalkRoute({{D->Location+Work[EvelynWorkPhase++%4],nullptr}});EvelynWorkAt=GetWorld()->GetTimeSeconds()+40;
  }
  if(Open && Evelyn->IsHidden()){Evelyn->WaitForUnobservedEntry();Evelyn->WalkRoute({{D->Location+FVector(420,-1060,90),nullptr}});}
  // Walk to the rear staff entrance before hiding; do not disappear in view.
  if(!Open && !Evelyn->IsHidden() && Evelyn->HasReachedDestination())
  {
   const FVector Back=D->Location+FVector(850,-1800,90);
   if(FVector::Dist2D(Evelyn->GetActorLocation(),Back)>150)Evelyn->WalkRoute({{D->Location+FVector(900,-700,90),nullptr},{Back,nullptr}});
   else
   {FVector V;FRotator R;GetWorld()->GetFirstPlayerController()->GetPlayerViewPoint(V,R);FHitResult H;FCollisionQueryParams Q;Q.AddIgnoredActor(Evelyn);if(GetWorld()->LineTraceSingleByChannel(H,V,Back,ECC_Visibility,Q) && H.Distance<FVector::Dist(V,Back)-100)Evelyn->SetNarrativeActive(false);}
  }
 }
 const bool bClaireShouldAppear=S->bClaireCallCompleted;
 if(bClaireShouldAppear)
 {
  Ensure(Claire,TEXT("Claire Hayes  ·  Journalist"),D->Location+FVector(-580,-455,90),FRotator(0,90,0));
  if(Claire && Open){Claire->SetNarrativeActive(true);if(!bClaireApproachStarted && !bClaireReturningToBooth)Claire->SetDinerSeated(true);}
 }
}

FString AEvergreenRegionManager::InteractionPrompt(const FVector& P) const
{
 auto* S=State();auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();
 if(!CanUseWorldStory(S,M) || Panel)return FString();
 if(const FString StoryPrompt=StoryInteractionPrompt(P);!StoryPrompt.IsEmpty())return StoryPrompt;
 if((S->ClairePhoneState==1 || S->ClairePhoneState==2) && FVector::Dist(P,Telephone)<190)return TEXT("E  Answer reception telephone");
 if(auto* W=M->GetWalterActor();W && !W->IsHidden() && FVector::Dist(P,W->GetActorLocation())<240)
 {
  if(S->bClaireCallCompleted && !S->bSpokeWithWalterAboutDiner && !S->Story.bEnvelopeReceived)return TEXT("E  Speak with Walter about the town");
  if((S->bMetClaireAtDiner || S->bWalterDinerFollowupUnlocked) && !S->bSpokeWithWalterAboutDiner)return TEXT("E  Speak with Walter about Daniel Ward");
 }
 if(Evelyn && !Evelyn->IsHidden() && FVector::Dist(P,Evelyn->GetActorLocation())<320)return TEXT("E  Speak with Evelyn Mercer");
 if(Claire && !Claire->IsHidden() && FVector::Dist(P,Claire->GetActorLocation())<240)return TEXT("E  Speak with Claire Hayes");
 if(S->bTutorialCompleted)if(const auto* Store=Destination(TEXT("supply"));Store && FVector::Dist2D(P,Store->Location+FVector(0,-400,0))<240)
  return IsOpenAt(*Store,S->CurrentGameMinute)?TEXT("E  Order motel supply bundle · $20 · delivery to motel"):TEXT("Supply store closed · opens 07:00");
 return FString();
}

bool AEvergreenRegionManager::TryInteract(AEvergreenPlayerCharacter* P)
{
 auto* S=State();auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();
 if(!P || Panel || !CanUseWorldStory(S,M))return false;
 if(TryStoryInteraction(P))return true;
 const FString Prompt=InteractionPrompt(P->GetActorLocation());if(Prompt.IsEmpty())return false;
 // Interaction requires an accessible nearby target; walls cannot be bypassed.
 FVector Aim=P->GetActorLocation();
 if(Prompt.Contains(TEXT("telephone")))Aim=Telephone;
 else if(Prompt.Contains(TEXT("Walter")))Aim=M->GetWalterActor()->GetActorLocation();
 else if(Prompt.Contains(TEXT("archived")))Aim=M->GetRecordMarker()->GetActorLocation();
 else if(Prompt.Contains(TEXT("Evelyn")))Aim=Evelyn->GetActorLocation();
 else if(Prompt.Contains(TEXT("Claire")))Aim=Claire->GetActorLocation();
 FHitResult H;FCollisionQueryParams Q;Q.AddIgnoredActor(P);if(Evelyn)Q.AddIgnoredActor(Evelyn);if(Claire)Q.AddIgnoredActor(Claire);if(M->GetWalterActor())Q.AddIgnoredActor(M->GetWalterActor());
 if(GetWorld()->LineTraceSingleByChannel(H,P->GetActorLocation()+FVector(0,0,35),Aim+FVector(0,0,35),ECC_Visibility,Q) && H.Distance<FVector::Dist(P->GetActorLocation(),Aim)-90)return false;
 if(Prompt.Contains(TEXT("archived"))){ApplyArchiveInspection(S);StartDialogue(TEXT("archive"));GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->AccentClue();return true;}
 if(Prompt.Contains(TEXT("telephone")))
 {if(Ring)Ring->Stop();S->ClairePhoneState=2;StartDialogue(S->ClairePhoneConversation.IsNone()?FName(TEXT("phone")):S->ClairePhoneConversation);return true;}
 if(Prompt.Contains(TEXT("town"))){StartDialogue(TEXT("walter_town"));return true;}
 if(Prompt.Contains(TEXT("Daniel Ward"))){StartDialogue(TEXT("walter_emily"));return true;}
 if(Prompt.Contains(TEXT("Evelyn"))){StartDialogue(S->bSpokeEvelynAtCounter?TEXT("evelyn_return"):TEXT("evelyn"));return true;}
 if(Prompt.Contains(TEXT("Claire")))
 {
  if(!S->bMetClaireAtDiner){StartDialogue(TEXT("diner"));return true;}
  if(S->bEmilyCarterReferenceFound && S->ClaireFollowUpDecision==INDEX_NONE){StartDialogue(TEXT("claire_followup"));return true;}
  if(S->DinerDecision==3 && !S->bEmilyCarterReferenceFound){StartDialogue(TEXT("diner_request"));return true;}
  StartDialogue(TEXT("claire_return"));return true;
 }
 if(Prompt.Contains(TEXT("Order")))
 {auto* B=GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>();const bool Ordered=B->OrderMotelSupplies();M->SetWorldPrompt(Ordered?TEXT("Order placed. Receive the delivery at the motel service bay."):TEXT("Order unavailable. Check funds or receive the outstanding delivery first."));return true;}
 return false;
}

void AEvergreenRegionManager::ToggleMap()
{
 if(Panel){if(!IsTalking())CloseInterface();return;}
 auto* S=State();auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();
 if(!CanOpenCountyMap(S,M) || M->IsDeskOpen() || M->IsConversationOpen())return;
 auto* PC=GetWorld()->GetFirstPlayerController();
 if(auto* Car=Cast<AEvergreenPocVehiclePawn>(PC->GetPawn()))
 {if(FMath::Abs(Car->GetVehicleMovementComponent()->GetForwardSpeed())>100){if(GEngine)GEngine->AddOnScreenDebugMessage(-1,2,FColor::Yellow,TEXT("Park before opening the regional map."));return;}Car->SetMenuBrake(true);}
 Panel=CreateWidget<UEvergreenRegionWidget>(PC);Panel->Configure(this,false);Panel->AddToViewport(45);Panel->SetKeyboardFocus();FInputModeUIOnly Input;Input.SetWidgetToFocus(Panel->TakeWidget());PC->SetInputMode(Input);PC->SetShowMouseCursor(true);
 if(auto* P=Cast<AEvergreenPlayerCharacter>(PC->GetPawn()))P->ClearMovementInput();
}

void AEvergreenRegionManager::SeatPlayerAtBooth(bool bSeat)
{
 auto* PC=GetWorld()->GetFirstPlayerController();
 auto* Player=PC?Cast<AEvergreenPlayerCharacter>(PC->GetPawn()):nullptr;
 const auto* Diner=Destination(TEXT("diner"));
 if(!Player || !Diner)return;
 if(bSeat && !bDinerSeatedForClaire)
 {
  PreDinerSeatLocation=Player->GetActorLocation();
  PreDinerSeatRotation=Player->GetActorRotation();
  DinerSeatX=DialogueId.ToString().StartsWith(TEXT("evelyn"))?580:-580;
  const FVector SeatPos=Diner->Location+FVector(DinerSeatX,-245,90);
  const FRotator FacingClaire=(Diner->Location+FVector(DinerSeatX,-455,90)-SeatPos).Rotation();
  Player->SetActorLocationAndRotation(SeatPos,FRotator(0,FacingClaire.Yaw,0),false,nullptr,ETeleportType::TeleportPhysics);
  Player->SetDinerSeated(true);
  bDinerSeatedForClaire=true;
 }
 else if(!bSeat && bDinerSeatedForClaire)
 {
  Player->SetDinerSeated(false);
  const FVector StandPos=Diner->Location+FVector(DinerSeatX>0?350:-350,-350,90);
  Player->SetActorLocationAndRotation(StandPos,PreDinerSeatRotation,false,nullptr,ETeleportType::TeleportPhysics);
  bDinerSeatedForClaire=false;
 }
}

void AEvergreenRegionManager::CloseInterface()
{
 if(Voice)Voice->Stop();if(Adrian){Adrian->PauseRoute(false);Adrian->SetAttentionTarget(nullptr);}if(DinerCustomer){DinerCustomer->PauseRoute(false);DinerCustomer->SetAttentionTarget(nullptr);}if(Panel){Panel->RemoveFromParent();Panel=nullptr;}
 if(Camera){Camera->Destroy();Camera=nullptr;}
 SeatPlayerAtBooth(false);
 if(bClaireApproachStarted && Claire)
 {
  if(const auto* D=Destination(TEXT("diner"))){Claire->WalkRoute({{D->Location+FVector(-200,-350,90),nullptr},{D->Location+FVector(-350,-455,90),nullptr}});bClaireReturningToBooth=true;}
 }
 if(bEvelynServingTable && Evelyn)
 {
  if(const auto* D=Destination(TEXT("diner")))Evelyn->WalkRoute({{D->Location+FVector(80,-700,90),nullptr},{D->Location+FVector(80,-1060,90),nullptr},{D->Location+FVector(420,-1060,90),nullptr}});
 }
 bEvelynServingTable=false;
 auto* PC=GetWorld()->GetFirstPlayerController();if(PC){if(auto* Car=Cast<AEvergreenPocVehiclePawn>(PC->GetPawn()))Car->SetMenuBrake(false);PC->SetInputMode(FInputModeGameOnly());PC->SetShowMouseCursor(false);if(PC->GetPawn())PC->SetViewTargetWithBlend(PC->GetPawn(),.4f);}
 if(Evelyn){Evelyn->PauseRoute(false);Evelyn->SetAttentionTarget(nullptr);}if(Claire){Claire->PauseRoute(false);Claire->SetAttentionTarget(nullptr);}
 if(auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();M && M->GetWalterActor()){M->GetWalterActor()->PauseRoute(false);M->GetWalterActor()->SetAttentionTarget(nullptr);}
 DialogueId=NAME_None;
}

void AEvergreenRegionManager::StartDialogue(FName Id)
{
 const bool Phone=Id==TEXT("phone") || Id==TEXT("question") || Id==TEXT("invitation");
 const bool Resume=Phone?State()->ClairePhoneConversation==Id:State()->ActiveWorldConversation==Id;
 StoryFeedback.Reset();
 bEvelynReturnContext=Id==TEXT("evelyn_return");
 DialogueId=Id;Line=Resume?(Phone?State()->ClairePhoneLine:State()->WorldConversationLine):0;State()->ActiveWorldConversation=Id;
 const auto* Lines=WorldLines().Find(Id);if(!Lines || (Line>=Lines->Num() && Id!=TEXT("phone") && Id!=TEXT("evelyn") && Id!=TEXT("evelyn_return") && Id!=TEXT("diner") && Id!=TEXT("diner_request") && Id!=TEXT("claire_followup")))Line=0;
 auto* PC=GetWorld()->GetFirstPlayerController();Panel=CreateWidget<UEvergreenRegionWidget>(PC);Panel->Configure(this,true);Panel->AddToViewport(45);Panel->SetKeyboardFocus();FInputModeUIOnly Input;Input.SetWidgetToFocus(Panel->TakeWidget());PC->SetInputMode(Input);PC->SetShowMouseCursor(true);
 if(auto* P=Cast<AEvergreenPlayerCharacter>(PC->GetPawn()))P->ClearMovementInput();
 if(Id.ToString().StartsWith(TEXT("story_"))){if(Adrian){Adrian->PauseRoute(true);Adrian->SetAttentionTarget(PC->GetPawn());}if(DinerCustomer){DinerCustomer->PauseRoute(true);DinerCustomer->SetAttentionTarget(PC->GetPawn());}}
 if(Id.ToString().StartsWith(TEXT("diner")) || Id.ToString().StartsWith(TEXT("claire")))
 {
  if(Claire){Claire->PauseRoute(true);Claire->SetAttentionTarget(PC->GetPawn());}
  if(!bClaireApproachStarted && (Id!=TEXT("diner") || Line>=3))SeatPlayerAtBooth(true);
 }
 else if(Id.ToString().StartsWith(TEXT("evelyn")))
 {
  if(Evelyn){Evelyn->PauseRoute(true);Evelyn->SetAttentionTarget(PC->GetPawn());}
 }
 else if(Id.ToString().StartsWith(TEXT("walter")))
 {
  if(auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();M && M->GetWalterActor()){M->GetWalterActor()->PauseRoute(true);M->GetWalterActor()->SetAttentionTarget(PC->GetPawn());}
 }
 PlayLine();
}

bool AEvergreenRegionManager::IsSpeaking() const
{
 return (Voice && Voice->IsPlaying()) || (DialogueId==TEXT("evelyn") && Line==4 && Evelyn && !Evelyn->HasReachedDestination());
}
bool AEvergreenRegionManager::IsChoosing() const
{
 const auto* StoryLines=WorldLines().Find(DialogueId);
 if((!StoryLines || Line>=StoryLines->Num()) && !StoryMenuOptions().IsEmpty())return true;
 if(DialogueId==TEXT("diner_stance"))return true;
 const auto* Lines=WorldLines().Find(DialogueId);
 if(!Lines || Line<Lines->Num())return false;
 return DialogueId==TEXT("phone") || DialogueId==TEXT("evelyn") || DialogueId==TEXT("evelyn_return") || DialogueId==TEXT("diner") || DialogueId==TEXT("diner_request") || DialogueId==TEXT("claire_followup");
}

FString AEvergreenRegionManager::DialogueSpeaker() const
{
 if(DialogueId==TEXT("story_result"))return TEXT("Journal");
 if(DialogueId.ToString().StartsWith(TEXT("story_")) && IsChoosing())return TEXT("Your decision");
 if(IsChoosing())
 {
  if(DialogueId==TEXT("evelyn") || DialogueId==TEXT("evelyn_return"))return TEXT("Evelyn Mercer — How do you respond?");
  if(DialogueId==TEXT("diner"))return TEXT("Claire Hayes — Ask a question");
  if(DialogueId==TEXT("diner_stance"))return TEXT("Claire Hayes — Where do you stand?");
  if(DialogueId==TEXT("diner_request"))return TEXT("Claire Hayes — Investigative decision");
  if(DialogueId==TEXT("claire_followup"))return TEXT("Claire Hayes — Share your findings?");
  return TEXT("How do you respond?");
 }
 const auto* Lines=WorldLines().Find(DialogueId);return Lines && Lines->IsValidIndex(Line)?(*Lines)[Line].Speaker:FString();
}

FString AEvergreenRegionManager::DialogueText() const
{
 if(DialogueId==TEXT("story_result"))return StoryFeedback;
 if(IsChoosing() && !StoryFeedback.IsEmpty())return StoryFeedback;
 if(DialogueId.ToString().StartsWith(TEXT("story_")) && IsChoosing())return TEXT("What will you do?");
 if(IsChoosing())
 {
  if(DialogueId==TEXT("evelyn"))return TEXT("Ask Evelyn about your relative or the town, or head over to meet Claire by the window.");
  if(DialogueId==TEXT("evelyn_return"))return TEXT("Ask Evelyn about the town's history, your relative, or get back to your day.");
  if(DialogueId==TEXT("diner"))return TEXT("Ask Claire about Daniel Ward and the properties Vale is trying to acquire.");
  if(DialogueId==TEXT("diner_stance"))return TEXT("Claire watches your reaction closely. Choose how open or guarded to be with her.");
  if(DialogueId==TEXT("diner_request"))return TEXT("Decide whether to look through the motel's old guest registers, consult Walter, or defer.");
  if(DialogueId==TEXT("claire_followup"))return TEXT("You found a loose receipt for Daniel Ward in Room 107 with a conflicting checkout date.");
  return TEXT("The investigation is optional. You can continue running the motel whichever response you choose.");
 }
 const auto* Lines=WorldLines().Find(DialogueId);return Lines && Lines->IsValidIndex(Line)?(*Lines)[Line].Text:FString();
}

TArray<FString> AEvergreenRegionManager::ChoiceOptions() const
{
 const auto StoryOptions=StoryMenuOptions();if(!StoryOptions.IsEmpty())return StoryOptions;
 const auto* S=State();
 if(DialogueId==TEXT("phone"))
 {
  return {TEXT("Of course. I'd like to know more."),TEXT("What exactly are you investigating?"),TEXT("I'm not sure I want to get involved."),TEXT("I'll get in touch if I find anything.")};
 }
 if(DialogueId==TEXT("evelyn") || DialogueId==TEXT("evelyn_return"))
 {
  const uint8 Mask=S?S->EvelynTopicsAskedMask:0;
  auto Tag=[Mask](const TCHAR* Text,int32 Bit){return (Mask&(1<<Bit))?FString(Text)+TEXT(" (Asked)"):FString(Text);};
  return {Tag(TEXT("What were they like?"),0),Tag(TEXT("Did you stay in touch with them?"),1),Tag(TEXT("Has the town changed much?"),2),TEXT("Show Evelyn the message from the envelope."),TEXT("Order something to eat or drink."),TEXT("Offer to help Evelyn with the tables."),TEXT("Thank Evelyn and continue exploring.")};
 }
 if(DialogueId==TEXT("diner"))
 {
  const uint8 Mask=S?S->ClaireQuestionsAskedMask:0;
  auto Tag=[Mask](const TCHAR* Text,int32 Bit){return (Mask&(1<<Bit))?FString(Text)+TEXT(" (Asked)"):FString(Text);};
  return {Tag(TEXT("Who was Daniel Ward?"),0),Tag(TEXT("Why did they contact you?"),1),Tag(TEXT("What did the police find?"),2),Tag(TEXT("Have you spoken to Walter?"),3),Tag(TEXT("Why are you still interested in this?"),4),Tag(TEXT("What aren't you telling me?"),5),TEXT("Continue — Share your reaction")};
 }
 if(DialogueId==TEXT("diner_stance"))
 {
  return {
   TEXT("Cooperative — \"If my relative thought this mattered, I want to help figure it out.\""),
   TEXT("Curious — \"I have plenty of questions, but I want to see what the facts show.\""),
   TEXT("Skeptical — \"Twelve years is a long time. It's easy to see patterns where there aren't any.\""),
   TEXT("Defensive — \"I just inherited a struggling motel. I don't want old rumors dragged onto my doorstep.\"")
  };
 }
 if(DialogueId==TEXT("diner_request"))
 {
  return {
   TEXT("I'll look through the records."),
   TEXT("I'll look, but I'm keeping anything I find."),
   TEXT("I'd rather speak with Walter first."),
   TEXT("I'm not getting involved right now.")
  };
 }
 if(DialogueId==TEXT("claire_followup"))
 {
  return {
   TEXT("Share what you found about Daniel Ward."),
   TEXT("Keep your findings to yourself for now.")
  };
 }
 return {};
}

FString AEvergreenRegionManager::ChoiceStateSignature() const
{
 const auto* S=State();
 return FString::Printf(TEXT("%s:%d:%d"),*DialogueId.ToString(),S?S->EvelynTopicsAskedMask:0,S?S->ClaireQuestionsAskedMask:0);
}

void AEvergreenRegionManager::UpdateDinerStaging()
{
 const auto* Diner=Destination(TEXT("diner"));if(!Diner)return;
 if(DialogueId==TEXT("evelyn"))
 {
  if(Line==4 && Evelyn && !bEvelynServingTable)
  {
   bEvelynServingTable=true;Evelyn->PauseRoute(false);
   Evelyn->WalkRoute({{Diner->Location+FVector(80,-1060,90),nullptr},{Diner->Location+FVector(80,-700,90),nullptr},{Diner->Location+FVector(300,-350,90),nullptr}});
  }
  if(Line==7)SeatPlayerAtBooth(true);
 }
 if(DialogueId==TEXT("diner") && Line==3 && !bClaireApproachStarted)SeatPlayerAtBooth(true);
 if(DialogueId==TEXT("story_show_envelope") && Line==4 && Evelyn)Evelyn->SetAttentionTarget(DinerCustomer);

}

void AEvergreenRegionManager::PlayLine()
{
 if(Voice)Voice->Stop();State()->WorldConversationLine=Line;State()->ActiveWorldConversation=DialogueId;
 if(DialogueId==TEXT("phone") || DialogueId==TEXT("question") || DialogueId==TEXT("invitation")){State()->ClairePhoneConversation=DialogueId;State()->ClairePhoneLine=Line;}
 GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
 UpdateDinerStaging();
 if(IsChoosing()){UpdateCamera();return;}
 const auto* Lines=WorldLines().Find(DialogueId);if(!Lines || !Lines->IsValidIndex(Line))return;
 const auto& L=(*Lines)[Line];
 if(!L.Clip.IsEmpty())Voice=GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->Play(L.Clip,EMotelAudioChannel::Dialogue,1.f);
 if(L.Clip.IsEmpty()){UpdateCamera();return;}
 if(L.Speaker==TEXT("Protagonist")){if(auto* P=Cast<AEvergreenPlayerCharacter>(GetWorld()->GetFirstPlayerController()->GetPawn()))P->AnimateSpeech(L.Clip);}
 else if(L.Speaker==TEXT("Evelyn") && Evelyn)Evelyn->AnimateSpeech(L.Clip);
 else if(L.Speaker==TEXT("Claire") && Claire && !DialogueId.ToString().StartsWith(TEXT("phone")) && !DialogueId.ToString().StartsWith(TEXT("question")) && !DialogueId.ToString().StartsWith(TEXT("invitation")))Claire->AnimateSpeech(L.Clip);
 else if(L.Speaker==TEXT("Walter"))if(auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();M && M->GetWalterActor())M->GetWalterActor()->AnimateSpeech(L.Clip);
 UpdateCamera();
}

void AEvergreenRegionManager::UpdateCamera()
{
 auto* PC=GetWorld()->GetFirstPlayerController();APawn* P=PC?PC->GetPawn().Get():nullptr;if(!P)return;
 if(!Camera)Camera=GetWorld()->SpawnActor<ACameraActor>();if(!Camera)return;
 FVector Target=P->GetActorLocation()+FVector(0,0,48),Position;
 const bool Phone=DialogueId==TEXT("phone") || DialogueId==TEXT("question") || DialogueId==TEXT("invitation");
 auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();
 if(DialogueId==TEXT("archive"))
 {Target=M->GetRecordMarker()->GetActorLocation();Position=Target+FVector(80,55,75);}
 else if(Phone)
 {
  if(Line%3==1){Target=Telephone;Position=Telephone+FVector(135,-60,85);}
  else if(Line%3==2){Target=Telephone+FVector(-80,0,-10);Position=Telephone+FVector(200,280,120);}
  else Position=Target+FVector(130,135,25);
 }
 else if(DialogueId.ToString().StartsWith(TEXT("story_")))
 {
  AActor* Partner=nullptr;const FString Id=DialogueId.ToString();
  if(Id.Contains(TEXT("adrian")) || Id.Contains(TEXT("investors")))Partner=Adrian;
  else if(Id.Contains(TEXT("walter")) || Id==TEXT("story_envelope"))Partner=M?M->GetWalterActor():nullptr;
  else if(Id.Contains(TEXT("evelyn")) || Id.Contains(TEXT("envelope")) || Id==TEXT("story_food") || Id==TEXT("story_help"))Partner=Evelyn;
  else if(Id.Contains(TEXT("claire")) || Id.Contains(TEXT("article")))Partner=Claire;
  else if(Id.Contains(TEXT("noah")))Partner=DinerCustomer;
  if(Partner)
  {
   if(DialogueSpeaker()!=TEXT("Protagonist"))Target=Partner->GetActorLocation()+FVector(0,0,53);
   const FVector Away=(P->GetActorLocation()-Partner->GetActorLocation()).GetSafeNormal2D();
   Position=Target+Away*155+FVector(-Away.Y,Away.X,0)*65+FVector(0,0,15);
  }
  else Position=Target+P->GetActorForwardVector()*160+FVector(0,0,25);
 }
 else if(bClaireApproachStarted && Claire && (DialogueId.ToString().StartsWith(TEXT("diner")) || DialogueId==TEXT("story_claire_question")))
 {
  if(DialogueSpeaker()!=TEXT("Protagonist"))Target=Claire->GetActorLocation()+FVector(0,0,53);
  const FVector Away=(P->GetActorLocation()-Claire->GetActorLocation()).GetSafeNormal2D();
  Position=Target+Away*160+FVector(-Away.Y,Away.X,0)*70+FVector(0,0,15);
 }
 else if(DialogueId.ToString().StartsWith(TEXT("diner")) || DialogueId.ToString().StartsWith(TEXT("claire")))
 {
  const auto* Diner=Destination(TEXT("diner"));
  const FVector BoothCenter=Diner?Diner->Location+FVector(-580,-350,118):P->GetActorLocation();
  if(DialogueId==TEXT("diner") && (Line==18 || Line==19) && Evelyn)
  {
   Target=Evelyn->GetActorLocation()+FVector(0,0,50);
   Position=BoothCenter+FVector(-125,95,45);
  }
  else
  {
   const FString Speaker=DialogueSpeaker();
   if(Claire && Speaker!=TEXT("Protagonist"))Target=Claire->GetActorLocation()+FVector(0,0,52);
   else Target=P->GetActorLocation()+FVector(0,0,52);
   Position=BoothCenter+FVector(210,Speaker==TEXT("Protagonist")?-85:85,42);
  }
 }
 else if(DialogueId.ToString().StartsWith(TEXT("walter")))
 {
  AActor* Walter=M?M->GetWalterActor():nullptr;
  if(Walter && DialogueSpeaker()!=TEXT("Protagonist"))Target=Walter->GetActorLocation()+FVector(0,0,53);
  const FVector Away=(P->GetActorLocation()-(Walter?Walter->GetActorLocation():P->GetActorLocation()-FVector(0,100,0))).GetSafeNormal2D();
  Position=Target+Away*185+FVector(110,0,20);
 }
 else
 {
  auto* Partner=DialogueId.ToString().StartsWith(TEXT("evelyn"))?Evelyn.Get():Claire.Get();
  if(Partner && DialogueSpeaker()!=TEXT("Protagonist"))Target=Partner->GetActorLocation()+FVector(0,0,53);
  const FVector Away=(P->GetActorLocation()-(Partner?Partner->GetActorLocation():P->GetActorLocation()-FVector(0,100,0))).GetSafeNormal2D();
  Position=Target+Away*185+FVector(110,0,20);
 }
 Camera->SetActorLocationAndRotation(Position,(Target-Position).Rotation());Camera->GetCameraComponent()->SetFieldOfView(52);PC->SetViewTargetWithBlend(Camera,.45f);
}

void AEvergreenRegionManager::ContinueDialogue()
{
 if(!IsTalking() || IsChoosing() || IsSpeaking())return;
 if(DialogueId==TEXT("story_result")){StoryFeedback.Reset();FinishDialogue();return;}
 const auto* Lines=WorldLines().Find(DialogueId);if(!Lines)return;
 ++Line;if(Line>=Lines->Num())
 {
  if(DialogueId==TEXT("diner") || DialogueId==TEXT("story_claire_question")){DialogueId=TEXT("diner_request");Line=0;PlayLine();return;}
  if(!StoryMenuOptions().IsEmpty() || DialogueId==TEXT("phone") || DialogueId==TEXT("evelyn") || DialogueId==TEXT("evelyn_return") || DialogueId==TEXT("diner") || DialogueId==TEXT("diner_request") || DialogueId==TEXT("claire_followup")){PlayLine();return;}
  if(DialogueId==TEXT("question")){DialogueId=TEXT("phone");Line=WorldLines().FindChecked(DialogueId).Num();PlayLine();return;}
  if(DialogueId==TEXT("evelyn_topic_0") || DialogueId==TEXT("evelyn_topic_1") || DialogueId==TEXT("evelyn_topic_2"))
  {
   DialogueId=bEvelynReturnContext?FName(TEXT("evelyn_return")):FName(TEXT("evelyn"));
   Line=WorldLines().FindChecked(DialogueId).Num();PlayLine();return;
  }
  if(DialogueId==TEXT("diner_q_0") || DialogueId==TEXT("diner_q_1") || DialogueId==TEXT("diner_q_2") || DialogueId==TEXT("diner_q_3") || DialogueId==TEXT("diner_q_4") || DialogueId==TEXT("diner_q_5"))
  {
   DialogueId=TEXT("diner");Line=WorldLines().FindChecked(DialogueId).Num();PlayLine();return;
  }
  if(DialogueId==TEXT("diner_stance_0") || DialogueId==TEXT("diner_stance_1") || DialogueId==TEXT("diner_stance_2") || DialogueId==TEXT("diner_stance_3"))
  {
   DialogueId=TEXT("diner_request");Line=0;PlayLine();return;
  }
  FinishDialogue();return;
 }
 PlayLine();
}

void AEvergreenRegionManager::ChooseResponse(int32 Choice)
{
 if(!IsChoosing())return;
 if(HandleStoryChoice(Choice))return;
 auto* S=State();
 if(DialogueId==TEXT("phone"))
 {
  if(Choice<0 || Choice>3)return;
  if(Choice==1){DialogueId=TEXT("question");Line=0;PlayLine();return;}
  S->ClaireResponse=Choice;S->ClaireTrust=Choice==0?10:Choice==2?-2:0;
  if(Choice==0){DialogueId=TEXT("invitation");Line=0;PlayLine();}
  else FinishDialogue();
  return;
 }
 if(DialogueId==TEXT("evelyn") || DialogueId==TEXT("evelyn_return"))
 {
  if(Choice<0 || Choice>6)return;
  if(Choice<=2)
  {
   ApplyEvelynTopic(S,Choice);
   DialogueId=FName(*FString::Printf(TEXT("evelyn_topic_%d"),Choice));Line=0;PlayLine();
   return;
  }
  if(Choice==3){if(!S->Story.bEnvelopeReceived){StoryFeedback=TEXT("Walter has an envelope for you at the motel.");return;}DialogueId=TEXT("story_show_envelope");Line=0;PlayLine();return;}
  if(Choice==4){DialogueId=TEXT("story_food");Line=0;PlayLine();return;}
  if(Choice==5){DialogueId=TEXT("story_help");Line=0;PlayLine();return;}
  DialogueId=DialogueId==TEXT("evelyn")?FName(TEXT("evelyn_bye")):FName(TEXT("evelyn_return_bye"));Line=0;PlayLine();
  return;
 }
 if(DialogueId==TEXT("diner"))
 {
  if(Choice<0 || Choice>6)return;
  if(Choice<=5)
  {
   ApplyClaireQuestion(S,Choice);
   DialogueId=FName(*FString::Printf(TEXT("diner_q_%d"),Choice));Line=0;PlayLine();
   return;
  }
  DialogueId=TEXT("diner_stance");Line=0;PlayLine();
  return;
 }
 if(DialogueId==TEXT("diner_stance"))
 {
  if(Choice<0 || Choice>3)return;
  ApplyClaireStance(S,Choice);
  DialogueId=FName(*FString::Printf(TEXT("diner_stance_%d"),Choice));Line=0;PlayLine();
  return;
 }
 if(DialogueId==TEXT("diner_request"))
 {
  if(Choice<0 || Choice>3)return;
  ApplyDinerDecision(S,Choice);
  DialogueId=FName(*FString::Printf(TEXT("diner_decision_%d"),Choice));Line=0;PlayLine();
  return;
 }
 if(DialogueId==TEXT("claire_followup"))
 {
  if(Choice<0 || Choice>1)return;
  ApplyClaireFollowUpDecision(S,Choice);
  DialogueId=FName(*FString::Printf(TEXT("claire_followup_%d"),Choice));Line=0;PlayLine();
  return;
 }
}

void AEvergreenRegionManager::FinishDialogue()
{
 const FName Finished=DialogueId;
 FinishStoryDialogue(Finished);
 auto* S=State();auto* M=GetWorld()->GetAuthGameMode<AEvergreenReceptionGameMode>();
 const bool Phone=DialogueId==TEXT("phone") || DialogueId==TEXT("invitation");
 if(Phone)
 {
  CompleteClaireCall(S);RouteAt=0;

  UE_LOG(LogTemp,Display,TEXT("WORLD_CALL_COMPLETE response=%d"),S->ClaireResponse);
 }
 if(DialogueId==TEXT("walter_town")){ApplyWalterFollowup(S);}
 if(DialogueId==TEXT("walter_emily")){ApplyWalterFollowup(S);}
 if(DialogueId==TEXT("archive")){FEvergreenStoryRules::Record(S,TEXT("registration"));}
 if(DialogueId==TEXT("evelyn_bye")){S->bMetEvelyn=true;S->bSpokeEvelynAtCounter=true;}
 if(DialogueId==TEXT("evelyn_return_bye")){S->bMetEvelyn=true;}
 if(DialogueId==TEXT("diner_decision_0") || DialogueId==TEXT("diner_decision_1") || DialogueId==TEXT("diner_decision_2") || DialogueId==TEXT("diner_decision_3"))
 {
  S->bMetClaireAtDiner=true;

  UE_LOG(LogTemp,Display,TEXT("WORLD_DINER_MEETING_COMPLETE decision=%d stance=%d"),S->DinerDecision,S->ClaireStance);
 }
 S->ActiveWorldConversation=NAME_None;S->WorldConversationLine=0;
 CloseInterface();GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
}

void AEvergreenRegionManager::SelectDestination(FName Id)
{
 if(!Destination(Id))return;State()->RegionalWaypoint=Id;RouteAt=0;GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>()->SaveCampaign();
}

FString AEvergreenRegionManager::JournalText() const
{
 const auto* S=State();if(!S)return FString();
 FString Journal=TEXT("CURRENT MISSION\n")+FEvergreenStoryRules::Title(FEvergreenStoryRules::Mission(S))+TEXT("\n")+FEvergreenStoryRules::Objective(S)+TEXT("\n\nMISSIONS\n");
 const int32 Current=static_cast<int32>(FEvergreenStoryRules::Mission(S));
 for(int32 I=0;I<=16;++I)Journal+=(I<Current?TEXT("[x] "):I==Current?TEXT("> "):TEXT("[ ] "))+FEvergreenStoryRules::Title(static_cast<EEvergreenStoryMission>(I))+TEXT("\n");
 Journal+=TEXT("\nEVIDENCE\n");
 for(FName Document:S->DiscoveredDocuments){const FString Description=FEvergreenStoryRules::EvidenceText(Document);if(!Description.IsEmpty())Journal+=Description+TEXT("\n\n");}
 Journal+=FString::Printf(TEXT("RELATIONSHIPS AND BUSINESS\nEvelyn trust: %d  |  Walter trust: %d  |  Claire trust: %d\nDiner equity: %.0f%%  |  Evelyn's balance: $%.0f\nVale share of commercial profits: %.0f%%\nMotel operations and employees continue while you explore. Room 107 remains held with the previous guest's belongings.\nM / J closes the journal."),S->Story.EvelynTrust,S->Story.WalterTrust,S->ClaireTrust,S->Story.DinerEquity*100,S->Story.EvelynBalance,S->Story.ValeProfitShare*100);
 return Journal;
}

FString AEvergreenRegionManager::NavigationText() const
{
 const auto* S=State();if(!S)return FString();
 if(const auto* D=Destination(S->RegionalWaypoint))
 {
  double Cm=0;for(int32 I=1;I<CurrentRoute.Num();++I)Cm+=FVector::Dist(CurrentRoute[I-1],CurrentRoute[I]);
  return FString::Printf(TEXT("%s · %.0f m · M map / journal"),*D->Name,Cm/100);
 }
 if(S->bMetClaireAtDiner && !S->bEmilyCarterReferenceFound && !S->bInvestigationDeferred)return TEXT("Examine archived guest registers at motel · M map / journal");
 if(S->bEmilyCarterReferenceFound && S->ClaireFollowUpDecision==INDEX_NONE)return TEXT("Decide whether to share Daniel Ward findings with Claire · M map / journal");
 return (S->ClairePhoneState==1 || S->ClairePhoneState==2)?TEXT("Reception telephone ringing · M map / journal"):TEXT("M  Regional map & journal");
}
