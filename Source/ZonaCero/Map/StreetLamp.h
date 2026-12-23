#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StreetLamp.generated.h"

/** Farol de calle. Algunos ya no andan: destildar Lit. */
UCLASS()
class ZONACERO_API AStreetLamp : public AActor
{
	GENERATED_BODY()

public:
	virtual void OnConstruction(const FTransform& Transform) override;

	/** Apaga las luces y las partes que tengan la etiqueta "Foco" en Component Tags. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	bool bLit = true;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateLights();
};
