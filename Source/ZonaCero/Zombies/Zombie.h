#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Zombie.generated.h"

class AAIController;
class ASurvivor;
class UAnimSequenceBase;
class UAudioComponent;
class USoundAttenuation;
class USoundBase;

UENUM(BlueprintType)
enum class EZombieState : uint8
{
	Wander UMETA(DisplayName = "Deambula"),
	Investigate UMETA(DisplayName = "Investiga"),
	Chase UMETA(DisplayName = "Persigue"),
	Attack UMETA(DisplayName = "Ataca"),
	Stagger UMETA(DisplayName = "Aturdido"),
	Dead UMETA(DisplayName = "Muerto")
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FZombieSpottedPlayer, class AZombie* /*Spotter*/, const FVector& /*At*/);

/**
 * Zombie: deambula con su horda, investiga ruidos, persigue y pega.
 * BP_Zombie es el básico. Para otro tipo: crear un Blueprint hijo de BP_Zombie, cambiar los
 * valores de "Zona Cero" y sumarlo a Specials en la horda.
 */
UCLASS()
class ZONACERO_API AZombie : public ACharacter
{
	GENERATED_BODY()

public:
	AZombie();

	virtual void Tick(float DeltaSeconds) override;

	/** Va a mirar un lugar, salvo que ya esté ocupado con el jugador. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void Investigate(const FVector& At);

	/** Un golpe lo empuja y le corta el ataque (salvo a los pesados), y le avisa dónde estás. */
	UFUNCTION(BlueprintCallable, Category = "Zona Cero")
	void TakeHit(float Amount, const FVector& Push);

	bool IsHead(const FVector& Point) const;
	FVector GetFeetLocation() const;

	/** Lo deja quieto al terminar la raid. */
	void Freeze();

	/** Lo hace esperar en el lugar antes de volver a deambular. */
	void SetIdle(float Seconds);

	FZombieSpottedPlayer OnSpottedPlayer;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero")
	EZombieState State = EZombieState::Wander;

	UPROPERTY(BlueprintReadOnly, Category = "Zona Cero")
	float Health = 100.f;

	/** Punto alrededor del cual deambula; lo mueve la horda. */
	FVector Home = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Cuerpo")
	float MaxHealth = 100.f;

	/** Segundos aturdido después de un golpe. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Cuerpo")
	float StaggerTime = 0.6f;

	/** Los golpes no lo frenan ni lo empujan. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Cuerpo")
	bool bHeavy = false;

	/** Desde esta altura para arriba es cabeza (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Cuerpo")
	float HeadHeight = 142.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Velocidad (cm por segundo)")
	float WanderSpeed = 80.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Velocidad (cm por segundo)")
	float InvestigateSpeed = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Velocidad (cm por segundo)")
	float ChaseSpeed = 280.f;

	/** Grados por segundo. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Velocidad (cm por segundo)")
	float TurnSpeed = 285.f;

	/** Hasta dónde ve (cm). La mitad si el jugador está agachado; más si usa la linterna. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Sentidos")
	float SightRange = 1600.f;

	/** Ángulo total de visión (grados). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Sentidos")
	float SightAngle = 110.f;

	/** A esta distancia te nota aunque esté de espaldas (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Sentidos")
	float TouchRange = 150.f;

	/** Segundos viéndote antes de perseguir. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Sentidos")
	float ReactionTime = 0.5f;

	/** Segundos que persigue sin verte. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Sentidos")
	float MemoryTime = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Ataque")
	float Damage = 20.f;

	/** Distancia a la que empieza el ataque (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Ataque")
	float AttackRange = 130.f;

	/** Si te alejás más que esto antes del golpe, falla (cm). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Ataque")
	float HitRange = 170.f;

	/** Segundos desde que empieza el ataque hasta que pega. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Ataque")
	float AttackWindup = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Ataque")
	float AttackCooldown = 0.8f;

	/** Velocidad con la que sigue avanzando mientras prepara el golpe (cm/s). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Zona Cero|Ataque")
	float LungeSpeed = 0.f;

	UPROPERTY(EditAnywhere, Category = "Zona Cero|Animaciones")
	TArray<TObjectPtr<UAnimSequenceBase>> AttackAnimations;

	UPROPERTY(EditAnywhere, Category = "Zona Cero|Animaciones")
	TArray<TObjectPtr<UAnimSequenceBase>> HitAnimations;

	/** Más de 1 es una voz más aguda. */
	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	float VoicePitch = 1.f;

	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> GroanSounds;

	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> StepSounds;

	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> AttackSounds;

	/** Cuando te descubre y empieza a perseguirte. */
	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> SpottedSounds;

	/** Cuando le pegan y sobrevive. */
	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> HitSounds;

	UPROPERTY(EditAnywhere, Category = "Zona Cero|Sonidos")
	TArray<TObjectPtr<USoundBase>> DeathSounds;

protected:
	virtual void BeginPlay() override;

private:
	void UpdateSenses(float Elapsed);
	bool CanSeePlayer() const;
	float GetCurrentSightRange() const;
	bool HasLineTo(const FVector& Point) const;
	float DistanceToPlayer() const;

	void TickWander(float DeltaSeconds);
	void TickInvestigate(float DeltaSeconds);
	void TickChase();
	void TickAttack(float DeltaSeconds);

	void StartWander();
	void StartAttack();
	void Die(const FVector& Push);
	void GoTo(const FVector& Destination, float Speed);
	void Halt();
	bool HasArrived(float DeltaSeconds);
	void FacePlayer(float DeltaSeconds);

	void UpdateSounds(float DeltaSeconds);
	void PlayVoice(const TArray<TObjectPtr<USoundBase>>& Options);
	void PlayAnimation(const TArray<TObjectPtr<UAnimSequenceBase>>& Options, float Seconds);

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UAudioComponent> Voice;

	UPROPERTY(VisibleAnywhere, Category = "Zona Cero")
	TObjectPtr<UAudioComponent> Steps;

	UPROPERTY(Transient)
	TObjectPtr<ASurvivor> Player;

	UPROPERTY(Transient)
	TObjectPtr<AAIController> AI;

	FVector LastKnown = FVector::ZeroVector;
	FVector Goal = FVector::ZeroVector;
	bool bHasGoal = false;
	bool bSeesPlayer = false;
	bool bHasStruck = false;
	float SeenFor = 0.f;
	float UnseenFor = 0.f;
	float SenseLeft = 0.f;
	float IdleLeft = 0.f;
	float TravelTime = 0.f;
	float AttackTime = 0.f;
	float StaggerLeft = 0.f;
	float GroanLeft = 0.f;
	float StepDistance = 0.f;
	float OwnPitch = 1.f;
};
