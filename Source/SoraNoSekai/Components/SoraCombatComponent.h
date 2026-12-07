#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SoraCombatComponent.generated.h"

class UAnimMontage;
class USoraAttributeComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSoraOnHitLanded, AActor*, Target, float, Damage);

/** One attack in a combo chain. Works without animation (timings drive the hit), montage is optional. */
USTRUCT(BlueprintType)
struct FSoraAttackData
{
	GENERATED_BODY()

	/** Animation key understood by USoraAnimInstance (e.g. "Light0", "Heavy"). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName AnimKey;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Damage = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float StaminaCost = 8.f;

	/** Total attack time, seconds. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Duration = 0.5f;

	/** When the blade connects, seconds after start. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float HitTime = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Range = 170.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Radius = 90.f;

	/** Forward lunge applied at the start of the swing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Lunge = 250.f;
};

/** Melee combat: light combo, heavy attack and dodge with invulnerability frames. */
UCLASS(ClassGroup = (Sora), meta = (BlueprintSpawnableComponent))
class SORANOSEKAI_API USoraCombatComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USoraCombatComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Combat")
	TArray<FSoraAttackData> LightCombo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Combat")
	FSoraAttackData HeavyAttack;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Combat|Dodge")
	float DodgeStaminaCost = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Combat|Dodge")
	float DodgeStrength = 1400.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Combat|Dodge")
	float DodgeDuration = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Combat|Dodge")
	float InvulnerabilityTime = 0.3f;

	/** Idle time after which the combo restarts from the first hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Combat")
	float ComboResetTime = 0.9f;

	UPROPERTY(BlueprintAssignable, Category = "Sora|Events")
	FSoraOnHitLanded OnHitLanded;

	UFUNCTION(BlueprintCallable, Category = "Sora|Combat")
	void RequestLightAttack();

	UFUNCTION(BlueprintCallable, Category = "Sora|Combat")
	void RequestHeavyAttack();

	/** Direction in world space; zero means "dodge backwards". */
	UFUNCTION(BlueprintCallable, Category = "Sora|Combat")
	void RequestDodge(FVector WorldDirection);

	UFUNCTION(BlueprintPure, Category = "Sora|Combat")
	bool IsBusy() const { return bIsAttacking || bIsDodging; }

	UFUNCTION(BlueprintPure, Category = "Sora|Combat")
	bool IsAttacking() const { return bIsAttacking; }

	UFUNCTION(BlueprintPure, Category = "Sora|Combat")
	bool IsInvulnerable() const { return bInvulnerable; }

	/** Cancels the current action (used when the owner is staggered or dies). */
	void Interrupt();

	/**
	 * Damages every hostile pawn inside the sphere (respects teams and dodge i-frames).
	 * BaseDamage is scaled by the owner's attack multiplier. Returns the number of targets hit.
	 */
	int32 DealDamageInSphere(const FVector& Center, float Radius, float BaseDamage, float Knockback = 0.f);

	/** Equipped weapon (Bridge: weapon type x element). Null = bare default stats. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Combat")
	TObjectPtr<class USoraWeapon> Weapon;

	void SetWeapon(class USoraWeapon* NewWeapon);

	/** Colour used for this character's slash trails. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Combat")
	FLinearColor SlashColor = FLinearColor(0.55f, 0.9f, 1.f, 1.f);

protected:
	virtual void BeginPlay() override;

private:
	void StartAttack(const FSoraAttackData& Attack);
	void PerformHit();
	void FinishAttack();
	void FinishDodge();
	void EndInvulnerability();
	USoraAttributeComponent* GetAttributes() const;

	FSoraAttackData CurrentAttack;
	int32 ComboIndex = 0;
	bool bIsAttacking = false;
	bool bIsDodging = false;
	bool bInvulnerable = false;
	bool bComboQueued = false;
	float LastAttackEndTime = -100.f;

	FTimerHandle HitTimer;
	FTimerHandle AttackEndTimer;
	FTimerHandle DodgeEndTimer;
	FTimerHandle InvulnTimer;
};
