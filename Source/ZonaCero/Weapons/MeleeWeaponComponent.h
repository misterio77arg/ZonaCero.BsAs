#pragma once

#include "CoreMinimal.h"
#include "Weapons/WeaponComponent.h"
#include "MeleeWeaponComponent.generated.h"

/** El caño. Cada golpe gasta energía y conecta un instante después del clic. */
UCLASS(ClassGroup = "Zona Cero", meta = (BlueprintSpawnableComponent))
class ZONACERO_API UMeleeWeaponComponent : public UWeaponComponent
{
	GENERATED_BODY()

public:
	virtual bool Attack() override;
	virtual bool IsBusy() const override { return bSwinging; }
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float StaminaCost = 20.f;

	/** Segundos hasta que el golpe conecta. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float HitTime = 0.18f;

	/** Duración total del golpe; marca el ritmo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Arma")
	float SwingTime = 0.6f;

	UPROPERTY(EditAnywhere, Category = "Arma|Sonidos")
	TArray<TObjectPtr<USoundBase>> SwingSounds;

	UPROPERTY(EditAnywhere, Category = "Arma|Sonidos")
	TArray<TObjectPtr<USoundBase>> FleshSounds;

	UPROPERTY(EditAnywhere, Category = "Arma|Sonidos")
	TArray<TObjectPtr<USoundBase>> WallSounds;

protected:
	virtual void BeginPlay() override;

private:
	void Strike();
	void UpdatePose();

	float Time = 0.f;
	bool bSwinging = false;
	bool bHasHit = false;
};
