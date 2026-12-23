#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Horde.generated.h"

class AZombie;
class UBillboardComponent;

/**
 * Crea un grupo de zombies alrededor de este punto y los hace moverse juntos.
 * Si uno ve al jugador, avisa a los que tiene cerca.
 */
UCLASS()
class ZONACERO_API AHorde : public AActor
{
	GENERATED_BODY()

public:
	AHorde();

	virtual void Tick(float DeltaSeconds) override;

	/** El zombie común. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<AZombie> ZombieClass;

	/** Tipos especiales y qué probabilidad (0 a 1) tiene cada zombie de ser uno. El resto son comunes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TMap<TSubclassOf<AZombie>, float> Specials;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	int32 Count = 4;

	/** Radio en el que aparecen (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float SpawnRadius = 300.f;

	/** Hasta dónde se aleja la horda de este punto (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float RoamRadius = 1400.f;

	/** Cada cuánto cambia de lugar, más o menos (segundos). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float RoamInterval = 25.f;

	/** Hasta dónde llega el aviso cuando uno ve al jugador (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float AlertRadius = 1000.f;

	const TArray<TObjectPtr<AZombie>>& GetZombies() const { return Zombies; }

private:
	bool IsNavigationReady() const;
	void SpawnAll();
	TSubclassOf<AZombie> PickClass() const;
	FVector RandomReachablePoint(float Radius) const;
	void OnSpottedPlayer(AZombie* Spotter, const FVector& At);

	UPROPERTY(Transient)
	TArray<TObjectPtr<AZombie>> Zombies;

	bool bSpawned = false;
	float RoamLeft = 0.f;
	float WaitedForNavigation = 0.f;
};
