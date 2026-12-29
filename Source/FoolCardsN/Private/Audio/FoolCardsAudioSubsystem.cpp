#include "Audio/FoolCardsAudioSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWave.h"

const TCHAR* UFoolCardsAudioSubsystem::GetCueAssetPath(EFoolAudioCue Cue)
{
	switch (Cue)
	{
	case EFoolAudioCue::CardSelect:     return TEXT("/Game/Audio/SFX_CardSelect.SFX_CardSelect");
	case EFoolAudioCue::CardPlace:      return TEXT("/Game/Audio/SFX_CardPlace.SFX_CardPlace");
	case EFoolAudioCue::CardUndo:       return TEXT("/Game/Audio/SFX_CardUndo.SFX_CardUndo");
	case EFoolAudioCue::CardSwap:       return TEXT("/Game/Audio/SFX_CardSwap.SFX_CardSwap");
	case EFoolAudioCue::CardRevealFlip: return TEXT("/Game/Audio/SFX_CardRevealFlip.SFX_CardRevealFlip");
	case EFoolAudioCue::EffectReveal:   return TEXT("/Game/Audio/SFX_EffectReveal.SFX_EffectReveal");
	case EFoolAudioCue::TurnResolve:    return TEXT("/Game/Audio/SFX_TurnResolve.SFX_TurnResolve");
	case EFoolAudioCue::TimerWarning:   return TEXT("/Game/Audio/SFX_TimerWarning.SFX_TimerWarning");
	case EFoolAudioCue::MatchVictory:   return TEXT("/Game/Audio/SFX_MatchVictory.SFX_MatchVictory");
	case EFoolAudioCue::MatchDefeat:    return TEXT("/Game/Audio/SFX_MatchDefeat.SFX_MatchDefeat");
	case EFoolAudioCue::MatchDraw:      return TEXT("/Game/Audio/SFX_MatchDraw.SFX_MatchDraw");
	case EFoolAudioCue::UIButtonClick:  return TEXT("/Game/Audio/SFX_UIButtonClick.SFX_UIButtonClick");
	default:                            return TEXT("");
	}
}

void UFoolCardsAudioSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI->GetSubsystem<UFoolCardsSettingsSubsystem>())
		{
			CachedSettings = SettingsSub->GetSettings();
			SettingsSub->OnSettingsChanged.AddUniqueDynamic(this, &UFoolCardsAudioSubsystem::OnSettingsChangedCallback);
		}
	}

	PreloadAllAudioAssets();
}

void UFoolCardsAudioSubsystem::Deinitialize()
{
	StopBgm();

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI->GetSubsystem<UFoolCardsSettingsSubsystem>())
		{
			SettingsSub->OnSettingsChanged.RemoveDynamic(this, &UFoolCardsAudioSubsystem::OnSettingsChangedCallback);
		}
	}

	SfxWaves.Empty();
	BgmWave = nullptr;
	Super::Deinitialize();
}

void UFoolCardsAudioSubsystem::PreloadAllAudioAssets()
{
	if (!BgmWave)
	{
		BgmWave = LoadObject<USoundWave>(nullptr, TEXT("/Game/Audio/BGM_FateTheater_Loop.BGM_FateTheater_Loop"));
		if (BgmWave)
		{
			BgmWave->bLooping = true;
		}
	}

	for (uint8 i = 0; i <= static_cast<uint8>(EFoolAudioCue::UIButtonClick); ++i)
	{
		const EFoolAudioCue Cue = static_cast<EFoolAudioCue>(i);
		if (!SfxWaves.Contains(Cue))
		{
			if (USoundWave* Wave = LoadObject<USoundWave>(nullptr, GetCueAssetPath(Cue)))
			{
				SfxWaves.Add(Cue, Wave);
			}
		}
	}
}

