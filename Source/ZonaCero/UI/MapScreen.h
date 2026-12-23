#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "MapScreen.generated.h"

class AShelterGameMode;
class UCanvasPanel;
class UTextBlock;
struct FRaidMap;

/** Botón de un mapa: recuerda cuál es y se lo avisa al refugio. */
UCLASS()
class ZONACERO_API UMapButton : public UButton
{
	GENERATED_BODY()

public:
	void Setup(AShelterGameMode* NewShelter, int32 NewIndex);

private:
	UFUNCTION()
	void OnPressedMap();

	UPROPERTY(Transient)
	TObjectPtr<AShelterGameMode> Shelter;

	int32 Index = INDEX_NONE;
};

/**
 * Elegir el mapa antes de salir: una imagen de fondo con un botón por mapa. Al apretar uno, se carga.
 * Qué muestra se cambia en BP_ShelterGameMode: Map Background y Raid Maps.
 */
UCLASS()
class ZONACERO_API UMapScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Arma el fondo y los botones con lo que dice el refugio. Llamar una vez, antes de mostrarla. */
	void SetShelter(AShelterGameMode* Shelter);

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Zona Cero")
	TArray<TObjectPtr<UMapButton>> MapButtons;

	UPROPERTY(Transient, BlueprintReadOnly, Category = "Zona Cero")
	TObjectPtr<UButton> BackButton;

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

private:
	UMapButton* MakeMapButton(const FRaidMap& Map);
	UTextBlock* MakeText(int32 Size, const FText& Content);

	/** Vuelve al depósito. */
	UFUNCTION()
	void Close();

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> Root;
};
