#include "Skills/SoraSkill.h"
#include "Characters/SoraCharacterBase.h"
#include "Characters/SoraPlayerCharacter.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraCombatComponent.h"
#include "FX/SoraFXActor.h"
#include "Engine/World.h"
#include "TimerManager.h"

namespace
{
	const FLinearColor Wind(0.45f, 0.95f, 0.85f, 1.f);
	const FLinearColor Shadow(0.65f, 0.25f, 1.f, 1.f);

	void Shake(ASoraCharacterBase* User, float Amount)
	{
		if (ASoraPlayerCharacter* Hero = Cast<ASoraPlayerCharacter>(User))
		{
			Hero->AddCameraShake(Amount);
		}
	}
}

// ---------------------------------------------------------------- Kaze-giri
USoraSkill_KazeGiri::USoraSkill_KazeGiri()
{
	DisplayName = TEXT("Кадзэ-гири");
	Description = TEXT("Рывок ветра сквозь врагов");
	Cooldown = 4.f;
	StaminaCost = 22.f;
	RequiredLevel = 1;
	Color = Wind;
}

void USoraSkill_KazeGiri::Execute(ASoraCharacterBase* User, USoraSkillComponent* Skills)
{
	const FVector Start = User->GetActorLocation();
	const FVector Forward = User->GetActorForwardVector();
	User->PlayAnim(TEXT("Skill0"), 0.6f);
	User->LaunchCharacter(Forward * 2600.f, true, false);

	ASoraFXActor::SpawnSlash(User->GetWorld(), Start + Forward * 250.f, User->GetActorRotation(), 520.f, Color, 0.3f);

	TWeakObjectPtr<ASoraCharacterBase> WeakUser = User;
	const float Damage = 42.f * Power();
	FTimerHandle Handle;
	User->GetWorldTimerManager().SetTimer(Handle, [WeakUser, Start, Damage, this]()
	{
		ASoraCharacterBase* U = WeakUser.Get();
		if (!U) return;
		const FVector End = U->GetActorLocation();
		const FVector Mid = (Start + End) * 0.5f;
		const float Radius = FVector::Dist(Start, End) * 0.5f + 130.f;
		U->GetCombat()->DealDamageInSphere(Mid, Radius, Damage, 300.f);
		ASoraFXActor::SpawnRing(U->GetWorld(), End, 220.f, Color, 0.35f);
		Shake(U, 0.8f);
	}, 0.2f, false);
}

// ---------------------------------------------------------------- Tsumuji
USoraSkill_Tsumuji::USoraSkill_Tsumuji()
{
	DisplayName = TEXT("Цумудзи");
	Description = TEXT("Вихрь клинка вокруг себя");
	Cooldown = 7.f;
	StaminaCost = 28.f;
	RequiredLevel = 2;
	Color = Wind;
}

void USoraSkill_Tsumuji::Execute(ASoraCharacterBase* User, USoraSkillComponent* Skills)
{
	TWeakObjectPtr<ASoraCharacterBase> WeakUser = User;
	const float Damage = 22.f * Power();
	User->PlayAnim(TEXT("Skill1"), 0.6f);
	for (int32 i = 0; i < 3; ++i)
	{
		FTimerHandle Handle;
		User->GetWorldTimerManager().SetTimer(Handle, [WeakUser, Damage, i, this]()
		{
			ASoraCharacterBase* U = WeakUser.Get();
			if (!U || U->IsDead()) return;
			const FVector C = U->GetActorLocation();
			U->GetCombat()->DealDamageInSphere(C, 330.f, Damage, i == 2 ? 600.f : 0.f);
			ASoraFXActor::SpawnRing(U->GetWorld(), C, 330.f, Color, 0.3f, 0.5f);
			U->AddActorWorldRotation(FRotator(0.f, 120.f, 0.f));
			Shake(U, 0.5f);
		}, 0.05f + i * 0.17f, false);
	}
}

// ---------------------------------------------------------------- Kyushu
USoraSkill_Kyushu::USoraSkill_Kyushu()
{
	DisplayName = TEXT("Кюсю");
	Description = TEXT("Поглощение: лечение и усиление клинка");
	Cooldown = 3.f;
	StaminaCost = 0.f;
	RequiredLevel = 3;
	bConsumesAbsorb = true;
	Color = Shadow;
}

void USoraSkill_Kyushu::Execute(ASoraCharacterBase* User, USoraSkillComponent* Skills)
{
	USoraAttributeComponent* A = User->GetAttributes();
	User->PlayAnim(TEXT("Skill2"), 1.2f);
	A->Heal(A->GetMaxHealth() * (0.3f + 0.05f * (Rank - 1)));
	A->ApplyDamageBuff(1.35f * Power(), 8.f);

	ASoraFXActor::SpawnBurst(User->GetWorld(), User->GetActorLocation(), 130.f, Color, 0.5f);
	ASoraFXActor::SpawnRing(User->GetWorld(), User->GetActorLocation(), 400.f, Color, 0.6f);
	Shake(User, 0.6f);
}

// ---------------------------------------------------------------- Kage no Hoko
USoraSkill_KageNoHoko::USoraSkill_KageNoHoko()
{
	DisplayName = TEXT("Кагэ-но Хоко");
	Description = TEXT("Взрыв тьмы: огромный урон вокруг");
	Cooldown = 18.f;
	StaminaCost = 40.f;
	RequiredLevel = 4;
	Color = Shadow;
}

void USoraSkill_KageNoHoko::Execute(ASoraCharacterBase* User, USoraSkillComponent* Skills)
{
	const float Radius = 540.f;
	User->PlayAnim(TEXT("Skill3"), 0.9f);
	// Telegraph: the ring gathers before the blast.
	ASoraFXActor::SpawnRing(User->GetWorld(), User->GetActorLocation(), Radius, Color, 0.4f, 1.0f);
	ASoraFXActor::SpawnBurst(User->GetWorld(), User->GetActorLocation(), 120.f, Color, 0.4f);

	TWeakObjectPtr<ASoraCharacterBase> WeakUser = User;
	const float Damage = 95.f * Power();
	FTimerHandle Handle;
	User->GetWorldTimerManager().SetTimer(Handle, [WeakUser, Damage, Radius, this]()
	{
		ASoraCharacterBase* U = WeakUser.Get();
		if (!U || U->IsDead()) return;
		const FVector C = U->GetActorLocation();
		U->GetCombat()->DealDamageInSphere(C, Radius, Damage, 1100.f);
		ASoraFXActor::SpawnBurst(U->GetWorld(), C, Radius * 0.6f, Color, 0.4f);
		ASoraFXActor::SpawnRing(U->GetWorld(), C, Radius * 1.4f, Color, 0.6f, 0.3f);
		Shake(U, 2.2f);
	}, 0.4f, false);
}
