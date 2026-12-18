#include "EvergreenMotelGuest.h"
#include "GroomComponent.h"
#include "GroomAsset.h"
#include "EvergreenMotelAudioSubsystem.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/AudioComponent.h"
#include "Components/LODSyncComponent.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundAttenuation.h"
#include "Engine/SkeletalMesh.h"
#include "Animation/Skeleton.h"
#include "EvergreenDoorInteractionComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NavigationSystem.h"
#include "NavigationPath.h"
#include "TimerManager.h"

USkeletalMesh* EvergreenMotelSample::LoadDriverMesh()
{
	return LoadObject<USkeletalMesh>(nullptr,
		TEXT("/Game/Characters/UEFN_Mannequin/Meshes/SKM_UEFN_Mannequin.SKM_UEFN_Mannequin"));
}

UAnimSequence* EvergreenMotelSample::LoadMotion(const TCHAR* Name)
{
	const TCHAR* Folder = FCString::Stricmp(Name, TEXT("Idle")) == 0 ? TEXT("Idle") :
		FCString::Stricmp(Name, TEXT("Run")) == 0 ? TEXT("Run") : TEXT("Walk");
	const TCHAR* AssetName = FCString::Stricmp(Name, TEXT("Idle")) == 0 ? TEXT("M_Relaxed_Stand_Idle_Loop") :
		FCString::Stricmp(Name, TEXT("Run")) == 0 ? TEXT("M_Relaxed_Run_Loop_F") : TEXT("M_Relaxed_Walk_Loop_F");
	const FString Path = FString::Printf(
		TEXT("/Game/Characters/UEFN_Mannequin/Animations/%s/%s.%s"), Folder, AssetName, AssetName);
	return LoadObject<UAnimSequence>(nullptr, *Path);
}

UClass* EvergreenMotelSample::LoadEllie()
{
	return LoadClass<AActor>(nullptr, TEXT("/Game/MetaHumans/Ellie/BP_Ellie.BP_Ellie_C"));
}

UClass* EvergreenMotelSample::LoadWalter()
{
	return LoadClass<AActor>(nullptr, TEXT("/Game/MetaHumans/Dean/BP_Dean.BP_Dean_C"));
}