void UFoolCardsAudioSubsystem::EnsureBgmPlaying(UWorld* World)
{
	if (!World || !World->IsGameWorld())
	{
		return;
	}
	if (!BgmWave)
	{
		PreloadAllAudioAssets();
	}
	if (!BgmWave)
	{
		return;
	}

	if (ActiveBgmComp && IsValid(ActiveBgmComp))
	{
		ApplyLiveBgmVolume();
		if (!ActiveBgmComp->IsPlaying() && GetEffectiveMusicVolume() > 0.001f)
		{
			ActiveBgmComp->Play();
		}
		return;
	}

	ActiveBgmComp = UGameplayStatics::SpawnSound2D(
		World,
		BgmWave.Get(),
		FMath::Max(0.0001f, GetEffectiveMusicVolume()),
		1.0f,
		0.0f,
		nullptr,
		/*bPersistAcrossLevelTransition=*/false,
		/*bAutoDestroy=*/false);
	ApplyLiveBgmVolume();
}

void UFoolCardsAudioSubsystem::StopBgm()
{
	if (ActiveBgmComp && IsValid(ActiveBgmComp))
	{
		ActiveBgmComp->Stop();
		ActiveBgmComp->DestroyComponent();
	}
	ActiveBgmComp = nullptr;
}

void UFoolCardsAudioSubsystem::PlayCue(EFoolAudioCue Cue)
{
	int32& Count = CueTriggerCounts.FindOrAdd(Cue);
	Count++;

	const float Vol = GetEffectiveSfxVolume();
	if (Vol <= 0.001f)
	{
		return;
	}

	USoundWave* Wave = GetLoadedCueWave(Cue);
	if (!Wave)
	{
		PreloadAllAudioAssets();
		Wave = GetLoadedCueWave(Cue);
	}
	if (!Wave)
	{
		return;
	}

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UWorld* World = GI->GetWorld())
		{
			if (World->IsGameWorld())
			{
				UGameplayStatics::PlaySound2D(World, Wave, Vol, 1.0f, 0.0f);
			}
		}
	}
}

void UFoolCardsAudioSubsystem::HandleMatchViewTransition(const FFoolPlayerVisibleViewUE& NewView)
{
	if (NewView.Phase == EFoolMatchPhase::NotStarted)
	{
		LastObservedMatchSeed = MIN_int64;
		LastObservedTurnNumber = -1;
		LastObservedPublicLogCount = -1;
		LastObservedPhase = EFoolMatchPhase::NotStarted;
		LastRevealedArenaMask = 0;
		LastWarningSecondPlayed = -1;
		return;
	}

	uint8 CurrentRevealedMask = 0;
	for (int32 i = 0; i < NewView.Arenas.Num() && i < 3; ++i)
	{
		if (NewView.Arenas[i].bEffectRevealed)
		{
			CurrentRevealedMask |= static_cast<uint8>(1u << i);
		}
	}

	// Detect brand-new match start
	const bool bNewMatch = (NewView.MatchSeed != LastObservedMatchSeed) ||
		(LastObservedPhase == EFoolMatchPhase::NotStarted) ||
		(NewView.PublicLog.Num() < LastObservedPublicLogCount);

	if (bNewMatch)
	{
		LastObservedMatchSeed = NewView.MatchSeed;
		LastObservedTurnNumber = NewView.TurnNumber;
		LastObservedPublicLogCount = NewView.PublicLog.Num();
		LastObservedPhase = NewView.Phase;
		LastRevealedArenaMask = CurrentRevealedMask;
		LastWarningSecondPlayed = -1;

		PlayCue(EFoolAudioCue::CardRevealFlip);
		if (CurrentRevealedMask != 0)
		{
			PlayCue(EFoolAudioCue::EffectReveal);
		}
		return;
	}

	// Strictly ignore score-recompute / UI-refresh calls where no state transition happened (G5!)
	const bool bPhaseToEnded = (LastObservedPhase != EFoolMatchPhase::MatchEnded && NewView.Phase == EFoolMatchPhase::MatchEnded);
	const bool bTurnAdvanced = (NewView.TurnNumber > LastObservedTurnNumber);
	const bool bNewEffectRevealed = ((CurrentRevealedMask & ~LastRevealedArenaMask) != 0);

	LastObservedTurnNumber = NewView.TurnNumber;
	LastObservedPublicLogCount = NewView.PublicLog.Num();
	LastObservedPhase = NewView.Phase;
	LastRevealedArenaMask = CurrentRevealedMask;

	if (bPhaseToEnded)
	{
		PlayCue(EFoolAudioCue::TurnResolve);
		if (NewView.FinalResult.Outcome == EFoolMatchOutcome::PlayerWin)
		{
			PlayCue(EFoolAudioCue::MatchVictory);
		}
		else if (NewView.FinalResult.Outcome == EFoolMatchOutcome::AIWin)
		{
			PlayCue(EFoolAudioCue::MatchDefeat);
		}
		else
		{
			PlayCue(EFoolAudioCue::MatchDraw);
		}
		return;
	}

	if (bTurnAdvanced)
	{
		LastWarningSecondPlayed = -1;
		PlayCue(EFoolAudioCue::TurnResolve);
		PlayCue(EFoolAudioCue::CardRevealFlip);
	}

	if (bNewEffectRevealed)
	{
		PlayCue(EFoolAudioCue::EffectReveal);
	}
}

