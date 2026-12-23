#include "Loot/LootItem.h"
#include "Loot/ItemData.h"

FString FormatMoney(int32 Amount)
{
	FString Digits = FString::FromInt(Amount);
	for (int32 Index = Digits.Len() - 3; Index > 0; Index -= 3)
	{
		Digits.InsertAt(Index, TEXT('.'));
	}
	return TEXT("$") + Digits;
}

ULootItem* ULootItem::Create(UItemData* Data, int32 Amount, int32 Loaded)
{
	check(Data);
	ULootItem* Item = NewObject<ULootItem>();
	Item->Data = Data;
	Item->Amount = Amount;
	Item->Loaded = Loaded;
	return Item;
}

ULootItem* ULootItem::CreateFound(UItemData* Data)
{
	const int32 Loaded = Data->Magazine > 0 ? FMath::RandRange(1, FMath::Max(Data->Magazine / 2, 1)) : 0;
	return Create(Data, FMath::RandRange(Data->FoundMin, FMath::Max(Data->FoundMin, Data->FoundMax)), Loaded);
}

int32 ULootItem::GetValue() const
{
	return Data->Value * Amount;
}

FText ULootItem::GetLabel() const
{
	const FString Name = Data->DisplayName.ToString();
	if (Data->Magazine > 0)
	{
		return FText::FromString(FString::Printf(TEXT("%s %d/%d"), *Name, Loaded, Data->Magazine));
	}
	return Data->MaxStack > 1 ? FText::FromString(FString::Printf(TEXT("%s x%d"), *Name, Amount)) : Data->DisplayName;
}

FIntPoint ULootItem::GetSize(bool bWhenRotated) const
{
	return bWhenRotated ? FIntPoint(Data->Size.Y, Data->Size.X) : Data->Size;
}
