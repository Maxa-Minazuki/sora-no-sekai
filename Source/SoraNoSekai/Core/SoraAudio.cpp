#include "Core/SoraAudio.h"
#include "Characters/SoraEnemyCharacter.h"
#include "Characters/SoraBossCharacter.h"
#include "Components/AudioComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Misc/ConfigCacheIni.h"
#include "EngineUtils.h"
#include "Misc/CommandLine.h"

float USoraAudioSubsystem::MasterVolume = 0.8f;
bool USoraAudioSubsystem::bVolumeLoaded = false;

namespace
{
	const TCHAR* Section = TEXT("/Script/SoraNoSekai.SoraAudio");
	// -SoraNoMusic: film/recording mode keeps effects and ambience but drops the music loops.
	const float MusicVolume = FParse::Param(FCommandLine::Get(), TEXT("SoraNoMusic")) ? 0.f : 0.55f;
	const float WindVolume = 0.35f;
}

USoraAudioSubsystem* USoraAudioSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<USoraAudioSubsystem>() : nullptr;
}

float USoraAudioSubsystem::GetMasterVolume()
{
	if (!bVolumeLoaded && GConfig)
	{
		GConfig->GetFloat(Section, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
		bVolumeLoaded = true;
	}
	return MasterVolume;
}

void USoraAudioSubsystem::SetMasterVolume(float Volume)
{
	MasterVolume = FMath::Clamp(Volume, 0.f, 1.f);
	bVolumeLoaded = true;
	if (GConfig)
	{
		GConfig->SetFloat(Section, TEXT("MasterVolume"), MasterVolume, GGameUserSettingsIni);
		GConfig->Flush(false, GGameUserSettingsIni);
	}
	if (ExploreMusic) ExploreMusic->SetVolumeMultiplier(MusicVolume * MasterVolume * (bBattle ? 0.f : 1.f));
	if (BattleMusic) BattleMusic->SetVolumeMultiplier(MusicVolume * MasterVolume * (bBattle ? 1.f : 0.f));
	if (Wind) Wind->SetVolumeMultiplier(WindVolume * MasterVolume);
}

USoundBase* USoraAudioSubsystem::LoadSound(FName Name)
{
	const FString N = TEXT("SW_") + Name.ToString();
	return LoadObject<USoundBase>(nullptr, *FString::Printf(TEXT("/Game/Sora/Audio/%s.%s"), *N, *N), nullptr, LOAD_Quiet | LOAD_NoWarn);
}

void USoraAudioSubsystem::Play(const UObject* WorldContext, FName Name, const FVector& Location, float Volume)
{
	USoundBase* Sound = LoadSound(Name);
	if (!Sound || !WorldContext)
	{
		return;
	}
	const float Vol = Volume * GetMasterVolume();
	const float Pitch = FMath::FRandRange(0.94f, 1.06f);
	if (Location.IsZero())
	{
		UGameplayStatics::PlaySound2D(WorldContext, Sound, Vol, Pitch);
	}
	else
	{
		UGameplayStatics::PlaySoundAtLocation(WorldContext, Sound, Location, Vol, Pitch);
	}
}

UAudioComponent* USoraAudioSubsystem::StartLoop(FName Name, float Volume)
{
	USoundBase* Sound = LoadSound(Name);
	if (!Sound)
	{
		return nullptr;
	}
	UAudioComponent* Comp = UGameplayStatics::CreateSound2D(this, Sound, Volume, 1.f, 0.f, nullptr, true, false);
	if (Comp)
	{
		Comp->bIsUISound = true; // keeps playing on the title screen and in the pause menu
		Comp->Play();
	}
	return Comp;
}

void USoraAudioSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	if (!InWorld.IsGameWorld())
	{
		return;
	}
	const float M = GetMasterVolume();
	ExploreMusic = StartLoop(TEXT("music_explore"), MusicVolume * M);
	BattleMusic = StartLoop(TEXT("music_battle"), 0.f);
	Wind = StartLoop(TEXT("amb_wind"), WindVolume * M);
}

bool USoraAudioSubsystem::IsBattle() const
{
	const APawn* Hero = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!Hero)
	{
		return false;
	}
	for (TActorIterator<ASoraEnemyCharacter> It(GetWorld()); It; ++It)
	{
		if (It->IsDead()) continue;
		if (It->IsA<ASoraBossCharacter>()) return true;
		if (It->IsEngaged() && FVector::Dist(It->GetActorLocation(), Hero->GetActorLocation()) < 2500.f) return true;
	}
	return false;
}

void USoraAudioSubsystem::Tick(float DeltaTime)
{
	if (!ExploreMusic || !BattleMusic)
	{
		return;
	}

	// Stay in battle music a few seconds after the last fight so it doesn't flicker.
	if (IsBattle())
	{
		BattleHold = 4.f;
	}
	else
	{
		BattleHold -= DeltaTime;
	}
	const bool bWantBattle = BattleHold > 0.f;
	if (bWantBattle != bBattle)
	{
		bBattle = bWantBattle;
		const float M = GetMasterVolume();
		ExploreMusic->AdjustVolume(1.5f, bBattle ? 0.001f : MusicVolume * M);
		BattleMusic->AdjustVolume(1.0f, bBattle ? MusicVolume * M : 0.001f);
	}
}
