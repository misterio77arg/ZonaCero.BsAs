#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Survivor.generated.h"

class AGroundItem;
class ALootContainer;
class UCameraComponent;
class UFirearmComponent;
class UFlashlightComponent;
class UGridInventory;
class UInputAction;
class UInputMappingContext;
class UInteractorComponent;
class UMeleeWeaponComponent;
class UStaticMeshComponent;
class USoundBase;
class UWeaponComponent;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSurvivorEvent);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInventoryRequested, ALootContainer*, Container);

/**
 * Jugador en primera persona: caminar, correr, agacharse, saltar, inclinarse y usar armas.
 * Los valores se ajustan en BP_Survivor, en las categorías que empiezan con "Zona Cero".
 */
UCLASS()
class ZONACERO_API ASurvivor : public ACharacter
{
	GENERATED_BODY()

public:
	ASurvivor();

	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	/** Le saca vida. Al llegar a cero avisa con OnDied. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void ReceiveDamage(float Amount);

	/** Gasta energía si alcanza; si no, devuelve false. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	bool SpendStamina(float Amount);

	/** Ruido breve, además del de moverse: un golpe o un disparo. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void ReportNoise(float Radius);

	/** Retroceso: levanta la mira. */
	void KickView(float Degrees);

	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void Equip(UWeaponComponent* Weapon);

	/** Con el inventario abierto el jugador se queda quieto. */
	void SetInputLocked(bool bLocked);

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	bool IsInputLocked() const { return bInputLocked; }

	/** Teclas asignadas a una acción en IMC_ZonaCero. */
	TArray<FKey> GetKeysFor(const UInputAction* Action) const;

	/** Congela al jugador al terminar la raid. */
	void DisableControls();

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	bool IsSprinting() const { return bIsSprinting; }

	/** Desde qué distancia te oyen los zombies en este momento (cm). */
	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	float GetNoiseRadius() const { return NoiseRadius; }

	FVector GetEyeLocation() const;
	FVector GetChestLocation() const;
	FVector GetFeetLocation() const;

	UCameraComponent* GetCamera() const { return Camera; }
	UFlashlightComponent* GetFlashlight() const { return Flashlight; }
	UMeleeWeaponComponent* GetMelee() const { return Melee; }
	UFirearmComponent* GetFirearm() const { return Firearm; }
	UWeaponComponent* GetEquipped() const { return Equipped; }
	UInteractorComponent* GetInteractor() const { return Interactor; }

	UFUNCTION(BlueprintPure, Category = "Zona Cero")
	UGridInventory* GetBackpack() const { return Backpack; }

	/** Pide abrir la mochila, sola o junto a un contenedor. La atiende la pantalla de inventario. */
	UPROPERTY(BlueprintAssignable, Category = "Zona Cero")
	FInventoryRequested OnInventoryRequested;

	/** Pide el menú de pausa. Lo atiende la raid. */
	UPROPERTY(BlueprintAssignable, Category = "Zona Cero")
	FSurvivorEvent OnPauseRequested;

	UPROPERTY(BlueprintAssignable, Category = "Zona Cero")
	FSurvivorEvent OnDamaged;

	UPROPERTY(BlueprintAssignable, Category = "Zona Cero")
	FSurvivorEvent OnDied;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero")
	float Health = 100.f;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero")
	float Stamina = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Vida y energía")
	float MaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Vida y energía")
	float MaxStamina = 100.f;

