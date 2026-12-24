#include "UI/MapScreen.h"
#include "Audio/GameSounds.h"
#include "ZonaCero.h"
#include "Shelter/ShelterGameMode.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

#if WITH_EDITOR
const FText UMapButton::GetPaletteCategory()
{
	return INVTEXT("Zona Cero");
}
#endif

TSharedRef<SWidget> UMapButton::RebuildWidget()
{
	OnClicked.AddUniqueDynamic(this, &UMapButton::OnPressedMap);
	return Super::RebuildWidget();
}

void UMapButton::OnPressedMap()
{
	AShelterGameMode* Shelter = GetWorld() ? GetWorld()->GetAuthGameMode<AShelterGameMode>() : nullptr;
	if (!Shelter)
	{
		return;
	}
	if (Map.IsNull())
	{
		const FString Message = FString::Printf(TEXT("El botón %s no tiene mapa: elegirlo en Details > Zona Cero > Map."), *GetName());
		UE_LOG(LogZonaCero, Warning, TEXT("%s"), *Message);
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 5.f, FColor::Orange, Message);
		return;
	}
	SetIsEnabled(false); // Un doble clic no lo carga dos veces.
	Shelter->StartRaid(Map);
}

void UMapScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	UGameSounds::DressButtons(this);
	if (BackButton)
	{
		BackButton->OnClicked.AddUniqueDynamic(this, &UMapScreen::Close);
	}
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
