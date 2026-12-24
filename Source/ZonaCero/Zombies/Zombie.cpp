#include "Zombies/Zombie.h"
#include "ZonaCero.h"
#include "Audio/GameSounds.h"
#include "Player/FlashlightComponent.h"
#include "Player/Survivor.h"
#include "AIController.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DetourCrowdAIController.h"
#include "Navigation/PathFollowingComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	constexpr float EyeHeight = 160.f;
	constexpr float SenseInterval = 0.1f;
	constexpr float WanderRadius = 400.f;
	constexpr float GiveUpTime = 15.f;
	constexpr float ArriveDistance = 60.f;
	constexpr float LungeStop = 90.f;
	constexpr float StepLength = 80.f;
	const FName AnimationSlot(TEXT("DefaultSlot"));
}

AZombie::AZombie()
{
	PrimaryActorTick.bCanEverTick = true;
	AIControllerClass = ADetourCrowdAIController::StaticClass(); // Esquiva a los demás zombies.
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	SpawnCollisionHandlingMethod = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	bUseControllerRotationYaw = false;

	GetCapsuleComponent()->InitCapsuleSize(30.f, 90.f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.f, 0.f, -90.f), FRotator(0.f, -90.f, 0.f));
	// Los golpes y tiros se miden contra la cápsula, no contra el modelo: el cuerpo no necesita física hasta que muere.
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	// Son muchos: el que no se ve no se anima, y el que está lejos se anima con menos cuadros.
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickMontagesWhenNotRendered;
	GetMesh()->bEnableUpdateRateOptimizations = true;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Interact, ECR_Ignore);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->GetNavMovementProperties()->bUseAccelerationForPaths = true;
	Movement->MaxAcceleration = 1200.f;
	Movement->bUseSeparateBrakingFriction = true;
	Movement->BrakingFriction = 0.f;
	Movement->BrakingDecelerationWalking = 1200.f; // También frena los empujones.
	Movement->MaxStepHeight = 30.f;
	Movement->bAlwaysCheckFloor = false; // Parado, el piso no cambia.

	// Se oye de dónde vienen. Lejos o detrás de una pared, suenan más apagados.
	auto AddSource = [this](const TCHAR* Name, float Height, float Near, float Falloff)
	{
		UAudioComponent* Source = CreateDefaultSubobject<UAudioComponent>(Name);
		Source->SetupAttachment(GetCapsuleComponent());
		Source->SetRelativeLocation(FVector(0.f, 0.f, Height));
		Source->bAutoActivate = false;
		Source->bOverrideAttenuation = true;
		FSoundAttenuationSettings& Settings = Source->AttenuationOverrides;
		Settings.AttenuationShapeExtents = FVector(Near);
		Settings.FalloffDistance = Falloff;
		Settings.bAttenuateWithLPF = true;
		Settings.LPFRadiusMin = Near + Falloff * 0.2f;
		Settings.LPFRadiusMax = Near + Falloff;
		Settings.LPFFrequencyAtMin = 20000.f;
		Settings.LPFFrequencyAtMax = 1800.f;
		Settings.bEnableOcclusion = true;
		Settings.OcclusionTraceChannel = ECC_Visibility;
		Settings.OcclusionLowPassFilterFrequency = 1200.f;
		Settings.OcclusionVolumeAttenuation = 0.6f;
		Settings.OcclusionInterpolationTime = 0.2f;
		return Source;
	};
	Voice = AddSource(TEXT("Voice"), 60.f, 200.f, 2800.f);
	Steps = AddSource(TEXT("Steps"), -85.f, 100.f, 1400.f);
}

void AZombie::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	Home = GetActorLocation();
	AI = Cast<AAIController>(GetController());
	Player = Cast<ASurvivor>(UGameplayStatics::GetPlayerPawn(this, 0));
	GetCharacterMovement()->RotationRate = FRotator(0.f, TurnSpeed, 0.f);

	if (UAnimInstance* Animation = GetMesh()->GetAnimInstance())
	{
		Animation->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion); // Las animaciones no mueven al zombie; de eso se encarga la IA.
	}

	OwnPitch = VoicePitch * FMath::FRandRange(0.85f, 1.15f); // Cada uno con su voz.
	GroanLeft = FMath::FRandRange(1.f, 8.f);
	IdleLeft = FMath::FRandRange(0.1f, 3.f);
	SenseLeft = FMath::FRandRange(0.f, SenseInterval); // Reparte el costo entre cuadros.
}

