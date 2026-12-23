#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "InventoryScreen.generated.h"

class ALootContainer;
class ARaidGameMode;
class ASurvivor;
class UBorder;
class UGridView;
class ULootItem;
class UTextBlock;
class UVerticalBox;
enum class ERaidResult : uint8;

/**
 * Pantalla de mochila y contenedor. El juego sigue corriendo mientras está abierta.
 * Clic: pasar al otro lado. Arrastrar: acomodar. Tecla de recargar mientras se arrastra: girar.
 * Clic derecho o arrastrar afuera: tirar al piso.
 */
UCLASS()
class ZONACERO_API UInventoryScreen : public UUserWidget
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
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& Event) override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UFUNCTION()
	void OnRaidEnded(ERaidResult Result);

	void BuildLayout();
	void Hide();
	void UpdateTexts();

	/** Grilla que hay en ese punto de la pantalla, o nada. */
	UGridView* GridAt(const FVector2D& ScreenPoint) const;

	void DropGrabbed();
	void ThrowAway(UGridView* From, ULootItem* Item);
	void CancelDrag();
	void StartDrag();
	void UpdateDragVisual();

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
	bool bOpen = false;
};
