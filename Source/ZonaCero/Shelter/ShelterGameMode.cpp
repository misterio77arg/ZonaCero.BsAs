#include "Shelter/ShelterGameMode.h"
#include "ZonaCero.h"
#include "Player/Survivor.h"
#include "Shelter/GameProfile.h"
#include "UI/GameOptions.h"
#include "UI/MapScreen.h"
#include "UI/MenuScreens.h"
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
	UGameOptions::Get()->ApplyVolume(this);
	UGameProfile* Profile = UGameProfile::Get(this);
	const bool bJustStarted = !Profile->IsOpen(); // Al volver de una raid, la partida ya está abierta.
	if (bJustStarted)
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
		if (bJustStarted)
		{
			ShowMenu();
		}
	}
}

void AShelterGameMode::ShowMenu()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!MenuScreenClass)
	{
		UE_LOG(LogZonaCero, Warning, TEXT("No hay menú principal: falta asignar Menu Screen Class en BP_ShelterGameMode."));
		return;
	}
	if (!PlayerController || (MenuScreen && MenuScreen->IsInViewport()))
	{
		return;
	}
	MenuScreen = CreateWidget<UMainMenuScreen>(PlayerController, MenuScreenClass);
	MenuScreen->OnClosed.AddWeakLambda(this, [this]() { Screen->SetKeyboardFocus(); });
	MenuScreen->AddToViewport(20);
	MenuScreen->SetKeyboardFocus();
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
