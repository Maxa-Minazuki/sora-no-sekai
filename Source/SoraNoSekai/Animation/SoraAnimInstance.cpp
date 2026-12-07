#include "Animation/SoraAnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Animation/AnimationPoseData.h"
#include "AnimationRuntime.h"
#include "BonePose.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PawnMovementComponent.h"

// ---------------------------------------------------------------------------
// Which animation plays for each gameplay key. Mixamo "Sword and Shield" pack.
// ---------------------------------------------------------------------------
namespace
{
	struct FKeyToAnim { const TCHAR* Key; const TCHAR* Anim; };
	const FKeyToAnim ActionTable[] = {
		{ TEXT("Light0"),    TEXT("A_Slash_5") },
		{ TEXT("Light1"),    TEXT("A_Slash") },
		{ TEXT("Light2"),    TEXT("A_Slash_3") },
		{ TEXT("Heavy"),     TEXT("A_Slash_4") },
		{ TEXT("Dodge"),     TEXT("A_Strafe_3") },
		{ TEXT("Hit"),       TEXT("A_Impact") },
		{ TEXT("Death"),     TEXT("A_Death") },
		{ TEXT("Skill0"),    TEXT("A_Attack_4") },   // Kaze-giri dash
		{ TEXT("Skill1"),    TEXT("A_180Turn_2") },  // Tsumuji spin
		{ TEXT("Skill2"),    TEXT("A_PowerUp") },    // Kyushu
		{ TEXT("Skill3"),    TEXT("A_Attack_3") },   // Kage no Hoko
		{ TEXT("EnemySwing"),TEXT("A_Attack_2") },
		{ TEXT("BossSlam"),  TEXT("A_Jump_2") },
		{ TEXT("BossDash"),  TEXT("A_Attack") },
		{ TEXT("BossWave"),  TEXT("A_Casting_2") },
		{ TEXT("Summon"),    TEXT("A_Casting") },
		{ TEXT("Talk"),      TEXT("A_SheathSword2") },
	};

	void SampleSequence(const UAnimSequence* Seq, float Time, FAnimationPoseData& Out)
	{
		const double Clamped = FMath::Clamp<double>(Time, 0.0, Seq->GetPlayLength());
		FAnimExtractContext Context(Clamped, false);
		Seq->GetAnimationPose(Out, Context);
	}
}

UAnimSequence* USoraAnimInstance::Load(const TCHAR* Name) const
{
	const FString Path = FString::Printf(TEXT("%s/%s.%s"), *AnimFolder, Name, Name);
	return LoadObject<UAnimSequence>(nullptr, *Path, nullptr, LOAD_NoWarn | LOAD_Quiet);
}

void USoraAnimInstance::NativeInitializeAnimation()
{
	Super::NativeInitializeAnimation();

	Idle = Load(TEXT("A_Idle_4"));
	Walk = Load(TEXT("A_Walk"));
	Run = Load(TEXT("A_Run"));
	for (const FKeyToAnim& Entry : ActionTable)
	{
		if (UAnimSequence* Seq = Load(Entry.Anim))
		{
			Actions.Add(Entry.Key, Seq);
		}
	}
}

bool USoraAnimInstance::PlayAction(FName Key, float Duration, bool bHoldLastFrame)
{
	TObjectPtr<UAnimSequence>* Found = Actions.Find(Key);
	if (!Found || !*Found)
	{
		return false;
	}

	UAnimSequence* Seq = *Found;
	const float Length = Seq->GetPlayLength();
	Action = Seq;
	ActionTime = 0.f;
	ActionRate = Duration > 0.f ? FMath::Clamp(Length / Duration, 0.5f, 3.f) : 1.f;
	// Keep the previous blend weight so chained attacks flow into each other.
	BlendIn = ActionWeight > 0.5f ? 0.05f : 0.08f;
	bHold = bHoldLastFrame;
	bStopping = false;
	return true;
}

void USoraAnimInstance::StopAction(float BlendOutTime)
{
	if (Action)
	{
		bStopping = true;
		BlendOut = FMath::Max(0.01f, BlendOutTime);
	}
}

void USoraAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	// --- Locomotion ---
	const APawn* Pawn = TryGetPawnOwner();
	const FVector Velocity = Pawn ? Pawn->GetVelocity() : FVector::ZeroVector;
	const float Speed = Velocity.Size2D();
	const bool bFalling = Pawn && Pawn->GetMovementComponent() && Pawn->GetMovementComponent()->IsFalling();

	const float TargetWalk = bFalling ? 0.f : FMath::Clamp(Speed / 180.f, 0.f, 1.f);
	const float TargetRun = bFalling ? 0.f : FMath::Clamp((Speed - 180.f) / 220.f, 0.f, 1.f);
	WalkWeight = FMath::FInterpTo(WalkWeight, TargetWalk, DeltaSeconds, 10.f);
	RunWeight = FMath::FInterpTo(RunWeight, TargetRun, DeltaSeconds, 10.f);

	IdleTime += DeltaSeconds;
	if (Idle && IdleTime > Idle->GetPlayLength())
	{
		IdleTime = FMath::Fmod(IdleTime, Idle->GetPlayLength());
	}
	if (Walk && Run)
	{
		// Cycle length morphs between walk and run; faster sprint plays the run faster.
		const float CycleLen = FMath::Lerp(Walk->GetPlayLength(), Run->GetPlayLength(), RunWeight);
		const float SprintScale = FMath::Max(1.f, Speed / 450.f);
		LocoPhase = FMath::Fmod(LocoPhase + DeltaSeconds * SprintScale / FMath::Max(CycleLen, 0.1f), 1.f);
	}

	// --- Action layer ---
	if (Action)
	{
		ActionTime += DeltaSeconds * ActionRate;
		const float Length = Action->GetPlayLength();
		const bool bFinished = ActionTime >= Length;

		if (bFinished && bHold && !bStopping)
		{
			ActionTime = Length;
			ActionWeight = 1.f;
		}
		else
		{
			const float Remaining = (Length - ActionTime) / FMath::Max(ActionRate, 0.01f);
			float Target = 1.f;
			if (bStopping || Remaining < BlendOut)
			{
				Target = 0.f;
			}
			const float Rate = Target > ActionWeight ? 1.f / BlendIn : 1.f / BlendOut;
			ActionWeight = FMath::FInterpConstantTo(ActionWeight, Target, DeltaSeconds, Rate);
			if (ActionWeight <= 0.f && (bStopping || bFinished))
			{
				Action = nullptr;
				bStopping = false;
			}
		}
	}
}

