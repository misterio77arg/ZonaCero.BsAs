#include "Loot/GroundItem.h"
#include "ZonaCero.h"
#include "Audio/GameSounds.h"
#include "Loot/GridInventory.h"
#include "Loot/ItemData.h"
#include "Loot/LootItem.h"
#include "Player/Survivor.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float CellSize = 20.f; // Centímetros por casilla.
	constexpr float Height = 12.f;
	constexpr float MinTouchSize = 35.f; // Para que lo chico también se pueda apuntar.
	constexpr float DropDistance = 80.f;
	constexpr float WallMargin = 25.f;
	constexpr float Spacing = 40.f;
}

AGroundItem::AGroundItem()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	Touch = CreateDefaultSubobject<UBoxComponent>(TEXT("Touch"));
	Touch->SetupAttachment(RootComponent);
	Touch->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Touch->SetCollisionResponseToAllChannels(ECR_Ignore);
	Touch->SetCollisionResponseToChannel(ECC_Interact, ECR_Block);
	Touch->SetCanEverAffectNavigation(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetStaticMesh(Cube.Object);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCanEverAffectNavigation(false);
}

void AGroundItem::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	if (!Data)
	{
		return;
	}
	const FVector Size(Data->Size.Y * CellSize, Data->Size.X * CellSize, Height);
	Body->SetRelativeLocation(FVector(0.f, 0.f, Height / 2.f));
	Body->SetRelativeScale3D(Size / 100.f);
	if (Material)
	{
		Body->SetMaterial(0, Material);
		Body->CreateDynamicMaterialInstance(0)->SetVectorParameterValue(TEXT("Color"), Data->Color);
	}
	const FVector TouchSize = Size.ComponentMax(FVector(MinTouchSize, MinTouchSize, Height * 1.5f));
	Touch->SetBoxExtent(TouchSize / 2.f);
	Touch->SetRelativeLocation(FVector(0.f, 0.f, TouchSize.Z / 2.f));
}

void AGroundItem::BeginPlay()
{
	Super::BeginPlay();
	if (Item)
	{
		return;
	}
	if (!Data)
	{
		UE_LOG(LogZonaCero, Warning, TEXT("%s no tiene elegido qué objeto es (Data)."), *GetName());
		Destroy();
		return;
	}
	Item = ULootItem::Create(Data, FMath::Min(Amount, Data->MaxStack), FMath::Min(Loaded, Data->Magazine));
}

AGroundItem* AGroundItem::Drop(ULootItem* Dropped, ASurvivor* Survivor)
{
	const FTransform Place(FRotator(0.f, FMath::FRandRange(0.f, 360.f), 0.f), FindSpot(Survivor));
	UClass* Class = Survivor->GroundItemClass ? Survivor->GroundItemClass.Get() : StaticClass();
	AGroundItem* Ground = Survivor->GetWorld()->SpawnActorDeferred<AGroundItem>(
		Class, Place, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	Ground->Item = Dropped;
	Ground->Data = Dropped->Data;
	Ground->FinishSpawning(Place);
	UGameSounds::Play(Survivor, UGameSounds::Get()->Drop, 0.5f);
	return Ground;
}

bool AGroundItem::PickUp(UGridInventory* Backpack)
{
	if (!Backpack->Add(Item))
	{
		return false;
	}
	UGameSounds::Play(this, UGameSounds::Get()->PickUp, 0.5f);
	Destroy();
	return true;
}

/** Prueba varios lugares y se queda con el más despejado de otros objetos. */
FVector AGroundItem::FindSpot(const ASurvivor* Survivor)
{
	FVector Best = Survivor->GetFeetLocation();
	float BestGap = -1.f;
	for (const float Degrees : { 0.f, 30.f, -30.f, 60.f, -60.f, 90.f, -90.f })
	{
		const FVector Spot = FloorTowards(Survivor, Degrees);
		float Gap = Spacing;
		for (const AGroundItem* Other : TActorRange<AGroundItem>(Survivor->GetWorld()))
		{
			Gap = FMath::Min(Gap, float(FVector::Dist(Other->GetActorLocation(), Spot)));
		}
		if (Gap > BestGap)
		{
			Best = Spot;
			BestGap = Gap;
		}
		if (Gap >= Spacing)
		{
			break;
		}
	}
	return Best;
}

FVector AGroundItem::FloorTowards(const ASurvivor* Survivor, float Degrees)
{
	const UWorld* World = Survivor->GetWorld();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(DropItem), false, Survivor);
	const FVector From = Survivor->GetChestLocation();
	const FVector Direction = Survivor->GetActorForwardVector().RotateAngleAxis(Degrees, FVector::UpVector);
	float Reach = DropDistance;
	FHitResult Hit;
	if (World->LineTraceSingleByChannel(Hit, From, From + Direction * (DropDistance + WallMargin), ECC_Visibility, Params))
	{
		Reach = FMath::Max(Hit.Distance - WallMargin, 0.f);
	}
	const FVector Above = From + Direction * Reach;
	return World->LineTraceSingleByChannel(Hit, Above, Above - FVector(0.f, 0.f, 2000.f), ECC_Visibility, Params)
		? Hit.ImpactPoint : Survivor->GetFeetLocation();
}
