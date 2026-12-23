#pragma once

#include "CoreMinimal.h"
#include "UI/GridScreen.h"
#include "InventoryScreen.generated.h"

class ALootContainer;
class ARaidGameMode;
class ASurvivor;
enum class ERaidResult : uint8;

/**
 * Pantalla de mochila y contenedor. El juego sigue corriendo mientras está abierta.
 * Clic: pasar al otro lado. Arrastrar: acomodar. Tecla de recargar mientras se arrastra: girar.
 * Clic derecho o arrastrar afuera: tirar al piso.
 */
UCLASS()
class ZONACERO_API UInventoryScreen : public UGridScreen
{
	GENERATED_BODY()

public:
	void SetRaid(ARaidGameMode* Raid);

	/** Abre la mochila sola (nullptr) o junto a un contenedor. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void Open(ALootContainer* NewContainer);

	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void Close();

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	bool IsOpen() const { return bOpen; }

	UGridView* GetContainerGrid() const { return ContainerGrid; }
	UGridView* GetBackpackGrid() const { return BackpackGrid; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual void BuildLayout(UCanvasPanel* Root) override;
	virtual void OnItemClicked(UGridView* From, ULootItem* Item) override;
	virtual void OnItemRightClicked(UGridView* From, ULootItem* Item) override;
	virtual void OnItemDroppedOutside(UGridView* From, ULootItem* Item) override;
	virtual bool IsRotateKey(const FKey& Key) const override;

private:
	UFUNCTION()
	void OnRaidEnded(ERaidResult Result);

	void Hide();
	void UpdateTexts();

	void ThrowAway(UGridView* From, ULootItem* Item);

	UPROPERTY(Transient)
	TObjectPtr<ASurvivor> Survivor;

	UPROPERTY(Transient)
	TObjectPtr<ALootContainer> Container;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ContainerBox;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ContainerTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BackpackTitle;

	UPROPERTY(Transient)
	TObjectPtr<UGridView> ContainerGrid;

	UPROPERTY(Transient)
	TObjectPtr<UGridView> BackpackGrid;

	bool bOpen = false;
};