UClass* EvergreenMotelSample::LoadKellan(){return LoadClass<AActor>(nullptr,TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan_C"));}

UClass* EvergreenMotelSample::LoadHannah()
{
	return LoadClass<AActor>(nullptr, TEXT("/Game/MetaHumans/Hannah/BP_Hannah.BP_Hannah_C"));
}

UClass* EvergreenMotelSample::LoadMetaHumanRetargetAnimBP()
{
	return LoadClass<UAnimInstance>(nullptr,
		TEXT("/Game/Blueprints/RetargetedCharacters/ABP_EvergreenMetaHumanRetarget.ABP_EvergreenMetaHumanRetarget_C"));
}

bool EvergreenMotelSample::PrepareMetaHumanForParentRetarget(
	AActor* CharacterVisual, USkeletalMeshComponent* SourceMesh)
{
	if (!IsValid(CharacterVisual) || !IsValid(SourceMesh))
	{
		return false;
	}

	UClass* RetargetAnimClass = LoadMetaHumanRetargetAnimBP();
	if (!RetargetAnimClass)
	{
		UE_LOG(LogTemp, Error, TEXT("MetaHuman runtime retarget AnimBP is missing."));
		return false;
	}

	TArray<USkeletalMeshComponent*> Parts;
	CharacterVisual->GetComponents(Parts);
	USkeletalMeshComponent* BodyPart = nullptr;
	for (USkeletalMeshComponent* Part : Parts)
	{
		const USkeletalMesh* PartMesh = Part ? Part->GetSkeletalMeshAsset() : nullptr;
		const USkeleton* Skeleton = PartMesh ? PartMesh->GetSkeleton() : nullptr;
		if (!Part || !Part->IsRegistered() || Part->GetName().StartsWith(TEXT("TRASH_")) ||
			!Skeleton || !Skeleton->GetPathName().EndsWith(TEXT("/metahuman_base_skel.metahuman_base_skel")))
		{
			continue;
		}
		if (Part->GetName() == TEXT("Body") || PartMesh->GetName().Contains(TEXT("BodyMesh")))
		{
			BodyPart = Part;
			break;
		}
	}

	if (!BodyPart)
	{
		UE_LOG(LogTemp, Error, TEXT("MetaHuman visual %s has no assembled MetaHuman body mesh."),
			*GetNameSafe(CharacterVisual));
		return false;
	}

	// The retarget node reads its immediate parent skeletal mesh. Reparent the
	// assembled body under the hidden Game Animation Sample mesh, as Epic's
	// parent-skeletal-mesh workflow requires. Keep the assembled BP's face and
	// grooming hierarchy under Body and let outfit pieces follow Body's pose.
	BodyPart->AttachToComponent(SourceMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	BodyPart->SetSimulatePhysics(false);
	BodyPart->AddTickPrerequisiteComponent(SourceMesh);
	BodyPart->SetAnimationMode(EAnimationMode::AnimationBlueprint);
	const FName RetargeterTag(TEXT("RTG_UEFN_to_Metahuman_nrw"));
	if (!BodyPart->ComponentTags.Contains(RetargeterTag))
	{
		BodyPart->ComponentTags.Add(RetargeterTag);
	}
	BodyPart->SetAnimInstanceClass(RetargetAnimClass);
	BodyPart->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	BodyPart->SetHiddenInGame(false, false);
	BodyPart->SetVisibility(true, false);

	for (USkeletalMeshComponent* Part : Parts)
	{
		if (!Part || Part == BodyPart || !Part->IsRegistered() || Part->GetName().StartsWith(TEXT("TRASH_")))
		{
			continue;
		}
		Part->AddTickPrerequisiteComponent(BodyPart);
 if(Part->GetName()==TEXT("Torso") || Part->GetName()==TEXT("Legs") || Part->GetName()==TEXT("Feet")){Part->SetLeaderPoseComponent(BodyPart,true);continue;}
 const USkeletalMesh* PartMesh = Part->GetSkeletalMeshAsset();
		const USkeleton* Skeleton = PartMesh ? PartMesh->GetSkeleton() : nullptr;
		if (!Skeleton || !Skeleton->GetPathName().EndsWith(TEXT("/metahuman_base_skel.metahuman_base_skel")))
		{
			continue;
		}

		Part->SetLeaderPoseComponent(BodyPart, true);
	}

 // Only select cards where the assembled groom actually contains card geometry.
 // Eyelash and stubble grooms can be strands-only; forcing cards hides them.
 TArray<UGroomComponent*> Grooms;
 CharacterVisual->GetComponents(Grooms);
 for (UGroomComponent* Groom : Grooms)
 {
  if (!Groom || !Groom->GroomAsset) continue;
  Groom->SetUseCards(!Groom->GroomAsset->GetHairGroupsCards().IsEmpty());
  Groom->SetHiddenInGame(false);
  Groom->SetVisibility(true);
 }
 return true;
}

AEvergreenMotelGuest::AEvergreenMotelGuest()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(24.0f, 88.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetRelativeLocation(FVector(0, 0, -88));
	GetMesh()->SetRelativeRotation(FRotator(0, -90, 0));
	GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	GetCharacterMovement()->bRunPhysicsWithNoController = true;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0, 360, 0);
	GetCharacterMovement()->MaxWalkSpeed = 160;
	GetCharacterMovement()->BrakingDecelerationWalking = 1400;
	GetCharacterMovement()->MaxStepHeight = 25.0f;
	GetCharacterMovement()->SetWalkableFloorAngle(46.0f);
	GetCharacterMovement()->NavAgentProps.AgentRadius = 24.0f;
	GetCharacterMovement()->NavAgentProps.AgentHeight = 176.0f;
	AutoPossessAI = EAutoPossessAI::Disabled;

	GuestLabel = CreateDefaultSubobject<UTextRenderComponent>(TEXT("GuestName"));
	GuestLabel->SetupAttachment(GetRootComponent());
	GuestLabel->SetRelativeLocation(FVector(0, 0, 112));
	GuestLabel->SetWorldSize(5.0f);
	GuestLabel->SetHorizontalAlignment(EHTA_Center);
	GuestLabel->SetTextRenderColor(FColor(231, 218, 176));
}

void AEvergreenMotelGuest::SetGuestName(const FText& Name)
{
	PersistentName=Name;
 GuestLabel->SetText(Name);
	// The handover updates Walter's label before he walks into reception. Keep
	// the assembled MetaHuman actor and its current animation in place.
	if (IsValid(NativeCharacterVisual))
	{
		return;
	}
	GetMesh()->SetSkeletalMesh(EvergreenMotelSample::LoadDriverMesh());
	Idle = EvergreenMotelSample::LoadMotion(TEXT("Idle"));
	Walk = EvergreenMotelSample::LoadMotion(TEXT("Walk"));
	LocomotionBlendSpace = LoadObject<UBlendSpace>(nullptr,
		TEXT("/Game/Evergreen/Characters/Animation/BS_MotelLocomotion.BS_MotelLocomotion"));
	GetMesh()->PlayAnimation(LocomotionBlendSpace ? static_cast<UAnimationAsset*>(LocomotionBlendSpace) : Idle, true);

	// Every visible guest uses an assembled human. Reuse the supplied customized
	// assets without displaying the hidden mannequin used to drive animation.
	{
		if (IsValid(NativeCharacterVisual))
		{
			NativeCharacterVisual->Destroy();
			NativeCharacterVisual = nullptr;
		}

		UClass* WalterClass = Name.ToString().Contains(TEXT("Claire Hayes"))?LoadClass<AActor>(nullptr,TEXT("/Game/MetaHumans/Claire/BP_Claire.BP_Claire_C")):Name.ToString().Contains(TEXT("Evelyn Mercer"))?LoadClass<AActor>(nullptr,TEXT("/Game/MetaHumans/Evelyn/BP_Evelyn.BP_Evelyn_C")):(Name.ToString().Contains(TEXT("Noah"))||Name.ToString().Contains(TEXT("Adrian Vale"))||Name.ToString().Contains(TEXT("Diner regular")))?EvergreenMotelSample::LoadKellan():Name.ToString().Contains(TEXT("Walter Bennett"))
			? EvergreenMotelSample::LoadWalter() : (Name.ToString().Contains(TEXT("Maya Bennett")) || Name.ToString().Contains(TEXT("Jordan Brooks")))
			? EvergreenMotelSample::LoadHannah() : Name.ToString().Contains(TEXT("June Parker")) ? EvergreenMotelSample::LoadWalter() : EvergreenMotelSample::LoadEllie();
		if (!WalterClass)
		{
			GetMesh()->SetVisibility(false, false);
			GetMesh()->SetHiddenInGame(true, false);
			UE_LOG(LogTemp, Error, TEXT("The selected assembled MetaHuman Blueprint failed to load."));
			return;
		}

		FTransform VisualTransform(GetMesh()->GetComponentQuat(), GetMesh()->GetComponentLocation(), GetActorScale3D());
		FActorSpawnParameters Parameters;
		Parameters.Owner = this;
		Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		NativeCharacterVisual = GetWorld()->SpawnActor<AActor>(WalterClass, VisualTransform, Parameters);
		if (NativeCharacterVisual)
		{
			NativeCharacterVisual->SetActorEnableCollision(false);
			NativeCharacterVisual->SetActorHiddenInGame(false);
			NativeCharacterVisual->AttachToComponent(GetMesh(), FAttachmentTransformRules::KeepWorldTransform);
			if (EvergreenMotelSample::PrepareMetaHumanForParentRetarget(NativeCharacterVisual, GetMesh()))
			{
				GetMesh()->SetVisibility(false, false);
				GetMesh()->SetHiddenInGame(true, false);
				UE_LOG(LogTemp, Display, TEXT("Motel character %s uses assembled MetaHuman %s with runtime retargeting."),
					*Name.ToString(), *NativeCharacterVisual->GetClass()->GetPathName());
				return;
			}

			NativeCharacterVisual->Destroy();
			NativeCharacterVisual = nullptr;
		}

		GetMesh()->SetVisibility(false, false);
		GetMesh()->SetHiddenInGame(true, false);
		UE_LOG(LogTemp, Error, TEXT("The selected assembled MetaHuman visual could not be initialized."));
	}
}

void AEvergreenMotelGuest::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(NativeCharacterVisual))
	{
		NativeCharacterVisual->Destroy();
		NativeCharacterVisual = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

void AEvergreenMotelGuest::WalkRoute(TArray<FEvergreenGuestStop> Route)
{
 if(bDinerSeated)SetDinerSeated(false);
	bRoutePaused=false;
 bRouteFailed = Route.IsEmpty();
	Stops = MoveTemp(Route);
	NextStop = 0;
	ProgressPosition = GetActorLocation();
	NoProgressSeconds = RepathDelay = 0;
	RebuildLocalPath();
	if (!HasReachedDestination() && Walk && !LocomotionBlendSpace)
	{
		GetMesh()->PlayAnimation(Walk, true);
	}
}

void AEvergreenMotelGuest::RebuildLocalPath()
{
	LocalPath.Reset();
	LocalPathIndex = 0;
	if (bRouteFailed || HasReachedDestination()) return;
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	if (!Navigation) return;
	const float HalfHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const FVector Start = GetActorLocation() - FVector(0, 0, HalfHeight);
	const FVector End = Stops[NextStop].Location - FVector(0, 0, HalfHeight);
	FNavLocation ProjectedStart, ProjectedEnd;
	if (!Navigation->ProjectPointToNavigation(Start, ProjectedStart, FVector(65, 65, 45)) ||
		!Navigation->ProjectPointToNavigation(End, ProjectedEnd, FVector(65, 65, 45))) return;
	UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
		this, ProjectedStart.Location, ProjectedEnd.Location, this);
	if (Path && Path->IsValid() && !Path->IsPartial())
	{
		for (const FVector& Point : Path->PathPoints)
			LocalPath.Add(Point + FVector(0, 0, HalfHeight));
		LocalPathIndex = LocalPath.Num() > 1 ? 1 : 0;
	}
}

void AEvergreenMotelGuest::AttachEquipment(AActor* Equipment, const FName Socket)
{
	if (!IsValid(Equipment)) return;
	TArray<USceneComponent*> Components;
	Equipment->GetComponents(Components);
	for (USceneComponent* Component : Components) if (Component) Component->SetMobility(EComponentMobility::Movable);
	Equipment->SetActorEnableCollision(false);
 FRotator Facing=(Equipment->GetActorLocation()-GetActorLocation()).Rotation();Facing.Pitch=Facing.Roll=0;SetActorRotation(Facing);
	Equipment->AttachToComponent(GetRootComponent(), FAttachmentTransformRules::SnapToTargetNotIncludingScale, Socket);
	Equipment->SetActorRelativeLocation(FVector(75, 0, -88));
	Equipment->SetActorRelativeRotation(FRotator(0, 90, 0));
 PushedEquipment=Equipment;SetPushingCart(true);
}

UAudioComponent* AEvergreenMotelGuest::Speak(const FString& ClipName)
{
	const FString Path = FString::Printf(TEXT("/Game/Evergreen/Narrative/Audio/SW_%s.SW_%s"), *ClipName, *ClipName);
	USoundBase* Voice = LoadObject<USoundBase>(nullptr, *Path);
	if (!Voice) return nullptr;
	if (SpeechAudio) SpeechAudio->Stop();
	AnimateSpeech(ClipName);
	SpeechAudio = UGameplayStatics::SpawnSoundAttached(Voice, GetRootComponent(), NAME_None, FVector(0, 0, 65),
		EAttachLocation::KeepRelativeOffset, true, 0.85f);
	if (SpeechAudio)
	{
		FSoundAttenuationSettings Settings;
		Settings.bAttenuate = true;
		Settings.bSpatialize = true;
		Settings.AttenuationShapeExtents = FVector(180.0f);
		Settings.FalloffDistance = 1000.0f;
		SpeechAudio->AdjustAttenuation(Settings);
 GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->RegisterVoice(SpeechAudio,EMotelAudioChannel::Dialogue,.85f);
	}
	return SpeechAudio;
}

void AEvergreenMotelGuest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
 const float Travel=FVector::Dist2D(GetActorLocation(),FootstepPosition);FootstepPosition=GetActorLocation();
 if(Travel<50 && GetVelocity().Size2D()>35 && GetCharacterMovement()->IsMovingOnGround() && !IsHidden())
 {FootstepDistance+=Travel;if(FootstepDistance>85){FootstepDistance=0;const FVector P=GetActorLocation()-FVector(0,0,80);GetGameInstance()->GetSubsystem<UEvergreenMotelAudioSubsystem>()->Play(TEXT("Footstep"),EMotelAudioChannel::Effects,.7f,&P);}}

 if(bWaitingEntry)
 {
  auto* PC=UGameplayStatics::GetPlayerController(this,0);FVector V;FRotator R;
  if(PC)PC->GetPlayerViewPoint(V,R);
  const FVector D=GetActorLocation()-V;
  FHitResult Hit;FCollisionQueryParams Params;Params.AddIgnoredActor(this);
  const bool bOccluded=GetWorld()->LineTraceSingleByChannel(Hit,V,GetActorLocation(),ECC_Visibility,Params) && Hit.Distance<D.Size()-100;
  if(!PC || FVector::DotProduct(D.GetSafeNormal(),R.Vector())<.3f || bOccluded){bWaitingEntry=false;SetNarrativeActive(true);}
  else return;
 }
 if(!bNarrativeActive)return;
 if(AttentionTarget.IsValid() && (HasReachedDestination() || bRoutePaused))
 {
  FRotator Facing=(AttentionTarget->GetActorLocation()-GetActorLocation()).Rotation();Facing.Pitch=Facing.Roll=0;
  SetActorRotation(FMath::RInterpTo(GetActorRotation(),Facing,DeltaSeconds,2.f));
 }
 if(bDinerSeated){GetCharacterMovement()->DisableMovement();return;}
 if(bRoutePaused){GetCharacterMovement()->StopMovementImmediately();return;}

 if(bPushing && (!PushedEquipment.IsValid() || PushedEquipment->GetAttachParentActor()!=this))SetPushingCart(false);
 if(bPushing && !bCleaning)
 {
  const bool Moving=GetVelocity().Size2D()>10;
  if(Moving!=bPushWalking){bPushWalking=Moving;if(auto* Asset=Moving?PushWalk.Get():PushIdle.Get())GetMesh()->PlayAnimation(Asset,true);}
  GetMesh()->GlobalAnimRateScale=Moving?.85f:1.f;
 }

	if (bCarrying)
	{
		const bool bMoving = GetVelocity().Size2D() > 10.f;
		if (bMoving != bCarryWalking)
		{
			bCarryWalking = bMoving;
			if (UAnimSequence* Asset = bMoving ? CarryWalk.Get() : CarryIdle.Get()) GetMesh()->PlayAnimation(Asset, true);
		}
		GetMesh()->GlobalAnimRateScale = bMoving ? .85f : 1.f;
	}
	if (LocomotionBlendSpace && !bCarrying && !bCleaning && !bPushing)
	{
		if (UAnimSingleNodeInstance* Instance = GetMesh()->GetSingleNodeInstance())
			Instance->SetBlendSpacePosition(FVector(FMath::Clamp(GetVelocity().Size2D() / 430.0f * 100.0f, 0.0f, 100.0f), 0, 0));
	}
	if (const APlayerController* Player = UGameplayStatics::GetPlayerController(this, 0))
	{
		FVector View;
		FRotator Rotation;
		Player->GetPlayerViewPoint(View, Rotation);
		GuestLabel->SetWorldRotation(FRotator(0, (View - GetActorLocation()).Rotation().Yaw, 0));
		if (NativeCharacterVisual)
			if (ULODSyncComponent* LOD = NativeCharacterVisual->FindComponentByClass<ULODSyncComponent>())
			{
				const float Distance = FVector::Dist(View, GetActorLocation());
				LOD->ForcedLOD = Distance > 1400 ? 3 : Distance > 500 ? 2 : -1;
			}
	}
	if (bRouteFailed || HasReachedDestination())
	{
		return;
	}
	if (GetMesh() && Walk && !LocomotionBlendSpace)
	{
		const float Speed = GetVelocity().Size2D();
		GetMesh()->GlobalAnimRateScale = FMath::Clamp(Speed / 160.0f, 0.65f, 1.15f);
	}
	const FEvergreenGuestStop& Stop = Stops[NextStop];
	if (AActor* Door = Stop.Door.Get())
	{
		if (UEvergreenDoorInteractionComponent* Interaction = Door->FindComponentByClass<UEvergreenDoorInteractionComponent>())
		{
			Interaction->OpenForPassage(this);
			if (!Interaction->IsPassageClear())
			{
				GetCharacterMovement()->StopMovementImmediately();
				return;
			}
		}
	}
	const FVector Delta = Stop.Location - GetActorLocation();
	if (Delta.SizeSquared2D() <= FMath::Square(24.0) && FMath::Abs(Delta.Z) < 45.0f)
	{
		++NextStop;
		NoProgressSeconds = 0;
		RebuildLocalPath();
		if (HasReachedDestination())
		{
			GetCharacterMovement()->StopMovementImmediately();
			if (Idle && !LocomotionBlendSpace)
			{
				GetMesh()->PlayAnimation(Idle, true);
			}
			UE_LOG(LogTemp, Display, TEXT("Motel guest arrived at %s"), *GetActorLocation().ToCompactString());
		}
		return;
	}
	RepathDelay = FMath::Max(0.0f, RepathDelay - DeltaSeconds);
	if (FVector::DistSquared(ProgressPosition, GetActorLocation()) > FMath::Square(12.0f))
	{
		ProgressPosition = GetActorLocation();
		NoProgressSeconds = 0;
	}
	else NoProgressSeconds += DeltaSeconds;
	if (NoProgressSeconds > 1.5f && RepathDelay <= 0)
	{
		// Re-open the door and find a new collision-respecting path. Never move
		// the actor by transform or mark a blocked route as completed.
		RebuildLocalPath();
		RepathDelay = 1.0f;
	}
	while (LocalPath.IsValidIndex(LocalPathIndex) &&
		FVector::DistSquared2D(GetActorLocation(), LocalPath[LocalPathIndex]) < FMath::Square(18.0f) &&
		FMath::Abs(GetActorLocation().Z - LocalPath[LocalPathIndex].Z) < 45)
		++LocalPathIndex;
	const FVector Target = LocalPath.IsValidIndex(LocalPathIndex) ? LocalPath[LocalPathIndex] : Stop.Location;
	FVector Direction = (Target - GetActorLocation()).GetSafeNormal2D();
	// Dynamic actors may temporarily block a baked path. Probe both shoulders
	// for a short walkable detour while the navigation system regenerates.
	if (NoProgressSeconds > .7f)
	{
		FCollisionQueryParams Params(SCENE_QUERY_STAT(GuestRecovery), false, this);
		FHitResult Hit;
		const FCollisionShape Shape = FCollisionShape::MakeCapsule(25, 70);
		for (float Angle : {0.f, 45.f, -45.f, 80.f, -80.f})
		{
			const FVector Candidate = Direction.RotateAngleAxis(Angle, FVector::UpVector);
			const FVector End = GetActorLocation() + Candidate * 80;
			FHitResult Floor;
			if (!GetWorld()->SweepSingleByChannel(Hit, GetActorLocation(), End, FQuat::Identity, ECC_Pawn, Shape, Params) &&
				GetWorld()->LineTraceSingleByChannel(Floor, End, End - FVector(0, 0, 135), ECC_Visibility, Params) &&
				Floor.ImpactNormal.Z > .69f)
			{
				Direction = Candidate;
				break;
			}
		}
	}
	AddMovementInput(Direction, 1.0f, true);
}


