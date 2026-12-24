#include "Loot/LootContainer.h"
#include "ZonaCero.h"
#include "Audio/GameSounds.h"
#include "Loot/GridInventory.h"
#include "Loot/ItemData.h"
#include "Loot/LootItem.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "UObject/ConstructorHelpers.h"

ALootContainer::ALootContainer()
{
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// Modelo provisorio: una caja con una manija. Se reemplaza desde el Blueprint.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(RootComponent);
	Body->SetStaticMesh(Cube.Object);
	Body->SetRelativeLocation(FVector(0.f, 0.f, 50.f));

	Handle = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Handle"));
	Handle->SetupAttachment(RootComponent);
	Handle->SetStaticMesh(Cube.Object);
	Handle->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ALootContainer::BeginPlay()
{
	Super::BeginPlay();
	SearchLeft = SearchSeconds;
	Inventory = UGridInventory::Create(this, GridSize);
	FillWithLoot();
}

void ALootContainer::Search(float DeltaSeconds)
{
	if (IsSearched())
	{
		return;
	}
	SearchLeft = FMath::Max(SearchLeft - DeltaSeconds, 0.f);
	RustleLeft -= DeltaSeconds;
	if (RustleLeft <= 0.f && !IsSearched())
	{
		RustleLeft = FMath::FRandRange(0.45f, 0.75f);
		UGameSounds::Play(this, SearchSounds, 0.4f);
	}
}

void ALootContainer::PlayOpenSound()
{
	RustleLeft = 0.5f; // Primero se oye abrir.
	UGameSounds::Play(this, OpenSounds, 0.6f);
}

void ALootContainer::FillWithLoot()
{
	Inventory->Empty();
	const int32 Amount = FMath::RandRange(MinItems, FMath::Max(MinItems, MaxItems));
	for (int32 Index = 0; Index < Amount; ++Index)
	{
		if (UItemData* Data = Pick())
		{
			Inventory->Add(ULootItem::CreateFound(Data));
		}
	}
}

UItemData* ALootContainer::Pick() const
{
	float Total = 0.f;
	for (const UItemData* Data : Loot)
	{
		Total += Data ? Data->Frequency : 0.f;
	}
	if (Total <= 0.f)
	{
		UE_LOG(LogZonaCero, Warning, TEXT("%s no tiene objetos en la lista Loot."), *GetName());
		return nullptr;
	}
	float Roll = FMath::FRand() * Total;
	UItemData* Picked = nullptr;
	for (UItemData* Data : Loot)
	{
		if (Data && Data->Frequency > 0.f)
		{
			Picked = Data;
			Roll -= Data->Frequency;
			if (Roll < 0.f)
			{
				break;
			}
		}
	}
	return Picked;
}
