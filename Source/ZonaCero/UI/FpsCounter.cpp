#include "UI/FpsCounter.h"
#include "UI/GameOptions.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr int32 FpsLayer = 100; // Por encima de los menús.
	constexpr double RefreshSeconds = 0.5;
}

UFpsCounter* UFpsCounter::Show(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	if (!Player || !Player->IsLocalController())
	{
		return nullptr;
	}
	UFpsCounter* Counter = CreateWidget<UFpsCounter>(Player, StaticClass());
	Counter->AddToViewport(FpsLayer);
	return Counter;
}

void UFpsCounter::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetVisibility(ESlateVisibility::HitTestInvisible); // No tapa los botones que tenga abajo.
	UCanvasPanel* Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;
	Label = WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), TEXT("Label"));
	FSlateFontInfo Font = Label->GetFont();
	Font.Size = 14;
	Font.OutlineSettings = FFontOutlineSettings(2, FLinearColor(0.f, 0.f, 0.f, 0.7f));
	Label->SetFont(Font);
	Label->SetJustification(ETextJustify::Right);
	Label->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* CanvasSlot = Root->AddChildToCanvas(Label);
	CanvasSlot->SetAnchors(FAnchors(1.f, 0.f));
	CanvasSlot->SetAlignment(FVector2D(1.f, 0.f));
	CanvasSlot->SetOffsets(FMargin(-12.f, 6.f, 200.f, 30.f));
}

void UFpsCounter::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	// Se esconde el texto y no el contador: uno escondido no recibe más Tick y no se enteraría de que lo prendieron.
	if (!UGameOptions::Get()->IsFpsShown())
	{
		Label->SetVisibility(ESlateVisibility::Collapsed);
		Since = 0.0;
		return;
	}
	const double Now = FPlatformTime::Seconds(); // El reloj de verdad: el del juego se frena en la pausa.
	if (Since == 0.0)
	{
		Since = Now;
		Frames = 0;
		return;
	}
	++Frames;
	if (Now - Since >= RefreshSeconds)
	{
		Label->SetText(FText::FromString(FString::Printf(TEXT("%d FPS"), FMath::RoundToInt32(Frames / (Now - Since)))));
		Label->SetVisibility(ESlateVisibility::HitTestInvisible);
		Since = Now;
		Frames = 0;
	}
}
