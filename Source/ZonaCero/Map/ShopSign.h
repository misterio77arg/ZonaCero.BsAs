#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ShopSign.generated.h"

class UMaterialInterface;
class UTextRenderComponent;

/** Cartel de comercio. Prendido brilla con su color; apagado solo se ve si algo lo alumbra. */
UCLASS()
class ZONACERO_API AShopSign : public AActor
{
	GENERATED_BODY()

public:
	AShopSign();

	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FText Text = INVTEXT("CARTEL");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FColor Color = FColor(255, 64, 51);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	bool bLit = true;

	/** Alto de las letras (centímetros). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float LetterHeight = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Materiales")
	TObjectPtr<UMaterialInterface> LitMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Materiales")
	TObjectPtr<UMaterialInterface> UnlitMaterial;

private:
	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UTextRenderComponent> Letters;
};
