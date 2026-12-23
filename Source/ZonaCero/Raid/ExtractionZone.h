#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExtractionZone.generated.h"

class UBoxComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FPlayerExtracted);

/** Salida del mapa: hay que quedarse adentro HoldSeconds seguidos. Si salís, la cuenta vuelve a cero. */
UCLASS()
class ZONACERO_API AExtractionZone : public AActor
{
	GENERATED_BODY()

public:
	AExtractionZone();

	virtual void Tick(float DeltaSeconds) override;

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	bool IsPlayerInside() const { return bPlayerInside; }

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	float GetTimeLeft() const { return TimeLeft; }

	UPROPERTY(BlueprintAssignable, Category = "Zona Cero")
	FPlayerExtracted OnExtracted;

	/** Nombre que aparece en pantalla. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	FText DisplayName = INVTEXT("Salida");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float HoldSeconds = 7.f;

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnBeginOverlap(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent, int32 BodyIndex, bool bFromSweep, const FHitResult& Sweep);

	UFUNCTION()
	void OnEndOverlap(UPrimitiveComponent* Component, AActor* Other, UPrimitiveComponent* OtherComponent, int32 BodyIndex);

	void SetPlayerInside(bool bInside);

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UBoxComponent> Area;

	bool bPlayerInside = false;
	float TimeLeft = 0.f;
};
