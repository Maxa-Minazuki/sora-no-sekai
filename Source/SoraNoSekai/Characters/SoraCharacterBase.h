#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SoraCharacterBase.generated.h"

class USoraAttributeComponent;
class USoraCombatComponent;
class UMaterialInstanceDynamic;

/** Shared base for the hero, companions and enemies: stats + combat + death handling. */
UCLASS(Abstract)
class SORANOSEKAI_API ASoraCharacterBase : public ACharacter
{
	GENERATED_BODY()

public:
	ASoraCharacterBase();

	UFUNCTION(BlueprintPure, Category = "Sora")
	USoraAttributeComponent* GetAttributes() const { return Attributes; }

	UFUNCTION(BlueprintPure, Category = "Sora")
	USoraCombatComponent* GetCombat() const { return Combat; }

	UFUNCTION(BlueprintPure, Category = "Sora")
	bool IsDead() const { return bIsDead; }

	/** Recolours the body (factories call this before BeginPlay). */
	void SetBodyMaterial(UMaterialInterface* Material) { BodyMaterial = Material; }

	/** Plays an animation from the character's action set (see USoraAnimInstance). Safe if none. */
	bool PlayAnim(FName Key, float Duration = -1.f, bool bHoldLastFrame = false);

	/** Experience granted to whoever kills this character. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Sora")
	int32 ExperienceReward = 0;

	/** Team name; characters with the same team never damage each other. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora")
	FName Team = TEXT("Neutral");

protected:
	virtual void BeginPlay() override;

	UFUNCTION()
	virtual void HandleHealthChanged(USoraAttributeComponent* InAttributes, float NewHealth, float Delta);

	UFUNCTION()
	virtual void HandleDeath(AActor* Killer);

	virtual bool ShouldRagdollOnDeath() const { return true; }

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora")
	TObjectPtr<USoraAttributeComponent> Attributes;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora")
	TObjectPtr<USoraCombatComponent> Combat;

	/** Optional material applied to every slot of the body mesh (placeholder colouring). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora")
	TObjectPtr<UMaterialInterface> BodyMaterial;

	/** Draws a katana in the right hand (NPCs turn it off). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Weapon")
	bool bShowKatana = true;

	/** Blade colour override (enemies get dark blades). Null = steel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Weapon")
	TObjectPtr<UMaterialInterface> BladeMaterial;

	/** Fine-tuning of how the katana sits in the hand bone. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Weapon")
	FRotator KatanaRotation = FRotator(0.f, 0.f, 0.f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Weapon")
	FVector KatanaOffset = FVector::ZeroVector;

	UPROPERTY(VisibleAnywhere, Category = "Sora|Weapon") TObjectPtr<USceneComponent> KatanaRoot;
	UPROPERTY(VisibleAnywhere, Category = "Sora|Weapon") TObjectPtr<UStaticMeshComponent> KatanaBlade;
	UPROPERTY(VisibleAnywhere, Category = "Sora|Weapon") TObjectPtr<UStaticMeshComponent> KatanaGuard;
	UPROPERTY(VisibleAnywhere, Category = "Sora|Weapon") TObjectPtr<UStaticMeshComponent> KatanaHandle;

	void AttachKatana();

	/** Seconds the corpse stays before being removed (0 = keep forever). */
	UPROPERTY(EditAnywhere, Category = "Sora")
	float CorpseLifeSpan = 6.f;

	virtual void Tick(float DeltaSeconds) override;

	bool bIsDead = false;

private:
	UPROPERTY()
	TArray<TObjectPtr<UMaterialInstanceDynamic>> BodyMaterials;

	float FlashAmount = 0.f;
};
