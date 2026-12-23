#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"
#include "InteractorComponent.generated.h"

class AGroundItem;
class ALootContainer;

/** Detecta qué contenedor u objeto tirado tiene el jugador en la mira. Va como hijo de la cámara. */
UCLASS(ClassGroup = "Zona Cero", meta = (BlueprintSpawnableComponent))
class ZONACERO_API UInteractorComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	UInteractorComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** Vuelve a mirar qué hay adelante. Se llama solo en cada cuadro. */
	void Refresh();

	/** Contenedor en la mira, o nada. */
	ALootContainer* GetContainer() const { return Container.Get(); }

	/** Objeto tirado en la mira, o nada. */
	AGroundItem* GetGroundItem() const { return GroundItem.Get(); }

	/** Hasta dónde llega la mano (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	float Reach = 230.f;

private:
	TWeakObjectPtr<ALootContainer> Container;
	TWeakObjectPtr<AGroundItem> GroundItem;
};
