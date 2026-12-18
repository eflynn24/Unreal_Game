#include "EvergreenPocEmployee.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "EvergreenBusinessSubsystem.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

AEvergreenPocEmployee::AEvergreenPocEmployee()
{
	PrimaryActorTick.bCanEverTick = true;
	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(SceneRoot);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(SceneRoot);
	if (CubeMesh.Succeeded()) Body->SetStaticMesh(CubeMesh.Object);
	Body->SetRelativeLocation(FVector(0.0f, 0.0f, 89.0f));
	Body->SetRelativeScale3D(FVector(0.34f, 0.27f, 0.72f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Head"));
	Head->SetupAttachment(SceneRoot);
	if (SphereMesh.Succeeded()) Head->SetStaticMesh(SphereMesh.Object);
	Head->SetRelativeLocation(FVector(0.0f, 0.0f, 151.0f));
	Head->SetRelativeScale3D(FVector(0.19f, 0.19f, 0.22f));
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AEvergreenPocEmployee::StartRoomPreparation(UEvergreenBusinessSubsystem* Subsystem,
	const FGuid& InEmployeeId, FName InBusinessId, FName InRoomId, const FVector& InDestination)
{
	BusinessSubsystem = Subsystem;
	EmployeeId = InEmployeeId;
	BusinessId = InBusinessId;
	RoomId = InRoomId;
	Destination = InDestination;
	bWalkingToTask = BusinessSubsystem != nullptr && EmployeeId.IsValid();
}

void AEvergreenPocEmployee::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bWalkingToTask)
	{
		return;
	}

	const FVector Current = GetActorLocation();
	const FVector GroundTarget(Destination.X, Destination.Y, Current.Z);
	const FVector Direction = (GroundTarget - Current).GetSafeNormal();
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}
	const FVector Next = FMath::VInterpConstantTo(Current, GroundTarget, DeltaSeconds, 135.0f);
	SetActorLocation(Next, false);
	if (FVector::DistSquared2D(Next, GroundTarget) < FMath::Square(45.0f))
	{
		bWalkingToTask = false;
		BusinessSubsystem->CompleteEmployeeTask(EmployeeId);
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green,
				TEXT("Housekeeper reached the room and completed the assigned task."));
		}
	}
}
