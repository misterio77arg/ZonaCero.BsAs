#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ItemData.generated.h"

/**
 * Un tipo de objeto. Para crear otro: duplicar uno de Content/Items, cambiarle los valores
 * y sumarlo a la lista Loot de los contenedores donde pueda aparecer.
 */
UCLASS(BlueprintType)
class ZONACERO_API UItemData : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objeto")
	FText DisplayName = INVTEXT("Objeto");

	/** Casillas que ocupa (ancho y alto). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objeto")
	FIntPoint Size = FIntPoint(1, 1);

	/** Precio por unidad. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objeto")
	int32 Value = 100;

	/** Cuántas unidades entran en una pila. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objeto", meta = (ClampMin = 1))
	int32 MaxStack = 1;

	/** Balas que carga, si es un arma de fuego. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objeto", meta = (ClampMin = 0))
	int32 Magazine = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Objeto")
	FLinearColor Color = FLinearColor(0.13f, 0.13f, 0.13f);

	/** Cuanto más alto, más común en los contenedores. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Al encontrarlo", meta = (ClampMin = 0))
	float Frequency = 10.f;

	/** Unidades que trae, como mínimo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Al encontrarlo", meta = (ClampMin = 1))
	int32 FoundMin = 1;

	/** Unidades que trae, como máximo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Al encontrarlo", meta = (ClampMin = 1))
	int32 FoundMax = 1;
};
