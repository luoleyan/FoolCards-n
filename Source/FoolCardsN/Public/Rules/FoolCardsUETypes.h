#pragma once

#include "CoreMinimal.h"
#include "Rules/FoolCardsCoreTypes.h"
#include "FoolCardsUETypes.generated.h"

UENUM(BlueprintType)
enum class EFoolCardSuit : uint8
{
	Swords UMETA(DisplayName = "宝剑 Swords"),
	Cups   UMETA(DisplayName = "奖杯 Cups"),
	Wands  UMETA(DisplayName = "权杖 Wands"),
	Stars  UMETA(DisplayName = "星星 Stars"),
	Joker  UMETA(DisplayName = "愚者王牌 Joker")
};

UENUM(BlueprintType)
enum class EFoolCardRank : uint8
{
	None       = 0,
	Ace        = 1,
	Two        = 2,
	Three      = 3,
	Four       = 4,
	Five       = 5,
	Six        = 6,
	Seven      = 7,
	Eight      = 8,
	Nine       = 9,
	Ten        = 10,
	Jack       = 11,
	Queen      = 12,
	King       = 13,
	JokerSmall = 14 UMETA(DisplayName = "小王 · 银月愚者"),
	JokerBig   = 15 UMETA(DisplayName = "大王 · 鎏金愚者")
};

UENUM(BlueprintType)
enum class EFoolHandRank : uint8
{
	None                    = 0  UMETA(DisplayName = "无牌型"),
	OnePair                 = 1  UMETA(DisplayName = "偶星"),
	TwoPair                 = 2  UMETA(DisplayName = "双偶星"),
	ThreeOfAKind            = 3  UMETA(DisplayName = "三贤者"),
	FullHouse               = 4  UMETA(DisplayName = "满座"),
	Straight                = 5  UMETA(DisplayName = "序列"),
	Flush                   = 6  UMETA(DisplayName = "同色"),
	FourOfAKind             = 7  UMETA(DisplayName = "四骑士"),
	SameSuitStraight        = 8  UMETA(DisplayName = "同色序列"),
	PerfectStraight         = 9  UMETA(DisplayName = "完美序列"),
	PerfectSameSuitStraight = 10 UMETA(DisplayName = "完美同色序列")
};

UENUM(BlueprintType)
enum class EFoolArenaEffectId : uint8
{
	None            = 0 UMETA(DisplayName = "未揭晓 / 无"),
	CourtBonus      = 1 UMETA(DisplayName = "宫廷加冕 (J/Q/K +15)"),
	Straight4       = 2 UMETA(DisplayName = "简短星轨 (4张成序列)"),
	SuitSwords      = 3 UMETA(DisplayName = "宝剑共鸣 (宝剑 +15)"),
	SuitCups        = 4 UMETA(DisplayName = "奖杯共鸣 (奖杯 +15)"),
	Flush4          = 5 UMETA(DisplayName = "聚色星阵 (4张成同色)"),
	PairFamilyBonus = 6 UMETA(DisplayName = "贤者礼赞 (偶星/双偶星/三贤者 +20)"),
	ExtraPlay       = 7 UMETA(DisplayName = "疾速落子 (首次投牌当回合出牌+1)"),
	ExtraSwap       = 8 UMETA(DisplayName = "命运再铸 (揭晓时双方换牌+2)")
};

UENUM(BlueprintType)
enum class EFoolMatchPhase : uint8
{
	NotStarted    = 0,
	PlayerAction  = 1,
	TurnResolving = 2,
	MatchEnded    = 3
};

UENUM(BlueprintType)
enum class EFoolArenaWinner : uint8
{
	Draw   = 0,
	Player = 1,
	AI     = 2
};

UENUM(BlueprintType)
enum class EFoolMatchOutcome : uint8
{
	Undecided = 0,
	PlayerWin = 1,
	AIWin     = 2,
	Draw      = 3
};

UENUM(BlueprintType)
enum class EFoolAIDifficulty : uint8
{
	Casual   = 0 UMETA(DisplayName = "休闲 AI"),
	Standard = 1 UMETA(DisplayName = "标准 AI"),
	Master   = 2 UMETA(DisplayName = "专家 AI")
};

UENUM(BlueprintType)
enum class EFoolActionError : uint8
{
	None = 0,
	InvalidPhase,
	MatchPaused,
	TurnAlreadyLocked,
	InvalidArenaIndex,
	CardNotInHand,
	PlayLimitReached,
	ArenaCapacityReached,
	NoStagedCardToUndo,
	NoSwapsRemaining,
	DeckEmpty,
	EmptyPassConfirmationRequired
};