FSoraAnimFrame USoraAnimInstance::BuildFrame() const
{
	FSoraAnimFrame F;
	F.Idle = Idle;
	F.Walk = Walk;
	F.Run = Run;
	F.IdleTime = IdleTime;
	F.LocoPhase = LocoPhase;
	F.WalkWeight = WalkWeight;
	F.RunWeight = RunWeight;
	F.Action = Action;
	F.ActionTime = ActionTime;
	F.ActionWeight = Action ? ActionWeight : 0.f;
	return F;
}

FAnimInstanceProxy* USoraAnimInstance::CreateAnimInstanceProxy()
{
	return new FSoraAnimProxy(this);
}

void USoraAnimInstance::DestroyAnimInstanceProxy(FAnimInstanceProxy* InProxy)
{
	delete static_cast<FSoraAnimProxy*>(InProxy);
}

// ---------------------------------------------------------------------------
// Proxy (runs on the animation worker thread)
// ---------------------------------------------------------------------------

void FSoraAnimProxy::PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds)
{
	FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);
	Frame = CastChecked<USoraAnimInstance>(InAnimInstance)->BuildFrame();
}

bool FSoraAnimProxy::Evaluate(FPoseContext& Output)
{
	if (!Frame.Idle)
	{
		return false; // no animations imported: keep the reference pose
	}

	FAnimationPoseData OutData(Output);
	SampleSequence(Frame.Idle, Frame.IdleTime, OutData);

	// Helper that samples a sequence into a temporary pose and blends it over Output.
	auto BlendOver = [&Output](const UAnimSequence* Seq, float Time, float Weight)
	{
		if (!Seq || Weight <= 0.001f)
		{
			return;
		}
		FCompactPose Pose;
		Pose.SetBoneContainer(&Output.Pose.GetBoneContainer());
		FBlendedCurve Curve;
		Curve.InitFrom(Output.Curve);
		UE::Anim::FStackAttributeContainer Attributes;
		FAnimationPoseData Sampled(Pose, Curve, Attributes);
		SampleSequence(Seq, Time, Sampled);

		FAnimationPoseData Current(Output);
		FCompactPose ResultPose;
		ResultPose.SetBoneContainer(&Output.Pose.GetBoneContainer());
		FBlendedCurve ResultCurve;
		ResultCurve.InitFrom(Output.Curve);
		UE::Anim::FStackAttributeContainer ResultAttributes;
		FAnimationPoseData Result(ResultPose, ResultCurve, ResultAttributes);
		FAnimationRuntime::BlendTwoPosesTogether(Sampled, Current, FMath::Clamp(Weight, 0.f, 1.f), Result);
		Output.Pose = ResultPose;
		Output.Curve = ResultCurve;
	};

	if (Frame.Walk && Frame.Run)
	{
		BlendOver(Frame.Walk, Frame.LocoPhase * Frame.Walk->GetPlayLength(), Frame.WalkWeight);
		BlendOver(Frame.Run, Frame.LocoPhase * Frame.Run->GetPlayLength(), Frame.WalkWeight * Frame.RunWeight);
	}

	BlendOver(Frame.Action, Frame.ActionTime, Frame.ActionWeight);

	LockHorizontalHips(Output);
	return true;
}

void FSoraAnimProxy::LockHorizontalHips(FPoseContext& Output)
{
	// Mixamo clips are not "in place": the hips travel forward and snap back every cycle, which looks like
	// lag/teleporting because the capsule already moves the character. Keep only the vertical hip motion.
	const FBoneContainer& Bones = Output.Pose.GetBoneContainer();
	const FReferenceSkeleton& RefSkeleton = Bones.GetReferenceSkeleton();

	if (HipsMeshIndex == INDEX_NONE && !bSearchedHips)
	{
		bSearchedHips = true;
		for (int32 i = 0; i < RefSkeleton.GetNum(); ++i)
		{
			if (RefSkeleton.GetBoneName(i).ToString().Contains(TEXT("Hips")))
			{
				HipsMeshIndex = i;
				break;
			}
		}
	}
	if (HipsMeshIndex == INDEX_NONE)
	{
		return;
	}

	const FCompactPoseBoneIndex Hips = Bones.MakeCompactPoseIndex(FMeshPoseBoneIndex(HipsMeshIndex));
	if (!Hips.IsValid())
	{
		return;
	}

	const FVector RefT = Output.Pose.GetRefPose(Hips).GetTranslation();
	// The axis with the largest rest offset is "up" (hip height); the other two are horizontal.
	const FVector Abs = RefT.GetAbs();
	const int32 Up = (Abs.X >= Abs.Y && Abs.X >= Abs.Z) ? 0 : (Abs.Y >= Abs.Z ? 1 : 2);

	FTransform& T = Output.Pose[Hips];
	FVector Locked = RefT;
	Locked[Up] = T.GetTranslation()[Up];
	T.SetTranslation(Locked);
}
