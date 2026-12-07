#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "SoraCommand.generated.h"

class ASoraPlayerCharacter;

/**
 * COMMAND pattern: every player action is an object with Execute().
 * Input only knows "which command does this key trigger"; the hero only knows how to act.
 * Commands that fail because the hero is busy are buffered and retried for a short time,
 * and every executed command is logged (used by the debug overlay and the auto-test).
 */
UCLASS(Abstract)
class SORANOSEKAI_API USoraCommand : public UObject
{
	GENERATED_BODY()
public:
	/** Returns true if the action actually happened. */
	virtual bool Execute(ASoraPlayerCharacter* Hero) PURE_VIRTUAL(USoraCommand::Execute, return false;);
	virtual FString GetName() const PURE_VIRTUAL(USoraCommand::GetName, return FString(););
	/** Bufferable commands are retried if the hero was busy (attacks, dodge, skills). */
	virtual bool IsBufferable() const { return true; }
};

UCLASS() class USoraCommand_LightAttack : public USoraCommand
{
	GENERATED_BODY()
public:
	virtual bool Execute(ASoraPlayerCharacter* Hero) override;
	virtual FString GetName() const override { return TEXT("Удар"); }
};

UCLASS() class USoraCommand_HeavyAttack : public USoraCommand
{
	GENERATED_BODY()
public:
	virtual bool Execute(ASoraPlayerCharacter* Hero) override;
	virtual FString GetName() const override { return TEXT("Тяжёлый удар"); }
};

UCLASS() class USoraCommand_Dodge : public USoraCommand
{
	GENERATED_BODY()
public:
	virtual bool Execute(ASoraPlayerCharacter* Hero) override;
	virtual FString GetName() const override { return TEXT("Уворот"); }
};

UCLASS() class USoraCommand_Skill : public USoraCommand
{
	GENERATED_BODY()
public:
	int32 Slot = 0;
	virtual bool Execute(ASoraPlayerCharacter* Hero) override;
	virtual FString GetName() const override { return FString::Printf(TEXT("Навык %d"), Slot + 1); }
};

UCLASS() class USoraCommand_Interact : public USoraCommand
{
	GENERATED_BODY()
public:
	virtual bool Execute(ASoraPlayerCharacter* Hero) override;
	virtual FString GetName() const override { return TEXT("Говорить"); }
	virtual bool IsBufferable() const override { return false; }
};

UCLASS() class USoraCommand_QuickHeal : public USoraCommand
{
	GENERATED_BODY()
public:
	virtual bool Execute(ASoraPlayerCharacter* Hero) override;
	virtual FString GetName() const override { return TEXT("Лечение"); }
	virtual bool IsBufferable() const override { return false; }
};

/** Invoker: runs commands, keeps the buffer and the history. */
UCLASS()
class SORANOSEKAI_API USoraCommandInvoker : public UObject
{
	GENERATED_BODY()
public:
	void Run(USoraCommand* Command, ASoraPlayerCharacter* Hero, float Now);
	/** Retries the buffered command; call every frame. */
	void Tick(ASoraPlayerCharacter* Hero, float Now);

	const TArray<FString>& GetHistory() const { return History; }

	/** How long a failed action stays queued. */
	float BufferWindow = 0.3f;

private:
	UPROPERTY() TObjectPtr<USoraCommand> Buffered;
	float BufferedAt = 0.f;
	TArray<FString> History;
};
