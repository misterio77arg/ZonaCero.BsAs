#include "Map/StreetLamp.h"
#include "Components/LightComponent.h"

void AStreetLamp::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	UpdateLights();
}

void AStreetLamp::BeginPlay()
{
	Super::BeginPlay();
	UpdateLights();
}

void AStreetLamp::UpdateLights()
{
	TInlineComponentArray<USceneComponent*> Parts(this);
	for (USceneComponent* Part : Parts)
	{
		if (Part->IsA<ULightComponent>() || Part->ComponentHasTag(TEXT("Foco")))
		{
			Part->SetVisibility(bLit);
		}
	}
}
