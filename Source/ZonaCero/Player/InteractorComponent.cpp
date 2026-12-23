#include "Player/InteractorComponent.h"
#include "ZonaCero.h"
#include "Loot/GroundItem.h"
#include "Loot/LootContainer.h"
#include "Engine/World.h"

UInteractorComponent::UInteractorComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
}

void UInteractorComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	Refresh();
}

void UInteractorComponent::Refresh()
{
	const FVector From = GetComponentLocation();
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(Interact), false, GetOwner());
	FHitResult Hit;
	GetWorld()->LineTraceSingleByChannel(Hit, From, From + GetForwardVector() * Reach, ECC_Interact, Params);
	Container = Cast<ALootContainer>(Hit.GetActor());
	GroundItem = Cast<AGroundItem>(Hit.GetActor());
}
