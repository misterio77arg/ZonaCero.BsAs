#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameSounds.generated.h"

class UButton;
class UUserWidget;
class USoundBase;

/**
 * Sonidos que no son de un arma, un zombie ni un contenedor: menús, objetos, reloj y final de la raid.
 * Se cambian en Audio/DA_Sonidos. Donde hay una lista se elige uno al azar; vacía, no suena nada.
 */
UCLASS(BlueprintType)
class ZONACERO_API UGameSounds : public UDataAsset
{
	GENERATED_BODY()

public:
	static const UGameSounds* Get();

	/** Reproduce uno de la lista, sin lugar (se oye igual de los dos lados). PitchRange: cuánto varía el tono. */
	static void Play(const UObject* WorldContext, const TArray<TObjectPtr<USoundBase>>& Options, float Volume = 1.f, float PitchRange = 0.06f);
	static USoundBase* Pick(const TArray<TObjectPtr<USoundBase>>& Options);

	/** Les pone sonido a los botones que no tengan uno propio en Style. */
	static void DressButton(UButton* Button);
	static void DressButtons(const UUserWidget* Screen);

	UPROPERTY(EditAnywhere, Category = "Botones")
	TObjectPtr<USoundBase> Hover;

	UPROPERTY(EditAnywhere, Category = "Botones")
	TObjectPtr<USoundBase> Click;

	/** Suena en bucle en el menú y en la pantalla de mapas. */
	UPROPERTY(EditAnywhere, Category = "Menú")
	TObjectPtr<USoundBase> MenuLoop;

	UPROPERTY(EditAnywhere, Category = "Menú", meta = (ClampMin = 0, ClampMax = 2))
	float MenuVolume = 0.6f;

	/** Pasar o acomodar un objeto en una grilla. */
	UPROPERTY(EditAnywhere, Category = "Objetos")
	TArray<TObjectPtr<USoundBase>> MoveItem;

	UPROPERTY(EditAnywhere, Category = "Objetos")
	TArray<TObjectPtr<USoundBase>> PickUp;

	UPROPERTY(EditAnywhere, Category = "Objetos")
	TArray<TObjectPtr<USoundBase>> Drop;

	/** Comprar o vender. */
	UPROPERTY(EditAnywhere, Category = "Objetos")
	TArray<TObjectPtr<USoundBase>> Money;

	/** Uno por segundo mientras se espera en la salida. */
	UPROPERTY(EditAnywhere, Category = "Raid")
	TArray<TObjectPtr<USoundBase>> ExtractionTick;

	UPROPERTY(EditAnywhere, Category = "Raid")
	TArray<TObjectPtr<USoundBase>> Extracted;

	UPROPERTY(EditAnywhere, Category = "Raid")
	TArray<TObjectPtr<USoundBase>> Died;

	/** La sirena: cuando queda un minuto y cuando se acaba el tiempo. */
	UPROPERTY(EditAnywhere, Category = "Raid")
	TArray<TObjectPtr<USoundBase>> Siren;
};
