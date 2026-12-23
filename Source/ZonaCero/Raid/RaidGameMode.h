#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "RaidGameMode.generated.h"

class AExtractionZone;
class ASurvivor;
class UInventoryScreen;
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

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	ASurvivor* GetSurvivor() const { return Survivor; }

	const TArray<TObjectPtr<AExtractionZone>>& GetZones() const { return Zones; }
	URaidHud* GetHud() const { return Hud; }
	UInventoryScreen* GetInventoryScreen() const { return InventoryScreen; }

	UPROPERTY(BlueprintAssignable, Category = "Zona Cero")
	FRaidEnded OnRaidEnded;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero")
	ERaidResult Result = ERaidResult::InProgress;

	UPROPERTY(BlueprintReadWrite, Category = "Zona Cero")
	float TimeLeft = 0.f;

	/** Cuánto dura la raid (segundos). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float DurationSeconds = 300.f;

	/** Pantalla con reloj, vida, energía y balas. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<URaidHud> RaidHudClass;

	/** Pantalla de mochila y contenedores. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<UInventoryScreen> InventoryScreenClass;

private:
	UFUNCTION()
	void OnPlayerDied();

	UFUNCTION()
	void OnPlayerExtracted();

	void Finish(ERaidResult NewResult);

	UPROPERTY(Transient)
	TObjectPtr<ASurvivor> Survivor;

	UPROPERTY(Transient)
	TArray<TObjectPtr<AExtractionZone>> Zones;

	UPROPERTY(Transient)
	TObjectPtr<URaidHud> Hud;

	UPROPERTY(Transient)
	TObjectPtr<UInventoryScreen> InventoryScreen;
};
