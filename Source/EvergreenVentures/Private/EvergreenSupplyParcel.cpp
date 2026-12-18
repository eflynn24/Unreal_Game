#include "EvergreenSupplyParcel.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/StaticMesh.h"
AEvergreenSupplyParcel::AEvergreenSupplyParcel()
{
 auto* Mesh=CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Imported supply crate"));SetRootComponent(Mesh);static ConstructorHelpers::FObjectFinder<UStaticMesh> Asset(TEXT("/Game/Evergreen/Motel/Meshes/SM_Crate.SM_Crate"));if(Asset.Succeeded())Mesh->SetStaticMesh(Asset.Object);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCanEverAffectNavigation(false);
 auto* Label=CreateDefaultSubobject<UTextRenderComponent>(TEXT("Delivery label"));Label->SetupAttachment(Mesh);Label->SetText(FText::FromString(TEXT("Housekeeping delivery\nE  Receive supplies")));Label->SetWorldSize(8);Label->SetRelativeLocation(FVector(0,0,55));Label->SetHorizontalAlignment(EHTA_Center);Label->SetTextRenderColor(FColor(225,226,200));
}
