#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShelterGameMode.generated.h"

class ASurvivor;
class UGameSounds;
class UAudioComponent;
class UItemData;
class UMainMenuScreen;
class UMapScreen;
class UShelterScreen;

/** Refugio: abre la partida guardada y muestra la pantalla de depósito y ventas. No hay personaje. */
UCLASS()
class ZONACERO_API AShelterGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AShelterGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Acá no se crea ningún personaje. */
	virtual void RestartPlayer(AController* NewPlayer) override {}

	/** Muestra el menú principal. Aparece solo al abrir el juego, no al volver de una raid. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void ShowMenu();

	/** Abre la pantalla para elegir a qué mapa salir. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void ShowMaps();

	/** Guarda y carga ese mapa. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void StartRaid(TSoftObjectPtr<UWorld> Map);

	UShelterScreen* GetScreen() const { return Screen; }
	UMapScreen* GetMapScreen() const { return MapScreen; }
	UMainMenuScreen* GetMenuScreen() const { return MenuScreen; }

	/** Menú principal: WBP_Menu. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<UMainMenuScreen> MenuScreenClass;

	/** Pantalla de elegir mapa: WBP_Mapas. Los mapas y el dibujo se cambian ahí, en el editor de widgets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<UMapScreen> MapScreenClass;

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

	UPROPERTY(Transient)
	TObjectPtr<UMapScreen> MapScreen;

	UPROPERTY(Transient)
	TObjectPtr<UMainMenuScreen> MenuScreen;

	/** El fuego que acompaña al humo del menú y de los mapas. */
	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> MenuLoop;

	/** Los mantiene cargados mientras dura el mapa. */
	UPROPERTY(Transient)
	TObjectPtr<const UGameSounds> Sounds;
};