UENUM(BlueprintType)
enum class EFoolCardTrackerStatus : uint8
{
	UnknownPool  = 0,
	PlayerHand   = 1,
	PlayerStaged = 2,
	PublicCard   = 3,
	PlayerArena  = 4,
	AIArena      = 5,
	DiscardPile  = 6
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolCardInstanceUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Card")
	int32 CardId = -1;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Card")
	EFoolCardSuit Suit = EFoolCardSuit::Swords;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Card")
	EFoolCardRank Rank = EFoolCardRank::None;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolWildcardAssignmentUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Rules")
	int32 OriginalCardId = -1;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Rules")
	EFoolCardSuit AssignedSuit = EFoolCardSuit::Swords;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Rules")
	EFoolCardRank AssignedRank = EFoolCardRank::None;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolScoreBreakdownUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Score")
	bool bActivated = false;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Score")
	int32 BaseCardPoints = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Score")
	EFoolHandRank BestHandRank = EFoolHandRank::None;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Score")
	int32 HandBonus = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Score")
	int32 EffectBonus = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Score")
	int32 TotalScore = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Score")
	TArray<int32> ContributingCardIds;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Score")
	TArray<FFoolWildcardAssignmentUE> WildcardAssignments;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolStagedPlacementUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 CardId = -1;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 ArenaIndex = -1;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	FFoolCardInstanceUE Card;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolArenaViewUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Arena")
	int32 ArenaIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Arena")
	bool bEffectRevealed = false;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Arena")
	EFoolArenaEffectId RevealedEffectId = EFoolArenaEffectId::None;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Arena")
	TArray<FFoolCardInstanceUE> PublicCards;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Arena")
	TArray<FFoolCardInstanceUE> PlayerCommitted;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Arena")
	TArray<FFoolCardInstanceUE> AICommitted;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Arena")
	FFoolScoreBreakdownUE PlayerScore;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Arena")
	FFoolScoreBreakdownUE AIScore;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Arena")
	EFoolArenaWinner Leader = EFoolArenaWinner::Draw;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolMatchResultUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	EFoolMatchOutcome Outcome = EFoolMatchOutcome::Undecided;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 PlayerArenaWins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 AIArenaWins = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 TiedArenas = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 PlayerTotalScore = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 AITotalScore = 0;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolMatchEventUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Log")
	int32 TurnNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Log")
	int32 ArenaIndex = -1;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Log")
	int32 CardId = -1;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Log")
	int32 Value = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Log")
	EFoolArenaEffectId EffectId = EFoolArenaEffectId::None;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Log")
	FString Description;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolPlayerVisibleViewUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int64 MatchSeed = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	EFoolAIDifficulty AIDifficulty = EFoolAIDifficulty::Standard;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 TurnNumber = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 TotalTurns = 4;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	EFoolMatchPhase Phase = EFoolMatchPhase::NotStarted;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	bool bPaused = false;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	bool bTurnTimerEnabled = false;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	float TurnTimeRemainingSeconds = 60.0f;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	bool bLowTimeWarning = false;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 DeckRemainingCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 OpponentHandCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 PlayerSwapsRemaining = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 PlayerCurrentTurnPlayLimit = 2;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	int32 PlayerRemainingPlays = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	bool bHasExtraPlayBonusActive = false;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	TArray<FFoolCardInstanceUE> PlayerHand;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	TArray<FFoolStagedPlacementUE> PlayerStagedPlays;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	TArray<FFoolCardInstanceUE> PublicDiscardPile;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	TArray<FFoolArenaViewUE> Arenas;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	FFoolMatchResultUE FinalResult;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Match")
	TArray<FFoolMatchEventUE> PublicLog;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolDeckTrackerEntryUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Deck")
	int32 CardId = -1;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Deck")
	EFoolCardSuit Suit = EFoolCardSuit::Swords;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Deck")
	EFoolCardRank Rank = EFoolCardRank::None;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Deck")
	EFoolCardTrackerStatus Status = EFoolCardTrackerStatus::UnknownPool;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolDeckTrackerViewUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Deck")
	int32 UnknownPoolCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Deck")
	int32 KnownVisibleCount = 0;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Deck")
	TArray<FFoolDeckTrackerEntryUE> Cards;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolPlacementPreviewUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Preview")
	bool bLegal = false;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Preview")
	EFoolActionError Error = EFoolActionError::None;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Preview")
	int32 ArenaIndex = -1;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Preview")
	int32 CardId = -1;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Preview")
	FFoolScoreBreakdownUE BeforeScore;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Preview")
	FFoolScoreBreakdownUE AfterScore;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Preview")
	int32 ScoreDelta = 0;
};

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolActionResultUE
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Action")
	bool bSuccess = false;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Action")
	EFoolActionError Error = EFoolActionError::None;

	UPROPERTY(BlueprintReadOnly, Category = "FoolCards|Action")
	FString Message;
};
