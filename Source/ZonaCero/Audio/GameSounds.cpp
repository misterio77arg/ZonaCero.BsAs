#include "Audio/GameSounds.h"
#include "ZonaCero.h"
#include "Blueprint/UserWidget.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

const UGameSounds* UGameSounds::Get()
{
	const UGameSounds* Sounds = LoadObject<UGameSounds>(nullptr, TEXT("/Game/Audio/DA_Sonidos.DA_Sonidos"), nullptr, LOAD_NoWarn);
	return Sounds ? Sounds : GetDefault<UGameSounds>();
}

USoundBase* UGameSounds::Pick(const TArray<TObjectPtr<USoundBase>>& Options)
{
	USoundBase* Sound = Options.IsEmpty() ? nullptr : Options[FMath::RandHelper(Options.Num())].Get();
	UE_CLOG(Sound, LogZonaCero, Verbose, TEXT("Suena %s"), *Sound->GetName()); // Las pruebas lo leen.
	return Sound;
}

void UGameSounds::Play(const UObject* WorldContext, const TArray<TObjectPtr<USoundBase>>& Options, float Volume, float PitchRange)
{
	if (USoundBase* Sound = Pick(Options))
	{
		UGameplayStatics::PlaySound2D(WorldContext, Sound, Volume, FMath::FRandRange(1.f - PitchRange, 1.f + PitchRange));
	}
}

void UGameSounds::DressButton(UButton* Button)
{
	const UGameSounds* Sounds = Get();
	FButtonStyle Style = Button->GetStyle();
	if (!Style.HoveredSlateSound.GetResourceObject())
	{
		Style.HoveredSlateSound.SetResourceObject(Sounds->Hover);
	}
	if (!Style.PressedSlateSound.GetResourceObject())
	{
		Style.PressedSlateSound.SetResourceObject(Sounds->Click);
	}
	Button->SetStyle(Style);
}

void UGameSounds::DressButtons(const UUserWidget* Screen)
{
	Screen->WidgetTree->ForEachWidget([](UWidget* Each)
	{
		if (UButton* Button = Cast<UButton>(Each))
		{
			DressButton(Button);
		}
	});
}
