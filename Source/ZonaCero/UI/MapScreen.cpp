#include "UI/MapScreen.h"
#include "Shelter/ShelterGameMode.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

namespace
{
	/** Alto con el que se arma la pantalla; después se agranda o achica entera. */
	constexpr float DesignHeight = 1080.f;
	const FLinearColor BackgroundColor(0.033f, 0.027f, 0.022f);
	const FLinearColor EmptyButtonColor(0.1f, 0.3f, 0.12f);
	const FLinearColor LabelColor(0.f, 0.f, 0.f, 0.65f);

	/** El botón es su imagen: algo apagada en reposo, entera con el mouse encima. */
	FButtonStyle MakeStyle(UTexture2D* Image)
	{
		auto Brush = [Image](float Brightness)
		{
			FSlateBrush Result;
			const FLinearColor Base = Image ? FLinearColor::White : EmptyButtonColor;
			Result.SetResourceObject(Image);
			Result.DrawAs = ESlateBrushDrawType::Image;
			Result.TintColor = FSlateColor(FLinearColor(Base.R * Brightness, Base.G * Brightness, Base.B * Brightness));
			return Result;
		};
		FButtonStyle Style;
		Style.SetNormal(Brush(0.7f));
		Style.SetHovered(Brush(1.f));
		Style.SetPressed(Brush(0.5f));
		Style.SetDisabled(Brush(0.2f));
		Style.SetNormalPadding(FMargin(0.f));
		Style.SetPressedPadding(FMargin(0.f));
		return Style;
	}

	void FillParent(UCanvasPanelSlot* Slot)
	{
		Slot->SetAnchors(FAnchors(0.f, 0.f, 1.f, 1.f));
		Slot->SetOffsets(FMargin(0.f));
	}
}

void UMapButton::Setup(AShelterGameMode* NewShelter, int32 NewIndex)
{
	Shelter = NewShelter;
	Index = NewIndex;
	OnClicked.AddDynamic(this, &UMapButton::OnPressedMap);
}

void UMapButton::OnPressedMap()
{
	SetIsEnabled(false); // Un doble clic no lo carga dos veces.
	Shelter->StartRaid(Index);
}

void UMapScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	Root = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Root;
}

void UMapScreen::SetShelter(AShelterGameMode* Shelter)
{
	UBorder* Background = WidgetTree->ConstructWidget<UBorder>();
	Background->SetBrushColor(BackgroundColor);
	FillParent(Root->AddChildToCanvas(Background));

	// La imagen se ve entera, sin deformarse. Los botones van adentro, así quedan siempre en el mismo lugar del dibujo.
	UTexture2D* Picture = Shelter->MapBackground;
	const float Aspect = Picture && Picture->GetSizeY() > 0 ? float(Picture->GetSizeX()) / Picture->GetSizeY() : 16.f / 9.f;
	UScaleBox* Scale = WidgetTree->ConstructWidget<UScaleBox>();
	Scale->SetStretch(EStretch::ScaleToFit);
	FillParent(Root->AddChildToCanvas(Scale));
	USizeBox* Frame = WidgetTree->ConstructWidget<USizeBox>();
	Frame->SetWidthOverride(DesignHeight * Aspect);
	Frame->SetHeightOverride(DesignHeight);
	Scale->AddChild(Frame);
	UCanvasPanel* Board = WidgetTree->ConstructWidget<UCanvasPanel>();
	Frame->AddChild(Board);
	if (Picture)
	{
		UImage* Image = WidgetTree->ConstructWidget<UImage>();
		Image->SetBrushFromTexture(Picture);
		FillParent(Board->AddChildToCanvas(Image));
	}

	for (int32 Index = 0; Index < Shelter->RaidMaps.Num(); ++Index)
	{
		const FRaidMap& Map = Shelter->RaidMaps[Index];
		UMapButton* Button = MakeMapButton(Map);
		Button->Setup(Shelter, Index);
		Button->SetIsEnabled(!Map.Map.IsNull());
		MapButtons.Add(Button);
		UCanvasPanelSlot* ButtonSlot = Board->AddChildToCanvas(Button);
		ButtonSlot->SetAnchors(FAnchors(Map.Position.X, Map.Position.Y));
		ButtonSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		ButtonSlot->SetPosition(FVector2D::ZeroVector);
		ButtonSlot->SetSize(Map.Size);
	}

	BackButton = WidgetTree->ConstructWidget<UButton>();
	BackButton->SetBackgroundColor(FLinearColor(0.16f, 0.14f, 0.12f));
	Cast<UButtonSlot>(BackButton->AddChild(MakeText(16, INVTEXT("Volver al refugio"))))->SetPadding(FMargin(16.f, 8.f));
	BackButton->OnClicked.AddDynamic(this, &UMapScreen::Close);
	UCanvasPanelSlot* BackSlot = Root->AddChildToCanvas(BackButton);
	BackSlot->SetAnchors(FAnchors(0.f, 1.f));
	BackSlot->SetAlignment(FVector2D(0.f, 1.f));
	BackSlot->SetPosition(FVector2D(32.f, -32.f));
	BackSlot->SetAutoSize(true);
}

UMapButton* UMapScreen::MakeMapButton(const FRaidMap& Map)
{
	UMapButton* Button = WidgetTree->ConstructWidget<UMapButton>();
	Button->SetStyle(MakeStyle(Map.Image));
	if (!Map.Title.IsEmpty())
	{
		// Una franja oscura abajo: el texto se lee sobre cualquier imagen.
		UBorder* Strip = WidgetTree->ConstructWidget<UBorder>();
		Strip->SetBrushColor(LabelColor);
		Strip->SetPadding(FMargin(12.f, 8.f));
		Strip->SetHorizontalAlignment(HAlign_Center);
		Strip->AddChild(MakeText(Map.TextSize, Map.Title));
		UButtonSlot* StripSlot = Cast<UButtonSlot>(Button->AddChild(Strip));
		StripSlot->SetPadding(FMargin(0.f));
		StripSlot->SetHorizontalAlignment(HAlign_Fill);
		StripSlot->SetVerticalAlignment(VAlign_Bottom);
	}
	return Button;
}

UTextBlock* UMapScreen::MakeText(int32 Size, const FText& Content)
{
	UTextBlock* Text = WidgetTree->ConstructWidget<UTextBlock>();
	FSlateFontInfo Font = Text->GetFont();
	Font.Size = Size;
	Text->SetFont(Font);
	Text->SetText(Content);
	return Text;
}

FReply UMapScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape)
	{
		Close();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

void UMapScreen::Close()
{
	RemoveFromParent();
}
