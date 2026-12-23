#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "GameProfile.generated.h"

class UGridInventory;
class UItemData;
class ULootItem;

/** Un objeto, como se escribe en el archivo de la partida. */
USTRUCT()
struct FSavedItem
{
	GENERATED_BODY()

	/** Ruta del asset: /Game/Items/DA_Lata.DA_Lata */
	UPROPERTY()
	FString Item;

	UPROPERTY()
	int32 X = 0;

	UPROPERTY()
	int32 Y = 0;

	UPROPERTY()
	bool bRotated = false;

	UPROPERTY()
	int32 Amount = 1;

	UPROPERTY()
	int32 Loaded = 0;
};

/** El archivo de la partida. */
USTRUCT()
struct FSavedGame
{
	GENERATED_BODY()

	UPROPERTY()
	int32 Version = 1;

	UPROPERTY()
	int32 Money = 0;

	UPROPERTY()
	TArray<FSavedItem> Stash;

	UPROPERTY()
	TArray<FSavedItem> Backpack;
};

/**
 * Lo que se conserva entre raids: plata, depósito y mochila.
 * Es un subsistema del GameInstance, así que sigue vivo al cambiar de mapa.
 *
 * Solo lee y escribe el disco después de OpenGame, que lo llama el refugio: si se juega un mapa
 * suelto desde el editor, la partida guardada no se toca.
 */
UCLASS()
class ZONACERO_API UGameProfile : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UGameProfile* Get(const UObject* WorldContext);

	/** Saved/SaveGames/partida.json, adentro de la carpeta del proyecto. */
	static FString GetDefaultPath();

	/** Carga la partida de ese archivo, o empieza una nueva si no existe. */
	void OpenGame(const FString& NewPath, const FIntPoint& StashSize, const FIntPoint& NewBackpackSize);
	void CloseGame();
	bool IsOpen() const { return !Path.IsEmpty(); }

	/** Devuelve false si no se pudo escribir. */
	bool SaveGame() const;

	void Sell(ULootItem* Item, UGridInventory* From);

	/** Si alcanza la plata y entra al menos una unidad. */
	bool CanBuy(UItemData* Data, int32 Amount, int32 UnitPrice) const;

	/** Compra para la mochila o, si no entra, el depósito. Solo se cobra lo que entró. */
	void Buy(UItemData* Data, int32 Amount, int32 UnitPrice);

	/** Si no extrajiste, lo que llevabas se pierde. */
	void FinishRaid(bool bExtracted);

	UGridInventory* GetStash() const { return Stash; }
	UGridInventory* GetBackpack() const { return Backpack; }

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero")
	int32 Money = 0;

private:
	static TArray<FSavedItem> Describe(const UGridInventory* Grid);
	void Fill(UGridInventory* Grid, const TArray<FSavedItem>& Saved);

	UPROPERTY()
	TObjectPtr<UGridInventory> Stash;

	UPROPERTY()
	TObjectPtr<UGridInventory> Backpack;

	FIntPoint BackpackSize = FIntPoint::ZeroValue;
	FString Path;
};
