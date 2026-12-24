#include "UI/RaidHud.h"
#include "Audio/GameSounds.h"
#include "Loot/GridInventory.h"
#include "Loot/GroundItem.h"
#include "Loot/LootContainer.h"
#include "Loot/LootItem.h"
#include "Player/InteractorComponent.h"
#include "Player/Survivor.h"
#include "Raid/ExtractionZone.h"
#include "Raid/RaidGameMode.h"
#include "Weapons/FirearmComponent.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"

namespace
{
	constexpr float LowTimeSeconds = 60.f;
	/** Evita que un clic de último momento cierre la pantalla final. */
	constexpr float RestartDelay = 0.8f;
	constexpr float FlashStart = 0.45f;
	constexpr float FlashSeconds = 0.5f;

	const FLinearColor Green(0.26f, 0.79f, 0.26f);
	const FLinearColor Red(1.f, 0.1f, 0.07f);

	FText FormatTime(float Seconds)
	{
		const int32 Total = FMath::CeilToInt(Seconds);
		return FText::FromString(FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60));
	}

	void SetTextIfAny(UTextBlock* Block, const FText& Text)
	{
		if (Block)
		{
			Block->SetText(Text);
		}
	}

	void Show(UWidget* Widget, bool bVisible)
	{
		if (Widget)
		{
			Widget->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

void URaidHud::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (WidgetTree && !WidgetTree->RootWidget)
	{
		BuildDefaultLayout();
	}
	Show(EndScreen, false);
	if (RestartButton)
	{
		RestartButton->OnClicked.AddDynamic(this, &URaidHud::OnRestartClicked);
		UGameSounds::DressButton(RestartButton);
	}
}

void URaidHud::BuildDefaultLayout()
{
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;

	auto Place = [Root](UWidget* Widget, const FAnchors& Anchors, const FVector2D& Alignment, const FMargin& Offsets, bool bAutoSize)
	{
		UCanvasPanelSlot* CanvasSlot = Root->AddChildToCanvas(Widget);
		CanvasSlot->SetAnchors(Anchors);
		CanvasSlot->SetAlignment(Alignment);
		CanvasSlot->SetOffsets(Offsets);
		CanvasSlot->SetAutoSize(bAutoSize);
	};
	auto MakeText = [this](const TCHAR* Name, int32 Size, ETextJustify::Type Justify)
	{
		UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
		FSlateFontInfo Font = Text->GetFont();
		Font.Size = Size;
		Font.OutlineSettings = FFontOutlineSettings(2, FLinearColor(0.f, 0.f, 0.f, 0.7f));
		Text->SetFont(Font);
		Text->SetJustification(Justify);
		return Text;
	};
	auto MakeBar = [this](const TCHAR* Name, const FLinearColor& Color)
	{
		UProgressBar* Bar = WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), Name);
		Bar->SetFillColorAndOpacity(Color);
		return Bar;
	};
	auto MakePanel = [this](const TCHAR* Name, const FLinearColor& Color)
	{
		UBorder* Panel = WidgetTree->ConstructWidget<UBorder>(UBorder::StaticClass(), Name);
		Panel->SetBrushColor(Color);
		return Panel;
	};

	const FAnchors Fill(0.f, 0.f, 1.f, 1.f);
	DamageFlash = MakePanel(TEXT("DamageFlash"), FLinearColor(0.3f, 0.f, 0.f, 0.f));
	Place(DamageFlash, Fill, FVector2D::ZeroVector, FMargin(0.f), false);

	Clock = MakeText(TEXT("Clock"), 28, ETextJustify::Center);
	Place(Clock, FAnchors(0.5f, 0.f), FVector2D(0.5f, 0.f), FMargin(0.f, 20.f, 0.f, 0.f), true);

	Objective = MakeText(TEXT("Objective"), 16, ETextJustify::Left);
	Place(Objective, FAnchors(0.f, 0.f), FVector2D::ZeroVector, FMargin(28.f, 24.f, 0.f, 0.f), true);

	Extraction = MakeText(TEXT("Extraction"), 24, ETextJustify::Center);
	Extraction->SetColorAndOpacity(FSlateColor(Green));
	Place(Extraction, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.f), FMargin(0.f, 120.f, 0.f, 0.f), true);

	Prompt = MakeText(TEXT("Prompt"), 18, ETextJustify::Center);
	Place(Prompt, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.f), FMargin(0.f, 50.f, 0.f, 0.f), true);

	Ammo = MakeText(TEXT("Ammo"), 24, ETextJustify::Right);
	Place(Ammo, FAnchors(1.f, 1.f), FVector2D(1.f, 1.f), FMargin(-28.f, -20.f, 0.f, 0.f), true);

	HealthBar = MakeBar(TEXT("HealthBar"), FLinearColor(0.75f, 0.09f, 0.07f));
	Place(HealthBar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FMargin(28.f, -26.f, 280.f, 20.f), false);

	StaminaBar = MakeBar(TEXT("StaminaBar"), FLinearColor(0.5f, 0.78f, 1.f));
	Place(StaminaBar, FAnchors(0.f, 1.f), FVector2D(0.f, 1.f), FMargin(28.f, -12.f, 280.f, 8.f), false);

	Crosshair = MakePanel(TEXT("Crosshair"), FLinearColor(1.f, 1.f, 1.f, 0.6f));
	Place(Crosshair, FAnchors(0.5f, 0.5f), FVector2D(0.5f, 0.5f), FMargin(0.f, 0.f, 4.f, 4.f), false);

	EndScreen = MakePanel(TEXT("EndScreen"), FLinearColor(0.003f, 0.003f, 0.004f, 0.88f));
	EndScreen->SetHorizontalAlignment(HAlign_Center);
	EndScreen->SetVerticalAlignment(VAlign_Center);
	Place(EndScreen, Fill, FVector2D::ZeroVector, FMargin(0.f), false);

	UVerticalBox* Box = WidgetTree->ConstructWidget<UVerticalBox>();
	EndScreen->SetContent(Box);
	auto AddRow = [Box](UWidget* Widget)
	{
		UVerticalBoxSlot* Row = Box->AddChildToVerticalBox(Widget);
		Row->SetHorizontalAlignment(HAlign_Center);
		Row->SetPadding(FMargin(0.f, 12.f));
	};
	EndTitle = MakeText(TEXT("EndTitle"), 56, ETextJustify::Center);
	AddRow(EndTitle);
	EndDetail = MakeText(TEXT("EndDetail"), 20, ETextJustify::Center);
	AddRow(EndDetail);

	RestartButton = WidgetTree->ConstructWidget<UButton>(UButton::StaticClass(), TEXT("RestartButton"));
	RestartLabel = MakeText(TEXT("RestartLabel"), 20, ETextJustify::Center);
	RestartButton->SetContent(RestartLabel);
	AddRow(RestartButton);
}

