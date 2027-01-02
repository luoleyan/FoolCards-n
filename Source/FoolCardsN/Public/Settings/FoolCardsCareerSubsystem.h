#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Rules/FoolCardsUETypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FoolCardsCareerSubsystem.generated.h"

UENUM(BlueprintType)
enum class EFoolCareerAchievementId : uint8
{
	FirstVictory      = 0,
	WinStreak3        = 1,
	Sweep3To0         = 2,
	BeatMasterAI      = 3,
	HighScore280      = 4,
	HighHandAchieved  = 5,
	HandMastery6      = 6,
	Veteran10         = 7,
	Count             = 8 UMETA(Hidden)
};

UENUM(BlueprintType)
enum class EFoolTrialMasteryRule : uint8
{
	Sweep3To0             = 0,
	HighHandFullHousePlus = 1,
	ScoreMargin35Plus     = 2,
	HighScore270Plus      = 3
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolFateTrialDefinition
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Trials")
	int32 TrialIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Trials")
	int64 Seed = 20261229LL;

	UPROPERTY(BlueprintReadOnly, Category = "Trials")
	EFoolAIDifficulty Difficulty = EFoolAIDifficulty::Standard;

	UPROPERTY(BlueprintReadOnly, Category = "Trials")
	int32 TwoStarTargetScore = 230;

	UPROPERTY(BlueprintReadOnly, Category = "Trials")
	EFoolTrialMasteryRule ThreeStarRule = EFoolTrialMasteryRule::Sweep3To0;

	UPROPERTY(BlueprintReadOnly, Category = "Trials")
	FString Title;

	UPROPERTY(BlueprintReadOnly, Category = "Trials")
	FString Subtitle;

	UPROPERTY(BlueprintReadOnly, Category = "Trials")
	FString ThreeStarDescription;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolDifficultyCareerStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 Matches = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 Wins = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 Losses = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 Draws = 0;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolMatchHistoryRecord
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	FString TimestampText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int64 MatchSeed = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	EFoolAIDifficulty AIDifficulty = EFoolAIDifficulty::Standard;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	EFoolMatchOutcome Outcome = EFoolMatchOutcome::Draw;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 PlayerArenaWins = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 AIArenaWins = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 TiedArenas = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 PlayerTotalScore = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 AITotalScore = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	EFoolHandRank BestHandRank = EFoolHandRank::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	TArray<EFoolArenaEffectId> ArenaEffects;

	// v1.2 Daily Fate Seed Challenge badge (default false for full v1.1 SaveGame backward compatibility)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	bool bIsDailyChallenge = false;

	// v1.4 Curated Fate Trial index (-1 = regular/daily match, 0..5 = Fate Trial ID; backward compatible)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 TrialIndex = -1;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolCardsCareerData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 TotalMatches = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 TotalWins = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 TotalLosses = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 TotalDraws = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 CurrentWinStreak = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 BestWinStreak = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 HighestMatchScore = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 HighestSingleArenaScore = 0;

	// Indexed by uint8(EFoolAIDifficulty): 0=Casual, 1=Standard, 2=Master
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	TArray<FFoolDifficultyCareerStats> DifficultyStats;

	// Indexed by uint8(EFoolHandRank): 0..10 (1..10 are the 10 frozen hand ranks)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	TArray<int32> HandRankCounts;

	// Indexed by CardId 0..53: lifetime times committed by player
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	TArray<int32> CardPlayCounts;

	// Indexed by uint8(EFoolCareerAchievementId): 0..7
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	TArray<bool> UnlockedAchievements;

	// Newest-first capped history of completed matches (max 20) for one-click deterministic seed replay
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	TArray<FFoolMatchHistoryRecord> RecentMatches;

	// v1.2 Local Offline Daily Fate Seed Challenge progress (0 new network calls; default 0 for v1.1 backward compat)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 TotalDailyCompleted = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 TotalDailyWins = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 BestDailyScore = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 CurrentDailyStreak = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 LastDailyCompletedDateKey = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	int32 LastDailyWonDateKey = 0;

	// v1.4 Curated Fate Trials best earned stars (6 trials, 0..3 each, max 18; normalized cleanly for older saves)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Career")
	TArray<int32> TrialBestStars;

	void EnsureNormalized();
};

UCLASS()
class FOOLCARDSN_API UFoolCardsCareerSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FFoolCardsCareerData CareerData;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFoolCardsCareerUpdated, const FFoolCardsCareerData&, NewData);

