#include "Core/SoraAutoTest.h"
#include "Characters/SoraPlayerCharacter.h"
#include "Characters/SoraEnemyCharacter.h"
#include "Characters/SoraBossCharacter.h"
#include "Characters/SoraNPC.h"
#include "Components/SoraAttributeComponent.h"
#include "Components/SoraInventoryComponent.h"
#include "Quests/SoraQuestSubsystem.h"
#include "World/SoraRift.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "SoraNoSekai.h"

ASoraAutoTest::ASoraAutoTest()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bTickEvenWhenPaused = true; // keeps running while the menu pauses the game
}

bool ASoraAutoTest::IsRequested()
{
	return FParse::Param(FCommandLine::Get(), TEXT("SoraAutoTest")) || IsFilm();
}

bool ASoraAutoTest::IsFilm()
{
	return FParse::Param(FCommandLine::Get(), TEXT("SoraFilm"));
}

void ASoraAutoTest::Shot(const TCHAR* Name)
{
	if (IsFilm())
	{
		return;
	}
	if (ShotDir.IsEmpty())
	{
		if (!FParse::Value(FCommandLine::Get(), TEXT("SoraShots="), ShotDir))
		{
			ShotDir = FPaths::ProjectSavedDir() / TEXT("AutoTest");
		}
	}
	const FString File = ShotDir / FString(Name) + TEXT(".png");
	FScreenshotRequest::RequestScreenshot(File, true, false);
	UE_LOG(LogSora, Display, TEXT("AUTOTEST shot %s"), *File);
}

void ASoraAutoTest::NextStep()
{
	++Step;
	StepTime = 0.f;
	bFlag = false;
}

