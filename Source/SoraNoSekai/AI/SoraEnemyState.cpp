#include "AI/SoraEnemyState.h"
#include "Characters/SoraEnemyCharacter.h"
#include "Components/SoraCombatComponent.h"
#include "Characters/SoraPlayerCharacter.h"
#include "Kismet/GameplayStatics.h"

void USoraEnemyState_Idle::Tick(ASoraEnemyCharacter* E, float DeltaSeconds)
{
	APawn* Player = UGameplayStatics::GetPlayerPawn(E, 0);
	const ASoraCharacterBase* PlayerCharacter = Cast<ASoraCharacterBase>(Player);
	if (!Player || (PlayerCharacter && PlayerCharacter->IsDead()))
	{
		return;
	}

	if (FVector::Dist(Player->GetActorLocation(), E->GetActorLocation()) <= E->AggroRadius)
	{
		E->Target = Player;
		E->SetState(ESoraEnemyState::Chase);
	}
	else if (FVector::Dist2D(E->HomeLocation, E->GetActorLocation()) > 150.f)
	{
		E->AddMovementInput((E->HomeLocation - E->GetActorLocation()).GetSafeNormal2D(), 0.5f); // walk back home
	}
}

void USoraEnemyState_Chase::Tick(ASoraEnemyCharacter* E, float DeltaSeconds)
{
	APawn* TargetPawn = E->Target.Get();
	const ASoraCharacterBase* TargetCharacter = Cast<ASoraCharacterBase>(TargetPawn);
	if (!TargetPawn || (TargetCharacter && TargetCharacter->IsDead())
		|| FVector::Dist(E->HomeLocation, E->GetActorLocation()) > E->LeashRadius)
	{
		E->Target = nullptr;
		E->SetState(ESoraEnemyState::Idle);
		return;
	}

	if (const ASoraPlayerCharacter* Hero = Cast<ASoraPlayerCharacter>(TargetPawn); Hero && Hero->IsInDialogue())
	{
		return; // wait politely while the hero is talking
	}

	const FVector ToTarget = TargetPawn->GetActorLocation() - E->GetActorLocation();
	const float Distance = ToTarget.Size2D();
	const float Now = E->GetWorld()->GetTimeSeconds();

	// Turn smoothly toward the target while running.
	const FRotator Desired = ToTarget.GetSafeNormal2D().Rotation();
	E->SetActorRotation(FMath::RInterpTo(E->GetActorRotation(), Desired, DeltaSeconds, 6.f));

	if (E->TrySpecialAttack(TargetPawn, Distance)) // boss hook (Template Method)
	{
		E->SetState(ESoraEnemyState::Attack);
		return;
	}

	if (Distance <= E->AttackRange)
	{
		if (Now - E->LastAttackTime >= E->AttackCooldown)
		{
			E->LastAttackTime = Now;
			E->SetActorRotation(Desired);
			E->GetCombat()->RequestLightAttack();
			E->SetState(ESoraEnemyState::Attack);
		}
		return; // wait in place for the cooldown
	}

	E->AddMovementInput(ToTarget.GetSafeNormal2D(), 1.f);
}

void USoraEnemyState_Attack::Tick(ASoraEnemyCharacter* E, float DeltaSeconds)
{
	if (!E->GetCombat()->IsAttacking() && E->GetWorld()->GetTimeSeconds() >= E->BusyUntil)
	{
		E->SetState(ESoraEnemyState::Chase);
	}
}

void USoraEnemyState_Stagger::Enter(ASoraEnemyCharacter* E)
{
	E->GetCombat()->Interrupt();
	E->PlayAnim(TEXT("Hit"), E->StaggerTime + 0.1f);
}

void USoraEnemyState_Stagger::Tick(ASoraEnemyCharacter* E, float DeltaSeconds)
{
	if (E->StateTime >= E->StaggerTime)
	{
		E->SetState(E->Target.IsValid() ? ESoraEnemyState::Chase : ESoraEnemyState::Idle);
	}
}
