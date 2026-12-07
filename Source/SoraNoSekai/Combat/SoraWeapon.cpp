#include "Combat/SoraWeapon.h"
#include "Components/SoraSkillComponent.h"
#include "Components/SoraAttributeComponent.h"
#include "FX/SoraFXActor.h"
#include "GameFramework/Character.h"

// ---------------------------------------------------------------- elements (implementors)

void USoraElement_Wind::ApplyHitEffect(AActor* Attacker, AActor* Target, float Damage) const
{
	if (ACharacter* Char = Cast<ACharacter>(Target))
	{
		const FVector Dir = (Target->GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D();
		Char->LaunchCharacter(Dir * 260.f + FVector(0.f, 0.f, 80.f), false, false);
	}
}

void USoraElement_Shadow::ApplyHitEffect(AActor* Attacker, AActor* Target, float Damage) const
{
	if (USoraSkillComponent* Skills = Attacker->FindComponentByClass<USoraSkillComponent>())
	{
		Skills->AddAbsorb(Damage * 0.35f);
	}
}

void USoraElement_Moon::ApplyHitEffect(AActor* Attacker, AActor* Target, float Damage) const
{
	if (FMath::FRand() < 0.2f)
	{
		if (USoraAttributeComponent* A = Target->FindComponentByClass<USoraAttributeComponent>())
		{
			A->ApplyDamage(Damage * 0.6f, Attacker); // moonlit echo strike
			ASoraFXActor::SpawnBurst(Target->GetWorld(), Target->GetActorLocation() + FVector(0, 0, 60), 70.f, GetColor(), 0.25f);
		}
	}
}

// ---------------------------------------------------------------- weapon (abstraction)

FString USoraWeapon::GetDisplayName() const
{
	return Element ? FString::Printf(TEXT("%s (%s)"), *GetTypeName(), *Element->GetName()) : GetTypeName();
}

FLinearColor USoraWeapon::GetSlashColor() const
{
	return Element ? Element->GetColor() : FLinearColor(0.55f, 0.9f, 1.f, 1.f);
}

void USoraWeapon::OnHit(AActor* Attacker, AActor* Target, float Damage) const
{
	if (Element && Attacker && Target)
	{
		Element->ApplyHitEffect(Attacker, Target, Damage);
	}
}

USoraWeapon* USoraWeapon::CreateForItem(UObject* Outer, FName ItemId)
{
	const FString Id = ItemId.ToString();
	USoraWeapon* Weapon = nullptr;

	if (Id.StartsWith(TEXT("odachi")))      Weapon = NewObject<USoraWeapon_Odachi>(Outer);
	else if (Id.StartsWith(TEXT("tanto")))  Weapon = NewObject<USoraWeapon_Tanto>(Outer);
	else                                    Weapon = NewObject<USoraWeapon_Katana>(Outer);

	if (Id.EndsWith(TEXT("yoru")) || Id.EndsWith(TEXT("kage")))  Weapon->Element = NewObject<USoraElement_Shadow>(Weapon);
	else if (Id.EndsWith(TEXT("raimei")) || Id.EndsWith(TEXT("tsuki"))) Weapon->Element = NewObject<USoraElement_Moon>(Weapon);
	else                                                         Weapon->Element = NewObject<USoraElement_Wind>(Weapon);
	return Weapon;
}
