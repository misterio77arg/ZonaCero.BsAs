#include "UI/InventoryScreen.h"
#include "Audio/GameSounds.h"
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
	constexpr float ColumnGap = 90.f;
}

void UInventoryScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::Collapsed);
}

void UInventoryScreen::BuildLayout(UCanvasPanel* Root)
{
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
	Grids = { ContainerGrid, BackpackGrid };

	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>();
	Columns->AddChildToHorizontalBox(ContainerBox)->SetPadding(FMargin(0.f, 0.f, ColumnGap, 0.f));
	Columns->AddChildToHorizontalBox(MakeColumn(BackpackTitle, BackpackGrid));
	UCanvasPanelSlot* ColumnsSlot = Root->AddChildToCanvas(Columns);
	ColumnsSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	ColumnsSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	ColumnsSlot->SetAutoSize(true);

	UTextBlock* Hint = MakeText(14, INVTEXT("Clic: pasar al otro lado     Arrastrar: acomodar     R al arrastrar: girar     Clic derecho o arrastrar afuera: tirar     F o Tab: cerrar"));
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
	if (Container)
	{
		Container->PlayOpenSound();
	}
	else
	{
		UGameSounds::Play(this, UGameSounds::Get()->MoveItem, 0.4f);
	}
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

FReply UInventoryScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	const FKey Key = Event.GetKey();
	if (!Event.IsRepeat() && (Key == EKeys::Escape || Survivor->GetKeysFor(Survivor->InteractAction).Contains(Key)
		|| Survivor->GetKeysFor(Survivor->InventoryAction).Contains(Key)))
	{
		Close();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

bool UInventoryScreen::IsRotateKey(const FKey& Key) const
{
	return Survivor->GetKeysFor(Survivor->ReloadAction).Contains(Key);
}

void UInventoryScreen::OnItemClicked(UGridView* From, ULootItem* Item)
{
	if (Container && Container->IsSearched())
	{
		if (From->GetInventory()->Transfer(Item, (From == BackpackGrid ? ContainerGrid : BackpackGrid)->GetInventory()))
		{
			UGameSounds::Play(this, UGameSounds::Get()->MoveItem, 0.5f);
		}
	}
}

void UInventoryScreen::OnItemRightClicked(UGridView* From, ULootItem* Item)
{
	ThrowAway(From, Item);
}

void UInventoryScreen::OnItemDroppedOutside(UGridView* From, ULootItem* Item)
{
	ThrowAway(From, Item);
}

void UInventoryScreen::ThrowAway(UGridView* From, ULootItem* Item)
{
	if (From->GetInventory()->Contains(Item)) // Una recarga pudo gastarlo mientras se arrastraba.
	{
		From->GetInventory()->Remove(Item);
		AGroundItem::Drop(Item, Survivor);
	}
}
