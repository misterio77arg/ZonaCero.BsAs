#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RaidGameMode.generated.h"

class AExtractionZone;
class ASurvivor;
class UInventoryScreen;
class UPauseScreen;
class URaidHud;

UENUM(BlueprintType)
enum class ERaidResult : uint8
{
	InProgress UMETA(DisplayName = "En curso"),
	Extracted UMETA(DisplayName = "Extrajo"),
	TimeUp UMETA(DisplayName = "Se acabó el tiempo"),
	Died UMETA(DisplayName = "Murió")
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRaidEnded, ERaidResult, Result);

/** Reglas de una raid: el reloj y cómo termina. Usa todas las ExtractionZone que haya en el mapa. */
UCLASS()
class ZONACERO_API ARaidGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	ARaidGameMode();

	virtual void StartPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Vuelve a cargar el mapa. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void RestartRaid();

	/** Si la raid se empezó desde el refugio, y no abriendo el mapa suelto. */
	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	bool CameFromShelter() const;

	/** Vuelve al refugio o, en un mapa suelto, empieza la raid de nuevo. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void LeaveRaid();

	/** Frena la partida y abre el menú de pausa. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void PauseRaid();

	/** Se va sin extraer: cuenta como perder, así que lo de la mochila se pierde. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void AbandonRaid();

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	ASurvivor* GetSurvivor() const { return Survivor; }

	const TArray<TObjectPtr<AExtractionZone>>& GetZones() const { return Zones; }
	URaidHud* GetHud() const { return Hud; }
	UInventoryScreen* GetInventoryScreen() const { return InventoryScreen; }
	UPauseScreen* GetPauseScreen() const { return PauseScreen; }

	UPROPERTY(BlueprintAssignable, Category = "Zona Cero")
	FRaidEnded OnRaidEnded;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero")
	ERaidResult Result = ERaidResult::InProgress;

	UPROPERTY(BlueprintReadWrite, Category = "Zona Cero")
	float TimeLeft = 0.f;

	/** Cuánto dura la raid (segundos). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float DurationSeconds = 300.f;

	/** Mapa al que se vuelve al terminar. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSoftObjectPtr<UWorld> ShelterMap;

	/** Pantalla con reloj, vida, energía y balas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<URaidHud> RaidHudClass;

	/** Pantalla de mochila y contenedores. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<UInventoryScreen> InventoryScreenClass;

	/** Menú de pausa: WBP_Pausa. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<UPauseScreen> PauseScreenClass;

private:
	UFUNCTION()
	void OnPlayerDied();

	UFUNCTION()
	void OnPlayerExtracted();

	void ResumeRaid();
	void Finish(ERaidResult NewResult);

	UPROPERTY(Transient)
	TObjectPtr<ASurvivor> Survivor;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AExtractionZone>> Zones;

	UPROPERTY(Transient)
	TObjectPtr<URaidHud> Hud;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryScreen> InventoryScreen;

	UPROPERTY(Transient)
	TObjectPtr<UPauseScreen> PauseScreen;
};
