#include "UI/InventoryScreen.h"
#include "Loot/GridInventory.h"
#include "Loot/GroundItem.h"
#include "Loot/LootContainer.h"
#include "Loot/LootItem.h"
#include "Player/Survivor.h"
#include "Raid/RaidGameMode.h"
#include "UI/GridView.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	/** Cuánto hay que mover el mouse para que sea un arrastre y no un clic. */
	constexpr float DragThreshold = 8.f;
	constexpr float ColumnGap = 90.f;
}

void UInventoryScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	BuildLayout();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UInventoryScreen::BuildLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;

	auto MakeText = [this](int32 Size)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = Size;
		Text->SetFont(Font);
		return Text;
	};
	auto MakeColumn = [this](UTextBlock* Title, UGridView* Grid)
	{
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		Column->AddChildToVerticalBox(Title)->SetPadding(FMargin(0.f, 0.f, 0.f, 12.f));
		Column->AddChildToVerticalBox(Grid)->SetHorizontalAlignment(HAlign_Left);
		return Column;
	};

	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>();
	Shade->SetBrushColor(FLinearColor(0.f, 0.f, 0.f, 0.6f));
	UCanvasPanelSlot* ShadeSlot = Root->AddChildToCanvas(Shade);
	ShadeSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	ShadeSlot->SetOffsets(FMargin(0.f));

	ContainerTitle = MakeText(18);
	ContainerTitle->SetMinDesiredWidth(300.f);
	ContainerGrid = CreateWidget<UGridView>(this);
	ContainerBox = MakeColumn(ContainerTitle, ContainerGrid);
	BackpackTitle = MakeText(18);
	BackpackGrid = CreateWidget<UGridView>(this);

	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>();
	Columns->AddChildToHorizontalBox(ContainerBox)->SetPadding(FMargin(0.f, 0.f, ColumnGap, 0.f));
	Columns->AddChildToHorizontalBox(MakeColumn(BackpackTitle, BackpackGrid));
	UCanvasPanelSlot* ColumnsSlot = Root->AddChildToCanvas(Columns);
	ColumnsSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	ColumnsSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	ColumnsSlot->SetAutoSize(true);

	UTextBlock* Hint = MakeText(14);
	Hint->SetText(INVTEXT("Clic: pasar al otro lado     Arrastrar: acomodar     R al arrastrar: girar     Clic derecho o arrastrar afuera: tirar     F o Tab: cerrar"));
	UCanvasPanelSlot* HintSlot = Root->AddChildToCanvas(Hint);
	HintSlot->SetAnchors(FAnchors(0.5f, 1.f));
	HintSlot->SetAlignment(FVector2D(0.5f, 1.f));
	HintSlot->SetPosition(FVector2D(0.f, -40.f));
	HintSlot->SetAutoSize(true);
}

void UInventoryScreen::SetRaid(ARaidGameMode* Raid)
{
	Survivor = Raid->GetSurvivor();
	Survivor->OnInventoryRequested.AddDynamic(this, &UInventoryScreen::Open);
	Raid->OnRaidEnded.AddDynamic(this, &UInventoryScreen::OnRaidEnded);
}

void UInventoryScreen::Open(ALootContainer* NewContainer)
{
	APlayerController* PlayerController = GetOwningPlayer();
	if (bOpen || !Survivor || !PlayerController)
	{
		return;
	}
	bOpen = true;
	Container = NewContainer;
	BackpackGrid->ShowInventory(Survivor->GetBackpack());
	ContainerGrid->ShowInventory(Container ? Container->GetInventory() : nullptr);
	ContainerBox->SetVisibility(Container ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	UpdateTexts();
	SetVisibility(ESlateVisibility::Visible);

	Survivor->SetInputLocked(true);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(TakeWidget());
	PlayerController->SetInputMode(Mode);
	PlayerController->SetShowMouseCursor(true);
}

void UInventoryScreen::Close()
{
	if (!bOpen)
	{
		return;
	}
	Hide();
	Survivor->SetInputLocked(false);
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->SetInputMode(FInputModeGameOnly());
		PlayerController->SetShowMouseCursor(false);
	}
}

void UInventoryScreen::Hide()
{
	bOpen = false;
	CancelDrag();
	Container = nullptr;
	SetVisibility(ESlateVisibility::Collapsed);
}

/** El mouse y el foco quedan para la pantalla final, que los pide por su cuenta. */
void UInventoryScreen::OnRaidEnded(ERaidResult Result)
{
	Hide();
}

void UInventoryScreen::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	if (!bOpen)
	{
		return;
	}
	if (Container)
	{
		// Tiempo del juego: el de la interfaz sigue corriendo aunque la partida se frene.
		Container->Search(GetWorld()->GetDeltaSeconds());
	}
	UpdateTexts();
}

