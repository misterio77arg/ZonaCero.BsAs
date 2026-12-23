#include "Player/FlashlightComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Kismet/GameplayStatics.h"

UFlashlightComponent::UFlashlightComponent()
{
	IntensityUnits = ELightUnits::Candelas;
	Intensity = 250.f;
	AttenuationRadius = 2500.f;
	InnerConeAngle = 12.f;
	OuterConeAngle = 32.f;
	LightColor = FColor(255, 240, 209);
	SetVisibleFlag(false);
}

void UFlashlightComponent::Toggle()
{
	bIsOn = !bIsOn;
	SetVisibility(bIsOn);
	if (ClickSound)
	{
		UGameplayStatics::PlaySound2D(this, ClickSound, 0.32f);
	}
}

bool UFlashlightComponent::Illuminates(const FVector& Point) const
{
	if (!bIsOn)
	{
		return false;
	}
	const FVector From = GetComponentLocation();
	const FVector ToPoint = Point - From;
	if (ToPoint.Size() > NoticeRange)
	{
		return false;
	}
	const float MinCos = FMath::Cos(FMath::DegreesToRadians(OuterConeAngle));
	if ((GetForwardVector() | ToPoint.GetSafeNormal()) < MinCos)
	{
		return false;
	}
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(Flashlight), false, GetOwner());
	return !GetWorld()->LineTraceTestByChannel(From, Point, ECC_Visibility, Params);
}
