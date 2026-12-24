#include "UI/GridScreen.h"
#include "Audio/GameSounds.h"
#include "Loot/GridInventory.h"
#include "Loot/LootItem.h"
#include "UI/GridView.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	/** Cuánto hay que mover el mouse para que sea un arrastre y no un clic. */
	constexpr float DragThreshold = 8.f;
}

void UGridScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;
	BuildLayout(Root);
}

UTextBlock* UGridScreen::MakeText(int32 Size, const FText& Content)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = Size;
	Text->SetFont(Font);
	Text->SetText(Content);
	return Text;
}

UVerticalBox* UGridScreen::MakeColumn(UTextBlock* Title, UGridView* Grid)
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
	Column->AddChildToVerticalBox(Grid)->SetHorizontalAlignment(HAlign_Left);
	return Column;
}

bool UGridScreen::IsRotateKey(const FKey& Key) const
{
	return Key == EKeys::R;
}

// --- Mouse y teclado ---

UGridView* UGridScreen::GridAt(const FVector2D& ScreenPoint) const
{
	for (UGridView* Grid : Grids)
	{
		if (Grid->HasPoint(ScreenPoint))
		{
			return Grid;
		}
	}
	return nullptr;
}

FReply UGridScreen::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Mouse = Event.GetScreenSpacePosition();
	UGridView* Grid = GridAt(Mouse);
	ULootItem* Item = Grid ? Grid->GetInventory()->ItemAt(Grid->CellAt(Mouse)) : nullptr;
	if (Item && !Grabbed)
	{
		if (Event.GetEffectingButton() == EKeys::RightMouseButton)
		{
			OnItemRightClicked(Grid, Item);
		}
		else if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			Grabbed = Item;
			GrabbedFrom = Grid;
			GrabPoint = Mouse;
			bDragRotated = Item->bRotated;
			// Capturar el mouse hace que el soltar llegue aunque sea fuera de la ventana.
			// El foco vuelve a la pantalla por si lo tenía un botón: hace falta para girar con la tecla.
			const TSharedRef<SWidget> Widget = TakeWidget();
			return FReply::Handled().CaptureMouse(Widget).SetUserFocus(Widget);
		}
	}
	return FReply::Handled();
}

/** Dos clics rápidos son dos clics: Slate manda el segundo por acá. */
FReply UGridScreen::NativeOnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return NativeOnMouseButtonDown(Geometry, Event);
}

FReply UGridScreen::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Mouse = Event.GetScreenSpacePosition();
	if (Grabbed && !bDragging && FVector2D::Distance(Geometry.AbsoluteToLocal(Mouse), Geometry.AbsoluteToLocal(GrabPoint)) > DragThreshold)
	{
		StartDrag();
	}
	UpdateDragVisual();
	return FReply::Handled();
}

FReply UGridScreen::NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Grabbed)
	{
		return FReply::Handled();
	}
	Mouse = Event.GetScreenSpacePosition();
	DropGrabbed();
	return FReply::Handled().ReleaseMouseCapture();
}

void UGridScreen::NativeOnMouseCaptureLost(const FCaptureLostEvent& Event)
{
	Super::NativeOnMouseCaptureLost(Event);
	CancelDrag();
}

FReply UGridScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Event.IsRepeat() && bDragging && IsRotateKey(Event.GetKey()))
	{
		bDragRotated = !bDragRotated;
		UpdateDragVisual();
	}
	return FReply::Handled();
}

// --- Arrastrar ---

void UGridScreen::StartDrag()
{
	bDragging = true;
	GrabbedFrom->SetDragged(Grabbed);
	DragVisual = UGridView::MakeItemWidget(WidgetTree, Grabbed);
	DragVisual->SetRenderOpacity(0.85f);
	Cast<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(DragVisual);
}

/** El objeto queda centrado en el mouse. */
void UGridScreen::UpdateDragVisual()
{
	if (DragVisual)
	{
		const FVector2D Size = FVector2D(Grabbed->GetSize(bDragRotated)) * UGridView::CellSize;
		UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(DragVisual->Slot);
		CanvasSlot->SetSize(Size - 6.f);
		CanvasSlot->SetPosition(FVector2D(GetCachedGeometry().AbsoluteToLocal(Mouse)) - Size / 2.f + 3.f);
	}
}

void UGridScreen::DropGrabbed()
{
	ULootItem* Item = Grabbed;
	UGridView* From = GrabbedFrom;
	const bool bWasDragging = bDragging;
	CancelDrag();

	if (bWasDragging)
	{
		if (UGridView* Target = GridAt(Mouse))
		{
			// La casilla de destino es la que queda bajo la esquina del objeto.
			const FVector2D Corner = FVector2D(Item->GetSize(bDragRotated) - FIntPoint(1, 1)) * UGridView::CellSize / 2.f;
			const FGeometry& Geometry = Target->GetCachedGeometry();
			const FVector2D Local = FVector2D(Geometry.AbsoluteToLocal(Mouse)) - Corner;
			if (From->GetInventory()->Move(Item, Target->GetInventory(), Target->CellAt(FVector2D(Geometry.LocalToAbsolute(Local))), bDragRotated))
			{
				UGameSounds::Play(this, UGameSounds::Get()->MoveItem, 0.5f);
			}
		}
		else
		{
			OnItemDroppedOutside(From, Item);
		}
	}
	else
	{
		OnItemClicked(From, Item);
	}
}

void UGridScreen::CancelDrag()
{
	if (GrabbedFrom)
	{
		GrabbedFrom->SetDragged(nullptr);
	}
	if (DragVisual)
	{
		DragVisual->RemoveFromParent();
	}
	DragVisual = nullptr;
	Grabbed = nullptr;
	GrabbedFrom = nullptr;
	bDragging = false;
}