/**
 * v1.1 Local Career Stats, 10-Hand Mastery Codex, 8 Achievements & 20-Match Seed Replay Vault.
 * Strictly read-only observer of completed match results — ZERO modification to G0 v1.0 frozen rules!
 */
UCLASS()
class FOOLCARDSN_API UFoolCardsCareerSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* kDefaultSaveSlotName = TEXT("FoolCardsN_CareerStats");
	static constexpr int32 kUserIndex = 0;
	static constexpr int32 kMaxHistoryRecords = 20;
	static constexpr int32 kFateTrialCount = 6;

	UPROPERTY(BlueprintAssignable, Category = "FoolCards|Career")
	FOnFoolCardsCareerUpdated OnCareerUpdated;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Career")
	const FFoolCardsCareerData& GetCareerData() const { return CareerData; }

	/** Suppresses recording during automated benchmarks/smoke tests so player save stays clean. */
	void SetRecordingSuppressed(bool bInSuppressed) { bRecordingSuppressed = bInSuppressed; }
	bool IsRecordingSuppressed() const { return bRecordingSuppressed; }

	/** Allows automated tests to isolate SaveGame disk tests to a temporary slot. */
	void SetSaveSlotNameOverride(const FString& InSlotName) { ActiveSaveSlotName = InSlotName; }
	FString GetActiveSaveSlotName() const { return ActiveSaveSlotName.IsEmpty() ? FString(kDefaultSaveSlotName) : ActiveSaveSlotName; }

	/**
	 * Records a newly finished match (strictly idempotent against duplicate calls for the same MatchSessionKey).
	 * Populates OutNewlyUnlockedNotes with any newly achieved Hand Ranks or Career Milestones.
	 */
	bool RecordCompletedMatch(
		const FFoolPlayerVisibleViewUE& FinalView,
		int32 MatchSessionId,
		TArray<FString>& OutNewlyUnlockedNotes,
		bool bPersistToDisk = true,
		bool bIsDailyChallenge = false,
		int32 DailyDateKeyOverride = 0,
		int32 TrialIndex = -1);

	// v1.4 Curated Deterministic Fate Trials (6 fixed-seed scenarios; strictly read-only over G0 v1.0 engine)
	UFUNCTION(BlueprintPure, Category = "FoolCards|Trials")
	static int32 GetFateTrialCount() { return kFateTrialCount; }

	UFUNCTION(BlueprintPure, Category = "FoolCards|Trials")
	static FFoolFateTrialDefinition GetFateTrialDefinition(int32 TrialIndex);

	UFUNCTION(BlueprintPure, Category = "FoolCards|Trials")
	static int32 EvaluateTrialStars(int32 TrialIndex, const FFoolPlayerVisibleViewUE& FinalView);

	UFUNCTION(BlueprintPure, Category = "FoolCards|Trials")
	int32 GetTrialBestStars(int32 TrialIndex) const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Trials")
	int32 GetTotalTrialStars() const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Trials")
	static int32 GetMaxTrialStars() { return kFateTrialCount * 3; }

	UFUNCTION(BlueprintPure, Category = "FoolCards|Career")
	int32 GetCollectedCardCount() const;

	/** Deterministic offline local-calendar Daily Fate Seed (YYYYMMDD, zero network calls). */
	UFUNCTION(BlueprintPure, Category = "FoolCards|Career")
	static int32 GetTodayDailyChallengeDateKey();

	UFUNCTION(BlueprintPure, Category = "FoolCards|Career")
	static int64 GetDailyChallengeSeedForDateKey(int32 DateKey);

	UFUNCTION(BlueprintPure, Category = "FoolCards|Career")
	bool HasCompletedDailyChallenge(int32 DateKey) const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Career")
	bool HasWonDailyChallenge(int32 DateKey) const;

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Career")
	void LoadCareerFromDisk();

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Career")
	bool SaveCareerToDisk() const;

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Career")
	void ResetCareerData(bool bSaveToDisk = true);

	UFUNCTION(BlueprintPure, Category = "FoolCards|Career")
	int32 GetUnlockedHandRankCount() const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Career")
	int32 GetUnlockedAchievementCount() const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Career")
	int32 GetCardPlayCount(int32 CardId) const;

	static FText GetAchievementTitle(EFoolCareerAchievementId Id);
	static FText GetAchievementDescription(EFoolCareerAchievementId Id);
	static FText GetCardShowroomLore(int32 CardId, EFoolCardSuit Suit, EFoolCardRank Rank);

private:
	FFoolCardsCareerData CareerData;
	FString ActiveSaveSlotName;
	bool bRecordingSuppressed = false;
	int32 LastRecordedSessionId = -1;
};
