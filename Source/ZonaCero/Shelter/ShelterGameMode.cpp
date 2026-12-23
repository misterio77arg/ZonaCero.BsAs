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
	FRaidMap& Downtown = RaidMaps.AddDefaulted_GetRef();
	Downtown.Title = INVTEXT("Centro");
	Downtown.Map = FSoftObjectPath(TEXT("/Game/Maps/Centro.Centro"));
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
	if (!PlayerController || (MapScreen && MapScreen->IsInViewport()))
	{
		return;
	}
	MapScreen = CreateWidget<UMapScreen>(PlayerController);
	MapScreen->SetShelter(this);
	MapScreen->AddToViewport(10); // Tapa la del depósito.
	MapScreen->SetKeyboardFocus();
}

void AShelterGameMode::StartRaid(int32 MapIndex)
{
	if (!RaidMaps.IsValidIndex(MapIndex) || RaidMaps[MapIndex].Map.IsNull())
	{
		UE_LOG(LogZonaCero, Warning, TEXT("No hay nivel asignado en Raid Maps %d de BP_ShelterGameMode."), MapIndex);
		return;
	}
	UGameProfile::Get(this)->SaveGame();
	UGameplayStatics::OpenLevelBySoftObjectPtr(this, RaidMaps[MapIndex].Map);
}
