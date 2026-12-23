#include "Loot/GridInventory.h"
#include "Loot/ItemData.h"
#include "Loot/LootItem.h"

namespace
{
	bool CanMerge(const ULootItem* Item, const ULootItem* Into)
	{
		return Item != Into && Item->Data == Into->Data && Into->Amount < Into->Data->MaxStack;
	}
}

UGridInventory* UGridInventory::Create(UObject* Owner, const FIntPoint& Size)
{
	UGridInventory* Inventory = NewObject<UGridInventory>(Owner);
	Inventory->Size = Size;
	return Inventory;
}

int32 UGridInventory::GetTotalValue() const
{
	int32 Total = 0;
	for (const ULootItem* Item : Items)
	{
		Total += Item->GetValue();
	}
	return Total;
}

int32 UGridInventory::Count(const UItemData* Data) const
{
	int32 Total = 0;
	for (const ULootItem* Item : Items)
	{
		Total += Item->Data == Data ? Item->Amount : 0;
	}
	return Total;
}

bool UGridInventory::Contains(const ULootItem* Item) const
{
	return Items.Contains(Item);
}

ULootItem* UGridInventory::ItemAt(const FIntPoint& Cell) const
{
	for (ULootItem* Item : Items)
	{
		if (FIntRect(Item->Cell, Item->Cell + Item->GetSize()).Contains(Cell))
		{
			return Item;
		}
	}
	return nullptr;
}

ULootItem* UGridInventory::First(const UItemData* Data) const
{
	for (ULootItem* Item : Items)
	{
		if (Item->Data == Data)
		{
			return Item;
		}
	}
	return nullptr;
}

bool UGridInventory::CanPlace(const ULootItem* Item, const FIntPoint& Cell, bool bRotated) const
{
	const FIntPoint End = Cell + Item->GetSize(bRotated);
	if (Cell.X < 0 || Cell.Y < 0 || End.X > Size.X || End.Y > Size.Y)
	{
		return false;
	}
	for (const ULootItem* Other : Items)
	{
		const FIntPoint OtherEnd = Other->Cell + Other->GetSize();
		if (Other != Item && Cell.X < OtherEnd.X && Other->Cell.X < End.X && Cell.Y < OtherEnd.Y && Other->Cell.Y < End.Y)
		{
			return false;
		}
	}
	return true;
}

bool UGridInventory::FindRoom(const ULootItem* Item, FIntPoint& OutCell, bool& bOutRotated) const
{
	for (const bool bRotated : { Item->bRotated, !Item->bRotated })
	{
		for (int32 Y = 0; Y < Size.Y; ++Y)
		{
			for (int32 X = 0; X < Size.X; ++X)
			{
				if (CanPlace(Item, FIntPoint(X, Y), bRotated))
				{
					OutCell = FIntPoint(X, Y);
					bOutRotated = bRotated;
					return true;
				}
			}
		}
	}
	return false;
}

bool UGridInventory::HasRoomFor(const ULootItem* Item) const
{
	for (const ULootItem* Other : Items)
	{
		if (CanMerge(Item, Other))
		{
			return true;
		}
	}
	FIntPoint Cell;
	bool bRotated;
	return FindRoom(Item, Cell, bRotated);
}

bool UGridInventory::Merge(ULootItem* Item, ULootItem* Into)
{
	const int32 Amount = FMath::Min(Item->Amount, Into->Data->MaxStack - Into->Amount);
	Into->Amount += Amount;
	Item->Amount -= Amount;
	return Item->Amount == 0;
}

bool UGridInventory::Add(ULootItem* Item)
{
	bool bMerged = false;
	for (ULootItem* Other : Items)
	{
		if (CanMerge(Item, Other))
		{
			bMerged = true;
			if (Merge(Item, Other))
			{
				OnChanged.Broadcast();
				return true;
			}
		}
	}
	FIntPoint Cell;
	bool bRotated;
	const bool bPlaced = FindRoom(Item, Cell, bRotated);
	if (bPlaced)
	{
		Item->Cell = Cell;
		Item->bRotated = bRotated;
		Items.Add(Item);
	}
	if (bPlaced || bMerged)
	{
		OnChanged.Broadcast();
	}
	return bPlaced;
}

bool UGridInventory::Place(ULootItem* Item, const FIntPoint& Cell, bool bRotated)
{
	if (!CanPlace(Item, Cell, bRotated))
	{
		return false;
	}
	Item->Cell = Cell;
	Item->bRotated = bRotated;
	Items.Add(Item);
	OnChanged.Broadcast();
	return true;
}

void UGridInventory::Remove(ULootItem* Item)
{
	if (Items.RemoveSingle(Item) > 0)
	{
		OnChanged.Broadcast();
	}
}

int32 UGridInventory::Take(const UItemData* Data, int32 Wanted)
{
	int32 Taken = 0;
	while (Taken < Wanted)
	{
		ULootItem* Item = First(Data);
		if (!Item)
		{
			break;
		}
		const int32 Amount = FMath::Min(Wanted - Taken, Item->Amount);
		Item->Amount -= Amount;
		Taken += Amount;
		if (Item->Amount == 0)
		{
			Items.RemoveSingle(Item);
		}
	}
	if (Taken > 0)
	{
		OnChanged.Broadcast();
	}
	return Taken;
}

void UGridInventory::Empty()
{
	Items.Empty();
	OnChanged.Broadcast();
}

bool UGridInventory::Transfer(ULootItem* Item, UGridInventory* Target)
{
	if (Target == this || !Contains(Item))
	{
		return false;
	}
	const bool bAdded = Target->Add(Item);
	if (bAdded)
	{
		Items.RemoveSingle(Item);
	}
	OnChanged.Broadcast(); // Aunque no entre todo, la pila puede haber bajado.
	return bAdded;
}

bool UGridInventory::Move(ULootItem* Item, UGridInventory* Target, const FIntPoint& Cell, bool bRotated)
{
	if (!Contains(Item)) // Una recarga pudo gastarlo mientras se arrastraba.
	{
		return false;
	}
	ULootItem* Other = Target->ItemAt(Cell);
	if (Other && CanMerge(Item, Other))
	{
		if (Merge(Item, Other))
		{
			Items.RemoveSingle(Item);
		}
	}
	else if (Target->CanPlace(Item, Cell, bRotated))
	{
		Item->Cell = Cell;
		Item->bRotated = bRotated;
		if (Target != this)
		{
			Items.RemoveSingle(Item);
			Target->Items.Add(Item);
		}
	}
	else
	{
		return false;
	}
	OnChanged.Broadcast();
	if (Target != this)
	{
		Target->OnChanged.Broadcast();
	}
	return true;
}