void AZombie::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (State == EZombieState::Dead)
	{
		return;
	}
	if (!AI)
	{
		AI = Cast<AAIController>(GetController());
	}
	if (!Player)
	{
		Player = Cast<ASurvivor>(UGameplayStatics::GetPlayerPawn(this, 0));
	}
	if (!AI || !Player)
	{
		return;
	}

	SenseLeft -= DeltaSeconds;
	if (SenseLeft <= 0.f)
	{
		SenseLeft += SenseInterval;
		UpdateSenses(SenseInterval);
	}

	switch (State)
	{
	case EZombieState::Wander:
		TickWander(DeltaSeconds);
		break;
	case EZombieState::Investigate:
		TickInvestigate(DeltaSeconds);
		break;
	case EZombieState::Chase:
		TickChase();
		break;
	case EZombieState::Attack:
		TickAttack(DeltaSeconds);
		break;
	case EZombieState::Stagger:
		StaggerLeft -= DeltaSeconds;
		if (StaggerLeft <= 0.f)
		{
			State = EZombieState::Chase;
		}
		break;
	default:
		break;
	}
	UpdateSounds(DeltaSeconds);
}

// --- Lo que le pasa desde afuera ---

void AZombie::Investigate(const FVector& At)
{
	if (State != EZombieState::Wander && State != EZombieState::Investigate)
	{
		return;
	}
	State = EZombieState::Investigate;
	TravelTime = 0.f;
	GoTo(At, InvestigateSpeed);
}

void AZombie::TakeHit(float Amount, const FVector& Push)
{
	if (State == EZombieState::Dead)
	{
		return;
	}
	Health -= Amount;
	if (Health <= 0.f)
	{
		Die(Push);
		return;
	}
	if (Player)
	{
		LastKnown = Player->GetFeetLocation();
	}
	UnseenFor = 0.f;
	PlayVoice(HitSounds);
	if (!bHeavy)
	{
		Halt();
		GetCharacterMovement()->Velocity = FVector(Push.X, Push.Y, 0.f);
		StaggerLeft = StaggerTime;
		State = EZombieState::Stagger;
		PlayAnimation(HitAnimations, StaggerTime);
	}
	else if (State != EZombieState::Attack)
	{
		State = EZombieState::Chase;
	}
	OnSpottedPlayer.Broadcast(this, LastKnown);
}

bool AZombie::IsHead(const FVector& Point) const
{
	return Point.Z - GetFeetLocation().Z >= HeadHeight;
}

