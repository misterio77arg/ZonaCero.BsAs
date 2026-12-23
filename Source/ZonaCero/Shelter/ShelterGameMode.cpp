#include "Shelter/ShelterGameMode.h"
#include "ZonaCero.h"
#include "Player/Survivor.h"
#include "Shelter/GameProfile.h"
#include "UI/MapScreen.h"
#include "UI/ShelterScreen.h"
#include "Blueprint/UserWidget.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

AShelterGameMode::AShelterGameMode()
{
	SurvivorClass = ASurvivor::StaticClass();
	ScreenClass = UShelterScreen::StaticClass();
}

void AShelterGameMode::StartPlay()
{
	Super::StartPlay();
	UGameProfile* Profile = UGameProfile::Get(this);
	if (!Profile->IsOpen())
	{
		Profile->OpenGame(UGameProfile::GetDefaultPath(), StashSize, SurvivorClass.GetDefaultObject()->BackpackSize);
	}
	if (!Ammo)
	{
		UE_LOG(LogZonaCero, Warning, TEXT("El refugio no vende balas: falta asignar Ammo en BP_ShelterGameMode."));
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (PlayerController && ScreenClass)
	{
		Screen = CreateWidget<UShelterScreen>(PlayerController, ScreenClass);
		Screen->SetShelter(this);
		Screen->AddToViewport();
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(Screen->TakeWidget());
		PlayerController->SetInputMode(Mode);
		PlayerController->SetShowMouseCursor(true);
	}
}

void AShelterGameMode::ShowMaps()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!MapScreenClass)
	{
		UE_LOG(LogZonaCero, Warning, TEXT("No se puede elegir mapa: falta asignar Map Screen Class en BP_ShelterGameMode."));
		return;
	}
	if (!PlayerController || (MapScreen && MapScreen->IsInViewport()))
	{
		return;
	}
	MapScreen = CreateWidget<UMapScreen>(PlayerController, MapScreenClass);
	MapScreen->AddToViewport(10); // Tapa la del depósito.
	MapScreen->SetKeyboardFocus();
}

void AShelterGameMode::StartRaid(TSoftObjectPtr<UWorld> Map)
{
	UGameProfile::Get(this)->SaveGame();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, Map);
}
