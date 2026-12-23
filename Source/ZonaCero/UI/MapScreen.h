#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "MapScreen.generated.h"

/**
 * Botón que sale a una raid. Está en la paleta del editor de widgets, en "Zona Cero": se arrastra a la pantalla
 * y en Details se elige Map. Adentro se le puede poner un texto o una imagen, como a cualquier botón.
 */
UCLASS(meta = (DisplayName = "Boton de mapa"))
class ZONACERO_API UMapButton : public UButton
{
	GENERATED_BODY()

public:
	/** Nivel que se carga al apretarlo. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Zona Cero")
	TSoftObjectPtr<UWorld> Map;

#if WITH_EDITOR
	virtual const FText GetPaletteCategory() override;
#endif

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UFUNCTION()
	void OnPressedMap();
};

/**
 * Pantalla para elegir el mapa antes de salir. Qué se ve se arma en WBP_Mapas, con el editor de widgets.
 */
UCLASS(Abstract)
class ZONACERO_API UMapScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Si en el diseño hay un botón que se llame así, vuelve al depósito. */
	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> BackButton;

	/** Vuelve al depósito. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void Close();

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
};
