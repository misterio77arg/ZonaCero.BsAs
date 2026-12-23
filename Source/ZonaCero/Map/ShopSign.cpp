#include "Map/ShopSign.h"
#include "Components/TextRenderComponent.h"

AShopSign::AShopSign()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent->SetMobility(EComponentMobility::Static);

	Letters = CreateDefaultSubobject<UTextRenderComponent>(TEXT("Letters"));
	Letters->SetupAttachment(RootComponent);
	Letters->SetMobility(EComponentMobility::Static);
	// Como las demás piezas del mapa, el frente mira hacia -X.
	Letters->SetRelativeRotation(FRotator(0.f, 180.f, 0.f));
	Letters->SetHorizontalAlignment(EHTA_Center);
	Letters->SetVerticalAlignment(EVRTA_TextCenter);
	Letters->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Letters->SetCastShadow(false);
}

void AShopSign::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Letters->SetText(Text);
	Letters->SetTextRenderColor(Color);
	Letters->SetWorldSize(LetterHeight);
	if (UMaterialInterface* Material = bLit ? LitMaterial : UnlitMaterial)
	{
		Letters->SetTextMaterial(Material);
	}
}
