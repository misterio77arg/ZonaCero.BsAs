#include "Player/Survivor.h"
#include "ZonaCero.h"
#include "Audio/GameSounds.h"
#include "Loot/GridInventory.h"
#include "Loot/GroundItem.h"
#include "Player/FlashlightComponent.h"
#include "Player/InteractorComponent.h"
#include "Shelter/GameProfile.h"
#include "UI/GameOptions.h"
#include "Weapons/FirearmComponent.h"
#include "Weapons/MeleeWeaponComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputActionValue.h"
#include "Kismet/GameplayStatics.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float BodyRadius = 30.f;
	constexpr float StandHeight = 180.f;
	constexpr float CrouchHeight = 120.f;
	constexpr float CrouchTransitionSpeed = 400.f;
	constexpr float EyeOffset = 12.f; // De los ojos al tope de la cabeza.
	constexpr float LeanSpeed = 6.f;
	constexpr float LeanWallMargin = 20.f;
	constexpr float MaxPitch = 88.f;
	constexpr float NoiseBurstSeconds = 0.25f;
	constexpr float StepLength = 150.f;
	constexpr float SprintStepLength = 210.f;
}

ASurvivor::ASurvivor()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = true;
	GetCapsuleComponent()->InitCapsuleSize(BodyRadius, StandHeight / 2.f);

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->NavAgentProps.bCanCrouch = true;
	Movement->SetCrouchedHalfHeight(CrouchHeight / 2.f);
	Movement->MaxAcceleration = 2200.f;
	Movement->bUseSeparateBrakingFriction = true;
	Movement->BrakingFriction = 0.f;
	Movement->BrakingDecelerationWalking = 2200.f;
	Movement->JumpZVelocity = 380.f;
	Movement->AirControl = 0.23f;
	Movement->MaxStepHeight = 30.f;

	Head = CreateDefaultSubobject<USceneComponent>(TEXT("Head"));
	Head->SetupAttachment(GetCapsuleComponent());
	Head->SetRelativeLocation(FVector(0.f, 0.f, StandHeight / 2.f - EyeOffset));

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Head);
	Camera->SetFieldOfView(100.f);

	Flashlight = CreateDefaultSubobject<UFlashlightComponent>(TEXT("Flashlight"));
	Flashlight->SetupAttachment(Camera);
	Flashlight->SetRelativeLocation(FVector(0.f, -15.f, -12.f));

	Interactor = CreateDefaultSubobject<UInteractorComponent>(TEXT("Interactor"));
	Interactor->SetupAttachment(Camera);

	Melee = CreateDefaultSubobject<UMeleeWeaponComponent>(TEXT("Melee"));
	Melee->SetupAttachment(Camera);
	Melee->SetRelativeLocation(FVector(55.f, 32.f, -36.f));

	Firearm = CreateDefaultSubobject<UFirearmComponent>(TEXT("Firearm"));
	Firearm->SetupAttachment(Camera);
	Firearm->SetRelativeLocation(FVector(42.f, 17.f, -17.f));

	// Modelos provisorios armados con formas básicas. Se reemplazan desde BP_Survivor.
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cylinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	auto AddPiece = [this](const TCHAR* Name, USceneComponent* Parent, UStaticMesh* Shape, const FVector& Location, const FVector& SizeCm)
	{
		UStaticMeshComponent* Piece = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Piece->SetupAttachment(Parent);
		Piece->SetStaticMesh(Shape);
		Piece->SetRelativeLocation(Location);
		Piece->SetRelativeScale3D(SizeCm / 100.f);
		Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Piece->SetCastShadow(false);
		return Piece;
	};
	Pipe = AddPiece(TEXT("Pipe"), Melee, Cylinder.Object, FVector(0.f, 0.f, 30.f), FVector(4.f, 4.f, 80.f));
	PipeHand = AddPiece(TEXT("PipeHand"), Melee, Cube.Object, FVector::ZeroVector, FVector(10.f, 9.f, 11.f));
	Slide = AddPiece(TEXT("Slide"), Firearm, Cube.Object, FVector(5.f, 0.f, 3.f), FVector(21.f, 3.5f, 4.5f));
	Grip = AddPiece(TEXT("Grip"), Firearm, Cube.Object, FVector(-2.f, 0.f, -4.f), FVector(5.f, 3.2f, 12.f));
	PistolHand = AddPiece(TEXT("PistolHand"), Firearm, Cube.Object, FVector(-3.f, 0.f, -6.5f), FVector(7.5f, 5.9f, 7.7f));

	UPointLightComponent* Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(Firearm);
	Flash->SetRelativeLocation(FVector(24.f, 0.f, 3.5f));
	Flash->SetLightColor(FLinearColor(1.f, 0.55f, 0.15f));
	Flash->SetIntensityUnits(ELightUnits::Candelas);
	Flash->SetIntensity(4.f);
	Flash->SetAttenuationRadius(900.f);
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);
	Firearm->Flash = Flash;
}

