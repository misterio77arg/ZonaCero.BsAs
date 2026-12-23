#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShelterGameMode.generated.h"

class ASurvivor;
class UItemData;
class UShelterScreen;

/** Refugio: abre la partida guardada y muestra la pantalla de depósito y ventas. No hay personaje. */
UCLASS()
class ZONACERO_API AShelterGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AShelterGameMode();

	virtual void StartPlay() override;

	/** Acá no se crea ningún personaje. */
	virtual void RestartPlayer(AController* NewPlayer) override {}

	/** Guarda y carga el mapa de la raid. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void StartRaid();

	UShelterScreen* GetScreen() const { return Screen; }

	/** Mapa al que se sale. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSoftObjectPtr<UWorld> RaidMap;

	/** Casillas del depósito (ancho y alto). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FIntPoint StashSize = FIntPoint(10, 8);

	/** Personaje de la raid: de ahí sale el tamaño de la mochila. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<ASurvivor> SurvivorClass;

	/** Balas que se venden en el refugio. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Compras")
	TObjectPtr<UItemData> Ammo;

	/** Cuántas balas trae cada compra. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Compras", meta = (ClampMin = 1))
	int32 AmmoPack = 5;

	/** Precio de cada bala. Al venderlas pagan mucho menos: el Value de DA_Balas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Compras", meta = (ClampMin = 0))
	int32 AmmoPrice = 1200;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<UShelterScreen> ScreenClass;

private:
	UPROPERTY(Transient)
	TObjectPtr<UShelterScreen> Screen;
};