FVector AZombie::GetFeetLocation() const
{
	return GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

void AZombie::Freeze()
{
	if (State != EZombieState::Dead)
	{
		Halt();
		GetCharacterMovement()->StopMovementImmediately();
		GetCharacterMovement()->DisableMovement();
		SetActorTickEnabled(false);
	}
}

void AZombie::SetIdle(float Seconds)
{
	Halt();
	State = EZombieState::Wander;
	IdleLeft = Seconds;
}

void AZombie::Die(const FVector& Push)
{
	State = EZombieState::Dead;
	Halt();
	PlayVoice(DeathSounds);
	SetActorTickEnabled(false);
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->DisableMovement();
	if (AI)
	{
		AI->UnPossess();
	}

	// El cuerpo cae con física y queda en el mapa, sin estorbar.
	USkeletalMeshComponent* Body = GetMesh();
	if (Body->GetPhysicsAsset())
	{
		Body->bEnableUpdateRateOptimizations = false;
		Body->SetCollisionProfileName(TEXT("Ragdoll"));
		Body->SetCollisionResponseToChannel(ECC_Weapon, ECR_Ignore);
		Body->SetCollisionResponseToChannel(ECC_Interact, ECR_Ignore);
		Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Body->SetSimulatePhysics(true);
		Body->SetPhysicsLinearVelocity(Push * 0.6f);
	}
}

// --- Sentidos ---

void AZombie::UpdateSenses(float Elapsed)
{
	bSeesPlayer = CanSeePlayer();
	if (bSeesPlayer)
	{
		SeenFor += Elapsed;
		UnseenFor = 0.f;
		LastKnown = Player->GetFeetLocation();
		if (SeenFor >= ReactionTime && (State == EZombieState::Wander || State == EZombieState::Investigate))
		{
			State = EZombieState::Chase;
			PlayVoice(SpottedSounds);
			OnSpottedPlayer.Broadcast(this, LastKnown);
		}
		return;
	}

	SeenFor = 0.f;
	UnseenFor += Elapsed;
	const bool bHears = DistanceToPlayer() <= Player->GetNoiseRadius();
	if (bHears || Player->GetFlashlight()->Illuminates(GetFeetLocation() + FVector(0.f, 0.f, EyeHeight)))
	{
		LastKnown = Player->GetFeetLocation();
		Investigate(LastKnown);
	}
}

bool AZombie::CanSeePlayer() const
{
	FVector ToPlayer = Player->GetFeetLocation() - GetFeetLocation();
	const float Distance = ToPlayer.Size();
	if (Distance > GetCurrentSightRange())
	{
		return false;
	}
	if (Distance > TouchRange && State != EZombieState::Attack)
	{
		ToPlayer.Z = 0.f;
		const float MinCos = FMath::Cos(FMath::DegreesToRadians(SightAngle / 2.f));
		if ((GetActorForwardVector() | ToPlayer.GetSafeNormal()) < MinCos)
		{
			return false;
		}
	}
	return HasLineTo(Player->GetEyeLocation()) || HasLineTo(Player->GetChestLocation());
}

float AZombie::GetCurrentSightRange() const
{
	if (Player->GetFlashlight()->IsOn())
	{
		return SightRange * Player->GetFlashlight()->SightMultiplier;
	}
	return Player->bIsCrouched ? SightRange * 0.5f : SightRange;
}

bool AZombie::HasLineTo(const FVector& Point) const
{
	// Los personajes no tapan el canal Visibility: si algo se cruza, es una pared.
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(ZombieSight), false, this);
	return !GetWorld()->LineTraceTestByChannel(GetFeetLocation() + FVector(0.f, 0.f, EyeHeight), Point, ECC_Visibility, Params);
}

float AZombie::DistanceToPlayer() const
{
	return FVector::Dist(GetFeetLocation(), Player->GetFeetLocation());
}

// --- Qué hace en cada estado ---

void AZombie::TickWander(float DeltaSeconds)
{
	if (IdleLeft > 0.f)
	{
		IdleLeft -= DeltaSeconds;
		if (IdleLeft <= 0.f)
		{
			const FVector2D Offset = FMath::RandPointInCircle(WanderRadius);
			TravelTime = 0.f;
			GoTo(Home + FVector(Offset, 0.f), WanderSpeed);
		}
	}
	else if (HasArrived(DeltaSeconds))
	{
		Halt();
		IdleLeft = FMath::FRandRange(1.f, 5.f);
	}
}

void AZombie::TickInvestigate(float DeltaSeconds)
{
	if (HasArrived(DeltaSeconds))
	{
		StartWander();
	}
}

void AZombie::TickChase()
{
	if (bSeesPlayer && DistanceToPlayer() <= AttackRange)
	{
		StartAttack();
		return;
	}
	if (UnseenFor > MemoryTime)
	{
		State = EZombieState::Investigate;
		TravelTime = 0.f;
		GoTo(LastKnown, InvestigateSpeed);
		return;
	}
	// Solo recalcula el camino si el objetivo se movió.
	if (!bHasGoal || FVector::Dist(Goal, LastKnown) > 30.f || GetCharacterMovement()->MaxWalkSpeed != ChaseSpeed)
	{
		GoTo(LastKnown, ChaseSpeed);
	}
}

