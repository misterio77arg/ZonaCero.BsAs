#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GridView.generated.h"

class UBorder;
class UCanvasPanel;
class UGridInventory;
class ULootItem;
class USizeBox;
class UWidgetTree;

/** Dibuja una UGridInventory. No maneja el mouse: de eso se encarga UInventoryScreen. */
UCLASS()
class ZONACERO_API UGridView : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Lado de una casilla, en píxeles de la interfaz. */
	static constexpr float CellSize = 72.f;

	/** Recuadro de un objeto, con su nombre y precio. */
	static UBorder* MakeItemWidget(UWidgetTree* Tree, const ULootItem* Item);

	void ShowInventory(UGridInventory* NewInventory);
	UGridInventory* GetInventory() const { return Inventory; }

	/** Se dibuja apagado mientras se arrastra. */
	void SetDragged(const ULootItem* Item);

	/** Casilla que hay en ese punto de la pantalla; puede caer afuera de la grilla. */
	FIntPoint CellAt(const FVector2D& ScreenPoint) const;

	/** Punto de la pantalla donde está esa casilla; admite fracciones. */
	FVector2D PointAt(const FVector2D& Cell) const;

	/** Si el punto cae sobre la grilla y la grilla se está mostrando. */
	bool HasPoint(const FVector2D& ScreenPoint) const;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

private:
	UFUNCTION()
	void Redraw();

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> Frame;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Canvas;

	UPROPERTY(Transient)
	TObjectPtr<UGridInventory> Inventory;

	TWeakObjectPtr<const ULootItem> Dragged;
};
