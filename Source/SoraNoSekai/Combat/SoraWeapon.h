#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SoraWeapon.generated.h"

class AActor;
class USoraElement;

/**
 * BRIDGE pattern.
 *   Abstraction  = USoraWeapon  (Katana / Odachi / Tanto): how the blade swings — damage, reach, speed.
 *   Implementor  = USoraElement (Wind / Shadow / Moon):   what the blade carries — colour and on-hit effect.
 * Any weapon can be paired with any element without writing 3x3 classes.
 */
UCLASS(Abstract)
class SORANOSEKAI_API USoraElement : public UObject
{
	GENERATED_BODY()
public:
	virtual FString GetName() const PURE_VIRTUAL(USoraElement::GetName, return FString(););
	virtual FLinearColor GetColor() const PURE_VIRTUAL(USoraElement::GetColor, return FLinearColor::White;);
	/** Called for every target the weapon hits. */
	virtual void ApplyHitEffect(AActor* Attacker, AActor* Target, float Damage) const PURE_VIRTUAL(USoraElement::ApplyHitEffect, );
};

/** Wind: pushes enemies back. */
UCLASS() class USoraElement_Wind : public USoraElement
{
	GENERATED_BODY()
public:
	virtual FString GetName() const override { return TEXT("Ветер"); }
	virtual FLinearColor GetColor() const override { return FLinearColor(0.45f, 0.95f, 0.85f, 1.f); }
	virtual void ApplyHitEffect(AActor* Attacker, AActor* Target, float Damage) const override;
};

/** Shadow: feeds extra Absorption to the wielder. */
UCLASS() class USoraElement_Shadow : public USoraElement
{
	GENERATED_BODY()
public:
	virtual FString GetName() const override { return TEXT("Тень"); }
	virtual FLinearColor GetColor() const override { return FLinearColor(0.7f, 0.3f, 1.f, 1.f); }
	virtual void ApplyHitEffect(AActor* Attacker, AActor* Target, float Damage) const override;
};

/** Moon: chance to strike again with a pale critical flash. */
UCLASS() class USoraElement_Moon : public USoraElement
{
	GENERATED_BODY()
public:
	virtual FString GetName() const override { return TEXT("Луна"); }
	virtual FLinearColor GetColor() const override { return FLinearColor(0.95f, 0.95f, 1.f, 1.f); }
	virtual void ApplyHitEffect(AActor* Attacker, AActor* Target, float Damage) const override;
};

UCLASS(Abstract)
class SORANOSEKAI_API USoraWeapon : public UObject
{
	GENERATED_BODY()
public:
	/** The bridge: the weapon delegates element behaviour to this object. */
	UPROPERTY() TObjectPtr<USoraElement> Element;

	virtual FString GetTypeName() const PURE_VIRTUAL(USoraWeapon::GetTypeName, return FString(););
	virtual float GetDamageMultiplier() const { return 1.f; }
	virtual float GetReachMultiplier() const { return 1.f; }
	/** >1 = faster swings (shorter attack durations). */
	virtual float GetSpeedMultiplier() const { return 1.f; }

	FString GetDisplayName() const;
	FLinearColor GetSlashColor() const;
	void OnHit(AActor* Attacker, AActor* Target, float Damage) const;

	/** Builds the weapon + element pair for an equipped item id. */
	static USoraWeapon* CreateForItem(UObject* Outer, FName ItemId);
};

UCLASS() class USoraWeapon_Katana : public USoraWeapon
{
	GENERATED_BODY()
public:
	virtual FString GetTypeName() const override { return TEXT("Катана"); }
};

UCLASS() class USoraWeapon_Odachi : public USoraWeapon
{
	GENERATED_BODY()
public:
	virtual FString GetTypeName() const override { return TEXT("Одати"); }
	virtual float GetDamageMultiplier() const override { return 1.35f; }
	virtual float GetReachMultiplier() const override { return 1.3f; }
	virtual float GetSpeedMultiplier() const override { return 0.8f; }
};

UCLASS() class USoraWeapon_Tanto : public USoraWeapon
{
	GENERATED_BODY()
public:
	virtual FString GetTypeName() const override { return TEXT("Танто"); }
	virtual float GetDamageMultiplier() const override { return 0.8f; }
	virtual float GetReachMultiplier() const override { return 0.8f; }
	virtual float GetSpeedMultiplier() const override { return 1.3f; }
};
