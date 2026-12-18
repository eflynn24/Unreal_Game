#if WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
#include "Misc/AutomationTest.h"
#include "EvergreenRegionManager.h"
#include "EvergreenCampaignSave.h"
#include "Kismet/GameplayStatics.h"
#include "Tests/AutomationEditorCommon.h"
#include "Editor.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "NavigationData.h"
#include "Engine/World.h"
#include "CollisionQueryParams.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenWorldRules,"Evergreen.OpenWorld.CallAndPersistence",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenWorldRules::RunTest(const FString&)
{
 auto* S=NewObject<UEvergreenCampaignSave>();
 TestFalse(TEXT("Call waits for the motel introduction"),AEvergreenRegionManager::ShouldRing(S));
 S->bTutorialCompleted=true;
 TestFalse(TEXT("Call waits until Sophie's accommodation is settled"),AEvergreenRegionManager::ShouldRing(S));
 S->bSophieAccommodationChoiceMade=true;S->bFinalWalterConversationComplete=true;
 S->IntroGuestCheckIns=1;S->IntroGuestCheckOuts=1;
 TestFalse(TEXT("One completed guest is too early for the call"),AEvergreenRegionManager::ShouldRing(S));
 S->IntroGuestCheckIns=2;
 TestFalse(TEXT("Both guests must check out before the call"),AEvergreenRegionManager::ShouldRing(S));
 S->IntroGuestCheckOuts=2;
 TestTrue(TEXT("Call rings before another guest, transaction or free-play delay"),AEvergreenRegionManager::ShouldRing(S));
 TestEqual(TEXT("No independent arrival is required"),S->IndependentArrivalCount,0);
 S->ClairePhoneState=1;TestFalse(TEXT("Pending call cannot trigger a second time"),AEvergreenRegionManager::ShouldRing(S));
 S->ClairePhoneState=2;S->ActiveWorldConversation=TEXT("phone");S->WorldConversationLine=8;S->RegionalWaypoint=TEXT("diner");S->ProtagonistCarCondition=.82f;S->bProtagonistHeadlights=true;
 TArray<uint8> Bytes;TestTrue(TEXT("In-progress call saves"),UGameplayStatics::SaveGameToMemory(S,Bytes));
 auto* Loaded=Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromMemory(Bytes));if(!TestNotNull(TEXT("Call reloads"),Loaded))return false;
 TestEqual(TEXT("Two check-ins survive reload"),Loaded->IntroGuestCheckIns,2);TestEqual(TEXT("Two check-outs survive reload"),Loaded->IntroGuestCheckOuts,2);
 TestEqual(TEXT("Dialogue resumes at the saved line"),Loaded->WorldConversationLine,8);TestEqual(TEXT("Destination persists"),Loaded->RegionalWaypoint,FName(TEXT("diner")));TestTrue(TEXT("Car condition and lights persist"),FMath::IsNearlyEqual(Loaded->ProtagonistCarCondition,.82f) && Loaded->bProtagonistHeadlights);
 AEvergreenRegionManager::CompleteClaireCall(Loaded);
 TestEqual(TEXT("Completing the call selects Evelyn's Diner"),Loaded->RegionalWaypoint,FName(TEXT("diner")));
 Loaded->RegionalWaypoint=TEXT("supply");AEvergreenRegionManager::CompleteClaireCall(Loaded);
 TestEqual(TEXT("A completed call never overwrites a later destination"),Loaded->RegionalWaypoint,FName(TEXT("supply")));
 Loaded->bClaireCallCompleted=true;Loaded->ClairePhoneState=0;Loaded->ClaireResponse=2;TestFalse(TEXT("Declining never causes the completed call to replay"),AEvergreenRegionManager::ShouldRing(Loaded));TestTrue(TEXT("Declining preserves free roam"),Loaded->bTutorialCompleted);
 FRegionalDestination D;D.Opens=360;D.Closes=1380;TestTrue(TEXT("Diner is open for the afternoon meeting"),AEvergreenRegionManager::IsOpenAt(D,15*60));TestFalse(TEXT("Diner is closed overnight"),AEvergreenRegionManager::IsOpenAt(D,2*60));return true;
}
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FEvergreenWorldRoutes,"Evergreen.OpenWorld.RoadsAndEntrances",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
bool FEvergreenWorldRoutes::RunTest(const FString&)
{
 FAutomationEditorCommonUtils::LoadMap(TEXT("/Game/Evergreen/Maps/DesertLantern_Motel"));auto* W=GEditor->GetEditorWorldContext().World();auto* Region=AEvergreenRegionManager::Find(W);if(!TestNotNull(TEXT("Regional manager is saved in the playable level"),Region))return false;
 auto* Motel=Region->Destination(TEXT("motel"));auto* Diner=Region->Destination(TEXT("diner"));if(!Motel || !Diner){AddError(TEXT("Required destinations missing"));return false;}
 for(const auto& Place:Region->Destinations){auto Path=Region->FindRoadRoute(Motel->Parking,Place.Parking);TestTrue(*FString::Printf(TEXT("%s has a connected road route"),*Place.Name),Path.Num()>0);}
 auto Path=Region->FindRoadRoute(Motel->Parking,Diner->Parking);double Length=0;for(int32 I=1;I<Path.Num();++I)Length+=FVector::Dist(Path[I-1],Path[I]);
 TestTrue(TEXT("Motel to downtown is about 1–2 minutes at 45–50 km/h"),Length>110000 && Length<165000);AddInfo(FString::Printf(TEXT("Motel-to-diner route %.0f m; estimated %.0f seconds at 45 km/h"),Length/100,Length/1250));
 FCollisionObjectQueryParams Objects(ECC_WorldStatic);FCollisionQueryParams Params(SCENE_QUERY_STAT(RegionalRoadValidation),true);
 int32 Gaps=0,Obstructions=0;
 for(const auto& Road:Region->Roads)for(int32 I=1;I<Road.Points.Num();++I)
 {
  const FVector A=Road.Points[I-1],B=Road.Points[I];const int32 Count=FMath::Max(1,FMath::CeilToInt(FVector::Dist(A,B)/250.f));
  const FVector Side=FVector(-(B-A).Y,(B-A).X,0).GetSafeNormal();
  for(int32 J=0;J<=Count;++J)for(float Across:{-.4f,0.f,.4f})for(bool Complex:{false,true})
  {
   const FVector P=FMath::Lerp(A,B,static_cast<double>(J)/Count)+Side*(Road.Width*Across);
   Params.bTraceComplex=Complex;FHitResult H;
   if(!W->LineTraceSingleByObjectType(H,P+FVector(0,0,80),P-FVector(0,0,100),Objects,Params) || FMath::Abs(H.ImpactPoint.Z-P.Z)>10)
   {if(Gaps<12)AddInfo(FString::Printf(TEXT("Surface gap %s %s lateral=%.1f complex=%d hit=%s height=%.1f"),*Road.Id.ToString(),*P.ToCompactString(),Across,Complex,*GetNameSafe(H.GetActor()),H.ImpactPoint.Z));++Gaps;}
  }
  Params.bTraceComplex=true;
  FHitResult Hit;if(W->SweepSingleByObjectType(Hit,A+FVector(0,0,100),B+FVector(0,0,100),(B-A).ToOrientationQuat(),Objects,FCollisionShape::MakeBox(FVector(200,100,60)),Params)){if(Obstructions<10)AddInfo(FString::Printf(TEXT("Road obstruction %s hit=%s at=%s"),*Road.Id.ToString(),*GetNameSafe(Hit.GetActor()),*Hit.ImpactPoint.ToCompactString()));++Obstructions;}
 }
 TestEqual(TEXT("Road graph follows a continuous physical driving surface"),Gaps,0);TestEqual(TEXT("Road centers clear the sedan body"),Obstructions,0);
 auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(W);
 if(Nav){Nav->Build();if(auto* Data=Nav->GetDefaultNavDataInstance())Data->EnsureBuildCompletion();}
 if(TestNotNull(TEXT("Pedestrian navigation exists"),Nav))for(FName Id:{FName(TEXT("diner")),FName(TEXT("supply"))})
 {
  auto* D=Region->Destination(Id);const FVector Outside=D->Location+FVector(0,150,10),Inside=D->Location+FVector(0,-400,10);
  auto* P=UNavigationSystemV1::FindPathToLocationSynchronously(W,Outside,Inside);TestTrue(*FString::Printf(TEXT("%s entry is physically navigable"),*D->Name),P && P->IsValid() && !P->IsPartial());
 }
 return true;
}
#endif
