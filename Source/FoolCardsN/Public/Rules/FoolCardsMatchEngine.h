#pragma once

#include "FoolCardsCoreTypes.h"

namespace FoolCards::Core
{
	// Authoritative pure C++ rule state machine for FoolCards-n (G0 v1.0 frozen baseline).
	// Zero dependencies on Unreal Engine world/UMG/Blueprint/Actors.
	class FMatchEngine
	{
	public:
		// Starts a new 4-turn match with deterministic RNG seed and AI difficulty tier (M5).
		// Executes strict Match Init -> Turn 1 Start (Arena 0 effect revealed before first play).
		void StartNewMatch(
			uint64_t InSeed,
			bool bInEnableTurnTimer = false,
			EAIDifficulty InAIDifficulty = EAIDifficulty::Standard);

		// Deterministic test helper: allows injecting fixed Arena effects (must be 3 distinct IDs, ExtraSwap not in Arena 0)
		// while preserving exact 54-card deck shuffle and conservation.
		void StartMatchWithFixedEffects(
			uint64_t InSeed,
			const std::array<EArenaEffectId, kArenaCount>& FixedEffects,
			bool bInEnableTurnTimer = false,
			EAIDifficulty InAIDifficulty = EAIDifficulty::Standard);

		void SetAIDifficulty(EAIDifficulty InDifficulty) { AIDifficulty = InDifficulty; }
		EAIDifficulty GetAIDifficulty() const { return AIDifficulty; }

		// Player actions (only valid during PlayerAction phase when not paused/locked)
		FActionResult StagePlayerCard(int32_t CardId, int32_t ArenaIndex);
		FActionResult UndoStagedCard(int32_t CardId);
		FActionResult UndoLastStagedCard();
		FActionResult SwapPlayerCard(int32_t CardId);

		// Re-entry-proof turn submission (FR-008 / AT-04 / G0-08):
		// Locks turn, runs AI purely from FAIObservationView, reveals both sides simultaneously,
		// evaluates all 3 arenas with unified scorer, then advances turn or ends match.
		FActionResult SubmitPlayerTurn(bool bConfirmEmptyPass = false);

		// Pause & optional 60s turn timer (G0-10 / FR-019 / FR-025 / AT-09)
		void SetPaused(bool bInPaused);
		bool IsPaused() const { return bPaused; }
		void SetTurnTimerEnabled(bool bEnabled);
		void TickTurnTimer(float DeltaSeconds);

		// Strictly const read-only placement preview (G0-08 / FR-032 / AT-13):
		// Zero mutation to state or RNG; uses only player-visible arena/staged data and unified scorer.
		FPlacementPreview SimulatePlacementPreview(int32_t CardId, int32_t ArenaIndex) const;
		FScoreBreakdown EvaluatePlayerArenaWithStaged(int32_t ArenaIndex) const;

		// Strict privacy-safe projections
		FPlayerVisibleView BuildPlayerVisibleView() const;
		FDeckTrackerView BuildDeckTrackerView() const;    // S-02 / AT-11
		FAIObservationView BuildAIObservationView() const; // G0-08 / AT-12

		// Container conservation & canonical identity invariant check (FR-012 / AT-06 / G0-06)
		bool VerifyDeckConservation() const;

		// Accessors for deterministic testing & audit
		uint64_t GetMatchSeed() const { return MatchSeed; }
		uint64_t GetMatchRngState() const { return MatchRng.GetState(); }
		uint64_t GetAiRngState() const { return AiRng.GetState(); }
		EMatchPhase GetPhase() const { return Phase; }
		int32_t GetTurnNumber() const { return TurnNumber; }
		int32_t GetDeckRemainingCount() const { return static_cast<int32_t>(Deck.size()); }
		const FMatchResult& GetMatchResult() const { return FinalResult; }
		const std::array<FArenaState, kArenaCount>& GetArenasInternal() const { return Arenas; }
		const FPlayerState& GetPlayerStateInternal() const { return PlayerState; }
		const FPlayerState& GetAIStateInternal() const { return AIState; }
		const std::vector<FCardInstance>& GetDeckInternal() const { return Deck; }
		const std::vector<FCardInstance>& GetDiscardPileInternal() const { return DiscardPile; }
		const std::vector<FMatchEvent>& GetAllEventsInternal() const { return EventLog; }

		// Test-only state mutation hooks for AT-11 / AT-12 / AT-14 / AT-15 boundary tests
		bool DebugSwapCardsBetweenDeckAndPlayerHand(int32_t HandIdx, int32_t DeckIdx);
		bool DebugSwapCardsBetweenDeckAndAIHand(int32_t HandIdx, int32_t DeckIdx);
		void DebugShuffleRemainingDeck(uint64_t ExtraSeed);
		void DebugMoveDeckCardsToDiscard(int32_t Count);

	private:
		void InitMatchCore(
			uint64_t InSeed,
			const std::array<EArenaEffectId, kArenaCount>* OptionalFixedEffects,
			bool bInEnableTurnTimer,
			EAIDifficulty InAIDifficulty);

		int32_t GetTurnPlayLimitForSide(const FPlayerState& SideState) const;
		int32_t CountStagedInArena(const FPlayerState& SideState, int32_t ArenaIndex) const;
		void UpdateExtraPlayTriggerStateForSide(FPlayerState& SideState, int32_t AffectedArenaIndex, bool bEmitEvents);

		FActionResult StageCardForSide(FPlayerState& SideState, int32_t CardId, int32_t ArenaIndex, bool bIsPlayer);
		FActionResult SwapCardForSide(FPlayerState& SideState, int32_t CardId, bool bIsPlayer);

		void RevealArenaEffect(int32_t ArenaIndex);
		void DrawTurnCards();
		void DrawOneCardForSide(FPlayerState& SideState);
		void ExecuteAITurnFromObservationOnly();
		void CommitAndRevealTurnPlays();
		void RecomputeAllArenaScores();
		void ResetTurnTimer();
		void EmitEvent(
			EMatchEventType Type,
			ESide Side,
			int32_t ArenaIndex,
			int32_t CardId,
			int32_t Value,
			EArenaEffectId EffectId,
			bool bPubliclyVisible,
			const std::string& Description);

	private:
		uint64_t MatchSeed = 0;
		EAIDifficulty AIDifficulty = EAIDifficulty::Standard;
		FDeterministicRng MatchRng;
		FDeterministicRng AiRng;

		EMatchPhase Phase = EMatchPhase::NotStarted;
		int32_t TurnNumber = 0;
		bool bTurnLocked = false;
		bool bPaused = false;
		bool bTurnTimerEnabled = false;
		float TurnTimeRemainingSeconds = kDefaultTurnTimerSeconds;

		std::vector<FCardInstance> Deck;        // Top of deck is index 0
		std::vector<FCardInstance> DiscardPile; // Public discards
		std::array<FArenaState, kArenaCount> Arenas;
		FPlayerState PlayerState;
		FPlayerState AIState;
		FMatchResult FinalResult;
		std::vector<FMatchEvent> EventLog;
	};
}
