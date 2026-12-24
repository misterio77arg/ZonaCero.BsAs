#include "UI/GameOptions.h"
#include "AudioDevice.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

UGameOptions* UGameOptions::Get()
{
	UGameOptions* Options = GEngine ? Cast<UGameOptions>(GEngine->GetGameUserSettings()) : nullptr;
	return Options ? Options : GetMutableDefault<UGameOptions>();
}

void UGameOptions::SetToDefaults()
{
	Super::SetToDefaults();
	Volume = 1.f;
	Sensitivity = 1.f;
	bShowFps = false;
}

void UGameOptions::ApplyVolume(const UObject* WorldContext) const
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	if (FAudioDevice* Device = World ? World->GetAudioDeviceRaw() : nullptr)
	{
		Device->SetTransientPrimaryVolume(GetVolume());
	}
}

int32 UGameOptions::GetQuality() const
{
	return FMath::Clamp(ScalabilityQuality.ViewDistanceQuality, 0, 3);
}

void UGameOptions::SetQuality(int32 Level)
{
	// La resolución interna queda como estaba: al subir a "épica" Unreal la pondría al 100 %, y en 4K es carísimo.
	const float Resolution = ScalabilityQuality.ResolutionQuality;
	SetOverallScalabilityLevel(FMath::Clamp(Level, 0, 3));
	ScalabilityQuality.ResolutionQuality = Resolution;
	// En "baja" Unreal apaga las sombras y la luz que rebota, y los interiores a oscuras se verían sin linterna: quedan en "media".
	ScalabilityQuality.ShadowQuality = FMath::Max(ScalabilityQuality.ShadowQuality, 1);
	ScalabilityQuality.GlobalIlluminationQuality = FMath::Max(ScalabilityQuality.GlobalIlluminationQuality, 1);
	ApplyNonResolutionSettings();
}

void UGameOptions::SetFullscreen(bool bFullscreen)
{
	const FIntPoint Desktop = GetDesktopResolution();
	SetFullscreenMode(bFullscreen ? EWindowMode::WindowedFullscreen : EWindowMode::Windowed);
	SetScreenResolution(bFullscreen ? Desktop : Desktop * 3 / 4);
	if (!GIsEditor)
	{
		ApplyResolutionSettings(false);
		ConfirmVideoMode();
	}
}
