#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "GameOptions.generated.h"

/**
 * Lo que se elige en la pantalla de opciones. Unreal lo guarda solo, junto con la resolución y la calidad,
 * en Saved/Config/.../GameUserSettings.ini. La clase se elige en DefaultEngine.ini (GameUserSettingsClassName).
 */
UCLASS(Config = GameUserSettings, ConfigDoNotCheckDefaults)
class ZONACERO_API UGameOptions : public UGameUserSettings
{
	GENERATED_BODY()

public:
	static constexpr float MinSensitivity = 0.2f;
	static constexpr float MaxSensitivity = 3.f;

	static UGameOptions* Get();

	virtual void SetToDefaults() override;

	float GetVolume() const { return FMath::Clamp(Volume, 0.f, 1.f); }
	void SetVolume(float NewVolume) { Volume = NewVolume; }

	/** Le pasa el volumen al audio. Hay que llamarlo al empezar cada mapa. */
	void ApplyVolume(const UObject* WorldContext) const;

	/** Multiplica a Mouse Sensitivity de BP_Survivor: 1 es la de fábrica. */
	float GetSensitivity() const { return FMath::Clamp(Sensitivity, MinSensitivity, MaxSensitivity); }
	void SetSensitivity(float NewSensitivity) { Sensitivity = NewSensitivity; }

	/** De 0 (baja) a 3 (épica). */
	int32 GetQuality() const;
	void SetQuality(int32 Level);

	/** Pantalla completa sin bordes, o ventana. Adentro del editor solo se anota. */
	bool IsFullscreen() const { return GetFullscreenMode() != EWindowMode::Windowed; }
	void SetFullscreen(bool bFullscreen);

	/** Muestra los cuadros por segundo en una esquina (UFpsCounter). */
	bool IsFpsShown() const { return bShowFps; }
	void SetFpsShown(bool bShow) { bShowFps = bShow; }

private:
	UPROPERTY(Config)
	float Volume = 1.f;

	UPROPERTY(Config)
	float Sensitivity = 1.f;

	UPROPERTY(Config)
	bool bShowFps = false;
};