void ASurvivor::BeginPlay()
{
	Super::BeginPlay();
	// Viniendo del refugio se entra con la mochila de la partida; en un mapa suelto, con una vacía.
	const UGameProfile* Profile = UGameProfile::Get(this);
	Backpack = Profile && Profile->IsOpen() ? Profile->GetBackpack() : UGridInventory::Create(this, BackpackSize);
	Backpack->OnChanged.AddDynamic(this, &ASurvivor::OnBackpackChanged);
	Health = MaxHealth;
	Stamina = MaxStamina;
	SetEquipped(Melee);
}

void ASurvivor::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		PlayerController ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()) : nullptr)
	{
		if (InputMapping)
		{
			Subsystem->AddMappingContext(InputMapping, 0);
		}
	}

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	if (!Input || !InputMapping)
	{
		UE_LOG(LogZonaCero, Error, TEXT("%s no tiene controles asignados: revisar la categoría Controles de BP_Survivor."), *GetName());
		return;
	}
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASurvivor::OnMove);
	Input->BindAction(MoveAction, ETriggerEvent::Completed, this, &ASurvivor::OnMove);
	Input->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASurvivor::OnLook);
	Input->BindAction(LeanAction, ETriggerEvent::Triggered, this, &ASurvivor::OnLean);
	Input->BindAction(LeanAction, ETriggerEvent::Completed, this, &ASurvivor::OnLean);
	Input->BindAction(SprintAction, ETriggerEvent::Started, this, &ASurvivor::OnSprint);
	Input->BindAction(SprintAction, ETriggerEvent::Completed, this, &ASurvivor::OnSprint);
	Input->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	Input->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	Input->BindAction(CrouchAction, ETriggerEvent::Started, this, &ASurvivor::OnCrouch);
	Input->BindAction(AttackAction, ETriggerEvent::Started, this, &ASurvivor::OnAttack);
	Input->BindAction(ReloadAction, ETriggerEvent::Started, this, &ASurvivor::OnReload);
	Input->BindAction(FlashlightAction, ETriggerEvent::Started, this, &ASurvivor::OnFlashlight);
	Input->BindAction(MeleeAction, ETriggerEvent::Started, this, &ASurvivor::OnMelee);
	Input->BindAction(FirearmAction, ETriggerEvent::Started, this, &ASurvivor::OnFirearm);
	Input->BindAction(InteractAction, ETriggerEvent::Started, this, &ASurvivor::OnInteract);
	Input->BindAction(InventoryAction, ETriggerEvent::Started, this, &ASurvivor::OnInventory);
	if (PauseAction)
	{
		Input->BindAction(PauseAction, ETriggerEvent::Started, this, &ASurvivor::OnPause);
	}
}

void ASurvivor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bControlsDisabled)
	{
		UpdateMovement();
		UpdateNoise(DeltaSeconds);
		UpdateStamina(DeltaSeconds);
		UpdateSteps(DeltaSeconds);
		UpdateHeartbeat(DeltaSeconds);
	}
	UpdateCamera(DeltaSeconds);
}

void ASurvivor::ReceiveDamage(float Amount)
{
	if (Health <= 0.f || bControlsDisabled)
	{
		return;
	}
	Health = FMath::Max(Health - Amount, 0.f);
	UGameSounds::Play(this, HurtSounds, 0.5f);
	OnDamaged.Broadcast();
	if (Health <= 0.f)
	{
		OnDied.Broadcast();
	}
}

bool ASurvivor::SpendStamina(float Amount)
{
	if (Stamina < Amount)
	{
		return false;
	}
	Stamina -= Amount;
	StaminaWait = StaminaRegenDelay;
	return true;
}

void ASurvivor::ReportNoise(float Radius)
{
	BurstNoise = Radius;
	BurstLeft = NoiseBurstSeconds;
	NoiseRadius = FMath::Max(NoiseRadius, Radius);
}

void ASurvivor::KickView(float Degrees)
{
	if (Controller)
	{
		FRotator Rotation = Controller->GetControlRotation();
		Rotation.Pitch = FMath::Min(FRotator::NormalizeAxis(Rotation.Pitch) + Degrees, MaxPitch);
		Controller->SetControlRotation(Rotation);
	}
}