void UFoolCardsAudioSubsystem::HandleLowTimeTick(const FFoolPlayerVisibleViewUE& View)
{
	if (!View.bTurnTimerEnabled || View.bPaused || View.Phase != EFoolMatchPhase::PlayerAction || !View.bLowTimeWarning)
	{
		return;
	}
	const int32 Sec = FMath::CeilToInt(View.TurnTimeRemainingSeconds);
	if (Sec >= 1 && Sec <= 10 && Sec != LastWarningSecondPlayed)
	{
		LastWarningSecondPlayed = Sec;
		PlayCue(EFoolAudioCue::TimerWarning);
	}
}

int32 UFoolCardsAudioSubsystem::GetCueTriggerCount(EFoolAudioCue Cue) const
{
	if (const int32* Found = CueTriggerCounts.Find(Cue))
	{
		return *Found;
	}
	return 0;
}

int32 UFoolCardsAudioSubsystem::GetTotalSfxTriggerCount() const
{
	int32 Total = 0;
	for (const TPair<EFoolAudioCue, int32>& Pair : CueTriggerCounts)
	{
		Total += Pair.Value;
	}
	return Total;
}

void UFoolCardsAudioSubsystem::ResetAuditCounters()
{
	CueTriggerCounts.Empty();
}

USoundWave* UFoolCardsAudioSubsystem::GetLoadedCueWave(EFoolAudioCue Cue) const
{
	if (const TObjectPtr<USoundWave>* Found = SfxWaves.Find(Cue))
	{
		return Found->Get();
	}
	return nullptr;
}

float UFoolCardsAudioSubsystem::GetEffectiveMusicVolume() const
{
	return FMath::Clamp(CachedSettings.MasterVolume * CachedSettings.MusicVolume, 0.0f, 1.0f);
}

float UFoolCardsAudioSubsystem::GetEffectiveSfxVolume() const
{
	return FMath::Clamp(CachedSettings.MasterVolume * CachedSettings.SfxVolume, 0.0f, 1.0f);
}

void UFoolCardsAudioSubsystem::OnSettingsChangedCallback(const FFoolCardsUserSettingsData& NewSettings)
{
	CachedSettings = NewSettings;
	ApplyLiveBgmVolume();
}

void UFoolCardsAudioSubsystem::ApplyLiveBgmVolume()
{
	if (!ActiveBgmComp || !IsValid(ActiveBgmComp))
	{
		return;
	}
	const float Vol = GetEffectiveMusicVolume();
	if (Vol <= 0.001f)
	{
		ActiveBgmComp->SetPaused(true);
	}
	else
	{
		ActiveBgmComp->SetPaused(false);
		ActiveBgmComp->SetVolumeMultiplier(Vol);
	}
}