void EvergreenMotelSample::PlayFacialPerformance(AActor* Visual, const FString& Clip, FTimerHandle& Timer)
{
	if (!IsValid(Visual)) return;
	const FString Path = FString::Printf(TEXT("/Game/Evergreen/Narrative/Facial/AN_%s.AN_%s"), *Clip, *Clip);
	UAnimSequence* Performance = LoadObject<UAnimSequence>(nullptr, *Path);
	if (!Performance) return;
	TArray<USkeletalMeshComponent*> Parts;
	Visual->GetComponents(Parts);
	for (USkeletalMeshComponent* Face : Parts)
	{
		if (!Face || !Face->GetName().StartsWith(TEXT("Face")) || !Face->GetSkeletalMeshAsset()) continue;
		TWeakObjectPtr<USkeletalMeshComponent> WeakFace(Face);
		UClass* OriginalClass = Face->GetAnimClass();
		Face->PlayAnimation(Performance, false);
		Visual->GetWorldTimerManager().ClearTimer(Timer);
		Visual->GetWorldTimerManager().SetTimer(Timer, [WeakFace, OriginalClass]()
		{
			if (WeakFace.IsValid() && OriginalClass)
			{
				WeakFace->SetAnimationMode(EAnimationMode::AnimationBlueprint);
				WeakFace->SetAnimInstanceClass(OriginalClass);
			}
		}, Performance->GetPlayLength(), false);
		break;
	}
}

