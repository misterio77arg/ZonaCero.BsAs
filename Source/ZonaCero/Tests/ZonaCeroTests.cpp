// Pruebas automáticas del juego. Se corren con Tools/Probar.ps1.

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Audio/GameSounds.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CapsuleComponent.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "EngineUtils.h"
#include "Engine/Engine.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/InputDeviceSubsystem.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/FileManager.h"
#include "Kismet/GameplayStatics.h"
#include "Loot/GridInventory.h"
#include "Loot/GroundItem.h"
#include "Loot/ItemData.h"
#include "Loot/LootContainer.h"
#include "Loot/LootItem.h"
#include "Misc/App.h"
#include "Misc/AutomationTest.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"
#include "DynamicRHI.h"
#include "Player/FlashlightComponent.h"
#include "Player/InteractorComponent.h"
#include "Player/Survivor.h"
#include "Raid/ExtractionZone.h"
#include "Raid/RaidGameMode.h"
#include "RenderTimer.h"
#include "Shelter/GameProfile.h"
#include "Shelter/ShelterGameMode.h"
#include "Sound/SoundBase.h"
#include "Tests/AutomationCommon.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "UI/FpsCounter.h"
#include "UI/GameOptions.h"
#include "UI/GridView.h"
#include "UI/InventoryScreen.h"
#include "ZonaCero.h"
#include "UI/MapScreen.h"
#include "UI/MenuScreens.h"
#include "UI/RaidHud.h"
#include "UI/ShelterScreen.h"
#include "UnrealClient.h"
#include "Weapons/FirearmComponent.h"
#include "Weapons/MeleeWeaponComponent.h"
#include "Zombies/Horde.h"
#include "Zombies/Zombie.h"

namespace ZonaCeroTests
{
	constexpr EAutomationTestFlags Flags = EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter;
	const TCHAR* const MapPath = TEXT("/Game/Maps/MapaPrueba");
	const TCHAR* const BasicZombie = TEXT("/Game/Blueprints/BP_Zombie.BP_Zombie_C");
	const TCHAR* const Runner = TEXT("/Game/Blueprints/BP_Corredor.BP_Corredor_C");
	const TCHAR* const Heavy = TEXT("/Game/Blueprints/BP_Gordo.BP_Gordo_C");

	TWeakObjectPtr<AZombie> Zombie;

	UWorld* World() { return AutomationCommon::GetAnyGameWorld(); }
	APlayerController* Controller() { return UGameplayStatics::GetPlayerController(World(), 0); }
	ASurvivor* Player() { return Cast<ASurvivor>(UGameplayStatics::GetPlayerPawn(World(), 0)); }
	ARaidGameMode* Raid() { return World()->GetAuthGameMode<ARaidGameMode>(); }
	float Gap() { return FVector::Dist2D(Player()->GetActorLocation(), Zombie->GetActorLocation()); }
	bool Is(EZombieState State) { return Zombie->State == State; }

	void Key(const FKey& InKey, bool bPressed)
	{
		Controller()->InputKey(FInputKeyEventArgs(nullptr, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(),
			InKey, bPressed ? IE_Pressed : IE_Released, FPlatformTime::Cycles64()));
	}
	void Press(const FKey& InKey) { Key(InKey, true); }
	void Release(const FKey& InKey) { Key(InKey, false); }

	void PlacePlayer(const FVector& Feet, float Yaw, float Pitch = 0.f)
	{
		Player()->SetActorLocation(Feet + FVector(0.f, 0.f, 92.f), false, nullptr, ETeleportType::TeleportPhysics);
		Controller()->SetControlRotation(FRotator(Pitch, Yaw, 0.f));
	}
	void PlaceZombie(const FVector& Feet)
	{
		const float Half = Zombie->GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
		Zombie->SetActorLocation(Feet + FVector(0.f, 0.f, Half + 2.f), false, nullptr, ETeleportType::TeleportPhysics);
	}

	UItemData* Data(const TCHAR* Name) { return LoadObject<UItemData>(nullptr, *FString::Printf(TEXT("/Game/Items/DA_%s.DA_%s"), Name, Name)); }
	ULootItem* Item(const TCHAR* Name, int32 Amount = 1, int32 Loaded = 0) { return ULootItem::Create(Data(Name), Amount, Loaded); }
	UGridInventory* Grid(int32 Width, int32 Height) { return UGridInventory::Create(GetTransientPackage(), FIntPoint(Width, Height)); }
	UGridInventory* Bag() { return Player()->GetBackpack(); }
	UInventoryScreen* Screen() { return Raid()->GetInventoryScreen(); }
	AShelterGameMode* Shelter() { return World()->GetAuthGameMode<AShelterGameMode>(); }

	/** El botón que lleva al centro, se llame como se llame en WBP_Mapas. */
	UMapButton* MapButton()
	{
		UMapButton* Found = nullptr;
		Shelter()->GetMapScreen()->WidgetTree->ForEachWidget([&Found](UWidget* Each)
		{
			UMapButton* Button = Cast<UMapButton>(Each);
			if (Button && Button->Map.GetAssetName() == TEXT("Centro"))
			{
				Found = Button;
			}
		});
		return Found;
	}

	UGameProfile* Profile() { return UGameProfile::Get(World()); }
	UUserWidget* TopScreen() { return Shelter() ? static_cast<UUserWidget*>(Shelter()->GetScreen()) : Screen(); }

	// Las pruebas usan un archivo propio: la partida real no se toca.
	FString TestSave() { return FPaths::ProjectSavedDir() / FString::Printf(TEXT("Pruebas/Partida_%u/partida.json"), FPlatformProcess::GetCurrentProcessId()); }
	void OpenTestGame() { Profile()->OpenGame(TestSave(), FIntPoint(10, 8), FIntPoint(5, 5)); }
	void DeleteTestSave()
	{
		// La carpeta es solo de esta prueba; así también se ve que guardar la crea si falta.
		IFileManager::Get().DeleteDirectory(*FPaths::GetPath(TestSave()), false, true);
	}

	FString Prompt() { return Raid()->GetHud()->Prompt->GetText().ToString(); }

	/** Mochila con la pistola (y balas sueltas) y nada más; la deja en la mano. */
	void GivePistol(int32 Loaded, int32 Reserve = 0)
	{
		Bag()->Empty();
		Bag()->Add(Item(TEXT("Pistola"), 1, Loaded));
		if (Reserve > 0)
		{
			Bag()->Add(Item(TEXT("Balas"), Reserve));
		}
		Player()->Equip(Player()->GetFirearm());
	}

	void LookAt(const FVector& Point)
	{
		Controller()->SetControlRotation((Point - Player()->GetEyeLocation()).Rotation());
	}

	TArray<AGroundItem*> Ground()
	{
		TArray<AGroundItem*> All;
		for (AGroundItem* Each : TActorRange<AGroundItem>(World()))
		{
			All.Add(Each);
		}
		return All;
	}

	// Teclado y mouse de la interfaz. Entran por Slate, igual que los de verdad; sin ventana visible
	// (así corre Probar.ps1) Slate no reparte el mouse, y entonces se le manda directo a la pantalla.
	void UiKey(const FKey& InKey)
	{
		const FKeyEvent Event(InKey, FModifierKeysState(), 0, false, 0, 0);
		FSlateApplication::Get().ProcessKeyDownEvent(Event);
		FSlateApplication::Get().ProcessKeyUpEvent(Event);
	}
	FVector2D MouseAt = FVector2D::ZeroVector;
	bool SlateFindsMouse()
	{
		FSlateApplication& Slate = FSlateApplication::Get();
		const bool bFound = Slate.LocateWindowUnderMouse(MouseAt, Slate.GetInteractiveTopLevelWindows()).IsValid();
		UE_LOG(LogTemp, Verbose, TEXT("ZC mouse por %s"), bFound ? TEXT("Slate") : TEXT("la pantalla"));
		return bFound;
	}
	void MouseMove(const FVector2D& Point)
	{
		const FPointerEvent Event(0, Point, MouseAt, TSet<FKey>(), EKeys::Invalid, 0.f, FModifierKeysState());
		MouseAt = Point;
		if (SlateFindsMouse())
		{
			FSlateApplication::Get().ProcessMouseMoveEvent(Event);
		}
		else
		{
			const TSharedRef<SWidget> Widget = TopScreen()->TakeWidget();
			Widget->OnMouseMove(Widget->GetCachedGeometry(), Event);
		}
	}
	void MouseButton(bool bDown, const FKey& Button = EKeys::LeftMouseButton)
	{
		const FPointerEvent Event(0, MouseAt, MouseAt, bDown ? TSet<FKey>{ Button } : TSet<FKey>(), Button, 0.f, FModifierKeysState());
		if (SlateFindsMouse())
		{
			if (bDown)
			{
				FSlateApplication::Get().ProcessMouseButtonDownEvent(nullptr, Event);
			}
			else
			{
				FSlateApplication::Get().ProcessMouseButtonUpEvent(Event);
			}
			return;
		}
		const TSharedRef<SWidget> Widget = TopScreen()->TakeWidget();
		if (bDown)
		{
			Widget->OnMouseButtonDown(Widget->GetCachedGeometry(), Event);
		}
		else
		{
			Widget->OnMouseButtonUp(Widget->GetCachedGeometry(), Event);
		}
	}
	void Click(const FVector2D& Point, const FKey& Button = EKeys::LeftMouseButton)
	{
		MouseMove(Point);
		MouseButton(true, Button);
		MouseButton(false, Button);
	}
	/** Arrastra de un punto a otro, girando en el camino si hace falta. */
	void Drag(const FVector2D& From, const FVector2D& To, bool bRotate = false)
	{
		MouseMove(From);
		MouseButton(true);
		MouseMove(From + FVector2D(40.f, 0.f));
		if (bRotate)
		{
			UiKey(EKeys::R);
		}
		MouseMove(To);
		MouseButton(false);
	}
	FVector2D CenterOf(const UGridView* View, const ULootItem* Of)
	{
		return View->PointAt(FVector2D(Of->Cell) + FVector2D(Of->GetSize()) / 2.f);
	}

	/** Encola los pasos de una prueba; cada uno espera a que termine el anterior. */
	struct FScript
	{
		FAutomationTestBase* Test;

		void Do(TFunction<void()> Action) const
		{
			Enqueue([Action = MoveTemp(Action)]() { Action(); return true; });
		}

		void Wait(float Seconds) const
		{
			Enqueue([Seconds, Start = -1.0]() mutable
			{
				const double Now = World()->GetTimeSeconds();
				if (Start < 0.0)
				{
					Start = Now;
				}
				return Now - Start >= Seconds;
			});
		}

		/** Con la partida en pausa el reloj del mundo no avanza: ahí se espera por cuadros. */
		void WaitFrames(int32 Count = 15) const
		{
			Enqueue([Count]() mutable { return --Count <= 0; });
		}

		/** Foto de la pantalla, interfaz incluida, en Saved/Pruebas. */
		void Snapshot(const TCHAR* Name) const
		{
			Do([Name]() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Pruebas/%s.png"), Name), true, false); });
			WaitFrames();
		}

		void Check(const FString& What, TFunction<bool()> Condition, TFunction<float()> Value = nullptr) const
		{
			Do([T = Test, What, Condition = MoveTemp(Condition), Value = MoveTemp(Value)]()
			{
				const FString Detail = Value ? FString::Printf(TEXT(" (%.2f)"), Value()) : FString();
				if (Condition())
				{
					UE_LOG(LogTemp, Display, TEXT("ZC OK     %s%s"), *What, *Detail);
				}
				else
				{
					T->AddError(TEXT("ZC FALLA  ") + What + Detail);
				}
			});
		}

		/** Espera hasta que se cumpla; si pasa el límite, falla. */
		void Until(const FString& What, float Limit, TFunction<bool()> Condition) const
		{
			Enqueue([T = Test, What, Limit, Condition = MoveTemp(Condition), Elapsed = 0.0]() mutable
			{
				if (Condition())
				{
					UE_LOG(LogTemp, Display, TEXT("ZC OK     %s (%.2f s)"), *What, Elapsed);
					return true;
				}
				Elapsed += FApp::GetDeltaTime();
				if (Elapsed > Limit)
				{
					T->AddError(FString::Printf(TEXT("ZC FALLA  %s: no pasó en %.0f s"), *What, Limit));
					return true;
				}
				return false;
			});
		}

		void EnterShelter() const
		{
			Do([]() { GEngine->Exec(World(), TEXT("Open /Game/Maps/Refugio")); });
			WaitForShelter();
		}

		void WaitForShelter() const
		{
			Until(TEXT("carga el refugio"), 15.f, []() { return World() && World()->HasBegunPlay() && Shelter() && Shelter()->GetScreen(); });
			Wait(0.2f);
		}

		/** Aprieta "Salir a la raid", elige el centro y saca las hordas. */
		void LeaveShelter() const
		{
			Do([]()
			{
				Shelter()->GetScreen()->StartRaidButton->OnClicked.Broadcast();
				MapButton()->OnClicked.Broadcast();
			});
			Until(TEXT("sale a la raid"), 15.f, []() { return World() && World()->HasBegunPlay() && Raid() && Player() && Raid()->GetHud(); });
			Do([]()
			{
				for (AHorde* Horde : TActorRange<AHorde>(World()))
				{
					Horde->Destroy();
				}
				for (AZombie* Each : TActorRange<AZombie>(World()))
				{
					Each->Destroy();
				}
			});
			Wait(0.1f);
		}

		void LoadMap() const
		{
			// AutomationOpenMap lo abriría ya, al armar la prueba; hay que abrirlo cuando le toca al paso.
			static TWeakObjectPtr<UWorld> Previous;
			Do([]()
			{
				Previous = World();
				GEngine->Exec(World(), *FString::Printf(TEXT("Open %s"), MapPath));
			});
			Until(TEXT("carga el mapa con jugador y navegación"), 15.f, []()
			{
				if (!World() || World() == Previous.Get() || !World()->HasBegunPlay())
				{
					return false;
				}
				UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World());
				FNavLocation Point;
				return Raid() && Player() && Navigation && !Navigation->IsNavigationBuildInProgress()
					&& Navigation->ProjectPointToNavigation(FVector(1200.f, 1200.f, 10.f), Point);
			});
		}

		/** Mapa sin hordas y con un solo zombie quieto. */
		void Setup(const TCHAR* ClassPath, const FVector& ZombieAt, float ZombieYaw, const FVector& PlayerAt, float PlayerYaw, float PlayerPitch = 0.f) const
		{
			LoadMap();
			Do([=]()
			{
				for (AZombie* Other : TActorRange<AZombie>(World()))
				{
					Other->Destroy();
				}
				for (AHorde* Horde : TActorRange<AHorde>(World()))
				{
					Horde->Destroy();
				}
				PlacePlayer(PlayerAt, PlayerYaw, PlayerPitch);
				UClass* Class = LoadClass<AZombie>(nullptr, ClassPath);
				Zombie = World()->SpawnActor<AZombie>(Class, ZombieAt + FVector(0.f, 0.f, 95.f), FRotator(0.f, ZombieYaw, 0.f));
				Zombie->SetIdle(1000.f);
			});
			Wait(0.1f);
		}

