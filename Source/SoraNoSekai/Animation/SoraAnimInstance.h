#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimInstanceProxy.h"
#include "SoraAnimInstance.generated.h"

class UAnimSequence;

/** Snapshot of everything the worker thread needs to build the pose. */
struct FSoraAnimFrame
{
	UAnimSequence* Idle = nullptr;
	UAnimSequence* Walk = nullptr;
	UAnimSequence* Run = nullptr;
	float IdleTime = 0.f;
	float LocoPhase = 0.f;  // 0..1, shared by walk and run so feet stay in sync
	float WalkWeight = 0.f; // idle -> walk
	float RunWeight = 0.f;  // walk -> run

	UAnimSequence* Action = nullptr;
	float ActionTime = 0.f;
	float ActionWeight = 0.f;
};

/** Native pose builder: no AnimGraph asset needed. */
struct FSoraAnimProxy : public FAnimInstanceProxy
{
	FSoraAnimProxy() = default;
	explicit FSoraAnimProxy(UAnimInstance* InInstance) : FAnimInstanceProxy(InInstance) {}

	FSoraAnimFrame Frame;

protected:
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override;
	virtual bool Evaluate(FPoseContext& Output) override;

private:
	void LockHorizontalHips(FPoseContext& Output);
	int32 HipsMeshIndex = INDEX_NONE;
	bool bSearchedHips = false;
};

/**
 * Code-driven animation for Mixamo characters:
 * idle / walk / run blended by speed, plus one full-body "action" layer (attacks, skills, dodge, hit, death)
 * that blends in and out. Gameplay calls PlayAction("Light0", duration) etc.
 */
UCLASS(Transient)
class SORANOSEKAI_API USoraAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	/** Plays the animation registered under Key so that it lasts Duration seconds (<=0: natural speed). */
	UFUNCTION(BlueprintCallable, Category = "Sora|Anim")
	bool PlayAction(FName Key, float Duration = -1.f, bool bHoldLastFrame = false);

	UFUNCTION(BlueprintCallable, Category = "Sora|Anim")
	void StopAction(float BlendOutTime = 0.15f);

	UFUNCTION(BlueprintPure, Category = "Sora|Anim")
	bool HasAnimations() const { return Idle != nullptr; }

	/** Folder that holds A_Idle, A_Run, ... (defaults to the Mixamo knight). */
	FString AnimFolder = TEXT("/Game/Sora/Characters/Knight/Anims");

	FSoraAnimFrame BuildFrame() const;

protected:
	virtual void NativeInitializeAnimation() override;
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;
	virtual void DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy) override;

private:
	UAnimSequence* Load(const TCHAR* Name) const;

	UPROPERTY() TObjectPtr<UAnimSequence> Idle;
	UPROPERTY() TObjectPtr<UAnimSequence> Walk;
	UPROPERTY() TObjectPtr<UAnimSequence> Run;
	UPROPERTY() TMap<FName, TObjectPtr<UAnimSequence>> Actions;

	// Locomotion state (game thread)
	float IdleTime = 0.f;
	float LocoPhase = 0.f;
	float WalkWeight = 0.f;
	float RunWeight = 0.f;

	// Action layer
	UPROPERTY() TObjectPtr<UAnimSequence> Action;
	float ActionTime = 0.f;
	float ActionRate = 1.f;
	float ActionWeight = 0.f;
	float BlendIn = 0.08f;
	float BlendOut = 0.15f;
	bool bHold = false;
	bool bStopping = false;
};
