#include "EvergreenDinerDoor.h"
#include "EvergreenDoorInteractionComponent.h"
#include "Components/StaticMeshComponent.h"
#include "UObject/ConstructorHelpers.h"
AEvergreenDinerDoor::AEvergreenDinerDoor()
{
 RootComponent=CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
 Leaf=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorLeaf"));Leaf->SetupAttachment(RootComponent);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Mesh(TEXT("/Engine/BasicShapes/Cube"));
 if(Mesh.Succeeded())Leaf->SetStaticMesh(Mesh.Object);
 Leaf->SetRelativeLocation(FVector(50,0,130));Leaf->SetRelativeScale3D(FVector(1,.045,2.6));
 Leaf->SetCollisionProfileName(TEXT("BlockAllDynamic"));Leaf->SetCanEverAffectNavigation(false);
 Interaction=CreateDefaultSubobject<UEvergreenDoorInteractionComponent>(TEXT("DoorInteraction"));
}