void URaidHud::SetRaid(ARaidGameMode* NewRaid)
{
	Raid = NewRaid;
	Raid->OnRaidEnded.AddDynamic(this, &URaidHud::OnRaidEnded);
	SetTextIfAny(RestartLabel, Raid->CameFromShelter() ? INVTEXT("  Volver al refugio  ") : INVTEXT("  Jugar de nuevo  "));
	Raid->GetSurvivor()->OnDamaged.AddDynamic(this, &URaidHud::OnDamaged);

	TArray<FString> Names;
	for (const AExtractionZone* Zone : Raid->GetZones())
	{
		Names.Add(Zone->DisplayName.ToString());
	}
	SetTextIfAny(Objective, FText::FromString(
		(Names.Num() == 1 ? TEXT("Salida: ") : TEXT("Salidas:\n")) + FString::Join(Names, TEXT("\n"))));
}

void URaidHud::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);

	if (DamageFlash && FlashOpacity > 0.f)
	{
		FlashOpacity = FMath::Max(FlashOpacity - DeltaTime * FlashStart / FlashSeconds, 0.f);
		DamageFlash->SetBrushColor(FLinearColor(0.3f, 0.f, 0.f, FlashOpacity));
	}

	const ASurvivor* Survivor = Raid ? Raid->GetSurvivor() : nullptr;
	if (!Survivor)
	{
		return;
	}
	SetTextIfAny(Clock, FormatTime(Raid->TimeLeft));
	if (Clock)
	{
		Clock->SetColorAndOpacity(FSlateColor(Raid->TimeLeft <= LowTimeSeconds ? Red : FLinearColor::White));
	}
	if (HealthBar)
	{
		HealthBar->SetPercent(Survivor->Health / Survivor->MaxHealth);
	}
	if (StaminaBar)
	{
		StaminaBar->SetPercent(Survivor->Stamina / Survivor->MaxStamina);
	}

	FText AmmoText;
	const UFirearmComponent* Gun = Survivor->GetFirearm();
	if (Survivor->GetEquipped() == Gun)
	{
		AmmoText = Gun->IsReloading() ? INVTEXT("Recargando...")
			: FText::FromString(FString::Printf(TEXT("%d / %d"), Gun->GetLoaded(), Gun->GetReserve()));
	}
	SetTextIfAny(Ammo, AmmoText);
	SetTextIfAny(Prompt, GetPromptText());

	FText ExtractionText;
	if (Raid->Result == ERaidResult::InProgress)
	{
		for (const AExtractionZone* Zone : Raid->GetZones())
		{
			if (Zone->IsPlayerInside())
			{
				ExtractionText = FText::FromString(FString::Printf(TEXT("%s\nSaliendo en %.1f"), *Zone->DisplayName.ToString(), Zone->GetTimeLeft()));
			}
		}
	}
	SetTextIfAny(Extraction, ExtractionText);
}

