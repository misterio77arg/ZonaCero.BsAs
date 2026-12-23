#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "LootItem.generated.h"

class UItemData;

/** 12300 -> "$12.300" */
ZONACERO_API FString FormatMoney(int32 Amount);

/** Un objeto concreto: de qué tipo es, cuántas unidades tiene y dónde está en su grilla. */
UCLASS(BlueprintType)
class ZONACERO_API ULootItem : public UObject
{
	GENERATED_BODY()

public:
	static ULootItem* Create(UItemData* Data, int32 Amount = 1, int32 Loaded = 0);

	/** Como aparece en un contenedor: con cantidad y cargador sorteados. */
	static ULootItem* CreateFound(UItemData* Data);

	UFUNCTION(BlueprintPure, Category = "Objeto")
	int32 GetValue() const;

	/** Nombre con la cantidad o las balas cargadas: "Balas x5", "Pistola 3/7". */
	UFUNCTION(BlueprintPure, Category = "Objeto")
	FText GetLabel() const;

	/** Casillas que ocupa, contando si está girado. */
	FIntPoint GetSize() const { return GetSize(bRotated); }
	FIntPoint GetSize(bool bWhenRotated) const;

	UPROPERTY(BlueprintReadOnly, Category = "Objeto")
	TObjectPtr<UItemData> Data;

	/** Casilla de su esquina de arriba a la izquierda. */
	UPROPERTY(BlueprintReadOnly, Category = "Objeto")
	FIntPoint Cell = FIntPoint::ZeroValue;

	UPROPERTY(BlueprintReadOnly, Category = "Objeto")
	bool bRotated = false;

	UPROPERTY(BlueprintReadOnly, Category = "Objeto")
	int32 Amount = 1;

	/** Balas en el cargador, si es un arma. */
	UPROPERTY(BlueprintReadOnly, Category = "Objeto")
	int32 Loaded = 0;
};
