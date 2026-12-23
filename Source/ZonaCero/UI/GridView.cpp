#include "UI/GridView.h"
#include "Loot/GridInventory.h"
#include "Loot/ItemData.h"
#include "Loot/LootItem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"

namespace
{
	const FLinearColor LineColor(0.05f, 0.05f, 0.055f, 0.95f);
	const FLinearColor CellColor(0.006f, 0.006f, 0.007f, 0.95f);
	const FLinearColor PriceColor(1.f, 0.79f, 0.21f);

	void Place(UCanvasPanel* Canvas, UWidget* Widget, const FVector2D& Position, const FVector2D& Size)
	{
		UCanvasPanelSlot* CanvasSlot = Canvas->AddChildToCanvas(Widget);
		CanvasSlot->SetPosition(Position);
		CanvasSlot->SetSize(Size);
	}
}

void UGridView::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	Frame = WidgetTree->ConstructWidget<USizeBox>();
	Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	Frame->SetContent(Canvas);
	WidgetTree->RootWidget = Frame;
}

void UGridView::NativeDestruct()
{
	ShowInventory(nullptr);
	Super::NativeDestruct();
}

UBorder* UGridView::MakeItemWidget(UWidgetTree* Tree, const ULootItem* Item)
{
	UBorder* Box = Tree->ConstructWidget<UBorder>();
	Box->SetBrushColor(Item->Data->Color);
	Box->SetPadding(FMargin(5.f, 3.f));
	Box->SetHorizontalAlignment(HAlign_Fill);
	Box->SetVerticalAlignment(VAlign_Fill);
	UOverlay* Content = Tree->ConstructWidget<UOverlay>();
	Box->SetContent(Content);

	auto AddText = [Tree, Content](const FText& String, const FLinearColor& Color, EVerticalAlignment Alignment)
	{
		UTextBlock* Text = Tree->ConstructWidget<UTextBlock>();
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = 10;
		Text->SetFont(Font);
		Text->SetText(String);
		Text->SetColorAndOpacity(FSlateColor(Color));
		UOverlaySlot* TextSlot = Content->AddChildToOverlay(Text);
		TextSlot->SetHorizontalAlignment(HAlign_Fill);
		TextSlot->SetVerticalAlignment(Alignment);
		return Text;
	};
	AddText(Item->GetLabel(), FLinearColor::White, VAlign_Top)->SetAutoWrapText(true);
	AddText(FText::FromString(FormatMoney(Item->GetValue())), PriceColor, VAlign_Bottom);
	return Box;
}

void UGridView::ShowInventory(UGridInventory* NewInventory)
{
	if (Inventory)
	{
		Inventory->OnChanged.RemoveDynamic(this, &UGridView::Redraw);
	}
	Inventory = NewInventory;
	if (Inventory)
	{
		Inventory->OnChanged.AddDynamic(this, &UGridView::Redraw);
	}
	Redraw();
}

void UGridView::SetDragged(const ULootItem* Item)
{
	if (Dragged.Get() != Item)
	{
		Dragged = Item;
		Redraw();
	}
}

void UGridView::Redraw()
{
	Canvas->ClearChildren();
	const FIntPoint Cells = Inventory ? Inventory->GetSize() : FIntPoint::ZeroValue;
	const FVector2D Total = FVector2D(Cells) * CellSize;
	Frame->SetWidthOverride(Total.X);
	Frame->SetHeightOverride(Total.Y);
	if (!Inventory)
	{
		return;
	}

	UBorder* Lines = WidgetTree->ConstructWidget<UBorder>();
	Lines->SetBrushColor(LineColor);
	Place(Canvas, Lines, FVector2D::ZeroVector, Total);
	for (int32 Y = 0; Y < Cells.Y; ++Y)
	{
		for (int32 X = 0; X < Cells.X; ++X)
		{
			UBorder* Cell = WidgetTree->ConstructWidget<UBorder>();
			Cell->SetBrushColor(CellColor);
			Place(Canvas, Cell, FVector2D(X, Y) * CellSize + 1.f, FVector2D(CellSize - 2.f));
		}
	}
	for (const ULootItem* Item : Inventory->GetItems())
	{
		UBorder* Box = MakeItemWidget(WidgetTree, Item);
		Box->SetRenderOpacity(Item == Dragged.Get() ? 0.3f : 1.f);
		Place(Canvas, Box, FVector2D(Item->Cell) * CellSize + 3.f, FVector2D(Item->GetSize()) * CellSize - 6.f);
	}
}

FIntPoint UGridView::CellAt(const FVector2D& ScreenPoint) const
{
	const FVector2D Local = FVector2D(GetCachedGeometry().AbsoluteToLocal(ScreenPoint)) / CellSize;
	return FIntPoint(FMath::FloorToInt32(Local.X), FMath::FloorToInt32(Local.Y));
}

FVector2D UGridView::PointAt(const FVector2D& Cell) const
{
	return FVector2D(GetCachedGeometry().LocalToAbsolute(Cell * CellSize));
}

bool UGridView::HasPoint(const FVector2D& ScreenPoint) const
{
	if (!Inventory || !IsVisible())
	{
		return false;
	}
	const FIntPoint Cell = CellAt(ScreenPoint);
	return Cell.X >= 0 && Cell.Y >= 0 && Cell.X < Inventory->GetSize().X && Cell.Y < Inventory->GetSize().Y;
}