		/** Le pega al zombie, que vuelve a su lugar antes de cada golpe. */
		void HitInPlace(const FVector& ZombieAt, int32 Hits) const
		{
			for (int32 Index = 0; Index < Hits; ++Index)
			{
				Do([ZombieAt]()
				{
					Player()->Stamina = 100.f;
					if (!Is(EZombieState::Dead))
					{
						PlaceZombie(ZombieAt);
					}
					Player()->GetMelee()->Attack();
				});
				Wait(0.65f);
			}
		}

		/** El centro con la navegación lista; sin hordas, salvo que se pidan. */
		void LoadCity(bool bWithHordes = false) const
		{
			static TWeakObjectPtr<UWorld> Previous;
			Do([]()
			{
				Previous = World();
				GEngine->Exec(World(), TEXT("Open /Game/Maps/Centro"));
			});
			Until(TEXT("carga el centro con la navegación"), 120.f, [bWithHordes]()
			{
				if (!World() || World() == Previous.Get() || !World()->HasBegunPlay() || !World()->GetMapName().EndsWith(TEXT("Centro")) || !Raid() || !Player())
				{
					return false;
				}
				if (!bWithHordes)
				{
					for (AHorde* Horde : TActorRange<AHorde>(World()))
					{
						Horde->Destroy();
					}
					for (AZombie* Each : TActorRange<AZombie>(World()))
					{
						Each->Destroy();
					}
				}
				const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World());
				FNavLocation Point;
				return Navigation && !UNavigationSystemV1::IsNavigationBeingBuilt(World())
					&& Navigation->ProjectPointToNavigation(FVector(11600.f, 0.f, 10.f), Point);
			});
		}

		/** Camina de verdad, con las teclas, siguiendo el camino de la navegación. */
		void RunTo(const FString& What, float Limit, TFunction<FVector()> Target) const
		{
			Enqueue([T = Test, What, Limit, Target = MoveTemp(Target), Points = TArray<FVector>(), Next = 0, Start = -1.0]() mutable
			{
				const double Now = World()->GetTimeSeconds();
				if (Start < 0.0)
				{
					Start = Now;
					const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World(), Player()->GetFeetLocation(), Target());
					if (!Path || !Path->IsValid() || Path->IsPartial())
					{
						T->AddError(FString::Printf(TEXT("ZC FALLA  %s: no hay camino"), *What));
						return true;
					}
					Points = Path->PathPoints;
					Press(EKeys::W);
					Press(EKeys::LeftShift);
				}
				while (Next < Points.Num() && FVector::Dist2D(Points[Next], Player()->GetActorLocation()) < 40.f)
				{
					++Next;
				}
				const bool bArrived = Next == Points.Num();
				if (bArrived || Now - Start > Limit)
				{
					Release(EKeys::W);
					Release(EKeys::LeftShift);
					if (bArrived)
					{
						UE_LOG(LogTemp, Display, TEXT("ZC OK     %s (%.1f s)"), *What, Now - Start);
					}
					else
					{
						T->AddError(FString::Printf(TEXT("ZC FALLA  %s: quedó en %s"), *What, *Player()->GetActorLocation().ToCompactString()));
					}
					return true;
				}
				const FVector To = Points[Next] - Player()->GetActorLocation();
				Controller()->SetControlRotation(FRotator(0.f, To.Rotation().Yaw, 0.f));
				return false;
			});
		}

		/** Foto desde un punto del mapa (pies del jugador), y cuánto tarda cada cuadro mirando para ahí. */
		void Photo(const TCHAR* Name, const FVector& Feet, float Yaw, float Pitch) const
		{
			Do([=]() { PlacePlayer(Feet, Yaw, Pitch); });
			Wait(1.f);
			Enqueue([Start = 0.0, Frames = 0, Name = FString(Name)]() mutable
			{
				if (Frames == 0)
				{
					Start = FPlatformTime::Seconds();
				}
				if (++Frames <= 120)
				{
					return false;
				}
				UE_LOG(LogTemp, Display, TEXT("ZC OK     foto %s, %.1f ms por cuadro"), *Name, (FPlatformTime::Seconds() - Start) * 1000.0 / 120.0);
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Pruebas/Centro_%s.png"), *Name), false, false);
				return true;
			});
			Wait(0.2f);
		}

		/** Cuánto tarda cada cuadro en este momento, separado en placa de video y procesador. */
		void Measure(const FString& Name) const
		{
			Enqueue([Name, Times = TArray<double>(), Last = 0.0, Gpu = 0.0, Game = 0.0, Render = 0.0]() mutable
			{
				const double Now = FPlatformTime::Seconds();
				if (Last > 0.0)
				{
					Times.Add((Now - Last) * 1000.0);
					Gpu += FPlatformTime::ToMilliseconds(RHIGetGPUFrameCycles());
					Game += FPlatformTime::ToMilliseconds(GGameThreadTime);
					Render += FPlatformTime::ToMilliseconds(GRenderThreadTime);
				}
				Last = Now;
				if (Times.Num() < 200)
				{
					return false;
				}
				double Total = 0.0;
				for (const double Time : Times) { Total += Time; }
				Times.Sort();
				const double Count = Times.Num();
				UE_LOG(LogTemp, Display, TEXT("ZC OK     %-28s %5.1f ms = %3.0f fps | 1%% peor %5.1f ms | placa %5.1f | juego %4.1f | dibujo %4.1f"),
					*Name, Total / Count, 1000.0 * Count / Total, Times[int32(Count * 0.99)], Gpu / Count, Game / Count, Render / Count);
				return true;
			});
		}

	private:
		static void Enqueue(TFunction<bool()> Step)
		{
			FAutomationTestFramework::Get().EnqueueLatentCommand(MakeShared<FFunctionLatentCommand>(MoveTemp(Step)));
		}
	};

	// Lugares del mapa de prueba. X es el fondo de la vereda norte; Y va a lo largo de la calle.
	const FVector Sidewalk(1200.f, 2000.f, 8.f);
	constexpr float West = -90.f;
	constexpr float East = 90.f;
	FVector Along(float Y) { return FVector(1200.f, Y, 8.f); }
}

using namespace ZonaCeroTests;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroControls, "ZonaCero.Controles", ZonaCeroTests::Flags)
bool FZonaCeroControls::RunTest(const FString&)
{
	const FScript S{ this };
	S.Setup(BasicZombie, FVector(-1700.f, -2700.f, 8.f), 180.f, Along(2600.f), West);
	S.Wait(0.3f);
	static FVector Start;
	S.Do([]() { Start = Player()->GetActorLocation(); Press(EKeys::W); });
	S.Wait(1.f);
	S.Check(TEXT("W camina hacia adelante a 3,2 m/s"), []() { return FMath::IsNearlyEqual(Player()->GetVelocity().Y, -320.f, 5.f); }, []() { return Player()->GetVelocity().Y; });
	S.Do([]() { Press(EKeys::LeftShift); });
	S.Wait(0.5f);
	S.Check(TEXT("Shift corre a 5,8 m/s"), []() { return Player()->IsSprinting() && FMath::IsNearlyEqual(Player()->GetVelocity().Size2D(), 580.f, 5.f); }, []() { return Player()->GetVelocity().Size2D(); });
	S.Do([]() { Release(EKeys::LeftShift); Release(EKeys::W); });
	S.Wait(0.5f);
	S.Check(TEXT("al soltar se detiene"), []() { return Player()->GetVelocity().Size() < 1.f; }, []() { return Player()->GetVelocity().Size(); });

	S.Do([]() { Start = Player()->GetActorLocation(); Press(EKeys::D); });
	S.Wait(0.4f);
	S.Check(TEXT("D va a la derecha"), []() { return Player()->GetActorLocation().X > Start.X + 50.f; });
	S.Do([]() { Release(EKeys::D); Press(EKeys::A); });
	S.Wait(0.6f);
	S.Check(TEXT("A va a la izquierda"), []() { return Player()->GetVelocity().X < -300.f; });
	S.Do([]() { Release(EKeys::A); Press(EKeys::S); });
	S.Wait(0.4f);
	S.Check(TEXT("S retrocede"), []() { return Player()->GetVelocity().Y > 300.f; });
	S.Do([]() { Release(EKeys::S); });
	S.Wait(0.4f);

	S.Do([]() { Start = Player()->GetActorLocation(); Press(EKeys::SpaceBar); });
	S.Wait(0.35f);
	S.Check(TEXT("Espacio salta"), []() { return Player()->GetActorLocation().Z > Start.Z + 50.f; }, []() { return Player()->GetActorLocation().Z - Start.Z; });
	S.Do([]() { Release(EKeys::SpaceBar); });
	S.Wait(0.8f);

	static float EyeStanding;
	S.Do([]() { EyeStanding = Player()->GetEyeLocation().Z; Press(EKeys::C); Release(EKeys::C); });
	S.Wait(0.4f);
	S.Check(TEXT("C agacha y baja la vista 60 cm"), []() { return Player()->bIsCrouched && FMath::IsNearlyEqual(EyeStanding - Player()->GetEyeLocation().Z, 60.f, 3.f); }, []() { return EyeStanding - Player()->GetEyeLocation().Z; });
	S.Do([]() { Press(EKeys::C); Release(EKeys::C); });
	S.Wait(0.4f);
	S.Check(TEXT("C de nuevo lo para"), []() { return !Player()->bIsCrouched && FMath::IsNearlyEqual(EyeStanding, Player()->GetEyeLocation().Z, 3.f); });

	static float LeanStart;
	S.Do([]() { LeanStart = Player()->GetEyeLocation().X; Press(EKeys::E); });
	S.Wait(0.4f);
	S.Check(TEXT("E inclina a la derecha"), []() { return FMath::IsNearlyEqual(Player()->GetEyeLocation().X - LeanStart, 40.f, 2.f); }, []() { return Player()->GetEyeLocation().X - LeanStart; });
	S.Do([]() { Release(EKeys::E); Press(EKeys::Q); });
	S.Wait(0.5f);
	S.Check(TEXT("Q inclina a la izquierda"), []() { return FMath::IsNearlyEqual(Player()->GetEyeLocation().X - LeanStart, -40.f, 2.f); }, []() { return Player()->GetEyeLocation().X - LeanStart; });
	S.Do([]() { Release(EKeys::Q); });

	static FRotator Look;
	S.Do([]()
	{
		Look = Controller()->GetControlRotation();
		const FInputDeviceId Device = IPlatformInputDeviceMapper::Get().GetDefaultInputDevice();
		Controller()->InputKey(FInputKeyEventArgs(nullptr, Device, EKeys::MouseX, 100.f, 1.f / 60.f, 1, FPlatformTime::Cycles64()));
		Controller()->InputKey(FInputKeyEventArgs(nullptr, Device, EKeys::MouseY, 100.f, 1.f / 60.f, 1, FPlatformTime::Cycles64()));
	});
	S.Wait(0.1f);
	S.Check(TEXT("el mouse a la derecha gira a la derecha"), []() { return FMath::IsNearlyEqual(FRotator::NormalizeAxis(Controller()->GetControlRotation().Yaw - Look.Yaw), 11.5f, 1.f); }, []() { return FRotator::NormalizeAxis(Controller()->GetControlRotation().Yaw - Look.Yaw); });
	S.Check(TEXT("el mouse hacia arriba mira hacia arriba"), []() { return FMath::IsNearlyEqual(FRotator::NormalizeAxis(Controller()->GetControlRotation().Pitch - Look.Pitch), 11.5f, 1.f); }, []() { return FRotator::NormalizeAxis(Controller()->GetControlRotation().Pitch - Look.Pitch); });

	S.Do([]() { Press(EKeys::T); Release(EKeys::T); });
	S.Wait(0.1f);
	S.Check(TEXT("T prende la linterna"), []() { return Player()->GetFlashlight()->IsOn() && Player()->GetFlashlight()->IsVisible(); });
	S.Do([]() { Press(EKeys::Two); Release(EKeys::Two); });
	S.Wait(0.1f);
	S.Check(TEXT("sin pistola en la mochila no se puede sacar"), []() { return Player()->GetEquipped() == Player()->GetMelee(); });
	S.Do([]() { GivePistol(7, 14); Player()->Equip(Player()->GetMelee()); Press(EKeys::Two); Release(EKeys::Two); });
	S.Wait(0.1f);
	S.Check(TEXT("2 saca la pistola"), []() { return Player()->GetEquipped() == Player()->GetFirearm() && Player()->GetFirearm()->IsVisible() && !Player()->GetMelee()->IsVisible(); });
	S.Do([]() { Press(EKeys::LeftMouseButton); Release(EKeys::LeftMouseButton); });
	S.Wait(0.1f);
	S.Check(TEXT("clic dispara"), []() { return Player()->GetFirearm()->GetLoaded() == 6; });
	S.Do([]() { Press(EKeys::R); Release(EKeys::R); });
	S.Wait(0.1f);
	S.Check(TEXT("R recarga"), []() { return Player()->GetFirearm()->IsReloading(); });
	S.Do([]() { Press(EKeys::One); Release(EKeys::One); });
	S.Wait(0.1f);
	S.Check(TEXT("1 vuelve al caño y corta la recarga"), []() { return Player()->GetEquipped() == Player()->GetMelee() && !Player()->GetFirearm()->IsReloading() && Player()->GetFirearm()->GetLoaded() == 6; });
	S.Do([]() { Press(EKeys::LeftMouseButton); Release(EKeys::LeftMouseButton); });
	S.Wait(0.1f);
	S.Check(TEXT("clic pega con el caño"), []() { return Player()->GetMelee()->IsBusy() && Player()->Stamina == 80.f; }, []() { return Player()->Stamina; });
	return true;
}

namespace
{
	/** Junta los nombres de los sonidos que se piden, sacados del registro: las pruebas corren sin placa de sonido. */
	struct FHeard : FOutputDevice
	{
		FHeard()
		{
			LogZonaCero.SetVerbosity(ELogVerbosity::Verbose);
			GLog->AddOutputDevice(this);
		}
		virtual ~FHeard() override
		{
			if (GLog)
			{
				GLog->RemoveOutputDevice(this);
			}
		}
		virtual void Serialize(const TCHAR* Text, ELogVerbosity::Type, const FName&) override
		{
			FScopeLock Guard(&Lock);
			FString Name = Text;
			if (Name.RemoveFromStart(TEXT("Suena ")))
			{
				Names.Add(Name);
			}
		}
		/** Si sonó alguna variante de ese sonido. Lo olvida, para poder volver a preguntar. */
		bool Take(const TCHAR* Start)
		{
			GLog->FlushThreadedLogs();
			FScopeLock Guard(&Lock);
			return Names.RemoveAll([Start](const FString& Each) { return Each.StartsWith(Start); }) > 0;
		}
		FCriticalSection Lock;
		TArray<FString> Names;
	};
	TUniquePtr<FHeard> Heard;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroSounds, "ZonaCero.Sonidos", ZonaCeroTests::Flags)
