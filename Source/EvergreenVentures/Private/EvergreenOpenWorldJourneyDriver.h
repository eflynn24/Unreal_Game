#pragma once
#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "EvergreenRegionManager.h"
#include "EvergreenDoorInteractionComponent.h"
#include "EvergreenReceptionGameMode.h"
#include "EvergreenBusinessSubsystem.h"
#include "EvergreenMotelGuest.h"
#include "EvergreenPlayerCharacter.h"
#include "EvergreenPocVehiclePawn.h"
#include "ChaosVehicleMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerInput.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "InputActionValue.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"
#include "UnrealClient.h"

// After the declared Sophie fixture, all travel uses walking and Chaos vehicle
// input handlers. Objective flags and actor transforms are changed by gameplay.
class FEvergreenOpenWorldJourneyDriver
{
public:
 explicit FEvergreenOpenWorldJourneyDriver(FAutomationTestBase& T,bool DinerOnly=false,bool DriveOnly=false):Test(T),bDinerOnly(DinerOnly),bDriveOnly(DriveOnly){if(DinerOnly)Phase=12;else if(DriveOnly)Phase=6;}
 bool Update(UWorld* W)
 {
  auto* M=W?W->GetAuthGameMode<AEvergreenReceptionGameMode>():nullptr;auto* PC=W?W->GetFirstPlayerController():nullptr;
  auto* B=W?W->GetGameInstance()->GetSubsystem<UEvergreenBusinessSubsystem>():nullptr;auto* R=AEvergreenRegionManager::Find(W);
  auto* P=PC?Cast<AEvergreenPlayerCharacter>(PC->GetPawn()):nullptr;const double Now=FPlatformTime::Seconds();
  if(bFailed)return true;
  if(!M || !PC || !B || !R || !PC->GetPawn())return Fail(TEXT("Milestone lacks a required gameplay system"));
  auto* S=B->GetCampaignState();if(Now-Since>250)return Fail(FString::Printf(TEXT("Milestone phase %d timed out at %s: %s"),Phase,*PC->GetPawn()->GetActorLocation().ToCompactString(),*R->InteractionPrompt(PC->GetPawn()->GetActorLocation())));
  if(PC->GetPawn()->GetActorLocation().Z< -150)return Fail(TEXT("Player or vehicle fell beneath the physical surface"));
  if(Now-DebugAt>10){DebugAt=Now;if(Car.IsValid()){auto* V=Car->GetVehicleMovementComponent();UE_LOG(LogTemp,Display,TEXT("ROAD_CONTROL yaw=%.1f gear=%d target=%d speed=%.0f throttle=%.2f brake=%.2f hand=%d reverse=%d"),Car->GetActorRotation().Yaw,V->GetCurrentGear(),V->GetTargetGear(),V->GetForwardSpeed(),V->GetThrottleInput(),V->GetBrakeInput(),V->GetHandbrakeInput(),V->bReverseAsBrake);}
   Shot(*FString::Printf(TEXT("debug-phase-%02d"),Phase));UE_LOG(LogTemp,Display,TEXT("MILESTONE phase=%d pawn=%s call=%d dialogue=%s"),Phase,*PC->GetPawn()->GetActorLocation().ToCompactString(),S->ClairePhoneState,*R->DialogueSpeaker());}
  switch(Phase)
  {
  case 0:
   if(S->bSophieAccommodationChoiceMade){Next();return false;}
   if(!Walk(P,PC,FVector(862,-2224,90),155))return false;
   if(!M->IsShowingSophieChoice()){M->TryNarrativeInteraction(P);return false;}
   Shot(TEXT("01-sophie-decision"));if(!M->ChooseSophieAccommodation(0))return Fail(TEXT("Sophie's real accommodation choice failed"));Next();return false;
  case 1:
   if(S->ClairePhoneState!=1)return false;
   Test.TestEqual(TEXT("Exactly two guest check-ins precede Claire"),S->IntroGuestCheckIns,2);Test.TestEqual(TEXT("Exactly two guest check-outs precede Claire"),S->IntroGuestCheckOuts,2);
   Test.TestEqual(TEXT("Claire rings before a third independent guest"),S->IndependentArrivalCount,0);Next();return false;
  case 2:
   {
    const FVector Route[]={FVector(1000,-2540,90),FVector(1950,-2540,90),FVector(1950,160,90),FVector(924,160,90),FVector(730,160,90),FVector(590,34,90),R->Telephone+FVector(0,120,-20)};
    if(WalkIndex<UE_ARRAY_COUNT(Route)){if(Walk(P,PC,Route[WalkIndex],40,false))++WalkIndex;return false;}
   }
   if(!M->TryNarrativeInteraction(P))return false;Shot(TEXT("02-claire-phone-call"));Next();return false;
  case 3:
   Talk(R,Now,0);
   if(!S->bClaireCallCompleted)return false;
   Test.TestEqual(TEXT("Phone completion selects Evelyn's Diner"),S->RegionalWaypoint,FName(TEXT("diner")));Next();return false;
  case 4:
   if(!M->GetWalterActor() || M->GetWalterActor()->IsHidden())return Fail(TEXT("Walter unavailable for the envelope objective"));
   {
    const FVector Route[]={FVector(590,34,90),FVector(680,160,90),FVector(840,160,90),FVector(1070,160,90)};
    if(WalterWalkIndex<UE_ARRAY_COUNT(Route)){if(Walk(P,PC,Route[WalterWalkIndex],30,false))++WalterWalkIndex;return false;}
   }
   if(!M->TryNarrativeInteraction(P))return false;Next();return false;
  case 5:
   Talk(R,Now,0);if(!S->Story.bEnvelopeReceived)return false;Shot(TEXT("03-walters-envelope"));Next();return false;
  case 6:
   if(!Car.IsValid())for(TActorIterator<AEvergreenPocVehiclePawn> It(W);It;++It)if(It->ActorHasTag(TEXT("EvergreenVehicle=Player")))Car=*It;
   if(!Car.IsValid())return Fail(TEXT("The protagonist's original car is missing"));
   if(!ApproachCar(P,PC))return false;
   PC->SetControlRotation((Car->GetActorLocation()-P->GetActorLocation()).Rotation());PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.));Next();return false;
  case 7:
   PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.));if(PC->GetPawn()!=Car.Get())return false;
   Test.TestTrue(TEXT("Driving restores car physics and collision"),Car->GetActorEnableCollision() && Car->GetMesh()->IsSimulatingPhysics());
   ReverseStart=Car->GetActorLocation();
   Turning=FMath::Abs(FMath::FindDeltaAngleDegrees(Car->GetActorRotation().Yaw,0))>20;
   Next();return false;
  case 8:
   // Reverse away from the porch, then continue east into the paved turnout.
   if(Turning && !BackTurned)
   {
    const float Angle=FMath::FindDeltaAngleDegrees(Car->GetActorRotation().Yaw,180);
    if(FMath::Abs(Angle)>12){Drive(-.65,-FMath::Clamp(Angle/35.f,-1.f,1.f),false);return false;}
    BackTurned=true;
   }
   if(Turning && Car->GetActorLocation().X<3500){Drive(-.65,0,false);return false;}
   Drive(0,0,true);if(FMath::Abs(Car->GetVehicleMovementComponent()->GetForwardSpeed())>35)return false;
   TurnBegan=Now;Next();return false;
  case 9:
   {
    const FVector Goal(4700,-334,10);const FVector Delta=Goal-Car->GetActorLocation();
    const float Angle=FMath::FindDeltaAngleDegrees(Car->GetActorRotation().Yaw,Delta.Rotation().Yaw);
    const float Speed=FMath::Abs(Car->GetVehicleMovementComponent()->GetForwardSpeed());
    Drive(Speed<350?.8f:Speed>500?-.2f:0.f,FMath::Clamp(Angle/35.f,-1.f,1.f),false);
    if(Delta.Size2D()>240 || FMath::Abs(Car->GetActorRotation().Yaw)>20)return false;
   }
   Next();return false;
  case 10:
   if(!Travel(R,TEXT("diner"),Now,PC))return false;Drive(0,0,true);Shot(TEXT("04-diner-parking"));if(bDriveOnly){Test.TestTrue(TEXT("Low and high speed road travel completed"),LowForward && HighForward);return true;}Next();return false;
  case 11:
   Drive(0,0,true);if(FMath::Abs(Car->GetVehicleMovementComponent()->GetForwardSpeed())>30)return false;
   PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.));Next();return false;
  case 12:
   if(S->bDinerEnteredOnce && R->IsTalking()){Shot(TEXT("05-diner-entry-recognition"));Phase=14;Since=Now;return false;}
   PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.));if(!P)return false;
   if(!Walk(P,PC,R->Destination(TEXT("diner"))->Location+FVector(0,-330,90),55))return false;
   Test.TestTrue(TEXT("Player enters through the physical diner entrance"),S->bDinerEnteredOnce);Shot(TEXT("05-diner-interior"));Next();return false;
  case 13:
   if(!R->GetEvelyn() || R->GetEvelyn()->IsHidden())return Fail(TEXT("Evelyn unavailable for the introduction"));
   if(!Walk(P,PC,R->GetEvelyn()->GetActorLocation()+FVector(0,180,0),35))return false;
   if(!M->TryNarrativeInteraction(P))return false;Next();return false;
  case 14:
   // Complete all three topics before showing the envelope.
   if(R->IsChoosing())
   {
    const uint8 Mask=S->EvelynTopicsAskedMask;
    R->ChooseResponse(!(Mask&1)?0:!(Mask&2)?1:!(Mask&4)?2:3);
   }
   else Talk(R,Now,0);
   if(!S->Story.bEnvelopeShown)return false;Shot(TEXT("06-evelyn-recognition"));Next();return false;
  case 15:
   if(R->IsTalking()){Shot(TEXT("07-claires-request"));Next();return false;}
   if(!R->GetClaire() || R->GetClaire()->IsHidden())return Fail(TEXT("Claire unavailable for her request"));

   Walk(P,PC,R->Destination(TEXT("diner"))->Location+FVector(0,-100,90),20);return false;
  case 16:
   Talk(R,Now,0);if(S->Story.ClaireRequest==INDEX_NONE)return false;
   if(R->IsTalking())return false;
   if(!Snapshot(S))return true;Shot(TEXT("08-free-exploration"));Phase=24;Since=Now;return false;
  case 17:
   if(!ApproachCar(P,PC))return false;
   PC->SetControlRotation((Car->GetActorLocation()-P->GetActorLocation()).Rotation());PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.));Next();return false;
  case 18:
   PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.));if(PC->GetPawn()!=Car.Get())return false;Next();return false;
  case 19:
   // Follow the connected network to the other hotel, then back to the motel.
   if(!Travel(R,TEXT("hotel"),Now,PC))return false;Shot(TEXT("09-riverside-hotel-road"));Next();return false;
  case 20:
   if(!Travel(R,TEXT("motel"),Now,PC))return false;Drive(0,0,true);Next();return false;
  case 21:
   Drive(0,0,true);if(FMath::Abs(Car->GetVehicleMovementComponent()->GetForwardSpeed())>30)return false;
   PC->InputKey(FInputKeyParams(EKeys::E,IE_Pressed,1.));Next();return false;
  case 22:
   PC->InputKey(FInputKeyParams(EKeys::E,IE_Released,0.));if(!P)return false;
   if(!Walk(P,PC,M->GetRecordMarker()->GetActorLocation()+FVector(110,0,-20),55))return false;
   if(!M->TryNarrativeInteraction(P))return false;Next();return false;
  case 23:
   Talk(R,Now,0);if(!S->Story.bRegistrationFound)return false;
   Test.TestTrue(TEXT("Both directions include low and high speed driving"),LowForward && HighForward && LowReturn && HighReturn);
   Test.TestTrue(TEXT("Return to the motel unlocks Daniel's Room 107 registration"),S->DiscoveredDocuments.Contains(TEXT("daniel_ward_registration")));
   Snapshot(S);Shot(TEXT("10-return-to-room107-records"));Test.AddInfo(TEXT("Sophie choice, immediate call, Walter envelope, original car, town drive, doors, diner introduction, Claire request, both hotels, return and registration completed through gameplay."));return true;
  case 24:
   {
    // Walk through the actual service entrance and each furnished back room.
    // Explicit corridor points keep the test from cutting through furniture.
    const FVector LocalRoute[]={
     FVector(80,-330,90),FVector(80,-700,90),FVector(80,-1060,90),
     FVector(480,-1130,90),FVector(480,-1280,90),
     FVector(550,-1280,90),FVector(550,-1510,90),FVector(550,-1280,90),
     FVector(160,-1280,90),FVector(160,-1530,90),FVector(160,-1280,90),
     FVector(-200,-1280,90),FVector(-200,-1500,90),FVector(-200,-1280,90),
     FVector(-600,-1280,90),FVector(-600,-1480,90),FVector(-600,-1280,90),
     FVector(480,-1280,90),FVector(480,-1130,90),FVector(80,-1060,90),
     FVector(80,-700,90),FVector(80,-330,90)};
    if(BackRoomWalkIndex<UE_ARRAY_COUNT(LocalRoute))
    {
     const FVector Goal=R->Destination(TEXT("diner"))->Location+LocalRoute[BackRoomWalkIndex];
     if(Walk(P,PC,Goal,35,false))
     {
      if(BackRoomWalkIndex==6)Shot(TEXT("11-kitchen-access"));
      if(BackRoomWalkIndex==9)Shot(TEXT("12-restroom-access"));
      if(BackRoomWalkIndex==12)Shot(TEXT("13-office-access"));
      if(BackRoomWalkIndex==15)Shot(TEXT("14-storage-access"));
      ++BackRoomWalkIndex;
     }
     return false;
    }
    Test.AddInfo(TEXT("Kitchen, restrooms, office and storage entered and exited on foot through their physical doors."));
    if(bDinerOnly)return true;
    CarWalkIndex=0;Phase=17;Since=Now;return false;
   }
  }
  return false;
 }
