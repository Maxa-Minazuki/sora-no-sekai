#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SoraSkillComponent.generated.h"

class USoraSkill;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FSoraOnSkillUsed, int32, Slot, USoraSkill*, Skill);

/** Owns the hero's skill slots, cooldowns and the Absorption meter (filled by landing hits). */
UCLASS(ClassGroup = (Sora), meta = (BlueprintSpawnableComponent))
class SORANOSEKAI_API USoraSkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	USoraSkillComponent();

	static constexpr int32 NumSlots = 4;

	UFUNCTION(BlueprintCallable, Category = "Sora|Skills")
	bool TryActivate(int32 Slot);

	/** Spends one skill point to raise the skill's rank. */
	UFUNCTION(BlueprintCallable, Category = "Sora|Skills")
	bool UpgradeSkill(int32 Slot);

	UFUNCTION(BlueprintPure, Category = "Sora|Skills")
	USoraSkill* GetSkill(int32 Slot) const;

	UFUNCTION(BlueprintPure, Category = "Sora|Skills")
	float GetCooldownRemaining(int32 Slot) const;

	UFUNCTION(BlueprintPure, Category = "Sora|Skills")
	bool IsUnlocked(int32 Slot) const;

	UFUNCTION(BlueprintPure, Category = "Sora|Skills")
	float GetAbsorbFraction() const { return Absorb / MaxAbsorb; }

	UFUNCTION(BlueprintCallable, Category = "Sora|Skills")
	void AddAbsorb(float Amount);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Skills")
	float MaxAbsorb = 100.f;

	/** Absorption gained per point of damage dealt. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora|Skills")
	float AbsorbPerDamage = 0.45f;

	UPROPERTY(BlueprintAssignable, Category = "Sora|Events")
	FSoraOnSkillUsed OnSkillUsed;

	/** Ranks for saving/loading. */
	TArray<int32> GetRanks() const;
	void SetRanks(const TArray<int32>& Ranks);

protected:
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void HandleHitLanded(AActor* Target, float Damage);

	UPROPERTY()
	TArray<TObjectPtr<USoraSkill>> Skills;

	TArray<float> ReadyTime;
	float Absorb = 0.f;
};