void UInventoryScreen::UpdateTexts()
{
	BackpackTitle->SetText(FText::FromString(TEXT("Mochila  ") + FormatMoney(Survivor->GetBackpack()->GetTotalValue())));
	if (Container)
	{
		ContainerTitle->SetText(Container->IsSearched() ? Container->DisplayName : FText::FromString(FString::Printf(
			TEXT("%s: revisando... %.1f"), *Container->DisplayName.ToString(), Container->GetSearchLeft())));
		// Hidden y no Collapsed: guarda el lugar, así la mochila no se corre al terminar de revisar.
		ContainerGrid->SetVisibility(Container->IsSearched() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
	}
}

// --- Mouse y teclado ---

UGridView* UInventoryScreen::GridAt(const FVector2D& ScreenPoint) const
{
	if (Container && ContainerGrid->HasPoint(ScreenPoint))
	{
		return ContainerGrid;
	}
	return BackpackGrid->HasPoint(ScreenPoint) ? BackpackGrid : nullptr;
}

FReply UInventoryScreen::NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Mouse = Event.GetScreenSpacePosition();
	UGridView* Grid = GridAt(Mouse);
	ULootItem* Item = Grid ? Grid->GetInventory()->ItemAt(Grid->CellAt(Mouse)) : nullptr;
	if (Item && !Grabbed)
	{
		if (Event.GetEffectingButton() == EKeys::RightMouseButton)
		{
			ThrowAway(Grid, Item);
		}
		else if (Event.GetEffectingButton() == EKeys::LeftMouseButton)
		{
			Grabbed = Item;
			GrabbedFrom = Grid;
			GrabPoint = Mouse;
			bDragRotated = Item->bRotated;
			// Capturar el mouse hace que el soltar llegue aunque sea fuera de la ventana.
			return FReply::Handled().CaptureMouse(TakeWidget());
		}
	}
	return FReply::Handled();
}

/** Dos clics rápidos son dos clics: Slate manda el segundo por acá. */
FReply UInventoryScreen::NativeOnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return NativeOnMouseButtonDown(Geometry, Event);
}

FReply UInventoryScreen::NativeOnMouseMove(const FGeometry& Geometry, const FPointerEvent& Event)
{
	Mouse = Event.GetScreenSpacePosition();
	if (Grabbed && !bDragging && FVector2D::Distance(Geometry.AbsoluteToLocal(Mouse), Geometry.AbsoluteToLocal(GrabPoint)) > DragThreshold)
	{
		StartDrag();
	}
	UpdateDragVisual();
	return FReply::Handled();
}

FReply UInventoryScreen::NativeOnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (Event.GetEffectingButton() != EKeys::LeftMouseButton || !Grabbed)
	{
		return FReply::Handled();
	}
	Mouse = Event.GetScreenSpacePosition();
	DropGrabbed();
	return FReply::Handled().ReleaseMouseCapture();
}

void UInventoryScreen::NativeOnMouseCaptureLost(const FCaptureLostEvent& Event)
{
	Super::NativeOnMouseCaptureLost(Event);
	CancelDrag();
}

FReply UInventoryScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (!Event.IsRepeat())
	{
		if (Key == EKeys::Escape || Survivor->GetKeysFor(Survivor->InteractAction).Contains(Key)
			|| Survivor->GetKeysFor(Survivor->InventoryAction).Contains(Key))
		{
			Close();
		}
		else if (bDragging && Survivor->GetKeysFor(Survivor->ReloadAction).Contains(Key))
		{
			bDragRotated = !bDragRotated;
			UpdateDragVisual();
		}
	}
	return FReply::Handled();
}

// --- Arrastrar ---

void UInventoryScreen::StartDrag()
{
	bDragging = true;
	GrabbedFrom->SetDragged(Grabbed);
	DragVisual = UGridView::MakeItemWidget(WidgetTree, Grabbed);
	DragVisual->SetRenderOpacity(0.85f);
	Cast<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(DragVisual);
}

/** El objeto queda centrado en el mouse. */
void UInventoryScreen::UpdateDragVisual()
{
	if (DragVisual)
	{
		const FVector2D Size = FVector2D(Grabbed->GetSize(bDragRotated)) * UGridView::CellSize;
		UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(DragVisual->Slot);
		CanvasSlot->SetSize(Size - 6.f);
		CanvasSlot->SetPosition(FVector2D(GetCachedGeometry().AbsoluteToLocal(Mouse)) - Size / 2.f + 3.f);
	}
}

void UInventoryScreen::DropGrabbed()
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
			From->GetInventory()->Move(Item, Target->GetInventory(), Target->CellAt(FVector2D(Geometry.LocalToAbsolute(Local))), bDragRotated);
		}
		else
		{
			ThrowAway(From, Item);
		}
	}
	else if (Container && Container->IsSearched())
	{
		From->GetInventory()->Transfer(Item, (From == BackpackGrid ? ContainerGrid : BackpackGrid)->GetInventory());
	}
}

void UInventoryScreen::ThrowAway(UGridView* From, ULootItem* Item)
{
	if (From->GetInventory()->Contains(Item)) // Una recarga pudo gastarlo mientras se arrastraba.
	{
		From->GetInventory()->Remove(Item);
		AGroundItem::Drop(Item, Survivor);
	}
}

void UInventoryScreen::CancelDrag()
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
