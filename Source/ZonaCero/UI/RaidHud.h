#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RaidHud.generated.h"

class ARaidGameMode;
class UBorder;
class UButton;
class UCanvasPanel;
class UProgressBar;
class UTextBlock;
enum class ERaidResult : uint8;

/**
 * Reloj, vida, energía, balas, cuenta de extracción y pantalla final. Solo lee el estado de la raid.
 *
 * Si no tiene un diseño propio, se arma sola. Para diseñarla a mano: crear un Widget Blueprint hijo
 * de esta clase, poner los elementos con estos mismos nombres y asignarlo en BP_RaidGameMode.
 */
UCLASS()
class ZONACERO_API URaidHud : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetRaid(ARaidGameMode* NewRaid);

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Clock;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Objective;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Extraction;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Ammo;

	/** Qué se puede agarrar o revisar. */
	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> Prompt;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> StaminaBar;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> Crosshair;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> DamageFlash;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> EndScreen;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EndTitle;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EndDetail;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> RestartButton;

	/** Texto del botón: "Volver al refugio" o, en un mapa suelto, "Jugar de nuevo". */
	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RestartLabel;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;

private:
	void BuildDefaultLayout();
	FText GetPromptText() const;
	FString GetLootText(bool bKept) const;

	UFUNCTION()
	void OnDamaged();

	UFUNCTION()
	void OnRaidEnded(ERaidResult Result);

	UFUNCTION()
	void OnRestartClicked();

	void EnableRestart();

	UPROPERTY(Transient)
	TObjectPtr<ARaidGameMode> Raid;

	float FlashOpacity = 0.f;
};
