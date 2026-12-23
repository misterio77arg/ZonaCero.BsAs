#include "Weapons/WeaponComponent.h"
#include "ZonaCero.h"
#include "Player/Survivor.h"
#include "Zombies/Zombie.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"

UWeaponComponent::UWeaponComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UWeaponComponent::BeginPlay()
{
	Super::BeginPlay();
	Survivor = Cast<ASurvivor>(GetOwner());
}

void UWeaponComponent::SetEquipped(bool bNewEquipped)
{
	bEquipped = bNewEquipped;
	SetVisibility(bNewEquipped, true);
}

bool UWeaponComponent::TraceFromCamera(float YawOffset, FHitResult& OutHit) const
{
	const UCameraComponent* Camera = Survivor->GetCamera();
	const FVector From = Camera->GetComponentLocation();
	const FVector Direction = Camera->GetForwardVector().RotateAngleAxis(YawOffset, Camera->GetUpVector());
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(Weapon), false, Survivor);
	return GetWorld()->LineTraceSingleByChannel(OutHit, From, From + Direction * Reach, ECC_Weapon, Params);
}

bool UWeaponComponent::HitZombie(const FHitResult& Hit) const
{
	AZombie* Zombie = Cast<AZombie>(Hit.GetActor());
	if (!Zombie)
	{
		return false;
	}
	const FVector Direction = (Hit.TraceEnd - Hit.TraceStart).GetSafeNormal();
	Zombie->TakeHit(Damage * (Zombie->IsHead(Hit.ImpactPoint) ? HeadMultiplier : 1.f), Direction * Knockback);
	return true;
}

void UWeaponComponent::PlaySound(USoundBase* Sound, float Volume) const
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound, Volume);
	}
}
