#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GridInventory.generated.h"

class UItemData;
class ULootItem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FInventoryChanged);

/** Grilla de objetos: la mochila del jugador o el contenido de un contenedor. */
UCLASS(BlueprintType)
class ZONACERO_API UGridInventory : public UObject
{
	GENERATED_BODY()

public:
	static UGridInventory* Create(UObject* Owner, const FIntPoint& Size);

	/** Suma del precio de todo lo que hay. */
	UFUNCTION(BlueprintPure, Category = "Inventario")
	int32 GetTotalValue() const;

	/** Unidades de ese objeto, sumando todas las pilas. */
	UFUNCTION(BlueprintPure, Category = "Inventario")
	int32 Count(const UItemData* Data) const;

	UFUNCTION(BlueprintPure, Category = "Inventario")
	bool Contains(const ULootItem* Item) const;

	/** El objeto que ocupa esa casilla, o nada. */
	ULootItem* ItemAt(const FIntPoint& Cell) const;

	/** El primero de ese tipo, o nada. */
	ULootItem* First(const UItemData* Data) const;

	bool CanPlace(const ULootItem* Item, const FIntPoint& Cell, bool bRotated) const;

	/** Si entra al menos una parte. No cambia nada. */
	bool HasRoomFor(const ULootItem* Item) const;

	/**
	 * Lo guarda en el primer hueco, girándolo si hace falta. Devuelve false si no entra.
	 * Lo apilable completa primero las pilas que ya hay; si no entra todo, Item queda con el resto.
	 */
	UFUNCTION(BlueprintCallable, Category = "Inventario")
	bool Add(ULootItem* Item);

	/** Lo guarda en esa casilla exacta, si está libre. */
	bool Place(ULootItem* Item, const FIntPoint& Cell, bool bRotated);

	UFUNCTION(BlueprintCallable, Category = "Inventario")
	void Remove(ULootItem* Item);

	/** Saca hasta Wanted unidades y devuelve cuántas había. */
	UFUNCTION(BlueprintCallable, Category = "Inventario")
	int32 Take(const UItemData* Data, int32 Wanted);

	UFUNCTION(BlueprintCallable, Category = "Inventario")
	void Empty();

	/** Pasa un objeto de esta grilla a otra, donde entre. */
	bool Transfer(ULootItem* Item, UGridInventory* Target);

	/** Mueve un objeto a una casilla exacta de esta grilla o de otra. */
	bool Move(ULootItem* Item, UGridInventory* Target, const FIntPoint& Cell, bool bRotated);

	const TArray<TObjectPtr<ULootItem>>& GetItems() const { return Items; }
	FIntPoint GetSize() const { return Size; }

	/** Avisa cada vez que cambia el contenido. */
	UPROPERTY(BlueprintAssignable, Category = "Inventario")
	FInventoryChanged OnChanged;

private:
	/** Busca el primer hueco de arriba a abajo, primero sin girarlo. */
	bool FindRoom(const ULootItem* Item, FIntPoint& OutCell, bool& bOutRotated) const;

	/** Pasa unidades de una pila a otra. Devuelve true si Item quedó vacío. */
	bool Merge(ULootItem* Item, ULootItem* Into);

	UPROPERTY()
	TArray<TObjectPtr<ULootItem>> Items;

	UPROPERTY()
	FIntPoint Size = FIntPoint::ZeroValue;
};
