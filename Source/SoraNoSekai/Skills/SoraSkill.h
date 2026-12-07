#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SoraSkill.generated.h"

class ASoraCharacterBase;
class USoraSkillComponent;

/**
 * Strategy pattern: every active skill is its own class with one Execute() method.
 * The skill component only checks cost/cooldown and calls Execute on whichever strategy sits in a slot.
 */
UCLASS(Abstract)
class SORANOSEKAI_API USoraSkill : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Skill")
	FString DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Skill")
	FString Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Skill")
	float Cooldown = 5.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Skill")
	float StaminaCost = 20.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Skill")
	int32 RequiredLevel = 1;

	/** Needs a full Absorption meter (and empties it). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Skill")
	bool bConsumesAbsorb = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Sora|Skill")
	FLinearColor Color = FLinearColor(0.5f, 0.9f, 1.f, 1.f);

	/** Upgraded with skill points: +15% power per rank. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sora|Skill")
	int32 Rank = 1;

	static constexpr int32 MaxRank = 5;

	float Power() const { return 1.f + 0.15f * (Rank - 1); }

	virtual void Execute(ASoraCharacterBase* User, USoraSkillComponent* Skills) PURE_VIRTUAL(USoraSkill::Execute, );
};

/** 1 — Kaze-giri: wind dash that cuts through everything in the path. */
UCLASS()
class USoraSkill_KazeGiri : public USoraSkill
{
	GENERATED_BODY()
public:
	USoraSkill_KazeGiri();
	virtual void Execute(ASoraCharacterBase* User, USoraSkillComponent* Skills) override;
};

/** 2 — Tsumuji: whirlwind spin hitting all around three times. */
UCLASS()
class USoraSkill_Tsumuji : public USoraSkill
{
	GENERATED_BODY()
public:
	USoraSkill_Tsumuji();
	virtual void Execute(ASoraCharacterBase* User, USoraSkillComponent* Skills) override;
};

/** 3 — Kyushu: release absorbed darkness to heal and empower the blade. */
UCLASS()
class USoraSkill_Kyushu : public USoraSkill
{
	GENERATED_BODY()
public:
	USoraSkill_Kyushu();
	virtual void Execute(ASoraCharacterBase* User, USoraSkillComponent* Skills) override;
};

/** 4 — Kage no Hoko: delayed shadow explosion, the ultimate. */
UCLASS()
class USoraSkill_KageNoHoko : public USoraSkill
{
	GENERATED_BODY()
public:
	USoraSkill_KageNoHoko();
	virtual void Execute(ASoraCharacterBase* User, USoraSkillComponent* Skills) override;
};