	/** Energía que recupera por segundo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Vida y energía")
	float StaminaRegen = 28.f;

	/** Pausa después de gastar energía (segundos). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Vida y energía")
	float StaminaRegenDelay = 0.7f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Velocidad (cm por segundo)")
	float WalkSpeed = 320.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Velocidad (cm por segundo)")
	float SprintSpeed = 580.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Velocidad (cm por segundo)")
	float CrouchSpeed = 170.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Inclinación")
	float LeanDistance = 40.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Inclinación")
	float LeanAngle = 12.f;

	/** Desde qué distancia te oyen los zombies al caminar (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Ruido (cm)")
	float WalkNoise = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Ruido (cm)")
	float SprintNoise = 1400.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Ruido (cm)")
	float CrouchNoise = 150.f;

	/** Casillas de la mochila (ancho y alto). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Mochila")
	FIntPoint BackpackSize = FIntPoint(5, 5);

	/** Lo que aparece en el piso al tirar un objeto. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Mochila")
	TSubclassOf<AGroundItem> GroundItemClass;

	/** Grados que gira la cámara por cada píxel del mouse. Las opciones del juego lo multiplican. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Cámara")
	float MouseSensitivity = 0.115f;

	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> StepSounds;

	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> HurtSounds;

	/** Latido con poca vida; más rápido y más fuerte cuanto menos queda. */
	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TObjectPtr<USoundBase> HeartbeatSound;

	/** Vida a la que empieza el latido (de 0 a 1). */
	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos", meta = (ClampMin = 0, ClampMax = 1))
	float HeartbeatBelow = 0.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputMappingContext> InputMapping;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> SprintAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> CrouchAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> LeanAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> ReloadAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> FlashlightAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> MeleeAction;

	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> FirearmAction;

	/** Revisar un contenedor o agarrar algo del piso. */
	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> InteractAction;

	/** Abrir la mochila. */
	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> InventoryAction;

	/** Abrir el menú de pausa. */
	UPROPERTY(EditDefaultsOnly, Category = "Zona Cero|Controles")
	TObjectPtr<UInputAction> PauseAction;

protected:
	virtual void BeginPlay() override;

private:
	void OnMove(const FInputActionValue& Value);
	void OnLook(const FInputActionValue& Value);
	void OnLean(const FInputActionValue& Value);
	void OnSprint(const FInputActionValue& Value);
	void OnCrouch();
	void OnAttack();
	void OnReload();
	void OnFlashlight();
	void OnMelee();
	void OnFirearm();
	void OnInteract();
	void OnInventory();
	void OnPause();

	UFUNCTION()
	void OnBackpackChanged();

	void ReleaseInput();
	void SetEquipped(UWeaponComponent* Weapon);
	void UpdateMovement();
	void UpdateCamera(float DeltaSeconds);
	void UpdateNoise(float DeltaSeconds);
	void UpdateStamina(float DeltaSeconds);
	void UpdateSteps(float DeltaSeconds);
	void UpdateHeartbeat(float DeltaSeconds);
	float FreeLeanFraction(float Side) const;

	/** Cabeza: baja al agacharse y se corre al inclinarse. La cámara cuelga de acá. */
	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<USceneComponent> Head;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UFlashlightComponent> Flashlight;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UMeleeWeaponComponent> Melee;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UFirearmComponent> Firearm;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UInteractorComponent> Interactor;

	// Piezas de los modelos. Tienen que ser UPROPERTY para que BP_Survivor guarde sus materiales.
	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UStaticMeshComponent> Pipe;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UStaticMeshComponent> PipeHand;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UStaticMeshComponent> Slide;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UStaticMeshComponent> Grip;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UStaticMeshComponent> PistolHand;

	UPROPERTY(Transient)
	TObjectPtr<UWeaponComponent> Equipped;

	UPROPERTY(Transient)
	TObjectPtr<UGridInventory> Backpack;

	FVector2D MoveInput = FVector2D::ZeroVector;
	float LeanInput = 0.f;
	float Lean = 0.f; // -1 izquierda, 1 derecha
	float BodyHeight = 180.f;
	float NoiseRadius = 0.f;
	float BurstNoise = 0.f;
	float BurstLeft = 0.f;
	float StaminaWait = 0.f;
	float StepDistance = 0.f;
	float HeartbeatLeft = 0.f;
	bool bWantsSprint = false;
	bool bIsSprinting = false;
	bool bInputLocked = false;
	bool bControlsDisabled = false;
};
