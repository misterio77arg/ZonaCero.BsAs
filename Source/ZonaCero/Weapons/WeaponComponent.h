#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "WeaponComponent.generated.h"

class ASurvivor;
class USoundBase;

/**
 * Base de las armas que lleva el jugador en la mano. Va como componente hijo de la cámara.
 * Las hijas (caño, pistola) deciden qué pasa al atacar.
 */
UCLASS(Abstract)
class ZONACERO_API UWeaponComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UWeaponComponent();

	/** Muestra o guarda el arma. */
	virtual void SetEquipped(bool bNewEquipped);

	/** Clic izquierdo. Devuelve false si no pudo atacar. */
	UFUNCTION(BlueprintCallable, Category = "Arma")
	virtual bool Attack() { return false; }

	/** Mientras está ocupada no se puede cambiar de arma. */
	virtual bool IsBusy() const { return false; }

	/** Si el jugador la tiene. */
	virtual bool IsAvailable() const { return true; }

	/** Daño de un golpe o tiro al cuerpo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float Damage = 35.f;

	/** Cuánto se multiplica el daño si pega en la cabeza. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float HeadMultiplier = 1.6f;

	/** Alcance (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float Reach = 200.f;

	/** Velocidad del empujón al zombie (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float Knockback = 400.f;

	/** Desde qué distancia lo oyen los zombies (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float Noise = 900.f;

protected:
	virtual void BeginPlay() override;

	/** Traza desde la cámara, girada `YawOffset` grados. */
	bool TraceFromCamera(float YawOffset, FHitResult& OutHit) const;

	/** Si lo que tocó la traza es un zombie, le pega y devuelve true. */
	bool HitZombie(const FHitResult& Hit) const;

	/** Uno al azar de la lista, con el tono apenas cambiado: así dos golpes seguidos no suenan iguales. */
	void PlaySound(const TArray<TObjectPtr<USoundBase>>& Options, float Volume = 1.f) const;

	UPROPERTY(Transient)
	TObjectPtr<ASurvivor> Survivor;

	bool bEquipped = false;
};