FText URaidHud::GetPromptText() const
{
	const ASurvivor* Survivor = Raid->GetSurvivor();
	if (Survivor->IsInputLocked() || Raid->Result != ERaidResult::InProgress)
	{
		return FText::GetEmpty();
	}
	const TArray<FKey> Keys = Survivor->GetKeysFor(Survivor->InteractAction);
	const FText KeyName = Keys.IsEmpty() ? INVTEXT("?") : Keys[0].GetDisplayName();
	if (const AGroundItem* Ground = Survivor->GetInteractor()->GetGroundItem())
	{
		const FText Label = Ground->GetItem()->GetLabel();
		return Survivor->GetBackpack()->HasRoomFor(Ground->GetItem())
			? FText::Format(INVTEXT("[{0}] Agarrar {1}"), KeyName, Label)
			: FText::Format(INVTEXT("{0} (no entra en la mochila)"), Label);
	}
	if (const ALootContainer* Container = Survivor->GetInteractor()->GetContainer())
	{
		return Container->IsSearched() && Container->GetInventory()->GetItems().IsEmpty()
			? FText::Format(INVTEXT("{0} (vacío)"), Container->DisplayName)
			: FText::Format(INVTEXT("[{0}] Revisar {1}"), KeyName, Container->DisplayName.ToLower());
	}
	return FText::GetEmpty();
}

FString URaidHud::GetLootText(bool bKept) const
{
	const UGridInventory* Backpack = Raid->GetSurvivor()->GetBackpack();
	const int32 Amount = Backpack->GetItems().Num();
	if (Amount == 0)
	{
		return TEXT("Tenías la mochila vacía.");
	}
	return FString::Printf(TEXT("%s %d %s por %s."), bKept ? TEXT("Te llevaste") : TEXT("Perdiste"),
		Amount, Amount == 1 ? TEXT("objeto") : TEXT("objetos"), *FormatMoney(Backpack->GetTotalValue()));
}

void URaidHud::OnDamaged()
{
	FlashOpacity = FlashStart;
}

void URaidHud::OnRaidEnded(ERaidResult Result)
{
	FText Title = INVTEXT("NO SALISTE A TIEMPO");
	FText Detail = INVTEXT("Sonó la sirena y la zona quedó cerrada.");
	if (Result == ERaidResult::Extracted)
	{
		Title = INVTEXT("EXTRAJISTE");
		Detail = FText::Format(INVTEXT("Saliste con {0} en el reloj."), FormatTime(Raid->TimeLeft));
	}
	else if (Result == ERaidResult::Died)
	{
		Title = INVTEXT("MORISTE");
		Detail = INVTEXT("La horda te alcanzó.");
	}
	SetTextIfAny(EndTitle, Title);
	SetTextIfAny(EndDetail, FText::FromString(Detail.ToString() + TEXT("\n") + GetLootText(Result == ERaidResult::Extracted)));
	if (EndTitle)
	{
		EndTitle->SetColorAndOpacity(FSlateColor(Result == ERaidResult::Extracted ? Green : Red));
	}
	Show(Objective, false);
	Show(Crosshair, false);
	Show(Ammo, false);
	Show(Prompt, false);
	if (EndScreen)
	{
		EndScreen->SetVisibility(ESlateVisibility::Visible);
	}
	if (RestartButton)
	{
		RestartButton->SetIsEnabled(false);
		FTimerHandle Timer;
		GetWorld()->GetTimerManager().SetTimer(Timer, this, &URaidHud::EnableRestart, RestartDelay, false);
	}
	if (APlayerController* PlayerController = GetOwningPlayer())
	{
		PlayerController->SetInputMode(FInputModeUIOnly());
		PlayerController->SetShowMouseCursor(true);
	}
}

void URaidHud::EnableRestart()
{
	RestartButton->SetIsEnabled(true);
	RestartButton->SetKeyboardFocus();
}

void URaidHud::OnRestartClicked()
{
	if (Raid)
	{
		Raid->LeaveRaid();
	}
}
