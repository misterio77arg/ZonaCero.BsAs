#pragma once

#include "CoreMinimal.h"
#include "Components/SpotLightComponent.h"
#include "FlashlightComponent.generated.h"

class USoundBase;

/** Linterna del jugador. Prendida, los zombies te ven desde más lejos y notan el haz si los alumbra. */
UCLASS(ClassGroup = "Zona Cero", meta = (BlueprintSpawnableComponent))
class ZONACERO_API UFlashlightComponent : public USpotLightComponent
{
	GENERATED_BODY()

public:
	UFlashlightComponent();

	UFUNCTION(BlueprintCallable, Category = "Linterna")
	void Toggle();

	UFUNCTION(BlueprintPure, Category = "Linterna")
	bool IsOn() const { return bIsOn; }

	/** Si el haz llega hasta ese punto sin que lo tape una pared. */
	bool Illuminates(const FVector& Point) const;

	/** Cuánto más lejos te ven con la linterna prendida; anula la ventaja de agacharse. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Linterna")
	float SightMultiplier = 1.6f;

	/** Hasta dónde un zombie nota que lo alumbran (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Linterna")
	float NoticeRange = 1400.f;

	UPROPERTY(EditAnywhere, Category = "Linterna")
	TObjectPtr<USoundBase> ClickSound;

private:
	bool bIsOn = false;
};
