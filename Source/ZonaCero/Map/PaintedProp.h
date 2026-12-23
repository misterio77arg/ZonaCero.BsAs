#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "PaintedProp.generated.h"

/**
 * Pieza del mapa con un color propio en cada copia: un auto, por ejemplo.
 * Se pintan las partes que usan un material hecho con M_Pintable; las demás quedan como están.
 */
UCLASS()
class ZONACERO_API APaintedProp : public AActor
{
	GENERATED_BODY()

public:
	virtual void OnConstruction(const FTransform& Transform) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FLinearColor Color = FLinearColor(0.1f, 0.1f, 0.11f);

protected:
	virtual void BeginPlay() override;

private:
	void Paint();
};
