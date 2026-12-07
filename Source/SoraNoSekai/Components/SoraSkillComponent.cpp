#include "Components/SoraSkillComponent.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraCombatComponent.h"
#include "Characters/SoraCharacterBase.h"
#include "Skills/SoraSkill.h"
#include "Core/SoraAudio.h"
#include "GameFramework/CharacterMovementComponent.h"

USoraSkillComponent::USoraSkillComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void USoraSkillComponent::BeginPlay()
{
	Super::BeginPlay();

	Skills = {
		NewObject<USoraSkill_KazeGiri>(this),
		NewObject<USoraSkill_Tsumuji>(this),
		NewObject<USoraSkill_Kyushu>(this),
		NewObject<USoraSkill_KageNoHoko>(this),
	};
	ReadyTime.Init(0.f, Skills.Num());

	if (USoraCombatComponent* Combat = GetOwner()->FindComponentByClass<USoraCombatComponent>())
	{
		Combat->OnHitLanded.AddDynamic(this, &USoraSkillComponent::HandleHitLanded);
	}
}

USoraSkill* USoraSkillComponent::GetSkill(int32 Slot) const
{
	return Skills.IsValidIndex(Slot) ? Skills[Slot].Get() : nullptr;
}

float USoraSkillComponent::GetCooldownRemaining(int32 Slot) const
{
	if (!ReadyTime.IsValidIndex(Slot) || !GetWorld())
	{
		return 0.f;
	}
	return FMath::Max(0.f, ReadyTime[Slot] - GetWorld()->GetTimeSeconds());
}

bool USoraSkillComponent::IsUnlocked(int32 Slot) const
{
	const USoraSkill* Skill = GetSkill(Slot);
	const USoraAttributeComponent* A = GetOwner()->FindComponentByClass<USoraAttributeComponent>();
	return Skill && A && A->Level >= Skill->RequiredLevel;
}

bool USoraSkillComponent::TryActivate(int32 Slot)
{
	ASoraCharacterBase* User = Cast<ASoraCharacterBase>(GetOwner());
	USoraSkill* Skill = GetSkill(Slot);
	if (!User || !Skill || User->IsDead() || !IsUnlocked(Slot) || GetCooldownRemaining(Slot) > 0.f)
	{
		return false;
	}
	USoraCombatComponent* Combat = User->GetCombat();
	if (User->GetCharacterMovement()->IsFalling() || (Combat->IsBusy() && !Combat->IsAttacking()))
	{
		return false; // airborne or mid-dodge
	}
	if (Skill->bConsumesAbsorb && Absorb < MaxAbsorb)
	{
		return false;
	}
	if (Skill->StaminaCost > 0.f && !User->GetAttributes()->SpendStamina(Skill->StaminaCost))
	{
		return false;
	}

	if (Combat->IsAttacking())
	{
		Combat->Interrupt(); // skills cancel normal attacks
	}
	if (Skill->bConsumesAbsorb)
	{
		Absorb = 0.f;
	}
	ReadyTime[Slot] = GetWorld()->GetTimeSeconds() + Skill->Cooldown;
	Skill->Execute(User, this);
	USoraAudioSubsystem::Play(this, TEXT("skill"), User->GetActorLocation(), 0.8f);
	OnSkillUsed.Broadcast(Slot, Skill);
	return true;
}

bool USoraSkillComponent::UpgradeSkill(int32 Slot)
{
	USoraSkill* Skill = GetSkill(Slot);
	USoraAttributeComponent* A = GetOwner()->FindComponentByClass<USoraAttributeComponent>();
	if (!Skill || !A || A->SkillPoints <= 0 || Skill->Rank >= USoraSkill::MaxRank || !IsUnlocked(Slot))
	{
		return false;
	}
	--A->SkillPoints;
	++Skill->Rank;
	return true;
}

void USoraSkillComponent::AddAbsorb(float Amount)
{
	Absorb = FMath::Clamp(Absorb + Amount, 0.f, MaxAbsorb);
}

void USoraSkillComponent::HandleHitLanded(AActor* Target, float Damage)
{
	AddAbsorb(Damage * AbsorbPerDamage);
}

TArray<int32> USoraSkillComponent::GetRanks() const
{
	TArray<int32> Ranks;
	for (const USoraSkill* Skill : Skills)
	{
		Ranks.Add(Skill ? Skill->Rank : 1);
	}
	return Ranks;
}

void USoraSkillComponent::SetRanks(const TArray<int32>& Ranks)
{
	for (int32 i = 0; i < Skills.Num() && i < Ranks.Num(); ++i)
	{
		Skills[i]->Rank = FMath::Clamp(Ranks[i], 1, USoraSkill::MaxRank);
	}
}
