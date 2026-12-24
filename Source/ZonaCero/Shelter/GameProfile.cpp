#include "Shelter/GameProfile.h"
#include "ZonaCero.h"
#include "Loot/GridInventory.h"
#include "Loot/ItemData.h"
#include "Loot/LootItem.h"
#include "Engine/GameInstance.h"
#include "HAL/FileManager.h"
#include "JsonObjectConverter.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"

UGameProfile* UGameProfile::Get(const UObject* WorldContext)
{
	const UGameInstance* GameInstance = UGameplayStatics::GetGameInstance(WorldContext);
	return GameInstance ? GameInstance->GetSubsystem<UGameProfile>() : nullptr;
}

FString UGameProfile::GetDefaultPath()
{
	FString Other; // Las pruebas usan otra, para no tocar la de verdad.
	if (FParse::Value(FCommandLine::Get(), TEXT("Partida="), Other))
	{
		return Other;
	}
	return FPaths::ProjectSavedDir() / TEXT("SaveGames/partida.json");
}

void UGameProfile::OpenGame(const FString& NewPath, const FIntPoint& StashSize, const FIntPoint& NewBackpackSize)
{
	Path = NewPath;
	BackpackSize = NewBackpackSize;
	Money = 0;
	Stash = UGridInventory::Create(this, StashSize);
	Backpack = UGridInventory::Create(this, BackpackSize);

	IFileManager& Files = IFileManager::Get();
	const FString Temporary = Path + TEXT(".tmp");
	if (!Files.FileExists(*Path) && Files.FileExists(*Temporary))
	{
		// El juego se cortó justo al reemplazar el archivo: lo último está en el temporal.
		Files.Move(*Path, *Temporary);
	}
	if (!Files.FileExists(*Path))
	{
		return;
	}
	FString Text;
	FSavedGame Saved;
	if (!FFileHelper::LoadFileToString(Text, *Path) || !FJsonObjectConverter::JsonObjectStringToUStruct(Text, &Saved))
	{
		// Se aparta en vez de pisarlo, por si se puede rescatar.
		UE_LOG(LogZonaCero, Warning, TEXT("La partida guardada está dañada; queda una copia en %s.roto"), *Path);
		Files.Move(*(Path + TEXT(".roto")), *Path);
		return;
	}
	Money = FMath::Max(Saved.Money, 0);
	Fill(Stash, Saved.Stash);
	Fill(Backpack, Saved.Backpack);
}

void UGameProfile::CloseGame()
{
	Path.Empty();
}

bool UGameProfile::SaveGame() const
{
	if (!IsOpen())
	{
		return false;
	}
	FSavedGame Saved;
	Saved.Money = Money;
	Saved.Stash = Describe(Stash);
	Saved.Backpack = Describe(Backpack);

	// Se escribe aparte y se reemplaza al final: un corte a mitad no arruina la partida.
	FString Text;
	const FString Temporary = Path + TEXT(".tmp");
	const bool bSaved = FJsonObjectConverter::UStructToJsonObjectString(Saved, Text)
		&& FFileHelper::SaveStringToFile(Text, *Temporary, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM)
		&& IFileManager::Get().Move(*Path, *Temporary);
	if (!bSaved)
	{
		UE_LOG(LogZonaCero, Error, TEXT("No se pudo guardar la partida en %s"), *Path);
	}
	return bSaved;
}

void UGameProfile::Sell(ULootItem* Item, UGridInventory* From)
{
	if (From->Contains(Item))
	{
		Money += Item->GetValue();
		From->Remove(Item);
	}
}

bool UGameProfile::CanBuy(UItemData* Data, int32 Amount, int32 UnitPrice) const
{
	if (!Data || Money < Amount * UnitPrice)
	{
		return false;
	}
	const ULootItem* Pack = ULootItem::Create(Data, Amount);
	return Backpack->HasRoomFor(Pack) || Stash->HasRoomFor(Pack);
}

void UGameProfile::Buy(UItemData* Data, int32 Amount, int32 UnitPrice)
{
	if (CanBuy(Data, Amount, UnitPrice))
	{
		ULootItem* Pack = ULootItem::Create(Data, Amount);
		const int32 Left = Backpack->Add(Pack) || Stash->Add(Pack) ? 0 : Pack->Amount;
		Money -= (Amount - Left) * UnitPrice;
	}
}

void UGameProfile::FinishRaid(bool bExtracted)
{
	if (!IsOpen())
	{
		return;
	}
	if (!bExtracted)
	{
		// Una mochila nueva: la pantalla final todavía muestra lo que había en la otra.
		Backpack = UGridInventory::Create(this, BackpackSize);
	}
	SaveGame();
}

TArray<FSavedItem> UGameProfile::Describe(const UGridInventory* Grid)
{
	TArray<FSavedItem> All;
	for (const ULootItem* Item : Grid->GetItems())
	{
		FSavedItem& Saved = All.AddDefaulted_GetRef();
		Saved.Item = Item->Data->GetPathName();
		Saved.X = Item->Cell.X;
		Saved.Y = Item->Cell.Y;
		Saved.bRotated = Item->bRotated;
		Saved.Amount = Item->Amount;
		Saved.Loaded = Item->Loaded;
	}
	return All;
}

void UGameProfile::Fill(UGridInventory* Grid, const TArray<FSavedItem>& Saved)
{
	for (const FSavedItem& Entry : Saved)
	{
		UItemData* Data = Cast<UItemData>(FSoftObjectPath(Entry.Item).TryLoad());
		if (!Data)
		{
			UE_LOG(LogZonaCero, Warning, TEXT("La partida tiene un objeto que ya no existe: %s"), *Entry.Item);
			continue;
		}
		ULootItem* Item = ULootItem::Create(Data, FMath::Clamp(Entry.Amount, 1, Data->MaxStack), FMath::Clamp(Entry.Loaded, 0, Data->Magazine));
		// Si cambió de tamaño y ya no entra ahí, va al primer hueco; si no hay, se vende.
		if (!Grid->Place(Item, FIntPoint(Entry.X, Entry.Y), Entry.bRotated) && !Grid->Add(Item) && !Stash->Add(Item))
		{
			UE_LOG(LogZonaCero, Warning, TEXT("No hay lugar para un objeto guardado y se vendió: %s"), *Entry.Item);
			Money += Item->GetValue();
		}
	}
}
