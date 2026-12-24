#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "LootContainer.generated.h"

class UGridInventory;
class UItemData;
class USoundBase;
class UStaticMeshComponent;

/** Algo que se puede revisar: cajón, heladera, caja fuerte. El contenido se sortea al empezar la raid. */
UCLASS()
class ZONACERO_API ALootContainer : public AActor
{
	GENERATED_BODY()

public:
	ALootContainer();

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	bool IsSearched() const { return SearchLeft <= 0.f; }

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	float GetSearchLeft() const { return SearchLeft; }

	/** Avanza la búsqueda; la pantalla lo llama mientras el jugador revisa. */
	void Search(float DeltaSeconds);

	/** Lo llama la pantalla al abrirlo. */
	void PlayOpenSound();

	/** Vacía el contenedor y sortea todo de nuevo. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void FillWithLoot();

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	UGridInventory* GetInventory() const { return Inventory; }

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FText DisplayName = INVTEXT("Cajón");

	/** Casillas que tiene (ancho y alto). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FIntPoint GridSize = FIntPoint(4, 3);

	/** Segundos que se tarda en revisarlo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float SearchSeconds = 2.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	int32 MinItems = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	int32 MaxItems = 3;

	/** Qué puede aparecer. Cuánto sale cada cosa depende de su Frequency. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TArray<TObjectPtr<UItemData>> Loot;

	/** Al empezar a revisarlo y al volver a abrirlo. */
	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> OpenSounds;

	/** Revolver, mientras se revisa. */
	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> SearchSounds;

protected:
	virtual void BeginPlay() override;

private:
	UItemData* Pick() const;

	/** Modelo. El origen del actor está en el piso y el frente mira hacia X. */
	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UStaticMeshComponent> Handle;

	UPROPERTY(Transient)
	TObjectPtr<UGridInventory> Inventory;

	float SearchLeft = 0.f;
	float RustleLeft = 0.f;
};
