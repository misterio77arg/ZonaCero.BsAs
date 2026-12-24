#include "Raid/ExtractionZone.h"
#include "ZonaCero.h"
#include "Audio/GameSounds.h"
#include "Player/Survivor.h"
#include "Components/BoxComponent.h"

AExtractionZone::AExtractionZone()
{
	PrimaryActorTick.bCanEverTick = true;
	Area = CreateDefaultSubobject<UBoxComponent>(TEXT("Area"));
	Area->SetBoxExtent(FVector(300.f, 300.f, 150.f));
	Area->SetCollisionProfileName(TEXT("Trigger"));
	// El perfil Trigger frena los canales propios: sin esto no se podría disparar ni agarrar nada adentro.
	Area->SetCollisionResponseToChannel(ECC_Weapon, ECR_Ignore);
	Area->SetCollisionResponseToChannel(ECC_Interact, ECR_Ignore);
	Area->SetCanEverAffectNavigation(false);
	Area->ShapeColor = FColor::Green;
	RootComponent = Area;
}

void AExtractionZone::BeginPlay()
{
	Super::BeginPlay();
	TimeLeft = HoldSeconds;
	Area->OnComponentBeginOverlap.AddDynamic(this, &AExtractionZone::OnBeginOverlap);
	Area->OnComponentEndOverlap.AddDynamic(this, &AExtractionZone::OnEndOverlap);
}

void AExtractionZone::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bPlayerInside)
	{
		return;
	}
	const int32 SecondsBefore = FMath::CeilToInt32(TimeLeft);
	TimeLeft = FMath::Max(TimeLeft - DeltaSeconds, 0.f);
	if (TimeLeft > 0.f && FMath::CeilToInt32(TimeLeft) != SecondsBefore)
	{
		UGameSounds::Play(this, UGameSounds::Get()->ExtractionTick, 0.5f, 0.f);
	}
	if (TimeLeft <= 0.f)
	{
		SetActorTickEnabled(false);
		OnExtracted.Broadcast();
	}
}

void AExtractionZone::OnBeginOverlap(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComponent, int32, bool, const FHitResult&)
{
	const ASurvivor* Survivor = Cast<ASurvivor>(Other);
	if (Survivor && OtherComponent == Survivor->GetRootComponent())
	{
		SetPlayerInside(true);
	}
}

void AExtractionZone::OnEndOverlap(UPrimitiveComponent*, AActor* Other, UPrimitiveComponent* OtherComponent, int32)
{
	const ASurvivor* Survivor = Cast<ASurvivor>(Other);
	if (Survivor && OtherComponent == Survivor->GetRootComponent())
	{
		SetPlayerInside(false);
	}
}

void AExtractionZone::SetPlayerInside(bool bInside)
{
	bPlayerInside = bInside;
	TimeLeft = HoldSeconds;
}