void ASoraAutoTest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	StepTime += DeltaSeconds;

	if (IsFilm() && Step != LoggedStep)
	{
		// Wall-clock time of every step, so the recording can be cut without guessing.
		UE_LOG(LogSora, Display, TEXT("FILM step %d utc %.3f"), Step, (FDateTime::UtcNow() - FDateTime(1970, 1, 1)).GetTotalSeconds());
		LoggedStep = Step;
	}

	ASoraPlayerCharacter* Player = Cast<ASoraPlayerCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	USoraQuestSubsystem* Quests = USoraQuestSubsystem::Get(this);
	if (!Player || !Quests)
	{
		return;
	}

	if (Elapsed > 330.f && Step < 100)
	{
		UE_LOG(LogSora, Warning, TEXT("AUTOTEST timeout at step %d (quest %d) hero at %s"), Step, Quests->GetStepIndex(), *Player->GetActorLocation().ToString());
		Shot(TEXT("99_timeout"));
		LogBlockers(Player);
		Step = 100;
	}

	// Walks like a player would: back onto the stone path (X ~ 0) first, then along it, then to the goal.
	auto WalkTo = [Player](const FVector& Where, float Stop) -> bool
	{
		const FVector Me = Player->GetActorLocation();
		const FVector To = Where - Me;
		if (To.Size2D() <= Stop) return true;
		const float PathX = Me.X * 0.f; // the path runs along X = 0 (island centre)
		FVector Goal = Where;
		if (FMath::Abs(To.Y) > 500.f && FMath::Abs(Me.X - PathX) > 160.f)
		{
			Goal = FVector(PathX, Me.Y + FMath::Sign(To.Y) * 150.f, Me.Z);
		}
		else if (FMath::Abs(To.Y) > 300.f)
		{
			Goal = FVector(PathX, Where.Y, Me.Z);
		}
		Player->AddMovementInput((Goal - Me).GetSafeNormal2D());
		return false;
	};

	auto Pulse = [this, DeltaSeconds](float Period) { return FMath::Fmod(StepTime, Period) < DeltaSeconds; };

	// Fight whatever enemy is nearest; returns false when none are left.
	auto Fight = [&]() -> bool
	{
		ASoraEnemyCharacter* Enemy = nullptr;
		float Best = FLT_MAX;
		for (TActorIterator<ASoraEnemyCharacter> It(GetWorld()); It; ++It)
		{
			if (!It->IsDead())
			{
				const float D = FVector::Dist(It->GetActorLocation(), Player->GetActorLocation());
				if (D < Best) { Best = D; Enemy = *It; }
			}
		}
		if (!Enemy) return false;

		if (!Player->GetLockOnTarget()) Player->ToggleLockOn();
		if (Best > 230.f) { WalkTo(Enemy->GetActorLocation(), 200.f); }
		else if (Pulse(0.45f)) { Player->LightAttack(); }

		if (Pulse(2.3f)) { Player->UseSkill(FMath::RandRange(0, 3)); }
		const USoraAttributeComponent* A = Player->GetAttributes();
		if (IsFilm() && A->GetHealth() < A->GetMaxHealth() * 0.6f)
		{
			// Film: the hero never falls — a death screen is not what a demo reel should show.
			const_cast<USoraAttributeComponent*>(A)->Heal(A->GetMaxHealth());
		}
		if (A->GetHealth() < A->GetMaxHealth() * 0.4f && Pulse(1.f)) { Player->GetInventory()->QuickHeal(); }
		if (A->GetHealth() < A->GetMaxHealth() * 0.4f && Pulse(1.5f)) { Player->Dodge(); }
		return true;
	};

	ASoraNPC* Elder = nullptr;
	for (TActorIterator<ASoraNPC> It(GetWorld()); It; ++It) { Elder = *It; break; }

	// Film: a smoothed outside camera that keeps the hero and the target in frame.
	auto FilmFightCam = [&](AActor* Target, float Dist, float SideOff, float Up)
	{
		APlayerController* PC = Cast<APlayerController>(Player->GetController());
		if (!Target || !PC) return;
		const FVector Hero = Player->GetActorLocation();
		const FVector To = (Target->GetActorLocation() - Hero).GetSafeNormal2D();
		const FVector Side = FVector::CrossProduct(FVector::UpVector, To);
		const FVector Want = Hero - To * Dist + Side * SideOff + FVector(0.f, 0.f, Up);
		const FVector Look = (Hero + Target->GetActorLocation()) * 0.5f + FVector(0.f, 0.f, 70.f);
		AActor* Cam = FilmCam.Get();
		if (!Cam)
		{
			Cam = GetWorld()->SpawnActor<ACameraActor>(Want, (Look - Want).Rotation());
			FilmCam = Cam;
			PC->SetViewTargetWithBlend(Cam, 0.8f, VTBlend_EaseInOut, 2.f);
		}
		const FVector Loc = FMath::VInterpTo(Cam->GetActorLocation(), Want, DeltaSeconds, 1.6f);
		const FRotator Rot = FMath::RInterpTo(Cam->GetActorRotation(), (Look - Loc).Rotation(), DeltaSeconds, 3.f);
		Cam->SetActorLocationAndRotation(Loc, Rot);
	};
	auto FilmCamOff = [&]()
	{
		if (AActor* Cam = FilmCam.Get())
		{
			if (APlayerController* PC = Cast<APlayerController>(Player->GetController())) PC->SetViewTargetWithBlend(Player, 1.0f, VTBlend_EaseInOut, 2.f);
			FilmCam = nullptr;
			Cam->SetLifeSpan(1.2f);
		}
	};

	switch (Step)
	{
	case 0: // title screen (closed without touching the player's real save)
		if (!bFlag && StepTime > 0.5f) { Player->OpenTitle(); bFlag = true; }
		if (StepTime > (IsFilm() ? 6.5f : 3.0f)) { Shot(TEXT("00_title")); Step = 50; StepTime = 0.f; }
		break;

	case 50:
		if (StepTime > 0.5f) { Player->StartPlaying(false); Step = FParse::Param(FCommandLine::Get(), TEXT("SoraQuick")) ? 60 : (IsFilm() ? 70 : 51); StepTime = 0.f; bFlag = false; }
		break;

	// ---- film: slow fly-around of the island before the hero moves ----
	case 70:
	{
		APlayerController* PC = Cast<APlayerController>(Player->GetController());
		const float Dur = 9.f;
		const float K = FMath::Clamp(StepTime / Dur, 0.f, 1.f);
		const float E = K * K * (3.f - 2.f * K);
		if (!bFlag)
		{
			FilmCenter = Player->GetActorLocation() + FVector(0.f, 0.f, 120.f);
			if (ACameraActor* Cam = GetWorld()->SpawnActor<ACameraActor>(FilmCenter, FRotator::ZeroRotator)) { FilmCam = Cam; if (PC) PC->SetViewTarget(Cam); }
			bFlag = true;
		}
		if (AActor* Cam = FilmCam.Get())
		{
			const float Yaw = FMath::DegreesToRadians(FMath::Lerp(200.f, 300.f, E));
			const float Radius = FMath::Lerp(2600.f, 900.f, E);
			const float Height = FMath::Lerp(1300.f, 260.f, E);
			const FVector Loc = FilmCenter + FVector(FMath::Cos(Yaw) * Radius, FMath::Sin(Yaw) * Radius, Height);
			Cam->SetActorLocationAndRotation(Loc, (FilmCenter - Loc).Rotation());
		}
		if (StepTime > Dur && PC && PC->GetViewTarget() != Player) { PC->SetViewTargetWithBlend(Player, 1.4f, VTBlend_EaseInOut, 2.f); }
		if (StepTime > Dur + 1.6f)
		{
			if (AActor* Cam = FilmCam.Get()) Cam->Destroy();
			FilmCam = nullptr;
			Step = 51; StepTime = 0.f; bFlag = false;
		}
		break;
	}

	// ---- quick visual check: hint + pause menu, then quit (no play-through) ----
	case 60:
		if (!bFlag && StepTime > 5.5f)
		{
			// Portrait camera in front of the hero so the katana grip is visible.
			const FVector Hero = Player->GetActorLocation();
			const FVector Fwd = Player->GetActorForwardVector();
			const FVector Right = Player->GetActorRightVector();
			const FVector CamLoc = Hero + Fwd * 230.f + Right * 90.f + FVector(0.f, 0.f, 20.f);
			const FRotator CamRot = (Hero + FVector(0.f, 0.f, 10.f) - CamLoc).Rotation();
			if (ACameraActor* Cam = GetWorld()->SpawnActor<ACameraActor>(CamLoc, CamRot))
			{
				if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
				{
					PC->SetViewTarget(Cam);
					PortraitCam = Cam;
				}
			}
			bFlag = true;
		}
		if (StepTime > 6.5f)
		{
			Shot(TEXT("01_start"));
			Step = 61; StepTime = 0.f; bFlag = false;
		}
		break;
	case 61:
		if (PortraitCam.IsValid())
		{
			if (APlayerController* PC = Cast<APlayerController>(Player->GetController())) PC->SetViewTarget(Player);
			PortraitCam->Destroy();
			PortraitCam = nullptr;
		}
		if (StepTime > 4.f) { Shot(TEXT("02_walk_hint")); Player->TogglePause(); Step = 62; StepTime = 0.f; }
		else { Player->AddMovementInput(FVector(0.f, 1.f, 0.f)); }
		break;
	case 62:
		if (StepTime > 1.f) { Shot(TEXT("03_pause")); Player->TogglePause(); Step = 63; StepTime = 0.f; }
		break;
	case 63: // dialogue close-up with typewriter + portrait
		if (!Player->IsInDialogue())
		{
			if (Elder)
			{
				const FVector Spot = Elder->GetActorLocation() + Elder->GetActorForwardVector() * 150.f;
				Player->SetActorLocation(Spot, false, nullptr, ETeleportType::TeleportPhysics);
			}
			if (Pulse(0.3f)) { Player->Interact(); }
			DialogueStart = StepTime;
		}
		else if (StepTime - DialogueStart > 1.6f)
		{
			Shot(TEXT("04_dialogue")); Step = 100; StepTime = 0.f;
			// Probe the spot where the full play-through used to get stuck (between the torii pillars).
			Player->SetActorLocation(FVector(-69.f, 275.f, 250094.f), false, nullptr, ETeleportType::TeleportPhysics);
			LogBlockers(Player);
		}
		if (StepTime > 8.f) { Step = 100; StepTime = 0.f; }
		break;

	case 51: // intro
		if (StepTime > (IsFilm() ? 3.5f : 2.5f))
		{
			Shot(TEXT("01_start"));
			for (TActorIterator<ASoraNPC> It(GetWorld()); It; ++It)
			{
				UE_LOG(LogSora, Display, TEXT("AUTOTEST npc: sim=%d meshRot=%s actorRot=%s mode=%d hp=%.0f"),
					It->GetMesh()->IsSimulatingPhysics(), *It->GetMesh()->GetRelativeRotation().ToString(),
					*It->GetActorRotation().ToString(), (int32)It->GetCharacterMovement()->MovementMode,
					It->GetAttributes()->GetHealth());
			}
			Step = 1; StepTime = 0.f; bFlag = false;
		}
		break;

	case 1: // walk to the elder and start talking
	{
		// Jitter check: how far do the hips drift horizontally from the capsule while walking?
		USkeletalMeshComponent* Mesh = Player->GetMesh();
		for (int32 b = 0; b < Mesh->GetNumBones(); ++b)
		{
			if (Mesh->GetBoneName(b).ToString().Contains(TEXT("Hips")))
			{
				const FVector Off = Mesh->GetBoneLocation(Mesh->GetBoneName(b)) - Player->GetActorLocation();
				MaxHipDrift = FMath::Max(MaxHipDrift, Off.Size2D());
				break;
			}
		}
		if (Elder && WalkTo(Elder->GetActorLocation(), 180.f) && StepTime > 0.5f)
		{
			UE_LOG(LogSora, Display, TEXT("AUTOTEST walk: max hip drift %.1f cm"), MaxHipDrift);
			Player->Interact();
			NextStep();
		}
		break;
	}

	case 2: // read the dialogue
		if (!bFlag && StepTime > 0.8f) { Shot(TEXT("02_dialogue")); bFlag = true; }
		if (StepTime > (IsFilm() ? 2.4f : 1.2f) && Pulse(IsFilm() ? 2.6f : 0.35f)) { Player->Interact(); }
		if (StepTime > 1.5f && !Player->IsInDialogue()) { NextStep(); }
		break;

	case 3: // clear the ruins
		if (IsFilm())
		{
			ASoraEnemyCharacter* Near = nullptr; float Best = FLT_MAX;
			for (TActorIterator<ASoraEnemyCharacter> It(GetWorld()); It; ++It)
			{
				const float D = FVector::Dist(It->GetActorLocation(), Player->GetActorLocation());
				if (!It->IsDead() && D < Best) { Best = D; Near = *It; }
			}
			FilmFightCam(Near, 560.f, 230.f, 105.f);
		}
		Fight();
		if (!bFlag && StepTime > 6.f) { Shot(TEXT("03_wave")); bFlag = true; }
		if (Quests->GetStepIndex() >= 2 && StepTime > 2.f) { NextStep(); }
		break;

	case 4: // report back
		if (IsFilm()) FilmCamOff();
		if (Elder && WalkTo(Elder->GetActorLocation(), 180.f))
		{
			if (Pulse(IsFilm() ? 2.6f : 0.35f)) { Player->Interact(); }
		}
		if (Quests->GetStepIndex() >= 3 && !Player->IsInDialogue()) { NextStep(); }
		break;

	case 5: // enter the rift
		for (TActorIterator<ASoraRift> It(GetWorld()); It; ++It)
		{
			WalkTo(It->GetActorLocation(), 80.f);
		}
		if (Quests->GetStepIndex() >= 4) { NextStep(); }
		break;

	case 6: // boss fight
		if (IsFilm())
		{
			// The boss is huge and the follow camera ends up inside it — film it from outside instead.
			ASoraBossCharacter* Boss = nullptr;
			for (TActorIterator<ASoraBossCharacter> It(GetWorld()); It; ++It) { if (!It->IsDead()) { Boss = *It; break; } }
			FilmFightCam(Boss, 820.f, 320.f, 150.f);
		}
		Fight();
		if (!bFlag && StepTime > 2.5f) { Shot(TEXT("04_boss")); bFlag = true; }
		if (StepTime > 20.f && StepTime - DeltaSeconds <= 20.f) { Shot(TEXT("05_boss_fight")); }
		if (Quests->GetStepIndex() >= 5) { NextStep(); }
		break;

	case 7: // victory, then the ending screen
		if (IsFilm()) FilmCamOff();
		if (!bFlag && StepTime > 2.f) { Shot(TEXT("06_victory")); bFlag = true; }
		if (StepTime > 12.f) { Shot(TEXT("06b_ending")); NextStep(); }
		break;

	case 8:
		if (StepTime > 0.5f && Player->IsEndingOpen()) { Player->ContinueFromEnding(); }
		if (StepTime > 1.5f) { Player->ToggleMenu(); NextStep(); }
		break;

	case 9:
		if (StepTime > (IsFilm() ? 4.f : 1.f)) { Shot(TEXT("07_menu")); Step = 100; StepTime = 0.f; }
		break;

	case 100:
		if (StepTime > 1.f)
		{
			const USoraAttributeComponent* A = Player->GetAttributes();
			UE_LOG(LogSora, Display, TEXT("AUTOTEST done in %.0fs: quest step %d, level %d, hp %.0f/%.0f, items %d"),
				Elapsed, Quests->GetStepIndex(), A->Level, A->GetHealth(), A->GetMaxHealth(),
				Player->GetInventory()->GetItems().Num());
			Step = 101;
			UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
		}
		break;

	default:
		break;
	}
}

void ASoraAutoTest::LogBlockers(APawn* Player)
{
	// What blocks the hero? Sweep the capsule in 8 horizontal directions and log every hit.
	for (int32 a = 0; a < 360; a += 45)
	{
		const FVector Dir = FRotator(0.f, (float)a, 0.f).Vector();
		FHitResult Hit;
		FCollisionQueryParams P(SCENE_QUERY_STAT(SoraStuck), false, Player);
		if (GetWorld()->SweepSingleByChannel(Hit, Player->GetActorLocation(), Player->GetActorLocation() + Dir * 80.f,
			FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34.f, 88.f), P))
		{
			UE_LOG(LogSora, Warning, TEXT("AUTOTEST stuck: dir %d blocked by %s comp %s"), a,
				Hit.GetActor() ? *Hit.GetActor()->GetActorNameOrLabel() : TEXT("-"), *GetNameSafe(Hit.GetComponent()));
		}
	}
}
