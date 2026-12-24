#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "MenuScreens.generated.h"

class ARaidGameMode;
class UButton;
class UOptionsScreen;
class USlider;
class UTextBlock;

DECLARE_MULTICAST_DELEGATE(FMenuClosed);

/**
 * Base de los menús. Lo que se ve se arma en los WBP, con el editor de widgets: acá solo se conecta cada botón
 * por su nombre. Si en el diseño falta alguno, simplemente no está.
 */
UCLASS(Abstract)
class ZONACERO_API UMenuScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void OpenOptions();

	/** Lo cierra y avisa con OnClosed. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void Close();

	UOptionsScreen* GetOptionsScreen() const { return OptionsScreen; }

	FMenuClosed OnClosed;

	/** Pantalla de opciones que se abre desde acá: WBP_Opciones. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero")
	TSubclassOf<UOptionsScreen> OptionsScreenClass;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> OptionsButton;

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	/** Teclas que hacen lo mismo que volver. */
	virtual bool IsBackKey(const FKey& Key) const;
	virtual void GoBack() { Close(); }

private:
	UPROPERTY(Transient)
	TObjectPtr<UOptionsScreen> OptionsScreen;
};

/** Menú principal: WBP_Menu. */
UCLASS(Abstract)
class ZONACERO_API UMainMenuScreen : public UMenuScreen
{
	GENERATED_BODY()

public:
	/** Entra al refugio. */
	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> PlayButton;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> QuitButton;

protected:
	virtual void NativeOnInitialized() override;
	virtual void GoBack() override {} // Es la primera pantalla: no hay adónde volver.

private:
	UFUNCTION()
	void OnQuit();
};

/** Pausa de la raid: WBP_Pausa. */
UCLASS(Abstract)
class ZONACERO_API UPauseScreen : public UMenuScreen
{
	GENERATED_BODY()

public:
	void SetRaid(ARaidGameMode* NewRaid) { Raid = NewRaid; }

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> ResumeButton;

	/** Muestra ConfirmPanel; si no hay, abandona directamente. */
	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> AbandonButton;

	/** Lo que pregunta si estás seguro. Aparece recién al apretar abandonar. */
	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> ConfirmPanel;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> ConfirmButton;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> CancelButton;

protected:
	virtual void NativeOnInitialized() override;
	virtual bool IsBackKey(const FKey& Key) const override;
	virtual void GoBack() override;

private:
	void ShowConfirm(bool bShow);

	UFUNCTION()
	void OnAbandon();

	UFUNCTION()
	void OnConfirm();

	UFUNCTION()
	void OnCancel();

	UPROPERTY(Transient)
	TObjectPtr<ARaidGameMode> Raid;
};

/** Opciones: WBP_Opciones. Todo se aplica en el momento y se guarda al cerrar. */
UCLASS(Abstract)
class ZONACERO_API UOptionsScreen : public UMenuScreen
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<USlider> VolumeSlider;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> VolumeText;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<USlider> SensitivitySlider;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SensitivityText;

	/** Cada clic pasa a la calidad siguiente. */
	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> QualityButton;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> QualityText;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> FullscreenButton;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FullscreenText;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> VSyncButton;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> VSyncText;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> FpsButton;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FpsText;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero", meta = (BindWidgetOptional))
	TObjectPtr<UButton> BackButton;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;

private:
	void Refresh();

	UFUNCTION()
	void OnVolume(float Value);

	UFUNCTION()
	void OnSensitivity(float Value);

	UFUNCTION()
	void OnQuality();

	UFUNCTION()
	void OnFullscreen();

	UFUNCTION()
	void OnVSync();

	UFUNCTION()
	void OnFps();
};