void AEvergreenMotelGuest::AnimateSpeech(const FString& ClipName)
{ EvergreenMotelSample::PlayFacialPerformance(NativeCharacterVisual, ClipName, FacialTimer); }

void AEvergreenMotelGuest::SetCarryingLuggage(bool bCarry)
{
	bCarrying = bCarry; bCarryWalking = false;
	GetCharacterMovement()->MaxWalkSpeed = bCarry ? 135.f : 160.f;
	GetMesh()->GlobalAnimRateScale = 1.f;
	if (bCarry)
	{
		CarryIdle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Evergreen/Characters/Animation/AN_BellhopCarryIdle.AN_BellhopCarryIdle"));
		CarryWalk = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Evergreen/Characters/Animation/AN_BellhopCarryWalk.AN_BellhopCarryWalk"));
		if (CarryIdle) GetMesh()->PlayAnimation(CarryIdle, true);
	}
	else GetMesh()->PlayAnimation(LocomotionBlendSpace ? static_cast<UAnimationAsset*>(LocomotionBlendSpace) : Idle, true);
}
void AEvergreenMotelGuest::SetCleaning(bool bClean)
{
	bCleaning = bClean;
	if (bClean)
	{
		if (UAnimSequence* Asset = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Evergreen/Characters/Animation/AN_MotelCleaning.AN_MotelCleaning")))
			GetMesh()->PlayAnimation(Asset, true);
	}
	else GetMesh()->PlayAnimation(LocomotionBlendSpace ? static_cast<UAnimationAsset*>(LocomotionBlendSpace) : Idle, true);
}

void AEvergreenMotelGuest::SetNarrativeActive(bool bActive)
{
 bNarrativeActive=bActive;SetActorHiddenInGame(!bActive);SetActorEnableCollision(bActive);
 GetMesh()->SetComponentTickEnabled(bActive);
 if(NativeCharacterVisual){NativeCharacterVisual->SetActorHiddenInGame(!bActive);NativeCharacterVisual->SetActorTickEnabled(bActive);TArray<USkeletalMeshComponent*> Parts;NativeCharacterVisual->GetComponents(Parts);for(auto* Part:Parts)Part->SetComponentTickEnabled(bActive);}
 if(!bActive){GetCharacterMovement()->StopMovementImmediately();GetCharacterMovement()->DisableMovement();if(SpeechAudio)SpeechAudio->Stop();}
 else if(!bDinerSeated && GetCharacterMovement()->MovementMode==MOVE_None)GetCharacterMovement()->SetMovementMode(MOVE_Walking);
}
void AEvergreenMotelGuest::WaitForUnobservedEntry(){SetNarrativeActive(false);bWaitingEntry=true;}
FText AEvergreenMotelGuest::GetGuestName() const {return PersistentName;}
TArray<FEvergreenGuestStop> AEvergreenMotelGuest::GetRemainingRoute() const
{TArray<FEvergreenGuestStop> Result;for(int32 I=NextStop;I<Stops.Num();++I)Result.Add(Stops[I]);return Result;}

void AEvergreenMotelGuest::SetPushingCart(bool bPush)
{
 bPushing=bPush;bPushWalking=false;GetCharacterMovement()->MaxWalkSpeed=bPush?135:160;
 if(bPush){PushIdle=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Evergreen/Characters/Animation/AN_MotelPushCartIdle.AN_MotelPushCartIdle"));PushWalk=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Evergreen/Characters/Animation/AN_MotelPushCartWalk.AN_MotelPushCartWalk"));if(PushIdle)GetMesh()->PlayAnimation(PushIdle,true);}
 else if(!bCleaning && !bCarrying)GetMesh()->PlayAnimation(LocomotionBlendSpace?static_cast<UAnimationAsset*>(LocomotionBlendSpace):Idle,true);
}

void AEvergreenMotelGuest::SetDinerSeated(bool bSeat)
{
 if(bDinerSeated==bSeat)return;bDinerSeated=bSeat;
 GetCharacterMovement()->StopMovementImmediately();
 GetCapsuleComponent()->SetCollisionEnabled(bSeat?ECollisionEnabled::NoCollision:ECollisionEnabled::QueryAndPhysics);
 if(bSeat)
 {
  GetCharacterMovement()->DisableMovement();
  if(auto* Pose=LoadObject<UAnimSequence>(nullptr,TEXT("/Game/Evergreen/Characters/Animation/AN_DinerSeated.AN_DinerSeated")))GetMesh()->PlayAnimation(Pose,true);
 }
 else {GetCharacterMovement()->SetMovementMode(MOVE_Walking);GetMesh()->PlayAnimation(LocomotionBlendSpace?static_cast<UAnimationAsset*>(LocomotionBlendSpace):Idle,true);}
}
