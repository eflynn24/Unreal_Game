#include "EvergreenMotelWeather.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "EngineUtils.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AEvergreenMotelWeather::AEvergreenMotelWeather()
{
 PrimaryActorTick.bCanEverTick=true;
 Rain=CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Exterior rain"));
 SetRootComponent(Rain);
 static ConstructorHelpers::FObjectFinder<UStaticMesh> Drop(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
 static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/Evergreen/Reception/Materials/MI_Glass.MI_Glass"));
 if(Drop.Succeeded())Rain->SetStaticMesh(Drop.Object);
 if(Material.Succeeded())Rain->SetMaterial(0,Material.Object);
 Rain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Rain->SetCanEverAffectNavigation(false);
 Rain->SetCastShadow(false);
}
void AEvergreenMotelWeather::BeginPlay()
{
 Super::BeginPlay();
 FRandomStream Random(7812);
 for(int32 i=0;i<180;++i)
 {
  const FVector P(Random.FRandRange(990,2300),Random.FRandRange(-2400,500),Random.FRandRange(10,800));
  Drops.Add(P);Rain->AddInstance(FTransform(FRotator(8,0,0),P,FVector(.012,.012,.18)));
 }
 for(TActorIterator<ADirectionalLight> It(GetWorld());It;++It)
 {
  DayLights.Add(It->GetLightComponent());DayIntensities.Add(It->GetLightComponent()->Intensity);
 }
 for(TActorIterator<AActor> It(GetWorld());It;++It)
  if(It->ActorHasTag(TEXT("EvergreenEveningExteriorLight")))
   if(auto* Light=It->FindComponentByClass<ULightComponent>())Light->SetVisibility(true);

}
void AEvergreenMotelWeather::Tick(float DeltaSeconds)
{
 Super::Tick(DeltaSeconds);Elapsed+=DeltaSeconds;
 const float Blend=FMath::SmoothStep(0.f,1.f,FMath::Clamp(Elapsed/18.f,0.f,1.f));
 for(int32 i=0;i<DayLights.Num();++i)if(IsValid(DayLights[i]))DayLights[i]->SetIntensity(DayIntensities[i]*FMath::Lerp(1.f,.18f,Blend));
 for(int32 i=0;i<Drops.Num();++i)
 {
  Drops[i]+=FVector(65,20,-950)*DeltaSeconds;
  if(Drops[i].Z<0){Drops[i].Z+=800;Drops[i].X=990+FMath::Fmod(Drops[i].X-990,1310.f);}
  Rain->UpdateInstanceTransform(i,FTransform(FRotator(8,0,0),Drops[i],FVector(.012,.012,.18)),false,i==Drops.Num()-1);
 }
}
