#include "Zombies/Horde.h"
#include "ZonaCero.h"
#include "Zombies/Zombie.h"
#include "Components/BillboardComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "NavigationSystem.h"

AHorde::AHorde()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
#if WITH_EDITORONLY_DATA
	// Ícono para encontrarla en el editor.
	if (UBillboardComponent* Icon = CreateEditorOnlyDefaultSubobject<UBillboardComponent>(TEXT("Icon")))
	{
		Icon->SetupAttachment(RootComponent);
		Icon->SetRelativeLocation(FVector(0.f, 0.f, 100.f));
	}
#endif
}

void AHorde::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bSpawned)
	{
		// La malla de navegación se calcula al cargar el mapa; hay que esperarla.
		if (IsNavigationReady())
		{
			SpawnAll();
		}
		else if (WaitedForNavigation < 10.f && (WaitedForNavigation += DeltaSeconds) >= 10.f)
		{
			UE_LOG(LogZonaCero, Warning, TEXT("%s no puede crear zombies: no hay navegación cerca. ¿Está dentro del NavMeshBoundsVolume?"), *GetName());
		}
		return;
	}

	RoamLeft -= DeltaSeconds;
	if (RoamLeft <= 0.f)
	{
		RoamLeft = RoamInterval * FMath::FRandRange(0.7f, 1.3f);
		const FVector Destination = RandomReachablePoint(RoamRadius);
		for (AZombie* Zombie : Zombies)
		{
			if (Zombie)
			{
				Zombie->Home = Destination;
			}
		}
	}
}

bool AHorde::IsNavigationReady() const
{
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Point;
	return Navigation && !Navigation->IsNavigationBuildInProgress()
		&& Navigation->ProjectPointToNavigation(GetActorLocation(), Point, FVector(100.f, 100.f, 100.f));
}

void AHorde::SpawnAll()
{
	bSpawned = true;
	RoamLeft = RoamInterval * FMath::FRandRange(0.3f, 1.f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const TSubclassOf<AZombie> Class = PickClass();
		if (!Class)
		{
			UE_LOG(LogZonaCero, Warning, TEXT("%s no tiene asignado ZombieClass."), *GetName());
			return;
		}
		const float HalfHeight = Class.GetDefaultObject()->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		const FVector Location = RandomReachablePoint(SpawnRadius) + FVector(0.f, 0.f, HalfHeight + 5.f);
		FActorSpawnParameters Params;
		Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		if (AZombie* Zombie = GetWorld()->SpawnActor<AZombie>(Class, Location, FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), Params))
		{
			Zombie->Home = GetActorLocation();
			Zombie->OnSpottedPlayer.AddUObject(this, &AHorde::OnSpottedPlayer);
			Zombies.Add(Zombie);
		}
	}
}

TSubclassOf<AZombie> AHorde::PickClass() const
{
	float Roll = FMath::FRand();
	for (const TPair<TSubclassOf<AZombie>, float>& Special : Specials)
	{
		Roll -= Special.Value;
		if (Roll < 0.f)
		{
			return Special.Key;
		}
	}
	return ZombieClass;
}

/** Solo lugares a los que se llega caminando: descarta techos. */
FVector AHorde::RandomReachablePoint(float Radius) const
{
	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Point;
	if (Navigation && Navigation->GetRandomReachablePointInRadius(GetActorLocation(), Radius, Point))
	{
		return Point.Location;
	}
	return GetActorLocation();
}

void AHorde::OnSpottedPlayer(AZombie* Spotter, const FVector& At)
{
	for (AZombie* Zombie : Zombies)
	{
		if (Zombie && Zombie != Spotter && Zombie->GetDistanceTo(Spotter) <= AlertRadius)
		{
			Zombie->Investigate(At);
		}
	}
}