void ASurvivor::Equip(UWeaponComponent* Weapon)
{
	if (Weapon && Weapon != Equipped && Weapon->IsAvailable() && !Equipped->IsBusy())
	{
		SetEquipped(Weapon);
	}
}

void ASurvivor::SetEquipped(UWeaponComponent* Weapon)
{
	Equipped = Weapon;
	Melee->SetEquipped(Weapon == Melee);
	Firearm->SetEquipped(Weapon == Firearm);
}

void ASurvivor::OnBackpackChanged()
{
	if (Equipped && !Equipped->IsAvailable())
	{
		SetEquipped(Melee);
	}
}

/** Suelta lo que estuviera apretado: con la entrada cortada, el aviso de soltar la tecla no llega. */
void ASurvivor::ReleaseInput()
{
	bWantsSprint = false;
	bIsSprinting = false;
	MoveInput = FVector2D::ZeroVector;
	LeanInput = 0.f;
	StopJumping();
}

void ASurvivor::SetInputLocked(bool bLocked)
{
	APlayerController* PlayerController = Cast<APlayerController>(Controller);
	if (!PlayerController || bControlsDisabled || bLocked == bInputLocked)
	{
		return;
	}
	bInputLocked = bLocked;
	PlayerController->FlushPressedKeys();
	if (bLocked)
	{
		ReleaseInput();
		DisableInput(PlayerController);
	}
	else
	{
		EnableInput(PlayerController);
	}
}

TArray<FKey> ASurvivor::GetKeysFor(const UInputAction* Action) const
{
	const APlayerController* PlayerController = Cast<APlayerController>(Controller);
	const UEnhancedInputLocalPlayerSubsystem* Subsystem =
		PlayerController ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()) : nullptr;
	return Subsystem && Action ? Subsystem->QueryKeysMappedToAction(Action) : TArray<FKey>();
}

void ASurvivor::DisableControls()
{
	bControlsDisabled = true;
	ReleaseInput();
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	Melee->SetComponentTickEnabled(false);
	Firearm->SetComponentTickEnabled(false);
	if (APlayerController* PlayerController = Cast<APlayerController>(Controller))
	{
		DisableInput(PlayerController);
	}
}

