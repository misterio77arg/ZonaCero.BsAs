#pragma once

#include "CoreMinimal.h"
#include "UI/GridScreen.h"
#include "ShelterScreen.generated.h"

class AShelterGameMode;
class UButton;
class UGameProfile;

/**
 * Pantalla del refugio: depósito, mochila, ventas y compras. Guarda después de cada cambio.
 * Clic: pasar al otro lado. Clic derecho: vender. Arrastrar: acomodar. R al arrastrar: girar.
 */
UCLASS()
class ZONACERO_API UShelterScreen : public UGridScreen
{
	GENERATED_BODY()

public:
	void SetShelter(AShelterGameMode* NewShelter);

	UGridView* GetStashGrid() const { return StashGrid; }
	UGridView* GetBackpackGrid() const { return BackpackGrid; }

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Zona Cero")
	TObjectPtr<UTextBlock> MoneyText;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Zona Cero")
	TObjectPtr<UButton> SellAllButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Zona Cero")
	TObjectPtr<UButton> BuyAmmoButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Zona Cero")
	TObjectPtr<UButton> StartRaidButton;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Zona Cero")
	TObjectPtr<UButton> MenuButton;

protected:
	virtual void BuildLayout(UCanvasPanel* Root) override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	virtual void OnItemClicked(UGridView* From, ULootItem* Item) override;
	virtual void OnItemRightClicked(UGridView* From, ULootItem* Item) override;

private:
	UFUNCTION()
	void OnInventoryChanged();

	UFUNCTION()
	void OnSellAll();

	UFUNCTION()
	void OnBuyAmmo();

	UFUNCTION()
	void OnStartRaid();

	UFUNCTION()
	void OnMenu();

	void Refresh();

	UPROPERTY(Transient)
	TObjectPtr<AShelterGameMode> Shelter;

	UPROPERTY(Transient)
	TObjectPtr<UGameProfile> Profile;

	UPROPERTY(Transient)
	TObjectPtr<UGridView> StashGrid;

	UPROPERTY(Transient)
	TObjectPtr<UGridView> BackpackGrid;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StashTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BackpackTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BuyAmmoLabel;

	/** Mover un objeto avisa dos veces (origen y destino): se guarda una sola, en el próximo cuadro. */
	bool bChanged = false;
};
