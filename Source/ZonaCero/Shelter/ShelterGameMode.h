#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "ShelterGameMode.generated.h"

class ASurvivor;
class UItemData;
class UMapScreen;
class UShelterScreen;
class UTexture2D;

/** Un mapa al que se puede salir, y su botón en la pantalla de elegir mapa. */
USTRUCT(BlueprintType)
struct FRaidMap
{
	GENERATED_BODY()

	/** Texto del botón. Vacío: solo la imagen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FText Title;

	/** Imagen del botón. Sin imagen queda verde liso. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TObjectPtr<UTexture2D> Image;

	/** Nivel que se carga al apretarlo. Sin nivel, el botón queda apagado. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSoftObjectPtr<UWorld> Map;

	/** Dónde va el medio del botón sobre la imagen de fondo: 0,0 arriba a la izquierda; 0.5,0.5 el centro; 1,1 abajo a la derecha. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FVector2D Position = FVector2D(0.5, 0.5);

	/** Ancho y alto del botón. La imagen de fondo mide 1080 de alto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FVector2D Size = FVector2D(480.0, 270.0);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero", meta = (ClampMin = 6))
	int32 TextSize = 24;
};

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

	/** Abre la pantalla para elegir a qué mapa salir. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void ShowMaps();

	/** Guarda y carga ese mapa de Raid Maps (el primero es el 0). */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void StartRaid(int32 MapIndex);

	UShelterScreen* GetScreen() const { return Screen; }
	UMapScreen* GetMapScreen() const { return MapScreen; }

	/** Imagen de fondo de la pantalla de elegir mapa. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Mapas")
	TObjectPtr<UTexture2D> MapBackground;

	/** Mapas a los que se puede salir: cada uno es un botón sobre esa imagen. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Mapas", meta = (TitleProperty = "Title"))
	TArray<FRaidMap> RaidMaps;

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
};
