#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "FpsCounter.generated.h"

class UTextBlock;

/** Cuadros por segundo, arriba a la derecha y por encima de todo. Se ve si está prendido en las opciones. */
UCLASS()
class ZONACERO_API UFpsCounter : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Lo pone en pantalla. Hay que llamarlo al empezar cada mapa. */
	static UFpsCounter* Show(const UObject* WorldContext);

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero")
	TObjectPtr<UTextBlock> Label;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;

private:
	/** Cuadros contados desde Since: el número es el promedio de cada medio segundo, para que se pueda leer. */
	int32 Frames = 0;
	double Since = 0.0;
};
