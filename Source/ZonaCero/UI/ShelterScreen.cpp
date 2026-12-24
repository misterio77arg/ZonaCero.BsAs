#include "UI/ShelterScreen.h"
#include "Audio/GameSounds.h"
#include "Loot/GridInventory.h"
#include "Loot/LootItem.h"
#include "Shelter/GameProfile.h"
#include "Shelter/ShelterGameMode.h"
#include "UI/GridView.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"

namespace
{
	constexpr float ColumnGap = 90.f;
	const FLinearColor BackgroundColor(0.033f, 0.027f, 0.022f);
	const FLinearColor MoneyColor(1.f, 0.79f, 0.21f);
	const FLinearColor ButtonColor(0.16f, 0.14f, 0.12f);
	const FLinearColor MainButtonColor(0.1f, 0.3f, 0.12f);

	void SetTitle(UTextBlock* Title, const TCHAR* Name, const UGridInventory* Grid)
	{
		Title->SetText(FText::FromString(FString::Printf(TEXT("%s  %s"), Name, *FormatMoney(Grid->GetTotalValue()))));
	}
}

void UShelterScreen::BuildLayout(UCanvasPanel* Root)
{
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(BackgroundColor);
	UCanvasPanelSlot* BackgroundSlot = Root->AddChildToCanvas(Background);
	BackgroundSlot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
	BackgroundSlot->SetOffsets(FMargin(0.f));

	UVerticalBox* Rows = WidgetTree->ConstructWidget<UVerticalBox>();
	UCanvasPanelSlot* RowsSlot = Root->AddChildToCanvas(Rows);
	RowsSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	RowsSlot->SetAlignment(FVector2D(0.5f, 0.5f));
	RowsSlot->SetAutoSize(true);

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
	Header->AddChildToHorizontalBox(MakeText(34, INVTEXT("Refugio")))->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	MoneyText = MakeText(34);
	MoneyText->SetColorAndOpacity(FSlateColor(MoneyColor));
	Header->AddChildToHorizontalBox(MoneyText);
	Rows->AddChildToVerticalBox(Header)->SetPadding(FMargin(0.f, 0.f, 0.f, 24.f));

	StashTitle = MakeText(18);
	StashGrid = CreateWidget<UGridView>(this);
	BackpackTitle = MakeText(18);
	BackpackGrid = CreateWidget<UGridView>(this);
	Grids = { StashGrid, BackpackGrid };

	UVerticalBox* BackpackColumn = MakeColumn(BackpackTitle, BackpackGrid);
	auto AddButton = [this, BackpackColumn](UTextBlock* Label, const FLinearColor& Color, float Gap)
	{
		UButton* Button = WidgetTree->ConstructWidget<UButton>();
		Button->SetBackgroundColor(Color);
		UGameSounds::DressButton(Button);
		Cast<UButtonSlot>(Button->AddChild(Label))->SetPadding(FMargin(12.f, 7.f));
		BackpackColumn->AddChildToVerticalBox(Button)->SetPadding(FMargin(0.f, Gap, 0.f, 0.f));
		return Button;
	};
	SellAllButton = AddButton(MakeText(14, INVTEXT("Vender todo lo de la mochila")), ButtonColor, 12.f);
	BuyAmmoLabel = MakeText(14);
	BuyAmmoButton = AddButton(BuyAmmoLabel, ButtonColor, 8.f);
	StartRaidButton = AddButton(MakeText(20, INVTEXT("Salir a la raid")), MainButtonColor, 8.f);
	MenuButton = AddButton(MakeText(14, INVTEXT("Menú principal")), ButtonColor, 8.f);
	SellAllButton->OnClicked.AddDynamic(this, &UShelterScreen::OnSellAll);
	BuyAmmoButton->OnClicked.AddDynamic(this, &UShelterScreen::OnBuyAmmo);
	StartRaidButton->OnClicked.AddDynamic(this, &UShelterScreen::OnStartRaid);
	MenuButton->OnClicked.AddDynamic(this, &UShelterScreen::OnMenu);

	UHorizontalBox* Columns = WidgetTree->ConstructWidget<UHorizontalBox>();
	Columns->AddChildToHorizontalBox(MakeColumn(StashTitle, StashGrid))->SetPadding(FMargin(0.f, 0.f, ColumnGap, 0.f));
	Columns->AddChildToHorizontalBox(BackpackColumn);
	Rows->AddChildToVerticalBox(Columns);

	UVerticalBoxSlot* HintSlot = Rows->AddChildToVerticalBox(MakeText(14,
		INVTEXT("Clic: pasar al otro lado     Clic derecho: vender     Arrastrar: acomodar     R al arrastrar: girar")));
	HintSlot->SetHorizontalAlignment(HAlign_Center);
	HintSlot->SetPadding(FMargin(0.f, 24.f, 0.f, 0.f));
}

