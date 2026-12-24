#include "UI/MenuScreens.h"
#include "Audio/GameSounds.h"
#include "ZonaCero.h"
#include "Player/Survivor.h"
#include "Raid/RaidGameMode.h"
#include "Shelter/GameProfile.h"
#include "UI/GameOptions.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	constexpr int32 OptionsLayer = 30; // Tapa a los otros menús.

	void SetTextIfAny(UTextBlock* Block, const FString& Text)
	{
		if (Block)
		{
			Block->SetText(FText::FromString(Text));
		}
	}
}

// --- Base ---

void UMenuScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	UGameSounds::DressButtons(this);
	SetIsFocusable(true);
	if (OptionsButton)
	{
		OptionsButton->OnClicked.AddUniqueDynamic(this, &UMenuScreen::OpenOptions);
	}
}

void UMenuScreen::OpenOptions()
{
	if (!OptionsScreenClass)
	{
		UE_LOG(LogZonaCero, Warning, TEXT("No se pueden abrir las opciones: falta asignar Options Screen Class en %s."), *GetClass()->GetName());
		return;
	}
	if (OptionsScreen && OptionsScreen->IsInViewport())
	{
		return;
	}
	OptionsScreen = CreateWidget<UOptionsScreen>(GetOwningPlayer(), OptionsScreenClass);
	OptionsScreen->OnClosed.AddWeakLambda(this, [this]() { SetKeyboardFocus(); });
	OptionsScreen->AddToViewport(OptionsLayer);
	OptionsScreen->SetKeyboardFocus();
}

void UMenuScreen::Close()
{
	if (IsInViewport())
	{
		RemoveFromParent();
		OnClosed.Broadcast();
	}
}

bool UMenuScreen::IsBackKey(const FKey& Key) const
{
	return Key == EKeys::Escape;
}

FReply UMenuScreen::NativeOnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (!Event.IsRepeat() && IsBackKey(Event.GetKey()))
	{
		GoBack();
		return FReply::Handled();
	}
	return Super::NativeOnKeyDown(Geometry, Event);
}

// --- Menú principal ---

void UMainMenuScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (PlayButton)
	{
		PlayButton->OnClicked.AddUniqueDynamic(this, &UMenuScreen::Close);
	}
	if (QuitButton)
	{
		QuitButton->OnClicked.AddUniqueDynamic(this, &UMainMenuScreen::OnQuit);
	}
}

void UMainMenuScreen::OnQuit()
{
	UGameProfile::Get(this)->SaveGame();
	UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
}

// --- Pausa ---

void UPauseScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (ResumeButton)
	{
		ResumeButton->OnClicked.AddUniqueDynamic(this, &UMenuScreen::Close);
	}
	if (AbandonButton)
	{
		AbandonButton->OnClicked.AddUniqueDynamic(this, &UPauseScreen::OnAbandon);
	}
	if (ConfirmButton)
	{
		ConfirmButton->OnClicked.AddUniqueDynamic(this, &UPauseScreen::OnConfirm);
	}
	if (CancelButton)
	{
		CancelButton->OnClicked.AddUniqueDynamic(this, &UPauseScreen::OnCancel);
	}
	ShowConfirm(false);
}

bool UPauseScreen::IsBackKey(const FKey& Key) const
{
	const ASurvivor* Survivor = Raid ? Raid->GetSurvivor() : nullptr;
	return Super::IsBackKey(Key) || (Survivor && Survivor->GetKeysFor(Survivor->PauseAction).Contains(Key));
}

void UPauseScreen::GoBack()
{
	if (ConfirmPanel && ConfirmPanel->IsVisible())
	{
		ShowConfirm(false);
	}
	else
	{
		Close();
	}
}

void UPauseScreen::ShowConfirm(bool bShow)
{
	if (ConfirmPanel)
	{
		ConfirmPanel->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	}
}

void UPauseScreen::OnAbandon()
{
	if (ConfirmPanel)
	{
		ShowConfirm(true);
	}
	else
	{
		OnConfirm();
	}
}

void UPauseScreen::OnConfirm()
{
	SetIsEnabled(false); // Un doble clic no lo hace dos veces.
	Raid->AbandonRaid();
}