private:
 void Talk(AEvergreenRegionManager* R,double Now,int32 Choice)
 {
  if(!R->IsTalking())return;
  if(R->IsChoosing())R->ChooseResponse(Choice);
  else if(!R->IsSpeaking() && Now-LastLine>.65){LastLine=Now;R->ContinueDialogue();}
 }
 bool Snapshot(UEvergreenCampaignSave* S)
 {
  TArray<uint8> Bytes;if(!UGameplayStatics::SaveGameToMemory(S,Bytes))return !Fail(TEXT("Campaign serialization failed"));
  if(!UGameplayStatics::SaveGameToSlot(S,TEXT("MilestoneVerificationOnly"),0))return !Fail(TEXT("Isolated disk save failed"));
  auto* L=Cast<UEvergreenCampaignSave>(UGameplayStatics::LoadGameFromSlot(TEXT("MilestoneVerificationOnly"),0));
  Test.TestTrue(TEXT("Story, choice, envelope and waypoint survive save/load"),L && L->bSophieAccommodationChoiceMade && L->bClaireCallCompleted && L->Story.bEnvelopeReceived && L->Story.ClaireRequest==S->Story.ClaireRequest && L->RegionalWaypoint==S->RegionalWaypoint && L->DiscoveredDocuments==S->DiscoveredDocuments);
  return L!=nullptr;
 }
 bool Walk(AEvergreenPlayerCharacter* P,APlayerController* PC,const FVector& Goal,float Radius,bool UseNavigation=true)
 {
  if(!P)return false;if(FVector::Dist2D(P->GetActorLocation(),Goal)<Radius){P->ClearMovementInput();return true;}
  for(TActorIterator<AActor> It(P->GetWorld());It;++It)if(FVector::Dist2D(It->GetActorLocation(),P->GetActorLocation())<190)if(auto* Door=It->FindComponentByClass<UEvergreenDoorInteractionComponent>())Door->OpenForPassage(P);
  const FVector Feet=P->GetActorLocation()-FVector(0,0,88);FVector Aim=Goal;
  auto* Nav=UseNavigation?UNavigationSystemV1::FindPathToLocationSynchronously(P,Feet,Goal-FVector(0,0,88),P):nullptr;
  if(Nav && Nav->IsValid() && !Nav->IsPartial())for(int32 I=1;I<Nav->PathPoints.Num();++I)if(FVector::Dist2D(P->GetActorLocation(),Nav->PathPoints[I])>35){Aim=Nav->PathPoints[I];break;}
  FVector Direction=(Aim-P->GetActorLocation()).GetSafeNormal2D();
  const double Now=FPlatformTime::Seconds();
  FCollisionQueryParams Q;Q.AddIgnoredActor(P);FHitResult H;
  auto Clear=[&](const FVector& D){return !P->GetWorld()->SweepSingleByChannel(H,P->GetActorLocation(),P->GetActorLocation()+D*105,FQuat::Identity,ECC_Pawn,FCollisionShape::MakeCapsule(30,78),Q);};
  if(Now<AvoidUntil && Clear(AvoidDirection))Direction=AvoidDirection;
  else if(!Clear(Direction))
  {
   double BestCost=UE_BIG_NUMBER;FVector BestDirection=Direction;
   for(float Turn:{-70.f,70.f,-110.f,110.f,180.f})
   {
    const FVector Candidate=Direction.RotateAngleAxis(Turn,FVector::UpVector);
    if(Clear(Candidate))
    {const double Cost=FVector::DistSquared2D(P->GetActorLocation()+Candidate*220,Goal);if(Cost<BestCost){BestCost=Cost;BestDirection=Candidate;}}
   }
   Direction=BestDirection;AvoidDirection=Direction;AvoidUntil=Now+.8;
  }
  PC->SetControlRotation(FRotator(-10,Direction.Rotation().Yaw,0));P->AddMovementInput(Direction,1,true);return false;
 }
 bool ApproachCar(AEvergreenPlayerCharacter* P,APlayerController* PC)
 {
  const FVector Back=Car->GetActorLocation()-Car->GetActorForwardVector()*520;
  const FVector Right=Car->GetActorRightVector();
  const FVector Route[]={Back-Right*500+FVector(0,0,88),Back+Right*200+FVector(0,0,88),Car->GetActorLocation()+Right*175+FVector(0,0,88)};
  if(CarWalkIndex<UE_ARRAY_COUNT(Route)){if(Walk(P,PC,Route[CarWalkIndex],25,false))++CarWalkIndex;return false;}
  return true;
 }
 bool Travel(AEvergreenRegionManager* R,FName Destination,double Now,APlayerController* PC)
 {
  if(Path.IsEmpty())
  {
   TargetParking=R->Destination(Destination)->Parking;auto Sparse=R->FindRoadRoute(Car->GetActorLocation(),TargetParking);if(Sparse.Num()<2){Fail(TEXT("Connected road route missing"));return false;}
   Path.Add(Sparse[0]);for(int32 I=1;I<Sparse.Num();++I){int32 N=FMath::Max(1,FMath::CeilToInt(FVector::Dist(Sparse[I-1],Sparse[I])/200));for(int32 J=1;J<=N;++J)Path.Add(FMath::Lerp(Sparse[I-1],Sparse[I],double(J)/N));}
   PathIndex=0;DriveBegan=Now;LastCar=Car->GetActorLocation();StuckAt=Now;
  }
  const FVector Position=Car->GetActorLocation();const float Speed=FMath::Abs(Car->GetVehicleMovementComponent()->GetForwardSpeed());
  // Choose the closest forward path sample, then aim several metres ahead.
  int32 Best=PathIndex;double Distance=UE_BIG_NUMBER;
  for(int32 I=PathIndex;I<FMath::Min(PathIndex+18,Path.Num());++I){double D=FVector::DistSquared2D(Position,Path[I]);if(D<Distance){Distance=D;Best=I;}}
  PathIndex=Best;int32 AimIndex=FMath::Min(PathIndex+FMath::Max(2,FMath::RoundToInt(Speed/350)),Path.Num()-1);
  const FVector Delta=Path[AimIndex]-Position;float Angle=FMath::FindDeltaAngleDegrees(Car->GetActorRotation().Yaw,Delta.Rotation().Yaw);
  float Desired=(Now-DriveBegan<10 || FMath::Abs(Angle)>30)?500:1550;
  // Brake before a junction rather than discovering the bend after entering it.
  // At highway speed a four-metre steering target was too late for a right turn,
  // sending the test driver onto the sidewalk and into legitimate streetlights.
  const int32 BendLookahead=FMath::CeilToInt(FMath::Max(2400.f,Speed*2.5f)/200.f);
  for(int32 I=PathIndex+1;I<FMath::Min(Path.Num()-1,PathIndex+BendLookahead);++I)
  {
   const FVector Before=Path[I]-Path[I-1],After=Path[I+1]-Path[I];
   if(FMath::Abs(FMath::FindDeltaAngleDegrees(Before.Rotation().Yaw,After.Rotation().Yaw))<25)continue;
   const float ToBend=FVector::Dist2D(Position,Path[I]);
   Desired=FMath::Min(Desired,FMath::Sqrt(350.f*350.f+2.f*350.f*FMath::Max(0.f,ToBend-650.f)));
  }
  Desired=FMath::Min(Desired,FMath::Max(120.f,float(FVector::Dist2D(Position,TargetParking))*.6f));
  if(Phase==10){LowForward|=Speed>300 && Speed<700;HighForward|=Speed>1350;}
  else {LowReturn|=Speed>300 && Speed<700;HighReturn|=Speed>1350;}
  // Reverse out of a parking apron when the route starts behind the car.
  if(Now-DriveBegan<8 && FMath::Abs(Angle)>110){Drive(-.45,-FMath::Clamp((180-FMath::Abs(Angle))/45.f,-1.f,1.f)*FMath::Sign(Angle),false);return false;}
  const float Steering=FMath::Clamp(Angle/38.f,-1.f,1.f);
  if(Speed>Desired+180)Drive(0,Steering,true);
  else Drive(Speed<Desired?.65f:0,Steering,false);
  PC->SetControlRotation(FRotator(-12,Car->GetActorRotation().Yaw,0));
  if(FVector::Dist2D(Position,LastCar)>100){LastCar=Position;StuckAt=Now;}
  if(Now-StuckAt>18){Fail(FString::Printf(TEXT("Vehicle stopped progressing toward %s at %s"),*Destination.ToString(),*Position.ToCompactString()));return false;}
  if(FVector::Dist2D(Position,TargetParking)<220){Drive(0,0,true);Test.AddInfo(FString::Printf(TEXT("Driven route to %s completed in %.1fs"),*Destination.ToString(),Now-DriveBegan));Path.Reset();return true;}
  return false;
 }
 void Drive(float Throttle,float Steering,bool Hand)
 {if(!Car.IsValid())return;Car->ApplyThrottle(FInputActionValue(Throttle));Car->ApplySteering(FInputActionValue(Steering));Car->ApplyBrake(FInputActionValue(Hand));}
 void Next(){++Phase;Since=FPlatformTime::Seconds();UE_LOG(LogTemp,Display,TEXT("MILESTONE_NEXT %d"),Phase);}
 bool Fail(const FString& Message){bFailed=true;Test.AddError(Message);return true;}
 void Shot(const TCHAR* Name){FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir()/TEXT("EnvironmentMilestone")/(FString(Name)+TEXT(".png")),true,false);}
 FAutomationTestBase& Test;int32 Phase=0,PathIndex=0,WalkIndex=0,WalterWalkIndex=0,CarWalkIndex=0,BackRoomWalkIndex=0;double Since=FPlatformTime::Seconds(),DebugAt=0,LastLine=0,DriveBegan=0,TurnBegan=0,StuckAt=0;
 bool bDinerOnly=false,bDriveOnly=false,bFailed=false;double AvoidUntil=0;FVector AvoidDirection;
 TWeakObjectPtr<AEvergreenPocVehiclePawn> Car;TArray<FVector> Path;FVector TargetParking,LastCar,ReverseStart;bool Turning=false,BackTurned=false,LowForward=false,HighForward=false,LowReturn=false,HighReturn=false;
};
#endif
