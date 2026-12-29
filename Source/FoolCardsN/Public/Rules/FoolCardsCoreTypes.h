#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace FoolCards::Core
{
	// Frozen G0 rule constants (docs/00-规则决议记录.md v1.0)
	inline constexpr int32_t kDeckSize = 54;
	inline constexpr int32_t kStandardCardCount = 52;
	inline constexpr int32_t kArenaCount = 3;
	inline constexpr int32_t kPublicCardsPerArena = 2;
	inline constexpr int32_t kInitialHandSize = 5;
	inline constexpr int32_t kDrawPerTurn = 2;
	inline constexpr int32_t kMaxHandSize = 7;                  // G0-01 / FR-023
	inline constexpr int32_t kMaxCommittedPerArenaPerSide = 4;  // G0-01 / FR-023
	inline constexpr int32_t kTotalTurns = 4;                   // G0-01
	inline constexpr int32_t kBasePlaysPerTurn = 2;             // G0-01 / FR-004
	inline constexpr int32_t kExtraPlayBonus = 1;               // S-03 EFF_EXTRA_PLAY
	inline constexpr int32_t kInitialSwaps = 5;                 // G0-09
	inline constexpr int32_t kPerTurnSwapRegen = 0;             // G0-09
	inline constexpr int32_t kMaxSwaps = 7;                     // G0-09
	inline constexpr int32_t kExtraSwapGrant = 2;               // S-03 EFF_EXTRA_SWAP
	inline constexpr float kDefaultTurnTimerSeconds = 60.0f;    // G0-10
	inline constexpr float kLowTimeWarningSeconds = 10.0f;      // G0-10 / AT-09

	// S-04 Frozen Tarot Suit System
	// Deterministic priority order (G0-04): Swords > Cups > Wands > Stars
	enum class ESuit : uint8_t
	{
		Swords = 0, // 宝剑
		Cups   = 1, // 奖杯
		Wands  = 2, // 权杖
		Stars  = 3, // 星星
		Joker  = 4  // 愚者王牌
	};

	// G0-05 & G0-06 Frozen Ranks
	enum class ERank : uint8_t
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
		JokerSmall = 14, // 小王 · 银月愚者
		JokerBig   = 15  // 大王 · 鎏金愚者
	};

	// G0-04 Frozen Hand Tier Order (1 = highest, 10 = lowest, 0 = None)
	enum class EHandRank : uint8_t
	{
		None                  = 0,
		OnePair               = 1,  // 偶星 (15)
		TwoPair               = 2,  // 双偶星 (30)
		ThreeOfAKind          = 3,  // 三贤者 (30)
		FullHouse             = 4,  // 满座 (55)
		Straight              = 5,  // 序列 (60)
		Flush                 = 6,  // 同色 (60)
		FourOfAKind           = 7,  // 四骑士 (80)
		SameSuitStraight      = 8,  // 同色序列 (120)
		PerfectStraight       = 9,  // 完美序列 (135)
		PerfectSameSuitStraight = 10 // 完美同色序列 (150)
	};

	// S-03 Frozen 8-Effect Pool
	enum class EArenaEffectId : uint8_t
	{
		None            = 0,
		CourtBonus      = 1, // EFF_COURT_BONUS: J/Q/K entity cards +15 each
		Straight4       = 2, // EFF_STRAIGHT_4: Straight & SameSuitStraight min 4 cards (excl. Perfect)
		SuitSwords      = 3, // EFF_SUIT_SWORDS: Swords entity cards +15 each
		SuitCups        = 4, // EFF_SUIT_CUPS: Cups entity cards +15 each
		Flush4          = 5, // EFF_FLUSH_4: Flush min 4 cards (not SameSuitStraight)
		PairFamilyBonus = 6, // EFF_PAIR_FAMILY_BONUS: OnePair/TwoPair/ThreeOfAKind +20
		ExtraPlay       = 7, // EFF_EXTRA_PLAY: +1 play limit on first post-reveal placement in arena (once/side/match)
		ExtraSwap       = 8  // EFF_EXTRA_SWAP: +2 swaps to both sides on reveal (capped at 7, Arena 1 or 2 only)
	};

	enum class ESide : uint8_t
	{
		Player = 0,
		AI     = 1
	};

	// M5 AI Difficulty Tiers (all strictly obey G0-08 / AT-12 legal observation view)
	enum class EAIDifficulty : uint8_t
	{
		Casual   = 0, // 新星旅者 · 休闲 AI
		Standard = 1, // 银星策士 · 标准 AI (default)
		Master   = 2  // 命运首席 · 专家 AI
	};

	enum class EMatchPhase : uint8_t
	{
		NotStarted    = 0,
		PlayerAction  = 1,
		TurnResolving = 2,
		MatchEnded    = 3
	};

	enum class EArenaWinner : uint8_t
	{
		Draw   = 0,
		Player = 1,
		AI     = 2
	};

	enum class EMatchOutcome : uint8_t
	{
		Undecided = 0,
		PlayerWin = 1,
		AIWin     = 2,
		Draw      = 3
	};

	enum class EActionError : uint8_t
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

	enum class ECardTrackerStatus : uint8_t
	{
		UnknownPool = 0, // Deck + Opponent unrevealed hand (indistinguishable by design, S-02 / AT-11)
		PlayerHand  = 1,
		PlayerStaged = 2,
		PublicCard  = 3,
		PlayerArena = 4,
		AIArena     = 5,
		DiscardPile = 6
	};

	enum class EMatchEventType : uint8_t
	{
		MatchStarted = 0,
		ArenaEffectRevealed,
		CardDrawn,
		HandFullDrawSkipped,
		DeckEmptyDrawSkipped,
		CardStaged,
		CardUndone,
		ExtraPlayGranted,
		ExtraPlayReclaimed,
		CardSwapped,
		ExtraSwapGranted,
		ExtraSwapCapped,
		TurnSubmitted,
		TurnResolved,
		TurnTimerExpired,
		MatchEnded
	};

	struct FCardInstance
	{
		int32_t CardId = -1; // Immutable canonical entity ID: 0..53
		ESuit Suit = ESuit::Swords;
		ERank Rank = ERank::None;

		bool operator==(const FCardInstance& Other) const
		{
			return CardId == Other.CardId && Suit == Other.Suit && Rank == Other.Rank;
		}
	};

	inline bool IsJoker(const FCardInstance& Card)
	{
		return Card.Suit == ESuit::Joker || Card.Rank == ERank::JokerSmall || Card.Rank == ERank::JokerBig;
	}

	inline int32_t GetBasePoints(ERank Rank)
	{
		const uint8_t Value = static_cast<uint8_t>(Rank);
		if (Value >= 1 && Value <= 13)
		{
			return static_cast<int32_t>(Value);
		}
		// G0-06: Both Small & Big Joker have 0 base points
		return 0;
	}

	inline int32_t GetSuitPriority(ESuit Suit)
	{
		// G0-04 deterministic priority: Swords(4) > Cups(3) > Wands(2) > Stars(1)
		switch (Suit)
		{
		case ESuit::Swords: return 4;
		case ESuit::Cups:   return 3;
		case ESuit::Wands:  return 2;
		case ESuit::Stars:  return 1;
		default:            return 0;
		}
	}

	inline int32_t GetHandBaseBonus(EHandRank Rank)
	{
		switch (Rank)
		{
		case EHandRank::PerfectSameSuitStraight: return 150;
		case EHandRank::PerfectStraight:         return 135;
		case EHandRank::SameSuitStraight:        return 120;
		case EHandRank::FourOfAKind:             return 80;
		case EHandRank::Flush:                   return 60;
		case EHandRank::Straight:                return 60;
		case EHandRank::FullHouse:               return 55;
		case EHandRank::ThreeOfAKind:            return 30;
		case EHandRank::TwoPair:                 return 30;
		case EHandRank::OnePair:                 return 15;
		default:                                 return 0;
		}
	}

	inline int32_t GetStandardCardIndex(ESuit Suit, ERank Rank)
	{
		const int32_t S = static_cast<int32_t>(Suit);
		const int32_t R = static_cast<int32_t>(Rank);
		if (S < 0 || S > 3 || R < 1 || R > 13)
		{
			return -1;
		}
		return S * 13 + (R - 1);
	}

	inline FCardInstance MakeCanonicalCard(int32_t CardId)
	{
		if (CardId >= 0 && CardId < kStandardCardCount)
		{
			return FCardInstance{
				CardId,
				static_cast<ESuit>(CardId / 13),
				static_cast<ERank>((CardId % 13) + 1)
			};
		}
		if (CardId == 52)
		{
			return FCardInstance{52, ESuit::Joker, ERank::JokerSmall};
		}
		if (CardId == 53)
		{
			return FCardInstance{53, ESuit::Joker, ERank::JokerBig};
		}
		return FCardInstance{-1, ESuit::Swords, ERank::None};
	}

	inline std::array<EArenaEffectId, 8> GetFrozenEffectPool()
	{
		return {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::Straight4,
			EArenaEffectId::SuitSwords,
			EArenaEffectId::SuitCups,
			EArenaEffectId::Flush4,
			EArenaEffectId::PairFamilyBonus,
			EArenaEffectId::ExtraPlay,
			EArenaEffectId::ExtraSwap
		};
	}

	// Deterministic SplitMix64 PRNG (zero platform/stdlib variance; state-inspectable for AT-13)
	class FDeterministicRng
	{
	public:
		explicit FDeterministicRng(uint64_t InSeed = 1)
			: State(InSeed == 0 ? 0x9E3779B97F4A7C15ULL : InSeed)
		{
		}

		uint64_t GetState() const { return State; }
		void SetState(uint64_t InState) { State = InState; }

		uint64_t NextU64()
		{
			uint64_t Z = (State += 0x9E3779B97F4A7C15ULL);
			Z = (Z ^ (Z >> 30)) * 0xBF58476D1CE4E5B9ULL;
			Z = (Z ^ (Z >> 27)) * 0x94D049BB133111EBULL;
			return Z ^ (Z >> 31);
		}

		int32_t NextIntRange(int32_t MinInclusive, int32_t MaxInclusive)
		{
			if (MaxInclusive <= MinInclusive)
			{
				return MinInclusive;
			}
			const uint64_t Range = static_cast<uint64_t>(MaxInclusive - MinInclusive) + 1ULL;
			const uint64_t Limit = (UINT64_MAX / Range) * Range;
			uint64_t Val = NextU64();
			while (Val >= Limit)
			{
				Val = NextU64();
			}
			return MinInclusive + static_cast<int32_t>(Val % Range);
		}

		template <typename T>
		void Shuffle(std::vector<T>& Items)
		{
			for (int32_t i = static_cast<int32_t>(Items.size()) - 1; i > 0; --i)
			{
				const int32_t j = NextIntRange(0, i);
				if (i != j)
				{
					std::swap(Items[static_cast<size_t>(i)], Items[static_cast<size_t>(j)]);
				}
			}
		}

	private:
		uint64_t State = 1;
	};

	struct FWildcardAssignment
	{
		int32_t OriginalCardId = -1;
		ESuit AssignedSuit = ESuit::Swords;
		ERank AssignedRank = ERank::None;

		bool operator==(const FWildcardAssignment& Other) const
		{
			return OriginalCardId == Other.OriginalCardId &&
				AssignedSuit == Other.AssignedSuit &&
				AssignedRank == Other.AssignedRank;
		}
	};

	struct FHandEvaluation
	{
		EHandRank HandRank = EHandRank::None;
		int32_t HandBaseBonus = 0;
		int32_t HandEffectBonus = 0; // e.g., EFF_PAIR_FAMILY_BONUS (+20) when applicable
		std::vector<int32_t> ContributingCardIds;
		std::vector<int32_t> BestSubsetCardIds;
		std::vector<FWildcardAssignment> WildcardAssignments;
		std::vector<int32_t> TieBreakRanks;       // Descending ranks (high Ace = 14 in high straights)
		std::vector<int32_t> TieBreakSuitPrios;   // Descending suit priority for contributing cards
		std::vector<int32_t> TieBreakInstanceIds; // Ascending CardInstanceIds for absolute determinism
	};

	struct FScoreBreakdownItem
	{
		std::string SourceKey; // e.g., "BasePoints", "HandBonus", "EFF_COURT_BONUS"
		int32_t Points = 0;
		std::vector<int32_t> RelatedCardIds;
	};

	struct FScoreBreakdown
	{
		bool bActivated = false; // False when side committed 0 cards in this arena (G0-03)
		int32_t BaseCardPoints = 0;
		EHandRank BestHandRank = EHandRank::None;
		int32_t HandBonus = 0;
		int32_t EffectBonus = 0;
		int32_t TotalScore = 0;
		FHandEvaluation HandEvaluation;
		std::vector<FScoreBreakdownItem> Items;
	};

	struct FStagedPlacement
	{
		int32_t CardId = -1;
		int32_t ArenaIndex = -1;
		FCardInstance Card;
	};

	struct FArenaState
	{
		int32_t ArenaIndex = 0;
		EArenaEffectId EffectId = EArenaEffectId::None;
		bool bEffectRevealed = false;
		std::vector<FCardInstance> PublicCards;
		std::vector<FCardInstance> PlayerCommitted;
		std::vector<FCardInstance> AICommitted;
		FScoreBreakdown PlayerScore;
		FScoreBreakdown AIScore;
		EArenaWinner Leader = EArenaWinner::Draw;
	};

	struct FPlayerState
	{
		ESide Side = ESide::Player;
		std::vector<FCardInstance> Hand;
		std::vector<FStagedPlacement> StagedPlays;
		int32_t SwapsRemaining = kInitialSwaps;
		bool bExtraPlayConsumedInMatch = false;
		bool bExtraPlayTriggeredThisTurn = false;
		int32_t ExtraPlayTriggerArenaIndex = -1;
	};

	struct FMatchResult
	{
		EMatchOutcome Outcome = EMatchOutcome::Undecided;
		int32_t PlayerArenaWins = 0;
		int32_t AIArenaWins = 0;
		int32_t TiedArenas = 0;
		int32_t PlayerTotalScore = 0;
		int32_t AITotalScore = 0;
		std::array<EArenaWinner, kArenaCount> ArenaWinners = {
			EArenaWinner::Draw, EArenaWinner::Draw, EArenaWinner::Draw
		};
	};

	struct FMatchEvent
	{
		int32_t TurnNumber = 0;
		EMatchEventType Type = EMatchEventType::MatchStarted;
		ESide Side = ESide::Player;
		int32_t ArenaIndex = -1;
		int32_t CardId = -1;
		int32_t Value = 0;
		EArenaEffectId EffectId = EArenaEffectId::None;
		bool bPubliclyVisible = true;
		std::string Description;
	};

	struct FActionResult
	{
		bool bSuccess = false;
		EActionError Error = EActionError::None;
		std::string Message;
	};

	struct FPlacementPreview
	{
		bool bLegal = false;
		EActionError Error = EActionError::None;
		int32_t ArenaIndex = -1;
		int32_t CardId = -1;
		FScoreBreakdown BeforeScore;
		FScoreBreakdown AfterScore;
		int32_t ScoreDelta = 0;
	};

	// S-02 / AT-11 Deck Tracker Entry (Never exposes AI unrevealed hand)
	struct FDeckTrackerCardEntry
	{
		int32_t CardId = -1;
		ESuit Suit = ESuit::Swords;
		ERank Rank = ERank::None;
		ECardTrackerStatus Status = ECardTrackerStatus::UnknownPool;
	};

	struct FDeckTrackerView
	{
		int32_t UnknownPoolCount = 0; // Deck + AI hidden hand
		int32_t KnownVisibleCount = 0;
		std::array<FDeckTrackerCardEntry, kDeckSize> Cards;
	};

	// Public arena snapshot shared by both PlayerVisibleView and AIObservationView
	struct FPublicArenaView
	{
		int32_t ArenaIndex = 0;
		bool bEffectRevealed = false;
		EArenaEffectId RevealedEffectId = EArenaEffectId::None; // Always None if !bEffectRevealed
		std::vector<FCardInstance> PublicCards;
		std::vector<FCardInstance> PlayerCommitted;
		std::vector<FCardInstance> AICommitted;
		FScoreBreakdown PlayerScore;
		FScoreBreakdown AIScore;
		EArenaWinner Leader = EArenaWinner::Draw;
	};

	// G0-08 / AT-12 Strict Read-Only AI Observation Snapshot
	// Physically omits: Player.Hand, Player.StagedPlays (unrevealed current turn), Deck order, Unrevealed effects!
	struct FAIObservationView
	{
		int32_t TurnNumber = 0;
		int32_t TotalTurns = kTotalTurns;
		int32_t DeckRemainingCount = 0;
		int32_t OpponentHandCount = 0;
		int32_t AISwapsRemaining = 0;
		int32_t AIRemainingPlaysThisTurn = 0;
		int32_t AICurrentTurnPlayLimit = kBasePlaysPerTurn;
		bool bAIExtraPlayConsumedInMatch = false;
		bool bAIExtraPlayTriggeredThisTurn = false;
		std::vector<FCardInstance> AIHand;
		std::vector<FStagedPlacement> AIStagedPlays;
		std::vector<FCardInstance> PublicDiscardPile;
		std::array<FPublicArenaView, kArenaCount> Arenas;
	};

	// Player-visible read-only view for HUD/UMG binding
	struct FPlayerVisibleView
	{
		uint64_t MatchSeed = 0;
		EAIDifficulty AIDifficulty = EAIDifficulty::Standard;
		int32_t TurnNumber = 0;
		int32_t TotalTurns = kTotalTurns;
		EMatchPhase Phase = EMatchPhase::NotStarted;
		bool bPaused = false;
		bool bTurnTimerEnabled = false;
		float TurnTimeRemainingSeconds = kDefaultTurnTimerSeconds;
		bool bLowTimeWarning = false;
		int32_t DeckRemainingCount = 0;
		int32_t OpponentHandCount = 0;
		int32_t PlayerSwapsRemaining = 0;
		int32_t PlayerCurrentTurnPlayLimit = kBasePlaysPerTurn;
		int32_t PlayerRemainingPlays = 0;
		bool bHasExtraPlayBonusActive = false;
		std::vector<FCardInstance> PlayerHand;
		std::vector<FStagedPlacement> PlayerStagedPlays;
		std::vector<FCardInstance> PublicDiscardPile;
		std::array<FPublicArenaView, kArenaCount> Arenas;
		FMatchResult FinalResult;
		std::vector<FMatchEvent> PublicLog;
	};
}