void UPauseScreen::OnCancel()
{
	ShowConfirm(false);
	SetKeyboardFocus();
}

// --- Opciones ---

void UOptionsScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	const UGameOptions* Options = UGameOptions::Get();
	if (VolumeSlider)
	{
		VolumeSlider->SetMinValue(0.f);
		VolumeSlider->SetMaxValue(1.f);
		VolumeSlider->SetValue(Options->GetVolume());
		VolumeSlider->OnValueChanged.AddUniqueDynamic(this, &UOptionsScreen::OnVolume);
	}
	if (SensitivitySlider)
	{
		SensitivitySlider->SetMinValue(UGameOptions::MinSensitivity);
		SensitivitySlider->SetMaxValue(UGameOptions::MaxSensitivity);
		SensitivitySlider->SetValue(Options->GetSensitivity());
		SensitivitySlider->OnValueChanged.AddUniqueDynamic(this, &UOptionsScreen::OnSensitivity);
	}
	if (QualityButton)
	{
		QualityButton->OnClicked.AddUniqueDynamic(this, &UOptionsScreen::OnQuality);
	}
	if (FullscreenButton)
	{
		FullscreenButton->OnClicked.AddUniqueDynamic(this, &UOptionsScreen::OnFullscreen);
	}
	if (VSyncButton)
	{
		VSyncButton->OnClicked.AddUniqueDynamic(this, &UOptionsScreen::OnVSync);
	}
	if (FpsButton)
	{
		FpsButton->OnClicked.AddUniqueDynamic(this, &UOptionsScreen::OnFps);
	}
	if (BackButton)
	{
		BackButton->OnClicked.AddUniqueDynamic(this, &UMenuScreen::Close);
	}
	Refresh();
}

/** Acá y no en Close: también guarda si se cierra el juego con las opciones abiertas. */
void UOptionsScreen::NativeDestruct()
{
	UGameOptions::Get()->SaveSettings();
	Super::NativeDestruct();
}

void UOptionsScreen::Refresh()
{
	static const TCHAR* const Qualities[] = { TEXT("Baja"), TEXT("Media"), TEXT("Alta"), TEXT("Épica") };
	const UGameOptions* Options = UGameOptions::Get();
	SetTextIfAny(VolumeText, FString::Printf(TEXT("%d %%"), FMath::RoundToInt32(Options->GetVolume() * 100.f)));
	SetTextIfAny(SensitivityText, FString::Printf(TEXT("%d %%"), FMath::RoundToInt32(Options->GetSensitivity() * 100.f)));
	SetTextIfAny(QualityText, Qualities[Options->GetQuality()]);
	SetTextIfAny(FullscreenText, Options->IsFullscreen() ? TEXT("Sí") : TEXT("No"));
	SetTextIfAny(VSyncText, Options->IsVSyncEnabled() ? TEXT("Sí") : TEXT("No"));
	SetTextIfAny(FpsText, Options->IsFpsShown() ? TEXT("Sí") : TEXT("No"));
}

void UOptionsScreen::OnVolume(float Value)
{
	UGameOptions::Get()->SetVolume(Value);
	UGameOptions::Get()->ApplyVolume(this);
	Refresh();
}

void UOptionsScreen::OnSensitivity(float Value)
{
	UGameOptions::Get()->SetSensitivity(Value);
	Refresh();
}

void UOptionsScreen::OnQuality()
{
	UGameOptions* Options = UGameOptions::Get();
	Options->SetQuality((Options->GetQuality() + 1) % 4);
	Refresh();
}

void UOptionsScreen::OnFullscreen()
{
	UGameOptions* Options = UGameOptions::Get();
	Options->SetFullscreen(!Options->IsFullscreen());
	Refresh();
}

void UOptionsScreen::OnVSync()
{
	UGameOptions* Options = UGameOptions::Get();
	Options->SetVSyncEnabled(!Options->IsVSyncEnabled());
	Options->ApplyNonResolutionSettings();
	Refresh();
}

void UOptionsScreen::OnFps()
{
	UGameOptions* Options = UGameOptions::Get();
	Options->SetFpsShown(!Options->IsFpsShown());
	Refresh();
}