FVector ASurvivor::GetFeetLocation() const
{
	return GetActorLocation() - FVector(0.f, 0.f, GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
}

FVector ASurvivor::GetEyeLocation() const
{
	return Head->GetComponentLocation();
}

FVector ASurvivor::GetChestLocation() const
{
	return GetFeetLocation() + FVector(0.f, 0.f, BodyHeight * 0.6f);
}

void ASurvivor::OnMove(const FInputActionValue& Value)
{
	// Al abrir la mochila caminando, este aviso puede llegar después del bloqueo, en el mismo cuadro.
	MoveInput = bInputLocked ? FVector2D::ZeroVector : Value.Get<FVector2D>();
}

void ASurvivor::OnLook(const FInputActionValue& Value)
{
	const FVector2D Look = Value.Get<FVector2D>() * MouseSensitivity * UGameOptions::Get()->GetSensitivity();
	if (Controller)
	{
		FRotator Rotation = Controller->GetControlRotation();
		Rotation.Yaw += Look.X;
		Rotation.Pitch = FMath::Clamp(FRotator::NormalizeAxis(Rotation.Pitch) + Look.Y, -MaxPitch, MaxPitch);
		Controller->SetControlRotation(Rotation);
	}
}

void ASurvivor::OnLean(const FInputActionValue& Value)
{
	LeanInput = bInputLocked ? 0.f : Value.Get<float>();
}

void ASurvivor::OnSprint(const FInputActionValue& Value)
{
	bWantsSprint = !bInputLocked && Value.Get<bool>();
}

void ASurvivor::OnCrouch()
{
	if (bIsCrouched)
	{
		UnCrouch(); // Unreal verifica solo que haya lugar arriba.
	}
	else
	{
		Crouch();
	}
}

void ASurvivor::OnAttack()
{
	Equipped->Attack();
}

void ASurvivor::OnReload()
{
	Firearm->Reload();
}

void ASurvivor::OnFlashlight()
{
	Flashlight->Toggle();
}

void ASurvivor::OnMelee()
{
	Equip(Melee);
}

void ASurvivor::OnFirearm()
{
	Equip(Firearm);
}

void ASurvivor::OnInteract()
{
	if (ALootContainer* Container = Interactor->GetContainer())
	{
		OnInventoryRequested.Broadcast(Container);
	}
	else if (AGroundItem* Ground = Interactor->GetGroundItem())
	{
		Ground->PickUp(Backpack);
	}
}

void ASurvivor::OnInventory()
{
	OnInventoryRequested.Broadcast(nullptr);
}

void ASurvivor::OnPause()
{
	OnPauseRequested.Broadcast();
}

void ASurvivor::UpdateMovement()
{
	const bool bRunningForward = bWantsSprint && MoveInput.Y > 0.1f;
	if (bIsCrouched && bRunningForward)
	{
		UnCrouch();
	}
	bIsSprinting = bRunningForward && !bIsCrouched;

	GetCharacterMovement()->MaxWalkSpeed = bIsSprinting ? SprintSpeed : WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
	if (!MoveInput.IsNearlyZero())
	{
		AddMovementInput(GetActorForwardVector(), MoveInput.Y);
		AddMovementInput(GetActorRightVector(), MoveInput.X);
	}
}

void ASurvivor::UpdateCamera(float DeltaSeconds)
{
	const float HalfHeight = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight();
	BodyHeight = FMath::FInterpConstantTo(BodyHeight, HalfHeight * 2.f, DeltaSeconds, CrouchTransitionSpeed);

	float Target = bIsSprinting ? 0.f : LeanInput;
	if (Target != 0.f)
	{
		Target *= FreeLeanFraction(FMath::Sign(Target));
	}
	Lean = FMath::FInterpConstantTo(Lean, Target, DeltaSeconds, LeanSpeed);

	Head->SetRelativeLocationAndRotation(
		FVector(0.f, Lean * LeanDistance, BodyHeight - EyeOffset - HalfHeight),
		FRotator(0.f, 0.f, Lean * LeanAngle));
	Camera->SetRelativeRotation(FRotator(FRotator::NormalizeAxis(GetControlRotation().Pitch), 0.f, 0.f));
}

/** Cuánto se puede inclinar (0 a 1) sin meter la cámara en una pared. */
float ASurvivor::FreeLeanFraction(float Side) const
{
	const FVector From = GetFeetLocation() + FVector(0.f, 0.f, BodyHeight - EyeOffset);
	const FVector To = From + GetActorRightVector() * Side * (LeanDistance + LeanWallMargin);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(Lean), false, this);
	FHitResult Hit;
	if (!GetWorld()->LineTraceSingleByChannel(Hit, From, To, ECC_Visibility, Params))
	{
		return 1.f;
	}
	return FMath::Clamp((Hit.Distance - LeanWallMargin) / LeanDistance, 0.f, 1.f);
}

void ASurvivor::UpdateNoise(float DeltaSeconds)
{
	if (GetVelocity().Size2D() < 30.f)
	{
		NoiseRadius = 0.f;
	}
	else if (bIsCrouched)
	{
		NoiseRadius = CrouchNoise;
	}
	else
	{
		NoiseRadius = bIsSprinting ? SprintNoise : WalkNoise;
	}

	if (BurstLeft > 0.f)
	{
		BurstLeft -= DeltaSeconds;
		NoiseRadius = FMath::Max(NoiseRadius, BurstNoise);
	}
}

void ASurvivor::UpdateStamina(float DeltaSeconds)
{
	if (StaminaWait > 0.f)
	{
		StaminaWait -= DeltaSeconds;
	}
	else
	{
		Stamina = FMath::Min(Stamina + StaminaRegen * DeltaSeconds, MaxStamina);
	}
}

void ASurvivor::UpdateSteps(float DeltaSeconds)
{
	if (!GetCharacterMovement()->IsMovingOnGround())
	{
		return;
	}
	StepDistance += GetVelocity().Size2D() * DeltaSeconds;
	if (StepDistance >= (bIsSprinting ? SprintStepLength : StepLength))
	{
		StepDistance = 0.f;
		UGameSounds::Play(this, StepSounds, bIsCrouched ? 0.05f : (bIsSprinting ? 0.5f : 0.2f), 0.08f);
	}
}

void ASurvivor::UpdateHeartbeat(float DeltaSeconds)
{
	HeartbeatLeft -= DeltaSeconds;
	const float Danger = 1.f - Health / FMath::Max(MaxHealth * HeartbeatBelow, 1.f); // De 0 (recién empieza) a 1.
	if (Danger >= 0.f && HeartbeatLeft <= 0.f && Health > 0.f)
	{
		HeartbeatLeft = FMath::Lerp(1.1f, 0.6f, Danger);
		if (HeartbeatSound)
		{
			UGameplayStatics::PlaySound2D(this, HeartbeatSound, FMath::Lerp(0.35f, 0.9f, Danger));
		}
	}
}
