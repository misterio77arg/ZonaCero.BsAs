#include "Weapons/MeleeWeaponComponent.h"
#include "Player/Survivor.h"

namespace
{
	/** Desvíos (grados) que se prueban si el centro de la mira no da en un zombie. */
	constexpr float AimAssist[] = { 0.f, -9.f, 9.f, -18.f, 18.f };

	// Posturas del caño, como (Pitch, Yaw, Roll).
	const FVector RestPose(-20.f, 0.f, 8.6f);
	const FVector RaisedPose(20.f, 17.f, 40.f);
	const FVector StrikePose(-91.7f, -28.6f, -45.8f);
}

void UMeleeWeaponComponent::BeginPlay()
{
	Super::BeginPlay();
	UpdatePose();
}

bool UMeleeWeaponComponent::Attack()
{
	if (bSwinging || !Survivor->SpendStamina(StaminaCost))
	{
		return false;
	}
	bSwinging = true;
	bHasHit = false;
	Time = 0.f;
	PlaySound(SwingSounds, 0.4f);
	return true;
}

void UMeleeWeaponComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bSwinging)
	{
		return;
	}
	Time += DeltaTime;
	if (!bHasHit && Time >= HitTime)
	{
		bHasHit = true;
		Strike();
	}
	if (Time >= SwingTime)
	{
		bSwinging = false;
	}
	UpdatePose();
}

void UMeleeWeaponComponent::Strike()
{
	bool bTouchedWall = false;
	for (const float Yaw : AimAssist)
	{
		FHitResult Hit;
		if (!TraceFromCamera(Yaw, Hit))
		{
			continue;
		}
		if (HitZombie(Hit))
		{
			PlaySound(FleshSounds, 0.63f);
			Survivor->ReportNoise(Noise);
			return;
		}
		bTouchedWall |= Yaw == 0.f;
	}
	if (bTouchedWall)
	{
		PlaySound(WallSounds, 0.4f);
		Survivor->ReportNoise(Noise);
	}
}

void UMeleeWeaponComponent::UpdatePose()
{
	const float RaisedAt = HitTime * 0.6f;
	FVector Pose = RestPose;
	if (bSwinging)
	{
		if (Time < RaisedAt)
		{
			Pose = FMath::Lerp(RestPose, RaisedPose, FMath::SmoothStep(0.f, RaisedAt, Time));
		}
		else if (Time < HitTime)
		{
			Pose = FMath::Lerp(RaisedPose, StrikePose, (Time - RaisedAt) / (HitTime - RaisedAt));
		}
		else
		{
			Pose = FMath::Lerp(StrikePose, RestPose, FMath::SmoothStep(HitTime + 0.08f, SwingTime, Time));
		}
	}
	SetRelativeRotation(FRotator(Pose.X, Pose.Y, Pose.Z));
}
