#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GridScreen.generated.h"

class UBorder;
class UCanvasPanel;
class UGridView;
class ULootItem;
class UTextBlock;
class UVerticalBox;

/**
 * Base de las pantallas con grillas de objetos: maneja los clics, arrastrar y girar.
 * Las hijas arman el diseño, anotan sus grillas en Grids y deciden qué hace cada clic.
 */
UCLASS(Abstract)
class ZONACERO_API UGridScreen : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& Event) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	/** Arma los elementos adentro de Root. Se llama una sola vez. */
	virtual void BuildLayout(UCanvasPanel* Root) {}

	virtual void OnItemClicked(UGridView* From, ULootItem* Item) {}
	virtual void OnItemRightClicked(UGridView* From, ULootItem* Item) {}

	/** Lo soltaron fuera de toda grilla. */
	virtual void OnItemDroppedOutside(UGridView* From, ULootItem* Item) {}

	/** Tecla que gira lo que se arrastra. */
	virtual bool IsRotateKey(const FKey& Key) const;

	void CancelDrag();

	UTextBlock* MakeText(int32 Size, const FText& Content = FText::GetEmpty());

	/** Una grilla con su título arriba. */
	UVerticalBox* MakeColumn(UTextBlock* Title, UGridView* Grid);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UGridView>> Grids;

private:
	/** Grilla que hay en ese punto de la pantalla, o nada. */
	UGridView* GridAt(const FVector2D& ScreenPoint) const;

	void StartDrag();
	void UpdateDragVisual();
	void DropGrabbed();

	/** Objeto que sigue al mouse. */
	UPROPERTY(Transient)
	TObjectPtr<UBorder> DragVisual;

	/** Objeto sobre el que se apretó el clic, todavía sin soltar. */
	UPROPERTY(Transient)
	TObjectPtr<ULootItem> Grabbed;

	UPROPERTY(Transient)
	TObjectPtr<UGridView> GrabbedFrom;

	FVector2D GrabPoint = FVector2D::ZeroVector;
	FVector2D Mouse = FVector2D::ZeroVector;
	bool bDragging = false;
	bool bDragRotated = false;
};
