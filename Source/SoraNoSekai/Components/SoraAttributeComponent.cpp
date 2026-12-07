#include "Components/SoraAttributeComponent.h"
#include "SoraNoSekai.h"

USoraAttributeComponent::USoraAttributeComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.05f;
}

void USoraAttributeComponent::BeginPlay()
{
	Super::BeginPlay();
	RecalculateDerivedStats(true);
}

void USoraAttributeComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!IsAlive() || Stamina >= MaxStamina)
	{
		return;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	if (Now - LastStaminaUseTime < StaminaRegenDelay)
	{
		return;
	}

	Stamina = FMath::Min(MaxStamina, Stamina + StaminaRegenPerSecond * DeltaTime);
	OnStaminaChanged.Broadcast(Stamina, MaxStamina);
}

float USoraAttributeComponent::ApplyDamage(float Amount, AActor* DamageInstigator)
{
	if (Amount <= 0.f || !IsAlive())
	{
		return 0.f;
	}

	Amount = FMath::Max(1.f, Amount - BonusDefense);

	const float OldHealth = Health;
	Health = FMath::Max(0.f, Health - Amount);
	const float Applied = OldHealth - Health;

	OnHealthChanged.Broadcast(this, Health, -Applied);

	if (!IsAlive())
	{
		OnDeath.Broadcast(DamageInstigator);
	}
	return Applied;
}

void USoraAttributeComponent::Heal(float Amount)
{
	if (Amount <= 0.f || !IsAlive())
	{
		return;
	}

	const float OldHealth = Health;
	Health = FMath::Min(MaxHealth, Health + Amount);
	OnHealthChanged.Broadcast(this, Health, Health - OldHealth);
}

bool USoraAttributeComponent::SpendStamina(float Amount)
{
	if (Stamina < Amount)
	{
		return false;
	}

	Stamina -= Amount;
	LastStaminaUseTime = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
	OnStaminaChanged.Broadcast(Stamina, MaxStamina);
	return true;
}

int32 USoraAttributeComponent::GetExperienceToNextLevel() const
{
	// Smooth curve: 100, 180, 300, 460, ...
	return 60 + 20 * Level * (Level + 1);
}

void USoraAttributeComponent::AddExperience(int32 Amount)
{
	if (Amount <= 0)
	{
		return;
	}

	Experience += Amount;
	while (Experience >= GetExperienceToNextLevel())
	{
		Experience -= GetExperienceToNextLevel();
		LevelUp();
	}
	OnExperienceChanged.Broadcast(Experience, GetExperienceToNextLevel());
}

float USoraAttributeComponent::GetAttackMultiplier() const
{
	float M = 1.f + (Strength - 10) * 0.05f + (Level - 1) * 0.03f + BonusAttack * 0.01f;
	if (GetDamageBuffRemaining() > 0.f)
	{
		M *= DamageBuff;
	}
	return M;
}

void USoraAttributeComponent::ApplyDamageBuff(float Multiplier, float Duration)
{
	DamageBuff = Multiplier;
	DamageBuffEndTime = GetWorld()->GetTimeSeconds() + Duration;
}

float USoraAttributeComponent::GetDamageBuffRemaining() const
{
	return GetWorld() ? FMath::Max(0.f, DamageBuffEndTime - GetWorld()->GetTimeSeconds()) : 0.f;
}

void USoraAttributeComponent::RefreshStats()
{
	const float Ratio = MaxHealth > 0.f ? Health / MaxHealth : 1.f;
	RecalculateDerivedStats(false);
	Health = FMath::Clamp(MaxHealth * Ratio, 1.f, MaxHealth);
	OnHealthChanged.Broadcast(this, Health, 0.f);
}

void USoraAttributeComponent::RestoreFull()
{
	RecalculateDerivedStats(true);
}

void USoraAttributeComponent::LevelUp()
{
	++Level;
	++Strength;
	++Agility;
	++Spirit;
	SkillPoints += 1;

	RecalculateDerivedStats(true);
	UE_LOG(LogSora, Log, TEXT("%s reached level %d"), *GetNameSafe(GetOwner()), Level);
	OnLevelUp.Broadcast(Level);
}

void USoraAttributeComponent::RecalculateDerivedStats(bool bRefill)
{
	MaxHealth = BaseMaxHealth + (Level - 1) * 12.f + (Spirit - 10) * 6.f + BonusMaxHealth;
	MaxStamina = BaseMaxStamina + (Agility - 10) * 4.f;

	Health = bRefill ? MaxHealth : FMath::Min(Health, MaxHealth);
	Stamina = bRefill ? MaxStamina : FMath::Min(Stamina, MaxStamina);

	OnHealthChanged.Broadcast(this, Health, 0.f);
	OnStaminaChanged.Broadcast(Stamina, MaxStamina);
}
