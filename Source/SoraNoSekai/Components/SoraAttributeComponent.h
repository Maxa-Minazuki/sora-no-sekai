#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SoraAttributeComponent.generated.h"

class USoraAttributeComponent;

// Observer pattern: UI, AI and other systems subscribe to these events instead of polling.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FSoraOnHealthChanged, USoraAttributeComponent*, Attributes, float, NewHealth, float, Delta);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSoraOnStaminaChanged, float, NewStamina, float, MaxStamina);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSoraOnExperienceChanged, int32, Experience, int32, ExperienceToNextLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSoraOnLevelUp, int32, NewLevel);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSoraOnDeath, AActor*, Killer);

/** RPG stats of any living actor: health, stamina, level, experience and core attributes. */
UCLASS(ClassGroup = (Sora), meta = (BlueprintSpawnableComponent))
class SORANOSEKAI_API USoraAttributeComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USoraAttributeComponent();

	// --- Core attributes ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Stats", meta = (ClampMin = "1"))
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	int32 Strength = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	int32 Agility = 10;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	int32 Spirit = 10;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	int32 Experience = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	int32 SkillPoints = 0;

	// --- Base values (before attribute scaling) ---
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	float BaseMaxHealth = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	float BaseMaxStamina = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	float StaminaRegenPerSecond = 25.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	float StaminaRegenDelay = 0.8f;

	// --- Events ---
	UPROPERTY(BlueprintAssignable, Category = "Sora|Events")
	FSoraOnHealthChanged OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "Sora|Events")
	FSoraOnStaminaChanged OnStaminaChanged;

	UPROPERTY(BlueprintAssignable, Category = "Sora|Events")
	FSoraOnExperienceChanged OnExperienceChanged;

	UPROPERTY(BlueprintAssignable, Category = "Sora|Events")
	FSoraOnLevelUp OnLevelUp;

	UPROPERTY(BlueprintAssignable, Category = "Sora|Events")
	FSoraOnDeath OnDeath;

	// --- API ---
	/** Returns the damage actually applied. */
	UFUNCTION(BlueprintCallable, Category = "Sora|Stats")
	float ApplyDamage(float Amount, AActor* DamageInstigator);

	UFUNCTION(BlueprintCallable, Category = "Sora|Stats")
	void Heal(float Amount);

	/** Returns false (and spends nothing) if there is not enough stamina. */
	UFUNCTION(BlueprintCallable, Category = "Sora|Stats")
	bool SpendStamina(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Sora|Stats")
	void AddExperience(int32 Amount);

	UFUNCTION(BlueprintPure, Category = "Sora|Stats")
	int32 GetExperienceToNextLevel() const;

	UFUNCTION(BlueprintPure, Category = "Sora|Stats")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Sora|Stats")
	float GetMaxHealth() const { return MaxHealth; }

	UFUNCTION(BlueprintPure, Category = "Sora|Stats")
	float GetStamina() const { return Stamina; }

	UFUNCTION(BlueprintPure, Category = "Sora|Stats")
	float GetMaxStamina() const { return MaxStamina; }

	UFUNCTION(BlueprintPure, Category = "Sora|Stats")
	bool IsAlive() const { return Health > 0.f; }

	/** Multiplier applied to outgoing physical damage. */
	UFUNCTION(BlueprintPure, Category = "Sora|Stats")
	float GetAttackMultiplier() const;

	/** Temporary outgoing-damage boost (e.g. the Absorb skill). */
	UFUNCTION(BlueprintCallable, Category = "Sora|Stats")
	void ApplyDamageBuff(float Multiplier, float Duration);

	UFUNCTION(BlueprintPure, Category = "Sora|Stats")
	float GetDamageBuffRemaining() const;

	// --- Equipment bonuses (set by the inventory) ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	float BonusAttack = 0.f;

	/** Flat damage reduction per hit. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	float BonusDefense = 0.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Stats")
	float BonusMaxHealth = 0.f;

	/** Call after changing bonuses or base stats. Keeps current health ratio. */
	UFUNCTION(BlueprintCallable, Category = "Sora|Stats")
	void RefreshStats();

	/** Restores health and stamina to max (rest, respawn, load). */
	UFUNCTION(BlueprintCallable, Category = "Sora|Stats")
	void RestoreFull();

protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void RecalculateDerivedStats(bool bRefill);
	void LevelUp();

	float Health = 0.f;
	float MaxHealth = 0.f;
	float Stamina = 0.f;
	float MaxStamina = 0.f;
	float LastStaminaUseTime = -100.f;
	float DamageBuff = 1.f;
	float DamageBuffEndTime = -1.f;
};
