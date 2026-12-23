#include "Map/PaintedProp.h"
#include "Components/StaticMeshComponent.h"

void APaintedProp::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Paint();
}

void APaintedProp::BeginPlay()
{
	Super::BeginPlay();
	Paint();
}

/** El color viaja en cada pieza y no en un material nuevo: así la placa dibuja todas las copias juntas. */
void APaintedProp::Paint()
{
	TInlineComponentArray<UStaticMeshComponent*> Parts(this);
	for (UStaticMeshComponent* Part : Parts)
	{
		Part->SetDefaultCustomPrimitiveDataVector3(0, FVector(Color.R, Color.G, Color.B));
	}
}
