#include "Raid/RaidGameMode.h"
#include "ZonaCero.h"
#include "Player/Survivor.h"
#include "Raid/ExtractionZone.h"
#include "Shelter/GameProfile.h"
#include "UI/GameOptions.h"
#include "UI/InventoryScreen.h"
#include "UI/MenuScreens.h"
#include "UI/RaidHud.h"
#include "Zombies/Zombie.h"
#include "Blueprint/UserWidget.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

ARaidGameMode::ARaidGameMode()
{
	PrimaryActorTick.bCanEverTick = true;
	DefaultPawnClass = ASurvivor::StaticClass();
	ShelterMap = FSoftObjectPath(TEXT("/Game/Maps/Refugio.Refugio"));
	RaidHudClass = URaidHud::StaticClass();
	InventoryScreenClass = UInventoryScreen::StaticClass();
}

void ARaidGameMode::StartPlay()
{
	Super::StartPlay();
	TimeLeft = DurationSeconds;
	UGameOptions::Get()->ApplyVolume(this);

	for (AExtractionZone* Zone : TActorRange<AExtractionZone>(GetWorld()))
	{
		Zones.Add(Zone);
		Zone->OnExtracted.AddDynamic(this, &ARaidGameMode::OnPlayerExtracted);
	}

	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	Survivor = PlayerController ? Cast<ASurvivor>(PlayerController->GetPawn()) : nullptr;
	if (!Survivor)
	{
		UE_LOG(LogZonaCero, Error, TEXT("La raid no encontró al jugador: revisar Default Pawn Class en BP_RaidGameMode y que el mapa tenga un PlayerStart."));
		SetActorTickEnabled(false);
		return;
	}
	Survivor->OnDied.AddDynamic(this, &ARaidGameMode::OnPlayerDied);
	Survivor->OnPauseRequested.AddDynamic(this, &ARaidGameMode::PauseRaid);

	PlayerController->SetInputMode(FInputModeGameOnly());
	PlayerController->SetShowMouseCursor(false);
	if (RaidHudClass)
	{
		Hud = CreateWidget<URaidHud>(PlayerController, RaidHudClass);
		Hud->SetRaid(this);
		Hud->AddToViewport();
	}
	if (InventoryScreenClass)
	{
		InventoryScreen = CreateWidget<UInventoryScreen>(PlayerController, InventoryScreenClass);
		InventoryScreen->SetRaid(this);
		InventoryScreen->AddToViewport(1);
	}
}

void ARaidGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Result == ERaidResult::InProgress)
	{
		TimeLeft = FMath::Max(TimeLeft - DeltaSeconds, 0.f);
		if (TimeLeft <= 0.f)
		{
			Finish(ERaidResult::TimeUp);
		}
	}
}

void ARaidGameMode::OnPlayerDied()
{
	Finish(ERaidResult::Died);
}

void ARaidGameMode::OnPlayerExtracted()
{
	Finish(ERaidResult::Extracted);
}

void ARaidGameMode::Finish(ERaidResult NewResult)
{
	if (Result != ERaidResult::InProgress)
	{
		return;
	}
	Result = NewResult;
	Survivor->DisableControls();
	for (AExtractionZone* Zone : Zones)
	{
		Zone->SetActorTickEnabled(false);
	}
	for (AZombie* Zombie : TActorRange<AZombie>(GetWorld()))
	{
		Zombie->Freeze();
	}
	if (UGameProfile* Profile = UGameProfile::Get(this))
	{
		Profile->FinishRaid(Result == ERaidResult::Extracted);
	}
	OnRaidEnded.Broadcast(Result);
}

void ARaidGameMode::PauseRaid()
{
	APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0);
	if (!PauseScreenClass)
	{
		UE_LOG(LogZonaCero, Warning, TEXT("No hay menú de pausa: falta asignar Pause Screen Class en BP_RaidGameMode."));
		return;
	}
	if (!PlayerController || !Survivor || Survivor->IsInputLocked() || Result != ERaidResult::InProgress)
	{
		return;
	}
	Survivor->SetInputLocked(true);
	UGameplayStatics::SetGamePaused(this, true);
	PauseScreen = CreateWidget<UPauseScreen>(PlayerController, PauseScreenClass);
	PauseScreen->SetRaid(this);
	PauseScreen->OnClosed.AddUObject(this, &ARaidGameMode::ResumeRaid);
	PauseScreen->AddToViewport(20);
	FInputModeUIOnly Mode;
	Mode.SetWidgetToFocus(PauseScreen->TakeWidget());
	PlayerController->SetInputMode(Mode);
	PlayerController->SetShowMouseCursor(true);
}

void ARaidGameMode::ResumeRaid()
{
	UGameplayStatics::SetGamePaused(this, false);
	Survivor->SetInputLocked(false);
	if (APlayerController* PlayerController = UGameplayStatics::GetPlayerController(this, 0))
	{
		PlayerController->SetInputMode(FInputModeGameOnly());
		PlayerController->SetShowMouseCursor(false);
	}
}

/** Queda en pausa hasta que carga el otro mapa, así no pasa nada en el medio. */
void ARaidGameMode::AbandonRaid()
{
	if (Result == ERaidResult::InProgress)
	{
		UGameProfile::Get(this)->FinishRaid(false);
		LeaveRaid();
	}
}

void ARaidGameMode::RestartRaid()
{
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

bool ARaidGameMode::CameFromShelter() const
{
	const UGameProfile* Profile = UGameProfile::Get(this);
	return Profile && Profile->IsOpen();
}

void ARaidGameMode::LeaveRaid()
{
	if (CameFromShelter())
	{
		UGameplayStatics::OpenLevelBySoftObjectPtr(this, ShelterMap);
	}
	else
	{
		RestartRaid();
	}
}