bool FZonaCeroSounds::RunTest(const FString&)
{
	const FScript S{ this };
	S.Do([]() { Heard = MakeUnique<FHeard>(); });
	auto Hears = [&S](const TCHAR* What, const TCHAR* Sound) { S.Check(What, [Sound]() { return Heard->Take(Sound); }); };

	// Un zombie que te descubre y te pega.
	S.Setup(BasicZombie, Along(1200.f), East, Along(1800.f), West);
	S.Until(TEXT("te descubre"), 5.f, []() { return Is(EZombieState::Chase); });
	Hears(TEXT("suena al descubrirte"), TEXT("zombie_te_vio"));
	S.Until(TEXT("te pega"), 10.f, []() { return Player()->Health < 100.f; });
	Hears(TEXT("suenan sus pasos"), TEXT("zombie_paso"));
	Hears(TEXT("suena su ataque"), TEXT("zombie_ataque"));
	Hears(TEXT("suena el dolor del jugador"), TEXT("jugador_herido"));
	S.Do([]() { Player()->Health = 1000.f; GivePistol(1); });
	S.Wait(0.5f);
	S.Do([]() { Zombie->TakeHit(1.f, FVector::ZeroVector); });
	S.Wait(0.1f);
	Hears(TEXT("suena cuando le pegan"), TEXT("zombie_golpeado"));
	S.Do([]() { Zombie->TakeHit(1000.f, FVector::ZeroVector); });
	S.Wait(0.1f);
	Hears(TEXT("suena al morir"), TEXT("zombie_muerte"));

	// La salida: un pitido por segundo y el portazo.
	S.Setup(BasicZombie, FVector(1700.f, -2700.f, 8.f), 0.f, FVector(0.f, 2500.f, 8.f), 0.f);
	S.Wait(2.5f);
	Hears(TEXT("la salida cuenta los segundos"), TEXT("salida_segundo"));
	S.Until(TEXT("extrae"), 8.f, []() { return Raid()->Result == ERaidResult::Extracted; });
	Hears(TEXT("suena al extraer"), TEXT("extraer"));

	// La sirena del último minuto y la del final.
	S.Setup(BasicZombie, FVector(1700.f, -2700.f, 8.f), 0.f, Sidewalk, 0.f);
	S.Do([]() { Raid()->TimeLeft = 60.2f; });
	S.Wait(0.5f);
	Hears(TEXT("sirena cuando queda un minuto"), TEXT("sirena"));
	S.Do([]() { Raid()->TimeLeft = 0.2f; });
	S.Wait(0.5f);
	Hears(TEXT("sirena al terminar"), TEXT("sirena"));

	// Lo que está asignado en la tabla y en los Blueprints: que no falte nada.
	S.Do([]()
	{
		int32 Missing = 0, Filled = 0;
		auto Inspect = [&](const UObject* Object)
		{
			for (TFieldIterator<FProperty> It(Object->GetClass()); It; ++It)
			{
				const FObjectPropertyBase* Single = CastField<FObjectPropertyBase>(*It);
				const FArrayProperty* List = CastField<FArrayProperty>(*It);
				const FObjectPropertyBase* Inner = List ? CastField<FObjectPropertyBase>(List->Inner) : Single;
				if (!Inner || Inner->PropertyClass != USoundBase::StaticClass() || !It->GetOwnerClass()->GetPathName().StartsWith(TEXT("/Script/ZonaCero")))
				{
					continue;
				}
				bool bOk = true;
				if (List)
				{
					FScriptArrayHelper Items(List, List->ContainerPtrToValuePtr<void>(Object));
					bOk = Items.Num() > 0;
					for (int32 Index = 0; Index < Items.Num(); ++Index)
					{
						bOk &= Inner->GetObjectPropertyValue(Items.GetRawPtr(Index)) != nullptr;
					}
				}
				else
				{
					bOk = Single->GetObjectPropertyValue(Single->ContainerPtrToValuePtr<void>(Object)) != nullptr;
				}
				++(bOk ? Filled : Missing);
				if (!bOk)
				{
					UE_LOG(LogTemp, Error, TEXT("ZC FALLA sin sonido: %s de %s"), *It->GetName(), *Object->GetClass()->GetName());
				}
			}
		};
		Inspect(UGameSounds::Get());
		Inspect(Raid());
		Inspect(Player());
		Inspect(Player()->GetFlashlight());
		TInlineComponentArray<UWeaponComponent*> Weapons(Player());
		for (const UWeaponComponent* Each : Weapons)
		{
			Inspect(Each);
		}
		for (const TCHAR* Name : { TEXT("Zombie"), TEXT("Corredor"), TEXT("Gordo"), TEXT("Cajon"), TEXT("Heladera"), TEXT("CajaFuerte"), TEXT("Mochila") })
		{
			Inspect(LoadClass<AActor>(nullptr, *FString::Printf(TEXT("/Game/Blueprints/BP_%s.BP_%s_C"), Name, Name))->GetDefaultObject());
		}
		if (!Missing && Filled > 40)
		{
			UE_LOG(LogTemp, Display, TEXT("ZC OK     %d lugares con su sonido"), Filled);
		}
		Heard.Reset();
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroMap, "ZonaCero.Mapa", ZonaCeroTests::Flags)
bool FZonaCeroMap::RunTest(const FString&)
{
	const FScript S{ this };
	// Entrar agachado al galpón por el hueco: parado no se pasa y adentro del hueco no se puede parar.
	S.Setup(BasicZombie, FVector(1700.f, -2700.f, 8.f), 0.f, FVector(-1200.f, 380.f, 8.f), East);
	S.Do([]() { Press(EKeys::W); });
	S.Wait(1.f);
	S.Check(TEXT("parado no entra por el hueco del galpón"), []() { return Player()->GetActorLocation().Y < 500.f; }, []() { return Player()->GetActorLocation().Y; });
	S.Do([]() { Press(EKeys::C); Release(EKeys::C); });
	S.Wait(3.f);
	S.Do([]() { Release(EKeys::W); });
	S.Check(TEXT("agachado sí"), []() { return Player()->GetActorLocation().Y > 600.f; }, []() { return Player()->GetActorLocation().Y; });
	S.Do([]() { PlacePlayer(FVector(-1200.f, 510.f, 8.f), East); Press(EKeys::C); Release(EKeys::C); });
	S.Wait(0.5f);
	S.Check(TEXT("debajo del hueco no se puede parar"), []() { return bool(Player()->bIsCrouched); });

	// Rampa a la terraza de la Casa B.
	S.Do([]() { PlacePlayer(FVector(650.f, -190.f, 8.f), 0.f); Press(EKeys::C); Release(EKeys::C); });
	S.Wait(0.5f);
	S.Do([]() { Press(EKeys::W); });
	S.Wait(2.6f);
	S.Do([]() { Release(EKeys::W); });
	S.Check(TEXT("se sube a la terraza por la rampa"), []() { return Player()->GetFeetLocation().Z > 280.f; }, []() { return Player()->GetFeetLocation().Z; });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroRaid, "ZonaCero.Raid", ZonaCeroTests::Flags)
bool FZonaCeroRaid::RunTest(const FString&)
{
	const FScript S{ this };
	const FVector FarZombie(1700.f, -2700.f, 8.f);
	const FVector Exit(0.f, 2500.f, 8.f);
	S.Setup(BasicZombie, FarZombie, 0.f, Exit, 0.f);
	S.Wait(3.f);
	S.Check(TEXT("en la salida empieza la cuenta"), []() { return Raid()->GetZones().Num() == 1 && Raid()->GetZones()[0]->IsPlayerInside() && Raid()->GetZones()[0]->GetTimeLeft() < 4.5f; });
	S.Do([]() { PlacePlayer(FVector(0.f, 1500.f, 8.f), 0.f); });
	S.Wait(0.2f);
	S.Check(TEXT("al salir vuelve a cero"), []() { return !Raid()->GetZones()[0]->IsPlayerInside() && Raid()->GetZones()[0]->GetTimeLeft() == 7.f; });
	S.Do([Exit]() { PlacePlayer(Exit, 0.f); });
	S.Until(TEXT("a los 7 segundos extrae"), 8.f, []() { return Raid()->Result == ERaidResult::Extracted; });
	S.Check(TEXT("la pantalla dice EXTRAJISTE"), []() { return Raid()->GetHud()->EndTitle->GetText().ToString() == TEXT("EXTRAJISTE"); });
	S.Check(TEXT("el botón espera un instante"), []() { return !Raid()->GetHud()->RestartButton->GetIsEnabled(); });
	S.Until(TEXT("y después se habilita"), 2.f, []() { return Raid()->GetHud()->RestartButton->GetIsEnabled(); });
	S.Do([]() { Raid()->GetHud()->RestartButton->OnClicked.Broadcast(); });
	S.Until(TEXT("se puede jugar de nuevo"), 15.f, []() { return World() && Raid() && Player() && Raid()->Result == ERaidResult::InProgress; });

	S.Setup(BasicZombie, FarZombie, 0.f, Sidewalk, 0.f);
	S.Do([]() { Raid()->TimeLeft = 0.5f; });
	S.Wait(0.8f);
	S.Check(TEXT("sin tiempo se pierde la raid"), []() { return Raid()->Result == ERaidResult::TimeUp; });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroSenses, "ZonaCero.Sentidos", ZonaCeroTests::Flags)
bool FZonaCeroSenses::RunTest(const FString&)
{
	const FScript S{ this };
	S.Setup(BasicZombie, Along(1200.f), West, Along(2200.f), West);
	S.Wait(2.f);
	S.Check(TEXT("de espaldas y quieto no te nota"), []() { return Is(EZombieState::Wander); });
	S.Do([]() { Press(EKeys::C); Release(EKeys::C); Press(EKeys::W); });
	S.Wait(3.f);
	S.Check(TEXT("agachado de espaldas no te oye"), []() { return Is(EZombieState::Wander); }, &Gap);
	S.Do([]() { Press(EKeys::LeftShift); });
	S.Wait(0.4f);
	S.Check(TEXT("corriendo te oye"), []() { return !Is(EZombieState::Wander); });
	S.Do([]() { Release(EKeys::LeftShift); Release(EKeys::W); });

	S.Setup(BasicZombie, Along(1200.f), East, Along(2200.f), West);
	S.Wait(0.2f);
	S.Check(TEXT("tarda en reaccionar"), []() { return Is(EZombieState::Wander); });
	S.Wait(0.6f);
	S.Check(TEXT("de frente te persigue"), []() { return Is(EZombieState::Chase); });

	S.Setup(BasicZombie, FVector(1100.f, -1400.f, 8.f), East, FVector(1100.f, -900.f, 8.f), West);
	S.Wait(2.f);
	S.Check(TEXT("no ve a través de la pared"), []() { return Is(EZombieState::Wander); });
	S.Do([]() { Player()->GetFlashlight()->Toggle(); });
	S.Wait(1.f);
	S.Check(TEXT("el haz no atraviesa paredes"), []() { return Is(EZombieState::Wander); });

	S.Setup(BasicZombie, FVector(0.f, 200.f, 0.f), East, FVector(0.f, 2200.f, 0.f), East);
	S.Wait(1.5f);
	S.Check(TEXT("a 20 m a oscuras no te ve"), []() { return Is(EZombieState::Wander); });
	S.Do([]() { Player()->GetFlashlight()->Toggle(); });
	S.Wait(1.f);
	S.Check(TEXT("con la linterna te ve de más lejos"), []() { return Is(EZombieState::Chase); });

	S.Setup(BasicZombie, Along(1200.f), West, Along(2200.f), East);
	S.Do([]() { Player()->GetFlashlight()->Toggle(); });
	S.Wait(1.f);
	S.Check(TEXT("de espaldas y sin alumbrarlo no te nota"), []() { return Is(EZombieState::Wander); });
	S.Do([]() { Controller()->SetControlRotation(FRotator(0.f, West, 0.f)); });
	S.Wait(0.3f);
	S.Check(TEXT("si lo alumbrás viene a mirar"), []() { return !Is(EZombieState::Wander); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroAttack, "ZonaCero.Ataque", ZonaCeroTests::Flags)
bool FZonaCeroAttack::RunTest(const FString&)
{
	const FScript S{ this };
	// El jugador está adentro de la Casa B; el zombie tiene que entrar por una puerta.
	S.Setup(BasicZombie, FVector(1100.f, -1400.f, 8.f), West, FVector(1200.f, -800.f, 8.f), 0.f);
	S.Do([]() { Zombie->Investigate(Player()->GetFeetLocation()); });
	S.Until(TEXT("rodea la casa y te encuentra"), 25.f, []() { return Is(EZombieState::Chase); });
	S.Until(TEXT("te pega"), 10.f, []() { return Player()->Health < 100.f; });
	S.Check(TEXT("saca 20 de vida"), []() { return Player()->Health == 80.f; }, []() { return Player()->Health; });
	S.Until(TEXT("te mata y termina la raid"), 15.f, []() { return Raid()->Result == ERaidResult::Died; });
	S.Check(TEXT("la pantalla dice MORISTE"), []() { return Raid()->GetHud()->EndTitle->GetText().ToString() == TEXT("MORISTE"); });
	static FVector Stopped;
	S.Do([]() { Stopped = Zombie->GetActorLocation(); });
	S.Wait(0.5f);
	S.Check(TEXT("los zombies se detienen"), []() { return Zombie->GetActorLocation().Equals(Stopped, 0.1f); });

	S.Setup(BasicZombie, Along(2300.f), West, Along(2000.f), West);
	S.Wait(0.5f);
	S.Do([]() { Press(EKeys::W); });
	S.Wait(5.f);
	S.Do([]() { Release(EKeys::W); });
	S.Check(TEXT("caminando zafás del común"), []() { return Player()->Health == 100.f && Is(EZombieState::Chase); }, &Gap);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroHorde, "ZonaCero.Horda", ZonaCeroTests::Flags)
bool FZonaCeroHorde::RunTest(const FString&)
{
	const FScript S{ this };
	static TArray<TWeakObjectPtr<AZombie>> All;
	static TArray<FVector> Starts;
	S.LoadMap();
	S.Wait(0.5f);
	S.Do([]()
	{
		All.Reset();
		Starts.Reset();
		for (AZombie* Each : TActorRange<AZombie>(World()))
		{
			All.Add(Each);
			Starts.Add(Each->GetActorLocation());
		}
	});
	S.Check(TEXT("son 12 zombies"), []() { return All.Num() == 12; }, []() { return float(All.Num()); });
	S.Check(TEXT("nacen en el suelo"), []() { return !All.ContainsByPredicate([](const TWeakObjectPtr<AZombie>& Each) { return FMath::Abs(Each->GetFeetLocation().Z) > 40.f; }); });
	S.Check(TEXT("nacen lejos del jugador"), []() { return !All.ContainsByPredicate([](const TWeakObjectPtr<AZombie>& Each) { return Each->GetDistanceTo(Player()) < 1200.f; }); });
	S.Do([]()
	{
		Player()->GetCharacterMovement()->DisableMovement();
		PlacePlayer(FVector(0.f, 0.f, 6000.f), 0.f);
	});
	S.Wait(60.f);
	S.Check(TEXT("en un minuto deambulan"), []()
	{
		int32 Moved = 0;
		for (int32 Index = 0; Index < All.Num(); ++Index)
		{
			Moved += FVector::Dist(All[Index]->GetActorLocation(), Starts[Index]) > 100.f;
		}
		return Moved >= 8;
	});
	S.Check(TEXT("siguen adentro del mapa"), []()
	{
		return !All.ContainsByPredicate([](const TWeakObjectPtr<AZombie>& Each)
		{
			const FVector Feet = Each->GetFeetLocation();
			return Feet.Z < -10.f || Feet.Z > 350.f || FMath::Abs(Feet.X) > 2000.f || FMath::Abs(Feet.Y) > 3000.f;
		});
	});
	S.Check(TEXT("uno avisa a los demás"), []()
	{
		for (AHorde* Horde : TActorRange<AHorde>(World()))
		{
			if (Horde->GetZombies().Num() == 5)
			{
				AZombie* Spotter = Horde->GetZombies()[0];
				for (int32 Index = 1; Index < 5; ++Index)
				{
					Horde->GetZombies()[Index]->SetActorLocation(Spotter->GetActorLocation() + FVector(0.f, 80.f * Index, 5.f));
				}
				Spotter->OnSpottedPlayer.Broadcast(Spotter, FVector(1200.f, 1400.f, 8.f));
				for (int32 Index = 1; Index < 5; ++Index)
				{
					if (Horde->GetZombies()[Index]->State != EZombieState::Investigate)
					{
						return false;
					}
				}
				return true;
			}
		}
		return false;
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroMelee, "ZonaCero.Golpes", ZonaCeroTests::Flags)
bool FZonaCeroMelee::RunTest(const FString&)
{
	const FScript S{ this };
	const FVector Near = Along(1840.f);
	S.Setup(BasicZombie, Near, West, Sidewalk, West, -28.f);
	S.Do([]() { Player()->GetMelee()->Attack(); });
	S.Wait(0.3f);
	S.Check(TEXT("el caño saca 35 y aturde"), []() { return Zombie->Health == 65.f && Is(EZombieState::Stagger); }, []() { return Zombie->Health; });
	S.Wait(0.35f);
	S.Check(TEXT("lo empuja"), []() { return Zombie->GetActorLocation().Y < 1800.f; }, []() { return Zombie->GetActorLocation().Y; });
	S.HitInPlace(Near, 1);
	S.Check(TEXT("aguanta 2 golpes al cuerpo"), []() { return !Is(EZombieState::Dead); }, []() { return Zombie->Health; });
	S.HitInPlace(Near, 1);
	S.Check(TEXT("muere al tercero"), []() { return Is(EZombieState::Dead); }, []() { return Zombie->Health; });
	S.Wait(1.5f);
	S.Check(TEXT("el cuerpo cae al piso"), []() { return Zombie->GetMesh()->IsSimulatingPhysics() && Zombie->GetMesh()->GetBoneLocation(TEXT("head")).Z < 70.f; }, []() { return Zombie->GetMesh()->GetBoneLocation(TEXT("head")).Z; });
	S.Do([]() { Press(EKeys::W); });
	S.Wait(1.5f);
	S.Do([]() { Release(EKeys::W); });
	S.Check(TEXT("el cuerpo no estorba"), []() { return Player()->GetActorLocation().Y < 1700.f; }, []() { return Player()->GetActorLocation().Y; });

	S.Setup(BasicZombie, Near, West, Sidewalk, West);
	S.HitInPlace(Near, 2);
	S.Check(TEXT("2 a la cabeza lo matan"), []() { return Is(EZombieState::Dead); }, []() { return Zombie->Health; });

	S.Setup(BasicZombie, Along(1600.f), West, Sidewalk, West);
	static int32 Swings;
	S.Do([]() { Swings = 0; });
	for (int32 Index = 0; Index < 7; ++Index)
	{
		S.Do([]() { Swings += Player()->GetMelee()->Attack(); });
		S.Wait(0.65f);
	}
	S.Check(TEXT("de lejos no llega"), []() { return Zombie->Health == 100.f; });
	S.Check(TEXT("la energía alcanza para 5 golpes seguidos"), []() { return Swings == 5; }, []() { return float(Swings); });

	S.Setup(BasicZombie, FVector(1100.f, -1145.f, 8.f), West, FVector(1100.f, -1045.f, 8.f), West);
	S.Do([]() { Player()->GetMelee()->Attack(); });
	S.Wait(0.4f);
	S.Check(TEXT("no pega a través de la pared"), []() { return Zombie->Health == 100.f; });

	S.Setup(BasicZombie, Along(1880.f), East, Sidewalk, West);
	S.Until(TEXT("ataca de cerca"), 3.f, []() { return Is(EZombieState::Attack); });
	S.Do([]() { Player()->GetMelee()->Attack(); });
	S.Wait(0.6f);
	S.Check(TEXT("un golpe a tiempo corta el ataque"), []() { return Player()->Health == 100.f && Zombie->Health < 100.f; }, []() { return Player()->Health; });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroPistol, "ZonaCero.Pistola", ZonaCeroTests::Flags)
bool FZonaCeroPistol::RunTest(const FString&)
{
	const FScript S{ this };
	S.Setup(BasicZombie, Along(1000.f), West, Sidewalk, West, -4.f);
	S.Do([]() { GivePistol(7); Player()->GetFirearm()->Attack(); });
	S.Check(TEXT("un tiro al cuerpo saca 55"), []() { return Zombie->Health == 45.f; }, []() { return Zombie->Health; });
	S.Check(TEXT("levanta la mira"), []() { return FMath::IsNearlyEqual(FRotator::NormalizeAxis(Controller()->GetControlRotation().Pitch), -2.f, 0.1f); });
	S.Check(TEXT("hay que esperar entre tiros"), []() { return !Player()->GetFirearm()->Attack(); });
	S.Wait(0.4f);
	S.Do([]() { Controller()->SetControlRotation(FRotator(-4.f, West, 0.f)); });
	S.Wait(0.05f);
	S.Do([]() { Player()->GetFirearm()->Attack(); });
	S.Check(TEXT("dos lo matan"), []() { return Is(EZombieState::Dead); }, []() { return Zombie->Health; });

	S.Setup(BasicZombie, Along(1000.f), West, Sidewalk, West, 0.f);
	S.Do([]() { GivePistol(7); Player()->GetFirearm()->Attack(); });
	S.Check(TEXT("uno a la cabeza lo mata"), []() { return Is(EZombieState::Dead); }, []() { return Zombie->Health; });

	// De espaldas a 30 m: el tiro va para otro lado, pero lo oye.
	S.Setup(BasicZombie, Along(-600.f), West, Along(2400.f), East);
	S.Do([]() { GivePistol(1); Player()->GetFirearm()->Attack(); });
	S.Wait(0.25f);
	S.Check(TEXT("el disparo se oye a 30 m"), []() { return Is(EZombieState::Investigate); });
	S.Wait(0.3f);
	S.Check(TEXT("sin balas no dispara"), []() { return !Player()->GetFirearm()->Attack() && Player()->GetFirearm()->GetLoaded() == 0; });
	S.Do([]() { Bag()->Add(Item(TEXT("Balas"), 5)); Player()->GetFirearm()->Reload(); });
	S.Wait(1.9f);
	S.Check(TEXT("recarga solo lo que hay"), []() { return Player()->GetFirearm()->GetLoaded() == 5 && Player()->GetFirearm()->GetReserve() == 0; });
	S.Do([]() { Bag()->Remove(Bag()->First(Data(TEXT("Pistola")))); });
	S.Check(TEXT("si la dejás, volvés al caño"), []() { return Player()->GetEquipped() == Player()->GetMelee() && Player()->GetMelee()->IsVisible(); });

	// El área de la salida no tiene que frenar los tiros.
	S.Setup(BasicZombie, FVector(0.f, 1900.f, 0.f), West, FVector(0.f, 2600.f, 0.f), West, -4.f);
	S.Do([]() { GivePistol(7); Player()->GetFirearm()->Attack(); });
	S.Check(TEXT("se puede disparar desde la salida"), []() { return Zombie->Health == 45.f; }, []() { return Zombie->Health; });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroTypes, "ZonaCero.Tipos", ZonaCeroTests::Flags)
bool FZonaCeroTypes::RunTest(const FString&)
{
	const FScript S{ this };
	const FVector Near = Along(1840.f);
	for (const bool bSprint : { false, true })
	{
		S.Setup(Runner, Along(2300.f), West, Sidewalk, West);
		S.Wait(0.3f);
		S.Do([bSprint]() { Press(EKeys::W); if (bSprint) { Press(EKeys::LeftShift); } });
		S.Wait(bSprint ? 3.f : 5.f);
		S.Do([]() { Release(EKeys::LeftShift); Release(EKeys::W); });
		if (bSprint)
		{
			S.Check(TEXT("corriendo zafás del corredor"), []() { return Player()->Health == 100.f && Gap() > 400.f; }, &Gap);
		}
		else
		{
			S.Check(TEXT("caminando te alcanza el corredor"), []() { return Player()->Health < 100.f; }, []() { return Player()->Health; });
		}
	}
	S.Setup(Runner, Near, West, Sidewalk, West, -28.f);
	S.HitInPlace(Near, 1);
	S.Check(TEXT("el corredor aguanta un golpe"), []() { return !Is(EZombieState::Dead); }, []() { return Zombie->Health; });
	S.HitInPlace(Near, 1);
	S.Check(TEXT("cae al segundo"), []() { return Is(EZombieState::Dead); }, []() { return Zombie->Health; });
	S.Setup(Runner, Near, West, Sidewalk, West);
	S.HitInPlace(Near, 1);
	S.Check(TEXT("o a uno en la cabeza"), []() { return Is(EZombieState::Dead); }, []() { return Zombie->Health; });

	S.Setup(Heavy, Near, West, Sidewalk, West, -28.f);
	S.Do([]() { Player()->Health = 10000.f; });
	S.HitInPlace(Near, 5);
	S.Check(TEXT("el gordo aguanta 5 golpes"), []() { return Zombie->Health == 25.f; }, []() { return Zombie->Health; });
	S.Check(TEXT("y saca 45 por golpe"), []() { return Player()->Health < 10000.f && FMath::Fmod(10000.f - Player()->Health, 45.f) == 0.f; }, []() { return Player()->Health; });
	S.HitInPlace(Near, 1);
	S.Check(TEXT("cae al sexto"), []() { return Is(EZombieState::Dead); }, []() { return Zombie->Health; });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroInventory, "ZonaCero.Inventario", ZonaCeroTests::Flags)
bool FZonaCeroInventory::RunTest(const FString&)
{
	const FScript S{ this };
	S.Do([S]()
	{
		auto Check = [S](const TCHAR* What, bool bOk)
		{
			if (bOk) { UE_LOG(LogTemp, Display, TEXT("ZC OK     %s"), What); }
			else { S.Test->AddError(FString(TEXT("ZC FALLA  ")) + What); }
		};
		const UItemData* Ammo = Data(TEXT("Balas"));

		UGridInventory* Box = Grid(3, 2);
		ULootItem* Battery = Item(TEXT("Bateria")); // 2x2
		ULootItem* Fernet = Item(TEXT("Fernet")); // 1x2
		Check(TEXT("entra lo que cabe"), Box->Add(Battery) && Box->Add(Fernet));
		Check(TEXT("lleno no acepta más"), !Box->HasRoomFor(Item(TEXT("Lata"))) && !Box->Add(Item(TEXT("Lata"))) && Box->GetItems().Num() == 2);
		Check(TEXT("suma el valor"), Box->GetTotalValue() == 7200);
		Check(TEXT("encuentra por casilla"), Box->ItemAt(FIntPoint(1, 1)) == Battery && Box->ItemAt(FIntPoint(2, 1)) == Fernet);

		UGridInventory* Flat = Grid(2, 1);
		Check(TEXT("gira para que entre"), Box->Transfer(Fernet, Flat) && Fernet->bRotated && !Box->Contains(Fernet));
		Check(TEXT("si no entra se queda"), !Box->Transfer(Battery, Flat) && Box->Contains(Battery) && !Battery->bRotated);
		Check(TEXT("no se superponen"), !Flat->Move(Fernet, Box, FIntPoint(1, 0), true) && Flat->Contains(Fernet) && Fernet->bRotated);
		Check(TEXT("no se sale del borde"), !Box->Move(Battery, Box, FIntPoint(2, 0), false) && !Box->Move(Battery, Box, FIntPoint(-1, 0), false));
		Check(TEXT("se corre sobre sí mismo"), Box->Move(Battery, Box, FIntPoint(1, 0), false) && Battery->Cell == FIntPoint(1, 0));

		UGridInventory* Stacks = Grid(2, 1);
		Stacks->Add(Item(TEXT("Balas"), 15));
		Stacks->Add(Item(TEXT("Balas"), 8));
		Check(TEXT("las balas se apilan hasta 20"), Stacks->GetItems().Num() == 2 && Stacks->GetItems()[0]->Amount == 20 && Stacks->Count(Ammo) == 23);
		Check(TEXT("valen por unidad"), Stacks->GetTotalValue() == 23 * 300);
		UGridInventory* Small = Grid(1, 1);
		ULootItem* Rest = Item(TEXT("Balas"), 19);
		Small->Add(Rest);
		Stacks->GetItems()[1]->Amount = 10;
		Check(TEXT("pasa solo las que entran"), !Small->Transfer(Rest, Stacks) && Rest->Amount == 9 && Small->Contains(Rest) && Stacks->Count(Ammo) == 40);
		Check(TEXT("saca de varias pilas"), Stacks->Take(Ammo, 25) == 25 && Stacks->Count(Ammo) == 15 && Stacks->GetItems().Num() == 1);
		Check(TEXT("arrastrar encima junta"), Small->Move(Rest, Stacks, Stacks->GetItems()[0]->Cell, false) && Small->Contains(Rest) && Rest->Amount == 4 && Stacks->Count(Ammo) == 20);
		Check(TEXT("no saca más de las que hay"), Stacks->Take(Ammo, 99) == 20 && Stacks->GetItems().IsEmpty());
		ULootItem* Spent = Item(TEXT("Balas"), 2);
		Stacks->Add(Spent);
		Stacks->Take(Ammo, 2);
		Check(TEXT("una pila gastada no reaparece"), !Stacks->Move(Spent, Small, FIntPoint::ZeroValue, false) && !Stacks->Transfer(Spent, Small) && !Small->Contains(Spent));
		Check(TEXT("formato de plata"), FormatMoney(0) == TEXT("$0") && FormatMoney(950) == TEXT("$950") && FormatMoney(12300) == TEXT("$12.300") && FormatMoney(1002003) == TEXT("$1.002.003"));
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroScreen, "ZonaCero.Pantalla", ZonaCeroTests::Flags)
bool FZonaCeroScreen::RunTest(const FString&)
{
	const FScript S{ this };
	static TStrongObjectPtr<ULootItem> Fernet;
	static TStrongObjectPtr<ULootItem> Battery;
	static TWeakObjectPtr<ALootContainer> Box;
	static FVector Start;
	const FVector FarZombie(1700.f, -2700.f, 8.f);

	S.Setup(BasicZombie, FarZombie, 0.f, FVector(-900.f, -1920.f, 8.f), 180.f);
	S.Do([]()
	{
		Box.Reset();
		for (ALootContainer* Each : TActorRange<ALootContainer>(World()))
		{
			// El cajón del kiosco: el más cercano a donde se paró el jugador.
			if (!Box.IsValid() || Each->GetDistanceTo(Player()) < Box->GetDistanceTo(Player()))
			{
				Box = Each;
			}
		}
		Box->GetInventory()->Empty();
		Fernet.Reset(Item(TEXT("Fernet")));
		Battery.Reset(Item(TEXT("Bateria")));
		Box->GetInventory()->Add(Battery.Get());
		Box->GetInventory()->Add(Fernet.Get());
		LookAt(Box->GetActorLocation() + FVector(0.f, 0.f, 30.f));
	});
	S.Wait(0.2f);
	S.Check(TEXT("muestra el cartel"), []() { return Prompt() == TEXT("[F] Revisar cajón"); });
	S.Do([]() { Start = Player()->GetActorLocation(); Press(EKeys::S); });
	S.Wait(0.1f);
	S.Do([]() { Press(EKeys::F); });
	S.Wait(0.2f);
	S.Check(TEXT("F abre el contenedor, todavía revisando"), []() { return Screen()->IsOpen() && !Box->IsSearched() && Screen()->GetContainerGrid()->GetVisibility() == ESlateVisibility::Hidden && Prompt().IsEmpty(); });
	S.Do([]() { Start = Player()->GetActorLocation(); });
	S.Wait(0.6f);
	S.Check(TEXT("aunque venía caminando se queda quieto"), []() { return Player()->GetVelocity().IsNearlyZero(1.f) && FVector::Dist(Start, Player()->GetActorLocation()) < 5.f; });
	S.Until(TEXT("termina de revisar"), 2.f, []() { return Box->IsSearched() && Screen()->GetContainerGrid()->IsVisible(); });
	S.Wait(0.2f);

	S.Do([]() { Click(CenterOf(Screen()->GetContainerGrid(), Fernet.Get())); });
	S.Check(TEXT("un clic lo pasa a la mochila"), []() { return Bag()->Contains(Fernet.Get()) && !Box->GetInventory()->Contains(Fernet.Get()); });
	S.Do([]() { Drag(CenterOf(Screen()->GetContainerGrid(), Battery.Get()), Screen()->GetBackpackGrid()->PointAt(FVector2D(4.f, 4.f))); });
	S.Check(TEXT("arrastrar lo deja donde soltás"), []() { return Bag()->Contains(Battery.Get()) && Battery->Cell == FIntPoint(3, 3); });
	S.Do([]() { Drag(CenterOf(Screen()->GetBackpackGrid(), Fernet.Get()), Screen()->GetBackpackGrid()->PointAt(FVector2D(2.f, 2.5f)), true); });
	S.Check(TEXT("R lo gira"), []() { return Fernet->bRotated && Fernet->Cell == FIntPoint(1, 2); });
	S.Do([]() { Drag(CenterOf(Screen()->GetBackpackGrid(), Battery.Get()), Screen()->GetBackpackGrid()->PointAt(FVector2D(6.f, -1.f))); });
	S.Check(TEXT("soltar afuera lo tira al piso"), []() { return !Bag()->Contains(Battery.Get()) && Ground().Num() == 1 && Ground()[0]->GetItem() == Battery.Get(); });
	S.Do([]() { if (!Ground().IsEmpty()) { Ground()[0]->PickUp(Bag()); } });

	S.Do([]() { UiKey(EKeys::F); });
	S.Wait(0.2f);
	S.Check(TEXT("F cierra"), []() { return !Screen()->IsOpen() && !Player()->IsInputLocked(); });
	S.Check(TEXT("avisa que quedó vacío"), []() { return Prompt() == TEXT("Cajón (vacío)"); });
	S.Do([]() { Start = Player()->GetActorLocation(); Release(EKeys::S); Press(EKeys::S); });
	S.Wait(0.3f);
	S.Do([]() { Release(EKeys::S); });
	S.Check(TEXT("y se puede volver a caminar"), []() { return FVector::Dist(Start, Player()->GetActorLocation()) > 40.f; });
	S.Do([]() { Release(EKeys::F); Press(EKeys::Tab); Release(EKeys::Tab); });
	S.Wait(0.1f);
	S.Check(TEXT("Tab abre la mochila sola"), []() { return Screen()->IsOpen() && !Screen()->GetContainerGrid()->GetInventory(); });
	S.Do([]() { UiKey(EKeys::Escape); });
	S.Wait(0.1f);
	S.Check(TEXT("Esc cierra"), []() { return !Screen()->IsOpen(); });

	S.Do([]() { Press(EKeys::Tab); Release(EKeys::Tab); });
	S.Wait(0.1f);
	S.Do([]() { Player()->ReceiveDamage(1000.f); });
	S.Wait(0.1f);
	S.Check(TEXT("al morir perdés todo"), []() { return !Screen()->IsOpen() && Raid()->GetHud()->EndDetail->GetText().ToString().Contains(TEXT("Perdiste 2 objetos por $7.200")); });

	S.Setup(BasicZombie, FarZombie, 0.f, FVector(0.f, 2500.f, 8.f), 0.f);
	S.Do([]() { Bag()->Add(Item(TEXT("Dolares"))); });
	S.Until(TEXT("al extraer te lo llevás"), 9.f, []() { return Raid()->GetHud()->EndDetail->GetText().ToString().Contains(TEXT("Te llevaste 1 objeto por $12.000")); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroGround, "ZonaCero.Piso", ZonaCeroTests::Flags)
bool FZonaCeroGround::RunTest(const FString&)
{
	const FScript S{ this };
	static TStrongObjectPtr<ULootItem> Pistol;
	static TStrongObjectPtr<ULootItem> Stack;
	static TStrongObjectPtr<ULootItem> Loose;
	static FVector Start;
	S.Setup(BasicZombie, FVector(1700.f, -2700.f, 8.f), 0.f, Along(2200.f), 0.f);
	S.Do([]()
	{
		GivePistol(3);
		Pistol.Reset(Bag()->GetItems()[0]);
		Press(EKeys::Tab);
		Release(EKeys::Tab);
	});
	S.Wait(0.2f);
	S.Do([]() { Click(CenterOf(Screen()->GetBackpackGrid(), Pistol.Get()), EKeys::RightMouseButton); UiKey(EKeys::Tab); });
	S.Wait(0.1f);
	S.Check(TEXT("clic derecho lo tira"), []() { return Bag()->GetItems().IsEmpty() && Ground().Num() == 1 && !Screen()->IsOpen(); });
	S.Check(TEXT("tirar la pistola te deja con el caño"), []() { return Player()->GetEquipped() == Player()->GetMelee(); });
	S.Check(TEXT("queda en el piso, adelante"), []() { const FVector At = Ground().IsEmpty() ? FVector::ZeroVector : Ground()[0]->GetActorLocation(); return FMath::IsNearlyEqual(At.Z, 8.f, 2.f) && At.X > 1250.f; });
	S.Do([]() { if (!Ground().IsEmpty()) { LookAt(Ground()[0]->GetActorLocation() + FVector(0.f, 0.f, 5.f)); } });
	S.Wait(0.1f);
	S.Check(TEXT("muestra qué es"), []() { return Prompt() == TEXT("[F] Agarrar Pistola 3/7"); });
	S.Do([]() { Press(EKeys::F); Release(EKeys::F); });
	S.Wait(0.1f);
	S.Check(TEXT("F lo agarra"), []() { return Bag()->GetItems().Num() == 1 && Bag()->Contains(Pistol.Get()) && Pistol->Loaded == 3 && Ground().IsEmpty() && Prompt().IsEmpty(); });

	// Mochila llena: solo entran las balas que completan una pila.
	S.Do([]()
	{
		Bag()->Empty();
		Stack.Reset(Item(TEXT("Balas"), 18));
		Loose.Reset(Item(TEXT("Balas"), 5));
		Bag()->Add(Stack.Get());
		while (Bag()->Add(Item(TEXT("Lata")))) {}
		LookAt(AGroundItem::Drop(Loose.Get(), Player())->GetActorLocation() + FVector(0.f, 0.f, 5.f));
	});
	S.Wait(0.1f);
	S.Do([]() { Press(EKeys::F); Release(EKeys::F); });
	S.Wait(0.1f);
	S.Check(TEXT("de una pila agarra lo que entra"), []() { return Stack->Amount == 20 && Loose->Amount == 3 && Ground().Num() == 1; });
	S.Check(TEXT("avisa si no entra"), []() { return Prompt() == TEXT("Balas x3 (no entra en la mochila)"); });

	S.Do([]()
	{
		for (AGroundItem* Each : Ground())
		{
			Each->Destroy();
		}
		Controller()->SetControlRotation(FRotator::ZeroRotator);
	});
	S.Wait(0.1f);
	S.Do([]() { for (int32 Index = 0; Index < 5; ++Index) { AGroundItem::Drop(Item(TEXT("Lata")), Player()); } });
	S.Check(TEXT("no se enciman"), []()
	{
		const TArray<AGroundItem*> All = Ground();
		for (const AGroundItem* A : All)
		{
			for (const AGroundItem* B : All)
			{
				if (A != B && A->GetDistanceTo(B) < 35.f)
				{
					return false;
				}
			}
		}
		return All.Num() == 5;
	});
	S.Do([]() { Start = Player()->GetActorLocation(); Press(EKeys::W); });
	S.Wait(1.f);
	S.Do([]() { Release(EKeys::W); });
	S.Check(TEXT("no estorban al caminar"), []() { return FVector::Dist(Start, Player()->GetActorLocation()) > 250.f; }, []() { return FVector::Dist(Start, Player()->GetActorLocation()); });

	// Pegado a la pared interior de la Casa B (Y = -1100), mirándola.
	S.Do([]() { PlacePlayer(FVector(1100.f, -1040.f, 8.f), West); });
	S.Wait(0.1f);
	S.Check(TEXT("no atraviesa la pared"), []() { return AGroundItem::Drop(Item(TEXT("Bateria")), Player())->GetActorLocation().Y > -1090.f; });

	S.Do([]()
	{
		PlacePlayer(FVector(0.f, 2500.f, 0.f), 180.f);
		LookAt(AGroundItem::Drop(Item(TEXT("Yerba")), Player())->GetActorLocation() + FVector(0.f, 0.f, 5.f));
	});
	S.Wait(0.1f);
	S.Check(TEXT("en la salida también se agarran"), []() { return Player()->GetInteractor()->GetGroundItem() != nullptr; });
	return true;
}

/** Revisa que a todos los contenedores del mapa abierto se llegue caminando desde From, y que traigan botín. */
static void CheckContainers(const FScript& S, int32 Expected, const FVector& From)
{
	static int32 Reached;
	S.Check(FString::Printf(TEXT("hay %d contenedores"), Expected), [Expected]() { int32 Total = 0; for (ALootContainer* Each : TActorRange<ALootContainer>(World())) { ++Total; } return Total == Expected; });
	S.Do([S, From]()
	{
		Reached = 0;
		UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World());
		Player()->SetActorTickEnabled(false);
		Player()->GetCharacterMovement()->DisableMovement();
		for (ALootContainer* Each : TActorRange<ALootContainer>(World()))
		{
			// Buscar un lugar al que se pueda llegar caminando y desde donde se lo alcance.
			bool bOk = false;
			for (int32 Index = 0; Index < 16 && !bOk; ++Index)
			{
				const FVector Around = Each->GetActorLocation() + FVector(110.f, 0.f, 0.f).RotateAngleAxis(22.5f * Index, FVector::UpVector);
				FNavLocation Spot;
				if (!Navigation->ProjectPointToNavigation(Around, Spot, FVector(50.f, 50.f, 60.f)))
				{
					continue;
				}
				const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World(), From, Spot.Location);
				if (!Path || !Path->IsValid() || Path->IsPartial())
				{
					continue;
				}
				// La mira sale de los ojos, parado.
				const FVector Eye = Spot.Location + FVector(0.f, 0.f, 168.f);
				UInteractorComponent* Interactor = Player()->GetInteractor();
				Interactor->SetWorldLocationAndRotation(Eye, (Each->GetActorLocation() + FVector(0.f, 0.f, 30.f) - Eye).Rotation());
				Interactor->Refresh();
				bOk = Interactor->GetContainer() == Each;
			}
			if (bOk) { ++Reached; }
			else { S.Test->AddError(FString::Printf(TEXT("ZC FALLA  no se llega a %s en %s"), *Each->DisplayName.ToString(), *Each->GetActorLocation().ToCompactString())); }
		}
	});
	S.Check(TEXT("se llega a todos caminando"), [Expected]() { return Reached == Expected; }, []() { return float(Reached); });
	S.Do([S]()
	{
		TArray<int32> Totals;
		bool bEnough = true;
		for (int32 Index = 0; Index < 200; ++Index)
		{
			int32 Total = 0;
			for (ALootContainer* Each : TActorRange<ALootContainer>(World()))
			{
				Each->FillWithLoot();
				Total += Each->GetInventory()->GetTotalValue();
				bEnough &= Each->GetInventory()->GetItems().Num() >= Each->MinItems;
			}
			Totals.Add(Total);
		}
		Totals.Sort();
		const FString Detail = FString::Printf(TEXT("siempre hay botín (mapa entero: mínimo %s, típico %s, máximo %s)"),
			*FormatMoney(Totals[0]), *FormatMoney(Totals[100]), *FormatMoney(Totals.Last()));
		if (bEnough && Totals[0] > 10000) { UE_LOG(LogTemp, Display, TEXT("ZC OK     %s"), *Detail); }
		else { S.Test->AddError(TEXT("ZC FALLA  ") + Detail); }
	});
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroContainers, "ZonaCero.Contenedores", ZonaCeroTests::Flags)
bool FZonaCeroContainers::RunTest(const FString&)
{
	const FScript S{ this };
	S.Setup(BasicZombie, FVector(1700.f, -2700.f, 8.f), 0.f, Along(2200.f), 0.f);
	CheckContainers(S, 14, FVector(0.f, -2700.f, 10.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroCityLoot, "ZonaCero.BotinCentro", ZonaCeroTests::Flags)
bool FZonaCeroCityLoot::RunTest(const FString&)
{
	const FScript S{ this };
	S.LoadCity();
	CheckContainers(S, 41, FVector(-11700.f, 0.f, 5.f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroCityHordes, "ZonaCero.ZombiesCentro", ZonaCeroTests::Flags)
bool FZonaCeroCityHordes::RunTest(const FString&)
{
	const FScript S{ this };
	static TArray<TWeakObjectPtr<AZombie>> All;
	static TArray<FVector> Starts;
	S.LoadCity(true);
	S.Wait(0.5f);
	S.Do([]()
	{
		All.Reset();
		Starts.Reset();
		for (AZombie* Each : TActorRange<AZombie>(World()))
		{
			All.Add(Each);
			Starts.Add(Each->GetActorLocation());
		}
	});
	S.Check(TEXT("son 36 zombies"), []() { return All.Num() == 36; }, []() { return float(All.Num()); });
	S.Check(TEXT("nacen lejos del jugador"), []() { return !All.ContainsByPredicate([](const TWeakObjectPtr<AZombie>& Each) { return Each->GetDistanceTo(Player()) < 3000.f; }); });
	S.Do([]()
	{
		Player()->GetCharacterMovement()->DisableMovement();
		PlacePlayer(FVector(0.f, 0.f, 9000.f), 0.f);
	});
	S.Wait(45.f);
	S.Check(TEXT("deambulan"), []()
	{
		int32 Moved = 0;
		for (int32 Index = 0; Index < All.Num(); ++Index)
		{
			Moved += All[Index].IsValid() && FVector::Dist(All[Index]->GetActorLocation(), Starts[Index]) > 100.f;
		}
		return Moved >= 24;
	});
	S.Check(TEXT("siguen adentro del mapa"), []()
	{
		return !All.ContainsByPredicate([](const TWeakObjectPtr<AZombie>& Each)
		{
			const FVector Feet = Each.IsValid() ? Each->GetFeetLocation() : FVector(0.f, 0.f, -1000.f);
			return Feet.Z < -10.f || Feet.Z > 850.f || FMath::Abs(Feet.X) > 12200.f || FMath::Abs(Feet.Y) > 12200.f;
		});
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroSave, "ZonaCero.Guardado", ZonaCeroTests::Flags)
bool FZonaCeroSave::RunTest(const FString&)
{
	const FScript S{ this };
	S.Do([S]()
	{
		auto Check = [S](const TCHAR* What, bool bOk)
		{
			if (bOk) { UE_LOG(LogTemp, Display, TEXT("ZC OK     %s"), What); }
			else { S.Test->AddError(FString(TEXT("ZC FALLA  ")) + What); }
		};
		IFileManager& Files = IFileManager::Get();
		DeleteTestSave();
		UGameProfile* Game = Profile();
		Check(TEXT("en un mapa suelto no hay partida abierta"), !Game->IsOpen() && !Game->SaveGame());
		OpenTestGame();
		Check(TEXT("la partida nueva empieza vacía"), Game->Money == 0 && Game->GetStash()->GetItems().IsEmpty() && Game->GetBackpack()->GetItems().IsEmpty());

		ULootItem* Radio = Item(TEXT("Radio")); // 2x1
		Game->Money = 1234567;
		Game->GetStash()->Add(Item(TEXT("Bateria")));
		Game->GetStash()->Add(Radio);
		Game->GetStash()->Move(Radio, Game->GetStash(), FIntPoint(9, 6), true);
		Game->GetBackpack()->Add(Item(TEXT("Pistola"), 1, 4));
		Game->GetBackpack()->Add(Item(TEXT("Balas"), 13));
		// La segunda vez el archivo ya existe y hay que reemplazarlo.
		Check(TEXT("guarda dos veces seguidas"), Game->SaveGame() && Game->SaveGame() && !Files.FileExists(*(TestSave() + TEXT(".tmp"))));
		OpenTestGame();
		Check(TEXT("vuelve la plata"), Game->Money == 1234567);
		Check(TEXT("vuelve el depósito"), Game->GetStash()->GetItems().Num() == 2 && Game->GetStash()->GetTotalValue() == 7800);
		const ULootItem* Loaded = Game->GetStash()->ItemAt(FIntPoint(9, 7));
		Check(TEXT("cada cosa en su lugar"), Loaded && Loaded->Data == Radio->Data && Loaded->bRotated && Loaded->Cell == FIntPoint(9, 6));
		const ULootItem* Gun = Game->GetBackpack()->First(Data(TEXT("Pistola")));
		Check(TEXT("vuelve la mochila con las balas"), Gun && Gun->Loaded == 4 && Game->GetBackpack()->Count(Data(TEXT("Balas"))) == 13);

		Files.Move(*(TestSave() + TEXT(".tmp")), *TestSave());
		OpenTestGame();
		Check(TEXT("se recupera de un corte al guardar"), Game->Money == 1234567 && Files.FileExists(*TestSave()));

		const FString Can = Data(TEXT("Lata"))->GetPathName();
		auto Entry = [](const FString& Name, int32 X) { return FString::Printf(TEXT("{\"item\":\"%s\",\"x\":%d,\"y\":0}"), *Name, X); };
		FFileHelper::SaveStringToFile(FString::Printf(TEXT("{\"money\":50,\"stash\":[%s,%s,%s,%s]}"),
			*Entry(TEXT("/Game/Items/DA_NoExiste.DA_NoExiste"), 0), *Entry(Can, 0), *Entry(Can, 0), *Entry(Can, 99)), *TestSave());
		OpenTestGame();
		Check(TEXT("tolera objetos raros"), Game->Money == 50 && Game->GetStash()->GetItems().Num() == 3);
		Game->OpenGame(TestSave(), FIntPoint(1, 1), FIntPoint(1, 1));
		Check(TEXT("lo que ya no entra se vende"), Game->Money == 650 && Game->GetStash()->GetItems().Num() == 1);

		FFileHelper::SaveStringToFile(TEXT("{ cortado"), *TestSave());
		OpenTestGame();
		Check(TEXT("dañada: empieza de cero y la aparta"), Game->Money == 0 && Files.FileExists(*(TestSave() + TEXT(".roto"))) && !Files.FileExists(*TestSave()));

		UItemData* Ammo = Data(TEXT("Balas"));
		Game->Money = 5999;
		Game->Buy(Ammo, 5, 1200);
		Check(TEXT("sin plata no compra"), Game->Money == 5999 && Game->GetBackpack()->GetItems().IsEmpty());
		Game->Money = 20000;
		Game->Buy(Ammo, 5, 1200);
		Check(TEXT("compra balas para la mochila"), Game->Money == 14000 && Game->GetBackpack()->Count(Ammo) == 5);
		DeleteTestSave();
		Game->OpenGame(TestSave(), FIntPoint(1, 1), FIntPoint(1, 1));
		Game->Money = 20000;
		Game->GetBackpack()->Add(Item(TEXT("Balas"), 18));
		Game->GetStash()->Add(Item(TEXT("Lata")));
		Game->Buy(Ammo, 5, 1200);
		Check(TEXT("solo cobra las que entran"), Game->Money == 17600 && Game->GetBackpack()->Count(Ammo) == 20);
		Check(TEXT("sin lugar no vende"), !Game->CanBuy(Ammo, 5, 1200));
		Game->CloseGame();
		DeleteTestSave();
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroShelter, "ZonaCero.Refugio", ZonaCeroTests::Flags)
bool FZonaCeroShelter::RunTest(const FString&)
{
	const FScript S{ this };
	static TStrongObjectPtr<ULootItem> Fernet;
	static TStrongObjectPtr<ULootItem> Watch;
	auto Money = []() { return Shelter()->GetScreen()->MoneyText->GetText().ToString(); };
	auto InStash = [](const ULootItem* Of) { return Profile()->GetStash()->Contains(Of); };
	auto InBag = [](const ULootItem* Of) { return Profile()->GetBackpack()->Contains(Of); };

	S.Do([]()
	{
		DeleteTestSave();
		OpenTestGame();
		Fernet.Reset(Item(TEXT("Fernet")));
		Watch.Reset(Item(TEXT("Reloj")));
		for (ULootItem* Each : { Fernet.Get(), Watch.Get(), Item(TEXT("Lata")), Item(TEXT("Yerba")) })
		{
			Profile()->GetBackpack()->Add(Each);
		}
		Profile()->GetStash()->Add(Item(TEXT("Bateria")));
	});
	S.EnterShelter();
	S.Check(TEXT("no hay personaje y se ve el mouse"), []() { return !Controller()->GetPawn() && Controller()->bShowMouseCursor; });
	S.Check(TEXT("entra en la pantalla"), []()
	{
		const FGeometry& All = Shelter()->GetScreen()->GetCachedGeometry();
		const FGeometry& Quit = Shelter()->GetScreen()->MenuButton->GetCachedGeometry();
		const FVector2D Corner = FVector2D(All.AbsoluteToLocal(Shelter()->GetScreen()->GetStashGrid()->PointAt(FVector2D::ZeroVector)));
		const FVector2D End = FVector2D(All.AbsoluteToLocal(Quit.LocalToAbsolute(Quit.GetLocalSize())));
		return Corner.X > 0.f && Corner.Y > 0.f && End.X > Corner.X && End.X < All.GetLocalSize().X && End.Y < All.GetLocalSize().Y;
	});
	S.Do([]() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Pruebas/Refugio.png"), true, false); });
	S.Wait(0.2f);

	S.Do([]() { Click(CenterOf(Shelter()->GetScreen()->GetBackpackGrid(), Fernet.Get())); });
	S.Check(TEXT("un clic lo guarda en el depósito"), [=]() { return InStash(Fernet.Get()) && !InBag(Fernet.Get()); });
	S.Do([]() { Click(CenterOf(Shelter()->GetScreen()->GetStashGrid(), Fernet.Get())); });
	S.Check(TEXT("otro clic lo devuelve"), [=]() { return InBag(Fernet.Get()) && !InStash(Fernet.Get()); });
	S.Do([]() { Drag(CenterOf(Shelter()->GetScreen()->GetBackpackGrid(), Fernet.Get()), Shelter()->GetScreen()->GetStashGrid()->PointAt(FVector2D(6.f, 5.5f)), true); });
	S.Check(TEXT("se arrastra y se gira"), [=]() { return InStash(Fernet.Get()) && Fernet->bRotated && Fernet->Cell == FIntPoint(5, 5); });
	S.Do([]() { Drag(CenterOf(Shelter()->GetScreen()->GetStashGrid(), Fernet.Get()), Shelter()->GetScreen()->GetStashGrid()->PointAt(FVector2D(5.f, -1.f))); });
	S.Check(TEXT("soltarlo afuera no lo pierde"), [=]() { return InStash(Fernet.Get()) && Fernet->Cell == FIntPoint(5, 5); });
	S.Do([]() { Click(CenterOf(Shelter()->GetScreen()->GetBackpackGrid(), Watch.Get()), EKeys::RightMouseButton); });
	S.Wait(0.1f);
	S.Check(TEXT("clic derecho vende"), [=]() { return Profile()->Money == 9000 && !InBag(Watch.Get()) && Money() == TEXT("$9.000"); });
	S.Do([]() { Shelter()->GetScreen()->BuyAmmoButton->OnClicked.Broadcast(); });
	S.Wait(0.1f);
	S.Check(TEXT("compra balas"), [=]() { return Money() == TEXT("$3.000") && Profile()->GetBackpack()->Count(Data(TEXT("Balas"))) == 5 && !Shelter()->GetScreen()->BuyAmmoButton->GetIsEnabled(); });
	S.Do([]() { Shelter()->GetScreen()->SellAllButton->OnClicked.Broadcast(); });
	S.Wait(0.1f);
	S.Check(TEXT("vender todo vacía solo la mochila"), [=]() { return Money() == TEXT("$5.500") && Profile()->GetBackpack()->GetItems().IsEmpty() && InStash(Fernet.Get()) && !Shelter()->GetScreen()->SellAllButton->GetIsEnabled(); });
	S.Do([]() { OpenTestGame(); });
	S.Check(TEXT("se guardó solo"), []() { return Profile()->Money == 5500 && Profile()->GetStash()->GetItems().Num() == 2 && Profile()->GetBackpack()->GetItems().IsEmpty(); });

	// Elegir el mapa. El diseño lo cambia el usuario: se prueba que ande, no dónde está cada cosa.
	S.Do([]() { Shelter()->GetScreen()->StartRaidButton->OnClicked.Broadcast(); });
	S.Wait(0.3f);
	S.Check(TEXT("aparece la pantalla de mapas"), []() { return Shelter()->GetMapScreen() && Shelter()->GetMapScreen()->IsInViewport(); });
	S.Check(TEXT("hay un botón que lleva al centro, y se ve"), []()
	{
		const FGeometry& All = Shelter()->GetMapScreen()->GetCachedGeometry();
		const FGeometry& Button = MapButton()->GetCachedGeometry();
		const FVector2D At = FVector2D(All.AbsoluteToLocal(Button.LocalToAbsolute(Button.GetLocalSize() * 0.5f)));
		return Button.GetLocalSize().X > 10.f && At.X > 0.f && At.Y > 0.f && At.X < All.GetLocalSize().X && At.Y < All.GetLocalSize().Y;
	});
	S.Do([]() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Pruebas/Mapas.png"), true, false); });
	S.Wait(0.2f);
	S.Do([]() { MapButton()->Map = nullptr; });
	S.Do([]()
	{
		TArray<UWidget*> All;
		Shelter()->GetMapScreen()->WidgetTree->GetAllWidgets(All);
		for (UWidget* Each : All)
		{
			UMapButton* Button = Cast<UMapButton>(Each);
			if (Button && Button->Map.IsNull()) { Button->OnClicked.Broadcast(); }
		}
	});
	S.Wait(0.2f);
	S.Check(TEXT("un botón sin mapa no hace nada"), []() { return Shelter() && Shelter()->GetMapScreen()->IsInViewport(); });
	S.Do([]() { Shelter()->GetMapScreen()->Close(); });
	S.Check(TEXT("se puede volver"), []() { return !Shelter()->GetMapScreen()->IsInViewport() && Shelter()->GetScreen()->IsInViewport(); });
	S.Do([]() { Profile()->CloseGame(); DeleteTestSave(); });
	return true;
}

/** Menú principal, opciones y pausa. El diseño lo cambia el usuario: se prueba que ande, no dónde está cada cosa. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroMenu, "ZonaCero.Menu", ZonaCeroTests::Flags)
bool FZonaCeroMenu::RunTest(const FString&)
{
	const FScript S{ this };
	static float OldVolume, OldSensitivity;
	static int32 OldQuality;
	static bool bOldVSync, bOldFps, bWasFull;
	static FIntPoint OldSize;
	static float Clock, Turn;
	auto Menu = []() { return Shelter()->GetMenuScreen(); };
	auto Options = [=]() { return Menu()->GetOptionsScreen(); };
	auto Pause = []() { return Raid()->GetPauseScreen(); };
	auto Fps = []() -> UTextBlock*
	{
		TArray<UUserWidget*> Found;
		UWidgetBlueprintLibrary::GetAllWidgetsOfClass(World(), Found, UFpsCounter::StaticClass());
		return Found.Num() == 1 ? CastChecked<UFpsCounter>(Found[0])->Label : nullptr;
	};
	auto Look = []()
	{
		const float Before = Controller()->GetControlRotation().Yaw;
		Controller()->InputKey(FInputKeyEventArgs(nullptr, IPlatformInputDeviceMapper::Get().GetDefaultInputDevice(), EKeys::MouseX, 100.f, 1.f / 60.f, 1, FPlatformTime::Cycles64()));
		return Before;
	};

	S.Do([]()
	{
		const UGameOptions* Now = UGameOptions::Get();
		OldVolume = Now->GetVolume();
		OldSensitivity = Now->GetSensitivity();
		OldQuality = Now->GetQuality();
		bOldVSync = Now->IsVSyncEnabled();
		bOldFps = Now->IsFpsShown();
		UGameOptions::Get()->SetFpsShown(false);
		DeleteTestSave();
		OpenTestGame();
		Profile()->GetBackpack()->Add(Item(TEXT("Reloj")));
		Profile()->GetStash()->Add(Item(TEXT("Bateria")));
	});
	S.EnterShelter();
	S.Check(TEXT("con la partida abierta no aparece el menú"), [=]() { return !Menu(); });
	S.Check(TEXT("las opciones son las del proyecto"), []() { return GEngine->GetGameUserSettings()->IsA<UGameOptions>(); });
	S.Do([]() { Shelter()->GetScreen()->MenuButton->OnClicked.Broadcast(); });
	S.Wait(0.3f);
	S.Check(TEXT("el refugio abre el menú, con sus tres botones"), [=]() { return Menu() && Menu()->IsInViewport() && Menu()->PlayButton && Menu()->OptionsButton && Menu()->QuitButton; });
	S.Snapshot(TEXT("Menu"));
	S.Wait(1.f); // Dos fotos, para ver que el humo se mueve.
	S.Snapshot(TEXT("MenuDespues"));
	S.Do([]() { UiKey(EKeys::Escape); });
	S.Check(TEXT("Esc no lo cierra"), [=]() { return Menu()->IsInViewport(); });

	S.Do([=]() { Menu()->OptionsButton->OnClicked.Broadcast(); });
	S.Wait(0.3f);
	S.Check(TEXT("abre las opciones, completas"), [=]()
	{
		const UOptionsScreen* O = Options();
		return O && O->IsInViewport() && O->VolumeSlider && O->VolumeText && O->SensitivitySlider && O->SensitivityText && O->QualityButton
			&& O->QualityText && O->FullscreenButton && O->FullscreenText && O->VSyncButton && O->VSyncText && O->FpsButton && O->FpsText && O->BackButton;
	});
	S.Snapshot(TEXT("Opciones"));
	S.Do([=]()
	{
		UGameOptions::Get()->SetQuality(3);
		Options()->VolumeSlider->OnValueChanged.Broadcast(0.4f);
		Options()->SensitivitySlider->OnValueChanged.Broadcast(2.f);
		Options()->VSyncButton->OnClicked.Broadcast();
		Options()->QualityButton->OnClicked.Broadcast();
	});
	S.Check(TEXT("cambian el volumen y la sensibilidad"), [=]() { return UGameOptions::Get()->GetVolume() == 0.4f && UGameOptions::Get()->GetSensitivity() == 2.f && Options()->VolumeText->GetText().ToString() == TEXT("40 %"); });
	S.Check(TEXT("después de épica viene baja"), [=]()
	{
		const IConsoleVariable* Distance = IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ViewDistanceQuality"));
		return UGameOptions::Get()->GetQuality() == 0 && Distance->GetInt() == 0 && Options()->QualityText->GetText().ToString() == TEXT("Baja");
	});
	S.Check(TEXT("en baja los interiores siguen a oscuras"), []() { return IConsoleManager::Get().FindConsoleVariable(TEXT("sg.GlobalIlluminationQuality"))->GetInt() == 1 && IConsoleManager::Get().FindConsoleVariable(TEXT("sg.ShadowQuality"))->GetInt() == 1; });
	S.Check(TEXT("cambia la sincronización vertical"), []() { return UGameOptions::Get()->IsVSyncEnabled() != bOldVSync; });
	S.Check(TEXT("de fábrica no se ven los FPS"), [=]() { return Fps() && !Fps()->IsVisible() && Options()->FpsText->GetText().ToString() == TEXT("No"); });
	S.Do([=]() { Options()->FpsButton->OnClicked.Broadcast(); });
	S.Until(TEXT("aparecen los FPS"), 15.f, [=]() { return Fps()->IsVisible(); });
	S.Check(TEXT("al prenderlos se ven, con un número"), [=]() { return Fps()->IsVisible() && FCString::Atoi(*Fps()->GetText().ToString()) > 0 && Options()->FpsText->GetText().ToString() == TEXT("Sí"); });
	S.Snapshot(TEXT("OpcionesFps"));
	S.Do([=]() { bWasFull = UGameOptions::Get()->IsFullscreen(); OldSize = UGameOptions::Get()->GetScreenResolution(); Options()->FullscreenButton->OnClicked.Broadcast(); });
	S.WaitFrames();
	S.Check(TEXT("pasa de pantalla completa a ventana, o al revés"), [=]()
	{
		return UGameOptions::Get()->IsFullscreen() != bWasFull && Options()->FullscreenText->GetText().ToString() == (bWasFull ? TEXT("No") : TEXT("Sí"));
	});
	S.Do([]()
	{
		UGameOptions* Now = UGameOptions::Get();
		Now->SetFullscreen(bWasFull);
		Now->SetScreenResolution(OldSize);
		Now->ConfirmVideoMode();
	});
	S.Do([]() { UiKey(EKeys::Escape); });
	S.Check(TEXT("Esc vuelve al menú"), [=]() { return !Options()->IsInViewport() && Menu()->IsInViewport(); });
	S.Do([]() { UGameOptions::Get()->SetVolume(1.f); UGameOptions::Get()->SetFpsShown(false); UGameOptions::Get()->LoadSettings(true); });
	S.Check(TEXT("quedaron guardadas en el disco"), []() { return UGameOptions::Get()->GetVolume() == 0.4f && UGameOptions::Get()->GetSensitivity() == 2.f && UGameOptions::Get()->IsFpsShown(); });
	S.Do([]() { UGameOptions::Get()->SetQuality(OldQuality); });
	S.Do([=]() { Menu()->PlayButton->OnClicked.Broadcast(); });
	S.Snapshot(TEXT("RefugioFps"));
	S.Check(TEXT("jugar entra al refugio"), [=]() { return !Menu()->IsInViewport() && Shelter()->GetScreen()->IsInViewport(); });

	S.LeaveShelter();
	S.Do([=]() { Turn = Look(); });
	S.Wait(0.1f);
	S.Check(TEXT("con el doble de sensibilidad gira el doble"), []()
	{
		return FMath::IsNearlyEqual(FMath::FindDeltaAngleDegrees(Turn, float(Controller()->GetControlRotation().Yaw)), 100.f * Player()->MouseSensitivity * 2.f, 0.5f);
	}, []() { return FMath::FindDeltaAngleDegrees(Turn, float(Controller()->GetControlRotation().Yaw)); });
	S.Do([]() { Press(EKeys::Escape); Release(EKeys::Escape); });
	S.WaitFrames();
	S.Check(TEXT("Esc frena la raid"), [=]() { return Pause() && Pause()->IsInViewport() && World()->IsPaused() && Controller()->bShowMouseCursor; });
	S.Do([]() { Clock = Raid()->TimeLeft; });
	S.Until(TEXT("los FPS aparecen en pausa"), 15.f, [=]() { return Fps() && Fps()->IsVisible(); });
	S.Check(TEXT("los FPS siguen en la raid, también en pausa"), [=]() { return Fps() && Fps()->IsVisible() && FCString::Atoi(*Fps()->GetText().ToString()) > 0; });
	S.Snapshot(TEXT("Pausa"));
	S.Do([]() { UGameOptions::Get()->SetFpsShown(false); });
	S.WaitFrames();
	S.Check(TEXT("y se apagan en el momento"), [=]() { return !Fps()->IsVisible(); });
	S.WaitFrames();
	S.Check(TEXT("el reloj no corre"), []() { return Raid()->TimeLeft == Clock; });
	S.Do([]() { UiKey(EKeys::P); });
	S.WaitFrames();
	S.Check(TEXT("la misma tecla sigue jugando"), [=]() { return !Pause()->IsInViewport() && !World()->IsPaused() && !Player()->IsInputLocked() && !Controller()->bShowMouseCursor && Raid()->TimeLeft < Clock; });

	S.Do([]() { Press(EKeys::Tab); Release(EKeys::Tab); });
	S.Wait(0.2f);
	S.Do([]() { UiKey(EKeys::Escape); });
	S.Wait(0.2f);
	S.Check(TEXT("con la mochila abierta, Esc solo la cierra"), []() { return !Screen()->IsOpen() && !World()->IsPaused(); });

	S.Do([]() { Press(EKeys::P); Release(EKeys::P); });
	S.WaitFrames();
	S.Do([=]() { Pause()->AbandonButton->OnClicked.Broadcast(); });
	S.WaitFrames();
	S.Check(TEXT("abandonar pregunta antes"), [=]() { return World()->IsPaused() && Pause()->ConfirmPanel->IsVisible() && Profile()->GetBackpack()->GetItems().Num() == 1; });
	S.Snapshot(TEXT("Abandonar"));
	S.Do([]() { UiKey(EKeys::Escape); });
	S.Check(TEXT("Esc cancela"), [=]() { return Pause()->IsInViewport() && !Pause()->ConfirmPanel->IsVisible(); });
	S.Do([=]() { Pause()->AbandonButton->OnClicked.Broadcast(); Pause()->ConfirmButton->OnClicked.Broadcast(); });
	S.WaitForShelter();
	S.Check(TEXT("abandonar vuelve al refugio sin la mochila"), []() { return Profile()->GetBackpack()->GetItems().IsEmpty() && Profile()->GetStash()->GetItems().Num() == 1 && !World()->IsPaused(); });
	S.Check(TEXT("y no muestra el menú"), [=]() { return !Menu(); });
	S.Do([]()
	{
		// Como recién abierto el juego: sin partida abierta, y con la de prueba en lugar de la de verdad.
		Profile()->CloseGame();
		FCommandLine::Append(*FString::Printf(TEXT(" -Partida=\"%s\""), *TestSave()));
	});
	S.EnterShelter();
	S.Check(TEXT("al abrir el juego aparece solo"), [=]() { return Menu() && Menu()->IsInViewport() && Profile()->IsOpen() && Profile()->GetStash()->GetItems().Num() == 1; });
	S.Do([]()
	{
		UGameOptions* Now = UGameOptions::Get();
		Now->SetVolume(OldVolume);
		Now->SetSensitivity(OldSensitivity);
		Now->SetVSyncEnabled(bOldVSync);
		Now->SetFpsShown(bOldFps);
		Now->SetQuality(OldQuality);
		Now->SaveSettings();
		Profile()->CloseGame();
		DeleteTestSave();
	});
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroCycle, "ZonaCero.Ciclo", ZonaCeroTests::Flags)
bool FZonaCeroCycle::RunTest(const FString&)
{
	const FScript S{ this };
	S.Do([]()
	{
		DeleteTestSave();
		OpenTestGame();
		Profile()->Money = 500;
		Profile()->GetStash()->Add(Item(TEXT("MateDePlata")));
		Profile()->GetBackpack()->Add(Item(TEXT("Lata")));
		Profile()->GetBackpack()->Add(Item(TEXT("Pistola"), 1, 3));
	});
	S.EnterShelter();
	S.LeaveShelter();
	S.Check(TEXT("se sale al centro"), []() { return World()->GetMapName().EndsWith(TEXT("Centro")) && Raid()->DurationSeconds == 600.f; });
	S.Check(TEXT("entrás con tu mochila"), []() { return Bag()->GetItems().Num() == 2; });
	S.Do([]() { Player()->Equip(Player()->GetFirearm()); });
	S.Check(TEXT("y con la pistola cargada"), []() { return Player()->GetEquipped() == Player()->GetFirearm() && Player()->GetFirearm()->GetLoaded() == 3; });
	S.Do([]()
	{
		Bag()->Add(Item(TEXT("Dolares")));
		const FVector Exit = Raid()->GetZones()[0]->GetActorLocation();
		PlacePlayer(FVector(Exit.X, Exit.Y, 8.f), 0.f);
	});
	S.Until(TEXT("extrae"), 9.f, []() { return Raid()->Result == ERaidResult::Extracted; });
	S.Check(TEXT("el botón dice volver al refugio"), []() { return Raid()->GetHud()->RestartLabel->GetText().ToString().Contains(TEXT("Volver al refugio")); });
	S.Do([]() { OpenTestGame(); });
	S.Check(TEXT("extraer guarda la mochila"), []() { return Profile()->GetBackpack()->GetTotalValue() == 30300; });
	S.Do([]() { Raid()->GetHud()->RestartButton->OnClicked.Broadcast(); });
	S.WaitForShelter();
	S.Check(TEXT("y se ve en el refugio"), []() { return Shelter()->GetScreen()->GetBackpackGrid()->GetInventory()->GetTotalValue() == 30300; });

	S.LeaveShelter();
	S.Do([]() { Bag()->Add(Item(TEXT("Yerba"))); OpenTestGame(); });
	S.Check(TEXT("cortar a mitad de la raid devuelve lo que llevabas al entrar"), []() { return Profile()->GetBackpack()->GetTotalValue() == 30300; });
	S.Do([]() { Player()->ReceiveDamage(1000.f); });
	S.Wait(0.1f);
	S.Check(TEXT("la pantalla final dice lo que perdiste"), []() { return Raid()->GetHud()->EndDetail->GetText().ToString().Contains(TEXT("Perdiste 4 objetos por $31.000")); });
	S.Do([]() { OpenTestGame(); });
	S.Check(TEXT("morir vacía la mochila"), []() { return Profile()->GetBackpack()->GetItems().IsEmpty(); });
	S.Check(TEXT("el depósito y la plata quedan"), []() { return Profile()->Money == 500 && Profile()->GetStash()->GetTotalValue() == 6000; });

	S.Do([]() { Profile()->GetBackpack()->Add(Item(TEXT("Reloj"))); });
	S.EnterShelter();
	S.LeaveShelter();
	S.Do([]() { Raid()->TimeLeft = 0.1f; });
	S.Until(TEXT("se acaba el tiempo"), 2.f, []() { return Raid()->Result == ERaidResult::TimeUp; });
	S.Do([]() { OpenTestGame(); });
	S.Check(TEXT("quedarse sin tiempo también la vacía"), []() { return Profile()->GetBackpack()->GetItems().IsEmpty() && Profile()->Money == 500; });
	S.Do([]() { Profile()->CloseGame(); DeleteTestSave(); });
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroCity, "ZonaCero.Centro", ZonaCeroTests::Flags)
bool FZonaCeroCity::RunTest(const FString&)
{
	const FScript S{ this };
	for (int32 Index = 0; Index < 2; ++Index)
	{
		S.LoadCity();
		S.Check(TEXT("raid de 10 minutos con dos salidas"), []() { return Raid()->DurationSeconds == 600.f && Raid()->GetZones().Num() == 2; });
		S.RunTo(FString::Printf(TEXT("corriendo se llega a la salida %d"), Index + 1), 120.f, [Index]()
		{
			const FVector Zone = Raid()->GetZones()[Index]->GetActorLocation();
			return FVector(Zone.X, Zone.Y, 5.f);
		});
		S.Until(TEXT("y se extrae"), 8.f, []() { return Raid()->Result == ERaidResult::Extracted; });
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroCityPhotos, "ZonaCero.Fotos", ZonaCeroTests::Flags)
bool FZonaCeroCityPhotos::RunTest(const FString&)
{
	const FScript S{ this };
	S.LoadCity();
	S.Wait(3.f);
	S.Photo(TEXT("Inicio"), FVector(-11700.f, 0.f, 5.f), 0.f, 5.f);
	S.Photo(TEXT("Avenida"), FVector(-5000.f, 300.f, 5.f), 0.f, 12.f);
	S.Photo(TEXT("Obelisco"), FVector(-1800.f, -1500.f, 5.f), 40.f, 30.f);
	S.Photo(TEXT("Corrientes"), FVector(150.f, 2400.f, 5.f), 90.f, 3.f);
	S.Photo(TEXT("SalidaNorte"), FVector(10300.f, 300.f, 5.f), -5.f, 0.f);
	S.Photo(TEXT("Farmacia"), FVector(2900.f, 300.f, 5.f), 45.f, 12.f);
	S.Photo(TEXT("Hotel"), FVector(5900.f, 500.f, 5.f), 40.f, 15.f);
	S.Do([]() { Press(EKeys::T); Release(EKeys::T); });
	S.Photo(TEXT("Colectivo"), FVector(-5150.f, 1050.f, 5.f), -138.f, 3.f);
	S.Photo(TEXT("ColectivoAtras"), FVector(-6900.f, -500.f, 5.f), 42.f, 3.f);
	S.Photo(TEXT("Colectivo2"), FVector(400.f, 5200.f, 5.f), 120.f, 3.f);
	S.Photo(TEXT("LocalAdentro"), FVector(3400.f, 2300.f, 12.f), -60.f, 0.f);
	S.Photo(TEXT("HotelAdentro"), FVector(6700.f, 1650.f, 12.f), 60.f, 5.f);
	S.Photo(TEXT("HotelPiso1"), FVector(7000.f, 2200.f, 402.f), -100.f, -5.f);
	S.Photo(TEXT("Botin"), FVector(3700.f, 1900.f, 12.f), 90.f, -10.f);
	S.Photo(TEXT("AutosInicio"), FVector(-11650.f, 350.f, 5.f), 35.f, -8.f);
	S.Photo(TEXT("AutoOxidado"), FVector(-10700.f, -350.f, 5.f), -140.f, -8.f);
	S.Photo(TEXT("AutoVolcado"), FVector(-5000.f, -350.f, 5.f), 5.f, -8.f);
	S.Photo(TEXT("AutoDeCostado"), FVector(-8450.f, 200.f, 5.f), 10.f, -8.f);
	// Con los 36 zombies, para comparar cuánto tarda cada cuadro.
	S.LoadCity(true);
	S.Photo(TEXT("InicioConZombies"), FVector(-11700.f, 0.f, 5.f), 0.f, 0.f);
	S.Photo(TEXT("ObeliscoConZombies"), FVector(-1200.f, 1000.f, 5.f), 5.f, 0.f);
	return true;
}

namespace ZonaCeroTests
{
	/** Las piezas del mapa hechas con ese Blueprint, siempre en el mismo orden. */
	TArray<AActor*> Pieces(const TCHAR* Blueprint)
	{
		TArray<AActor*> All;
		for (AActor* Each : TActorRange<AActor>(World()))
		{
			if (Each->GetClass()->GetName() == FString(Blueprint) + TEXT("_C"))
			{
				All.Add(Each);
			}
		}
		All.Sort([](const AActor& A, const AActor& B) { return A.GetName() < B.GetName(); });
		return All;
	}

	/** Punto adentro de una pieza: metros hacia el fondo, a la derecha y hacia arriba. */
	FVector Inside(const AActor* Piece, float Back, float Right, float Up)
	{
		return Piece->GetActorTransform().TransformPosition(FVector(Back, Right, Up) * 100.f);
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroBuildings, "ZonaCero.Edificios", ZonaCeroTests::Flags)
bool FZonaCeroBuildings::RunTest(const FString&)
{
	const FScript S{ this };
	S.LoadCity();
	S.Check(TEXT("los autos tienen modelo y apoyan en la calle"), []()
	{
		TArray<AActor*> Cars = Pieces(TEXT("BP_Auto"));
		Cars.Append(Pieces(TEXT("BP_AutoLargo")));
		for (const AActor* Car : Cars)
		{
			const UStaticMeshComponent* Model = Car->FindComponentByClass<UStaticMeshComponent>();
			if (!Model || !Model->GetStaticMesh() || FMath::Abs(Model->Bounds.GetBox().Min.Z) > 30.f)
			{
				return false;
			}
		}
		return Cars.Num() > 0;
	});
	S.Check(TEXT("hay 12 locales y 2 edificios"), []() { return Pieces(TEXT("BP_Local")).Num() == 12 && Pieces(TEXT("BP_EdificioSubible")).Num() == 2; });
	S.Check(TEXT("se llega al fondo de todos los locales"), []()
	{
		for (const AActor* Shop : Pieces(TEXT("BP_Local")))
		{
			const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(World(), Player()->GetFeetLocation(), Inside(Shop, 10.f, -2.f, 0.15f));
			if (!Path || !Path->IsValid() || Path->IsPartial())
			{
				UE_LOG(LogTemp, Display, TEXT("ZC sin camino a %s"), *Shop->GetActorLocation().ToCompactString());
				return false;
			}
		}
		return true;
	});
	S.Do([]()
	{
		const AActor* Shop = Pieces(TEXT("BP_Local"))[0];
		PlacePlayer(Inside(Shop, -2.f, 0.f, 0.1f), 0.f);
	});
	S.Wait(0.3f);
	S.RunTo(TEXT("se entra a un local por la puerta"), 15.f, []() { return Inside(Pieces(TEXT("BP_Local"))[0], 10.f, -2.f, 0.15f); });

	for (int32 Index = 0; Index < 2; ++Index)
	{
		auto Building = [Index]() { return Pieces(TEXT("BP_EdificioSubible"))[Index]; };
		const FString Name = FString::Printf(TEXT("edificio %d: "), Index + 1);
		S.Do([=]() { PlacePlayer(Inside(Building(), -2.f, 4.f, 0.1f), 0.f); });
		S.Wait(0.3f);
		for (const float Height : { 4.f, 8.f })
		{
			S.RunTo(Name + FString::Printf(TEXT("se camina hasta los %.0f m"), Height), 40.f, [=]() { return Inside(Building(), 8.f, 2.f, Height + 0.05f); });
			S.Wait(0.2f);
			S.Check(Name + TEXT("y se está en ese piso"), [=]() { return FMath::Abs(Player()->GetFeetLocation().Z - Height * 100.f) < 20.f; }, []() { return Player()->GetFeetLocation().Z; });
		}
		S.RunTo(Name + TEXT("se vuelve a la calle"), 40.f, [=]() { return Inside(Building(), -2.f, 4.f, 0.1f); });
		S.Check(Name + TEXT("abajo"), []() { return Player()->GetFeetLocation().Z < 20.f; });
	}
	return true;
}

/** El cuerpo físico recién se crea al morir: tiene que caer y quedar sobre el piso, se lo esté mirando o no. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroBodies, "ZonaCero.Cuerpos", ZonaCeroTests::Flags)
bool FZonaCeroBodies::RunTest(const FString&)
{
	const FScript S{ this };
	for (const float Yaw : { East, West })
	{
		const FString Name = Yaw == East ? TEXT("mirándolo: ") : TEXT("de espaldas: ");
		S.Setup(BasicZombie, Along(500.f), 0.f, Along(0.f), Yaw);
		S.Wait(1.f);
		S.Do([]() { Zombie->TakeHit(1000.f, FVector(0.f, 300.f, 0.f)); });
		S.Wait(3.f);
		S.Check(Name + TEXT("el cuerpo tiene física"), []() { return Zombie->GetMesh()->IsSimulatingPhysics(); });
		S.Check(Name + TEXT("cayó y quedó en el piso"), []()
		{
			const float Head = Zombie->GetMesh()->GetSocketLocation(TEXT("head")).Z;
			return Head > -10.f && Head < 70.f;
		}, []() { return float(Zombie->GetMesh()->GetSocketLocation(TEXT("head")).Z); });
		S.Check(Name + TEXT("cerca de donde murió"), []()
		{
			return FVector::Dist2D(Zombie->GetMesh()->GetSocketLocation(TEXT("pelvis")), Zombie->GetActorLocation()) < 300.f;
		});
	}
	// Una foto de la caída, para mirarla.
	S.Photo(TEXT("Cuerpo"), Along(100.f), East, -20.f);

	// El común de cerca, en el centro y de noche: quieto, de los tres lados, y atacando.
	static const FVector Street(-5000.f, 300.f, 5.f);
	auto Appear = [&S](float Distance)
	{
		S.Do([Distance]()
		{
			if (Zombie.IsValid())
			{
				Zombie->Destroy();
			}
			PlacePlayer(Street, 0.f);
			Player()->MaxHealth = Player()->Health = 100000.f;
			Zombie = World()->SpawnActor<AZombie>(LoadClass<AZombie>(nullptr, BasicZombie), Street + FVector(Distance, 0.f, 95.f), FRotator(0.f, 180.f, 0.f));
			Zombie->SetIdle(1000.f);
		});
	};
	S.LoadCity();
	S.Do([]() { Player()->GetFlashlight()->Toggle(); });
	auto Shoot = [&S](const TCHAR* Name)
	{
		S.Do([Name]() { FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Pruebas/Zombie_%s.png"), Name), false, false); });
		S.Wait(0.2f);
	};
	Appear(230.f);
	S.Do([]() { Zombie->SetActorTickEnabled(false); });
	S.Wait(4.f);
	Shoot(TEXT("Frente"));
	S.Do([]() { Zombie->SetActorRotation(FRotator(0.f, 90.f, 0.f)); });
	S.Wait(0.5f);
	Shoot(TEXT("Costado"));
	S.Do([]() { Zombie->SetActorRotation(FRotator(0.f, 0.f, 0.f)); });
	S.Wait(0.5f);
	Shoot(TEXT("Espalda"));
	Appear(1000.f);
	S.Until(TEXT("viene hacia la luz"), 6.f, []() { return Is(EZombieState::Chase) && Gap() < 450.f; });
	Shoot(TEXT("Camina"));
	S.Until(TEXT("llega y ataca"), 8.f, []() { return Is(EZombieState::Attack); });
	S.Wait(0.35f);
	Shoot(TEXT("Ataca"));
	S.Wait(0.2f);
	Shoot(TEXT("Ataca2"));
	return true;
}

/** No es una prueba de sí o no: mide. Se corre sola, con Tools/Medir.ps1. */
IMPLEMENT_SIMPLE_AUTOMATION_TEST(FZonaCeroPerformance, "ZonaCero.Rendimiento", ZonaCeroTests::Flags)
bool FZonaCeroPerformance::RunTest(const FString&)
{
	const FScript S{ this };
	// Ajustes a comparar: "nombre:comando+comando;nombre:comando". Cada uno se suma a los anteriores.
	FString Text;
	FParse::Value(FCommandLine::Get(), TEXT("Ajustes="), Text);
	TArray<FString> Variants;
	Text.ParseIntoArray(Variants, TEXT(";"));
	Variants.Insert(TEXT("Actual:"), 0);

	S.LoadCity(true);
	S.Do([]()
	{
		const FIntPoint Size = GEngine->GameViewport->Viewport->GetSizeXY();
		UE_LOG(LogTemp, Display, TEXT("ZC OK     resolución %dx%d"), Size.X, Size.Y);
		// Que nadie muera ni se termine la raid en el medio.
		Player()->MaxHealth = Player()->Health = 1000000.f;
		Press(EKeys::T);
		Release(EKeys::T);
	});
	for (const FString& Variant : Variants)
	{
		FString Name, Commands;
		if (!Variant.Split(TEXT(":"), &Name, &Commands))
		{
			continue;
		}
		S.Do([Commands]()
		{
			TArray<FString> List;
			Commands.ParseIntoArray(List, TEXT("+"));
			for (const FString& Each : List)
			{
				GEngine->Exec(World(), *Each);
			}
		});
		auto Spot = [&](const TCHAR* Place, const FVector& Feet, float Yaw)
		{
			S.Do([=]() { PlacePlayer(Feet, Yaw); });
			S.Wait(1.5f);
			S.Measure(Name + TEXT(" ") + Place);
			S.Do([Name, Place]()
			{
				if (FParse::Param(FCommandLine::Get(), TEXT("Detalle"))) { GEngine->Exec(World(), TEXT("ProfileGPU")); }
				FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / FString::Printf(TEXT("Pruebas/Rendimiento_%s_%s.png"), *Name, Place), false, false);
			});
			S.Wait(0.3f);
		};
		Spot(TEXT("Inicio"), FVector(-11700.f, 0.f, 5.f), 0.f);
		Spot(TEXT("Obelisco"), FVector(-3400.f, 300.f, 5.f), 0.f);
		Spot(TEXT("Local"), FVector(3400.f, 2300.f, 12.f), -60.f);
		// Una docena de zombies encima, con la linterna prendida y a los tiros.
		S.Do([]()
		{
			GivePistol(8, 60);
			int32 Index = 0;
			for (AZombie* Each : TActorRange<AZombie>(World()))
			{
				if (Index < 12)
				{
					const float Angle = FMath::DegreesToRadians(-50.f + 100.f * Index / 11.f);
					Each->SetActorLocation(FVector(-2600.f, -300.f, 100.f) + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.f) * (Index % 2 ? 700.f : 450.f));
					Each->Investigate(FVector(-2600.f, -300.f, 5.f));
					++Index;
				}
			}
			Press(EKeys::LeftMouseButton);
			Release(EKeys::LeftMouseButton);
		});
		Spot(TEXT("Pelea"), FVector(-2600.f, -300.f, 5.f), 0.f);
	}
	return true;
}
#endif
