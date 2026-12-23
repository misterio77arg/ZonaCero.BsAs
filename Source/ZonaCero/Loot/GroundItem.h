#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GroundItem.generated.h"

class ASurvivor;
class UBoxComponent;
class UGridInventory;
class UItemData;
class ULootItem;
class UMaterialInterface;
class UStaticMeshComponent;

/**
 * Un objeto tirado en el piso: una caja con el tamaño y el color del objeto.
 * No estorba al caminar ni tapa la vista; solo lo detecta el InteractorComponent.
 * También se puede poner a mano en el mapa: arrastrar BP_ObjetoTirado y elegir Data.
 */
UCLASS()
class ZONACERO_API AGroundItem : public AActor
{
	GENERATED_BODY()

public:
	AGroundItem();

	virtual void OnConstruction(const FTransform& Transform) override;

	/** Lo deja en el piso, delante del jugador. */
	static AGroundItem* Drop(ULootItem* Dropped, ASurvivor* Survivor);

	/** Lo guarda en la mochila. Devuelve false si no entró todo; de una pila puede entrar una parte. */
	bool PickUp(UGridInventory* Backpack);

	ULootItem* GetItem() const { return Item; }

	/** Qué objeto es. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TObjectPtr<UItemData> Data;

	/** Unidades, si se apila. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero", meta = (ClampMin = 1))
	int32 Amount = 1;

	/** Balas en el cargador, si es un arma. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero", meta = (ClampMin = 0))
	int32 Loaded = 0;

	/** Material con un parámetro Color, que toma el color del objeto. */
	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero")
	TObjectPtr<UMaterialInterface> Material;

protected:
	virtual void BeginPlay() override;

private:
	static FVector FindSpot(const ASurvivor* Survivor);
	static FVector FloorTowards(const ASurvivor* Survivor, float Degrees);

	/** Lo que se apunta con la mira: un poco más grande que lo chico. */
	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UBoxComponent> Touch;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(Transient)
	TObjectPtr<ULootItem> Item;
};