void UShelterScreen::SetShelter(AShelterGameMode* NewShelter)
{
	Shelter = NewShelter;
	Profile = UGameProfile::Get(Shelter);
	StashGrid->ShowInventory(Profile->GetStash());
	BackpackGrid->ShowInventory(Profile->GetBackpack());
	Profile->GetStash()->OnChanged.AddDynamic(this, &UShelterScreen::OnInventoryChanged);
	Profile->GetBackpack()->OnChanged.AddDynamic(this, &UShelterScreen::OnInventoryChanged);
	BuyAmmoLabel->SetText(FText::FromString(FString::Printf(TEXT("Comprar %d balas  %s"),
		Shelter->AmmoPack, *FormatMoney(Shelter->AmmoPack * Shelter->AmmoPrice))));
	Refresh();
}

void UShelterScreen::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	if (bChanged)
	{
		bChanged = false;
		Profile->SaveGame();
		Refresh();
	}
}

void UShelterScreen::Refresh()
{
	MoneyText->SetText(FText::FromString(FormatMoney(Profile->Money)));
	SetTitle(StashTitle, TEXT("Depósito"), Profile->GetStash());
	SetTitle(BackpackTitle, TEXT("Mochila"), Profile->GetBackpack());
	SellAllButton->SetIsEnabled(!Profile->GetBackpack()->GetItems().IsEmpty());
	BuyAmmoButton->SetIsEnabled(Profile->CanBuy(Shelter->Ammo, Shelter->AmmoPack, Shelter->AmmoPrice));
}

void UShelterScreen::OnInventoryChanged()
{
	bChanged = true;
}

void UShelterScreen::OnItemClicked(UGridView* From, ULootItem* Item)
{
	if (From->GetInventory()->Transfer(Item, (From == StashGrid ? BackpackGrid : StashGrid)->GetInventory()))
	{
		UGameSounds::Play(this, UGameSounds::Get()->MoveItem, 0.5f);
	}
}

void UShelterScreen::OnItemRightClicked(UGridView* From, ULootItem* Item)
{
	Profile->Sell(Item, From->GetInventory());
	UGameSounds::Play(this, UGameSounds::Get()->Money, 0.5f);
}

void UShelterScreen::OnSellAll()
{
	const TArray<TObjectPtr<ULootItem>> Items = Profile->GetBackpack()->GetItems(); // Copia: vender los va sacando.
	for (ULootItem* Item : Items)
	{
		Profile->Sell(Item, Profile->GetBackpack());
	}
	UGameSounds::Play(this, UGameSounds::Get()->Money, 0.5f);
}

void UShelterScreen::OnBuyAmmo()
{
	Profile->Buy(Shelter->Ammo, Shelter->AmmoPack, Shelter->AmmoPrice);
	UGameSounds::Play(this, UGameSounds::Get()->Money, 0.5f);
}

void UShelterScreen::OnStartRaid()
{
	Shelter->ShowMaps();
}

void UShelterScreen::OnMenu()
{
	Shelter->ShowMenu();
}
