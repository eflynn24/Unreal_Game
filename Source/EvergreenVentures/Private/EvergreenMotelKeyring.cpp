#include "EvergreenMotelKeyring.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"

AEvergreenMotelKeyring::AEvergreenMotelKeyring()
{
	PrimaryActorTick.bCanEverTick = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("KeyringRoot"));
	SetRootComponent(Root);
	UStaticMesh* BrassKey = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* BrassLoop = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	UMaterialInterface* Brass = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Evergreen/Reception/Materials/MI_Bronze.MI_Bronze"));
	auto Part = [this, Brass](const TCHAR* Name, UStaticMesh* Mesh, FVector Location, FVector Scale, FRotator Rotation = FRotator::ZeroRotator)
	{
		UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(FName(Name));
		Component->SetupAttachment(Root);
		Component->SetStaticMesh(Mesh);
		Component->SetMaterial(0, Brass);
		Component->SetRelativeLocation(Location);
		Component->SetRelativeScale3D(Scale);
		Component->SetRelativeRotation(Rotation);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return Component;
	};
	Part(TEXT("Brass key loop"), BrassLoop, FVector::ZeroVector, FVector(.11f, .11f, .025f));
	Part(TEXT("Front desk key shaft"), BrassKey, FVector(13, 0, 0), FVector(.18f, .025f, .018f));
	Part(TEXT("Front desk key head"), BrassKey, FVector(-3, 0, 0), FVector(.045f, .065f, .022f));
	Part(TEXT("Office key shaft"), BrassKey, FVector(6, 11, -2), FVector(.13f, .022f, .016f), FRotator(0, 0, -8));
	Part(TEXT("Office key head"), BrassKey, FVector(-6, 14, -2), FVector(.04f, .052f, .02f));
}

void AEvergreenMotelKeyring::GiveTo(USkeletalMeshComponent* RecipientMesh)
{
	if (!RecipientMesh) return;
	AttachToComponent(RecipientMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, FName(TEXT("hand_r")));
	SetActorRelativeLocation(FVector(3, 1, -1));
	SetActorRelativeRotation(FRotator(0, 90, 0));
}
