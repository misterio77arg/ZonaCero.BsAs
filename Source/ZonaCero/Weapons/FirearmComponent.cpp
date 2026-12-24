#include "Weapons/FirearmComponent.h"
#include "Loot/GridInventory.h"
#include "Loot/ItemData.h"
#include "Loot/LootItem.h"
#include "Player/Survivor.h"

namespace
{
	constexpr float FlashSeconds = 0.05f;
	constexpr float RecoilPose = 14.f;
	constexpr float ReloadPose = -40.f;
}

UFirearmComponent::UFirearmComponent()
{
	Damage = 55.f;
	HeadMultiplier = 2.f;
	Reach = 6000.f;
	Knockback = 250.f;
	Noise = 3500.f;
}

void UFirearmComponent::SetEquipped(bool bNewEquipped)
{
	Super::SetEquipped(bNewEquipped);
	// Al guardarla se corta la recarga, sin perder balas.
	ReloadLeft = 0.f;
	FlashLeft = 0.f;
	if (Flash)
	{
		Flash->SetVisibility(false, true);
	}
}

ULootItem* UFirearmComponent::GetGun() const
{
	const UGridInventory* Backpack = Survivor ? Survivor->GetBackpack() : nullptr;
	return Backpack && Item ? Backpack->First(Item) : nullptr;
}

int32 UFirearmComponent::GetLoaded() const
{
	const ULootItem* Gun = GetGun();
	return Gun ? Gun->Loaded : 0;
}

int32 UFirearmComponent::GetReserve() const
{
	const UGridInventory* Backpack = Survivor ? Survivor->GetBackpack() : nullptr;
	return Backpack && Ammo ? Backpack->Count(Ammo) : 0;
}

bool UFirearmComponent::Attack()
{
	ULootItem* Gun = GetGun();
	if (!Gun || FireWait > 0.f || IsReloading())
	{
		return false;
	}
	FireWait = FireInterval;
	if (Gun->Loaded <= 0)
	{
		PlaySound(EmptySounds, 0.4f);
		return false;
	}
	--Gun->Loaded;
	PlaySound(ShotSounds);
	if (Flash)
	{
		Flash->SetVisibility(true, true);
		FlashLeft = FlashSeconds;
	}

	FHitResult Hit;
	if (TraceFromCamera(0.f, Hit))
	{
		HitZombie(Hit);
	}
	Survivor->ReportNoise(Noise);
	Survivor->KickView(Recoil);
	Pitch = RecoilPose;
	return true;
}

bool UFirearmComponent::Reload()
{
	if (!bEquipped || IsReloading() || !IsAvailable() || GetLoaded() >= Item->Magazine || GetReserve() <= 0)
	{
		return false;
	}
	ReloadLeft = ReloadSeconds;
	PlaySound(ReloadSounds, 0.4f);
	return true;
}

void UFirearmComponent::FinishReload()
{
	if (ULootItem* Gun = GetGun())
	{
		const int32 Amount = FMath::Min(Item->Magazine - Gun->Loaded, GetReserve());
		Gun->Loaded += Amount;
		Survivor->GetBackpack()->Take(Ammo, Amount); // Al final: avisa a la pantalla que la mochila cambió.
	}
}

void UFirearmComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	FireWait = FMath::Max(FireWait - DeltaTime, 0.f);
	if (ReloadLeft > 0.f)
	{
		ReloadLeft -= DeltaTime;
		if (ReloadLeft <= 0.f)
		{
			FinishReload();
		}
	}
	if (FlashLeft > 0.f)
	{
		FlashLeft -= DeltaTime;
		if (FlashLeft <= 0.f && Flash)
		{
			Flash->SetVisibility(false, true);
		}
	}

	Pitch = FMath::FInterpTo(Pitch, IsReloading() ? ReloadPose : 0.f, DeltaTime, 12.f);
	SetRelativeRotation(FRotator(Pitch, 0.f, 0.f));
}
