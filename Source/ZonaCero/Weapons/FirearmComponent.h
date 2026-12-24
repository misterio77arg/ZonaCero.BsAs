#pragma once

#include "CoreMinimal.h"
#include "Weapons/WeaponComponent.h"
#include "FirearmComponent.generated.h"

class UItemData;
class ULootItem;

/**
 * La pistola. Pocas balas y mucho ruido.
 * Solo sirve si el objeto Item está en la mochila; las balas cargadas quedan en ese objeto.
 */
UCLASS(ClassGroup = "Zona Cero", meta = (BlueprintSpawnableComponent))
class ZONACERO_API UFirearmComponent : public UWeaponComponent
{
	GENERATED_BODY()

public:
	UFirearmComponent();

	virtual bool Attack() override;
	virtual void SetEquipped(bool bNewEquipped) override;
	virtual bool IsAvailable() const override { return GetGun() != nullptr; }
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Devuelve false si está llena, sin reserva o ya recargando. */
	UFUNCTION(BlueprintCallable, Category = "Arma")
	bool Reload();

	UFUNCTION(BlueprintPure, Category = "Arma")
	bool IsReloading() const { return ReloadLeft > 0.f; }

	/** Balas en el cargador. */
	UFUNCTION(BlueprintPure, Category = "Arma")
	int32 GetLoaded() const;

	/** Balas sueltas en la mochila. */
	UFUNCTION(BlueprintPure, Category = "Arma")
	int32 GetReserve() const;

	/** Objeto que hay que llevar en la mochila para usarla. Su Magazine dice cuántas balas carga. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	TObjectPtr<UItemData> Item;

	/** Balas que usa. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	TObjectPtr<UItemData> Ammo;

	/** Segundos entre tiros. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float FireInterval = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float ReloadSeconds = 1.8f;

	/** Cuánto levanta la mira cada tiro (grados). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float Recoil = 2.f;

	UPROPERTY(EditAnywhere, Category = "Arma|Sonidos")
	TArray<TObjectPtr<USoundBase>> ShotSounds;

	UPROPERTY(EditAnywhere, Category = "Arma|Sonidos")
	TArray<TObjectPtr<USoundBase>> EmptySounds;

	UPROPERTY(EditAnywhere, Category = "Arma|Sonidos")
	TArray<TObjectPtr<USoundBase>> ReloadSounds;

	/** Fogonazo: lo asigna el jugador, que es quien crea el componente. */
	UPROPERTY()
	TObjectPtr<USceneComponent> Flash;

private:
	void FinishReload();
	ULootItem* GetGun() const;

	float FireWait = 0.f;
	float ReloadLeft = 0.f;
	float FlashLeft = 0.f;
	float Pitch = 0.f;
};
