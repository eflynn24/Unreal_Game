#include "EvergreenMotelLuggage.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"

AEvergreenMotelLuggage::AEvergreenMotelLuggage()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);
	CaseBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Imported guest suitcase"));
	CaseBody->SetupAttachment(SceneRoot);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Case(TEXT("/Game/Evergreen/Motel/Meshes/SM_GuestSuitcase.SM_GuestSuitcase"));
	if (Case.Succeeded()) CaseBody->SetStaticMesh(Case.Object);
	CaseBody->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	CaseBody->SetCanEverAffectNavigation(false);
}

void AEvergreenMotelLuggage::AssignToVehicle(AActor* Vehicle, const FGuid& Reservation, const FString& Guest)
{
	CustomerVehicle = Vehicle;
	ReservationId = Reservation;
	GuestName = Guest;
	State = EEvergreenLuggageState::InVehicle;
	SetActorEnableCollision(false);
	AttachToActor(Vehicle, FAttachmentTransformRules::KeepWorldTransform);
}

bool AEvergreenMotelLuggage::AttachToBellhop(USkeletalMeshComponent* EmployeeMesh)
{
	return AttachToCarrier(EmployeeMesh, 145.0f);
}

bool AEvergreenMotelLuggage::AttachToCarrier(USkeletalMeshComponent* Carrier, float MaxDistance)
{
	if (!IsValid(Carrier) || State != EEvergreenLuggageState::InVehicle ||
		!IsValid(CustomerVehicle) || !ReservationId.IsValid() ||
		FVector::Dist2D(Carrier->GetOwner()->GetActorLocation(), GetActorLocation()) > MaxDistance) return false;
	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	SetActorEnableCollision(false);
	CarrierMesh = Carrier;
	State = EEvergreenLuggageState::Carried;
	SetActorTickEnabled(true);
	Tick(0.0f);
	return true;
}

void AEvergreenMotelLuggage::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (USkeletalMeshComponent* Mesh = CarrierMesh.Get())
	{
		const FVector Hand = Mesh->GetSocketLocation(TEXT("hand_r"));
		const float Yaw = Mesh->GetOwner()->GetActorRotation().Yaw;
		SetActorLocationAndRotation(Hand - FVector(0, 0, 54), FRotator(0, Yaw + 90, 0));
	}
}

bool AEvergreenMotelLuggage::LeaveInRoom(const FVector& Location, const FRotator& Rotation)
{
	USkeletalMeshComponent* Carrier = CarrierMesh.Get();
	if (!Carrier || State != EEvergreenLuggageState::Carried || RoomId.IsNone() ||
		FVector::Dist2D(Carrier->GetOwner()->GetActorLocation(), Location) > 190 ||
		FMath::Abs(Carrier->GetOwner()->GetActorLocation().Z - Location.Z - 88) > 65) return false;
	CarrierMesh.Reset();
	SetActorTickEnabled(false);
	SetActorLocationAndRotation(Location, Rotation);
	SetActorEnableCollision(true);
	State = EEvergreenLuggageState::Delivered;
	return true;
}

void AEvergreenMotelLuggage::RestoreCheckpoint(AActor* Vehicle,FGuid Reservation,const FString& Guest,FName Room,EEvergreenLuggageState SavedState,USkeletalMeshComponent* Employee)
{
 CustomerVehicle=Vehicle;ReservationId=Reservation;GuestName=Guest;RoomId=Room;State=SavedState;
 if(State==EEvergreenLuggageState::Carried && Employee){CarrierMesh=Employee;SetActorTickEnabled(true);SetActorEnableCollision(false);Tick(0);}
 else if(State==EEvergreenLuggageState::InVehicle && Vehicle){AttachToActor(Vehicle,FAttachmentTransformRules::KeepWorldTransform);SetActorEnableCollision(false);}
 else{SetActorTickEnabled(false);SetActorEnableCollision(true);}
}