void AZombie::TickAttack(float DeltaSeconds)
{
	AttackTime += DeltaSeconds;
	FacePlayer(DeltaSeconds);
	const float Distance = DistanceToPlayer();
	if (!bHasStruck && AttackTime >= AttackWindup)
	{
		bHasStruck = true;
		if (CanSeePlayer() && Distance <= HitRange)
		{
			Player->ReceiveDamage(Damage);
		}
	}
	if (State != EZombieState::Attack)
	{
		return;
	}

	if (AttackTime >= AttackWindup + AttackCooldown)
	{
		State = EZombieState::Chase;
		bHasGoal = false;
	}
	else if (bHasStruck || Distance < LungeStop || LungeSpeed <= 0.f)
	{
		if (bHasGoal)
		{
			Halt();
		}
	}
	else if (!bHasGoal || FVector::Dist(Goal, Player->GetFeetLocation()) > 30.f)
	{
		GoTo(Player->GetFeetLocation(), LungeSpeed);
	}
}

void AZombie::StartWander()
{
	Halt();
	State = EZombieState::Wander;
	IdleLeft = FMath::FRandRange(1.5f, 4.f);
}

void AZombie::StartAttack()
{
	Halt();
	State = EZombieState::Attack;
	AttackTime = 0.f;
	bHasStruck = false;
	PlayVoice(AttackSounds);
	PlayAnimation(AttackAnimations, AttackWindup + AttackCooldown);
}

// --- Movimiento ---

void AZombie::GoTo(const FVector& Destination, float Speed)
{
	Goal = Destination;
	bHasGoal = true;
	GetCharacterMovement()->MaxWalkSpeed = Speed;
	if (AI)
	{
		AI->MoveToLocation(Destination, ArriveDistance, false, true, true, false);
	}
}

void AZombie::Halt()
{
	bHasGoal = false;
	if (AI)
	{
		AI->StopMovement();
	}
}

bool AZombie::HasArrived(float DeltaSeconds)
{
	TravelTime += DeltaSeconds;
	return !AI || AI->GetMoveStatus() == EPathFollowingStatus::Idle || TravelTime > GiveUpTime;
}

void AZombie::FacePlayer(float DeltaSeconds)
{
	const FVector ToPlayer = Player->GetActorLocation() - GetActorLocation();
	const FRotator Target(0.f, ToPlayer.Rotation().Yaw, 0.f);
	SetActorRotation(FMath::RInterpConstantTo(GetActorRotation(), Target, DeltaSeconds, TurnSpeed));
}

// --- Sonido y animación ---

void AZombie::UpdateSounds(float DeltaSeconds)
{
	GroanLeft -= DeltaSeconds;
	if (GroanLeft <= 0.f)
	{
		GroanLeft = State == EZombieState::Chase ? FMath::FRandRange(2.f, 5.f) : FMath::FRandRange(5.f, 12.f);
		if (!Voice->IsPlaying())
		{
			PlayVoice(GroanSounds);
		}
	}

	StepDistance += GetVelocity().Size2D() * DeltaSeconds;
	if (StepDistance >= StepLength)
	{
		StepDistance = 0.f;
		// Los pasos se oyen a 15 m; más lejos ni se reproducen.
		USoundBase* Sound = DistanceToPlayer() < 1500.f ? UGameSounds::Pick(StepSounds) : nullptr;
		if (Sound)
		{
			Steps->SetSound(Sound);
			Steps->SetVolumeMultiplier(0.5f);
			Steps->SetPitchMultiplier(FMath::FRandRange(0.9f, 1.1f));
			Steps->Play();
		}
	}
}

void AZombie::PlayVoice(const TArray<TObjectPtr<USoundBase>>& Options)
{
	if (USoundBase* Sound = UGameSounds::Pick(Options))
	{
		Voice->SetSound(Sound);
		Voice->SetPitchMultiplier(OwnPitch);
		Voice->Play();
	}
}

void AZombie::PlayAnimation(const TArray<TObjectPtr<UAnimSequenceBase>>& Options, float Seconds)
{
	UAnimInstance* Animation = GetMesh()->GetAnimInstance();
	if (!Animation || Options.IsEmpty())
	{
		return;
	}
	if (UAnimSequenceBase* Sequence = Options[FMath::RandHelper(Options.Num())])
	{
		const float Rate = FMath::Clamp(Sequence->GetPlayLength() / Seconds, 0.6f, 2.f);
		Animation->PlaySlotAnimationAsDynamicMontage(Sequence, AnimationSlot, 0.1f, 0.2f, Rate);
	}
}
