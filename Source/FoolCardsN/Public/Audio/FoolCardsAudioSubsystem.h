#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Rules/FoolCardsUETypes.h"
#include "Settings/FoolCardsSettingsSubsystem.h"
#include "FoolCardsAudioSubsystem.generated.h"

class UAudioComponent;
class USoundWave;

UENUM(BlueprintType)
enum class EFoolAudioCue : uint8
{
	CardSelect      = 0,
	CardPlace       = 1,
	CardUndo        = 2,
	CardSwap        = 3,
	CardRevealFlip  = 4,
	EffectReveal    = 5,
	TurnResolve     = 6,
	TimerWarning    = 7,
	MatchVictory    = 8,
	MatchDefeat     = 9,
	MatchDraw       = 10,
	UIButtonClick   = 11
};

/**
 * M4/M5 Fate Theater Audio Subsystem (FR-024 / FR-027 / G5).
 * - Loads real cooked /Game/Audio/ USoundWave assets (1 BGM loop + 12 SFX).
 * - Scales BGM & SFX live from UFoolCardsSettingsSubsystem (Master * Music / Master * Sfx).
 * - Strict G5 deduplication: only plays match transition cues on actual state/event transitions,
 *   never re-triggering on score recomputation, UI redraws, or speculative hover previews.
 */
UCLASS()
class FOOLCARDSN_API UFoolCardsAudioSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Audio")
	void PreloadAllAudioAssets();

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Audio")
	void EnsureBgmPlaying(UWorld* World);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Audio")
	void StopBgm();

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Audio")
	void PlayCue(EFoolAudioCue Cue);

	/**
	 * Strictly deduplicated semantic transition handler (G5).
	 * Calling this repeatedly with identical match snapshots triggers ZERO audio cues.
	 */
	UFUNCTION(BlueprintCallable, Category = "FoolCards|Audio")
	void HandleMatchViewTransition(const FFoolPlayerVisibleViewUE& NewView);

	/**
	 * Strictly deduplicated 10s low-time warning tick (triggers at most once per integer second <= 10).
	 */
	UFUNCTION(BlueprintCallable, Category = "FoolCards|Audio")
	void HandleLowTimeTick(const FFoolPlayerVisibleViewUE& View);

	UFUNCTION(BlueprintPure, Category = "FoolCards|Audio")
	int32 GetCueTriggerCount(EFoolAudioCue Cue) const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Audio")
	int32 GetTotalSfxTriggerCount() const;

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Audio")
	void ResetAuditCounters();

	UFUNCTION(BlueprintPure, Category = "FoolCards|Audio")
	USoundWave* GetLoadedCueWave(EFoolAudioCue Cue) const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Audio")
	USoundWave* GetLoadedBgmWave() const { return BgmWave.Get(); }

	UFUNCTION(BlueprintPure, Category = "FoolCards|Audio")
	float GetEffectiveMusicVolume() const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Audio")
	float GetEffectiveSfxVolume() const;

private:
	UFUNCTION()
	void OnSettingsChangedCallback(const FFoolCardsUserSettingsData& NewSettings);

	void ApplyLiveBgmVolume();
	static const TCHAR* GetCueAssetPath(EFoolAudioCue Cue);

	UPROPERTY(Transient)
	TObjectPtr<USoundWave> BgmWave;

	UPROPERTY(Transient)
	TMap<EFoolAudioCue, TObjectPtr<USoundWave>> SfxWaves;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> ActiveBgmComp;

	FFoolCardsUserSettingsData CachedSettings;
	TMap<EFoolAudioCue, int32> CueTriggerCounts;

	// G5 Deduplication state
	int64 LastObservedMatchSeed = MIN_int64;
	int32 LastObservedTurnNumber = -1;
	int32 LastObservedPublicLogCount = -1;
	EFoolMatchPhase LastObservedPhase = EFoolMatchPhase::NotStarted;
	uint8 LastRevealedArenaMask = 0;
	int32 LastWarningSecondPlayed = -1;
};
