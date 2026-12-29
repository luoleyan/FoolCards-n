#include "Rules/FoolCardsMatchEngine.h"
#include "Rules/FoolCardsAI.h"
#include "Rules/FoolCardsHandEvaluator.h"

#include <algorithm>

namespace FoolCards::Core
{
	void FMatchEngine::StartNewMatch(
		uint64_t InSeed, bool bInEnableTurnTimer, EAIDifficulty InAIDifficulty)
	{
		InitMatchCore(InSeed, nullptr, bInEnableTurnTimer, InAIDifficulty);
	}

	void FMatchEngine::StartMatchWithFixedEffects(
		uint64_t InSeed,
		const std::array<EArenaEffectId, kArenaCount>& FixedEffects,
		bool bInEnableTurnTimer,
		EAIDifficulty InAIDifficulty)
	{
		InitMatchCore(InSeed, &FixedEffects, bInEnableTurnTimer, InAIDifficulty);
	}

	void FMatchEngine::InitMatchCore(
		uint64_t InSeed,
		const std::array<EArenaEffectId, kArenaCount>* OptionalFixedEffects,
		bool bInEnableTurnTimer,
		EAIDifficulty InAIDifficulty)
	{
		MatchSeed = InSeed;
		AIDifficulty = InAIDifficulty;
		MatchRng = FDeterministicRng(InSeed);
		AiRng = FDeterministicRng(InSeed ^ 0x9E3779B97F4A7C15ULL);

		Phase = EMatchPhase::NotStarted;
		TurnNumber = 0;
		bTurnLocked = false;
		bPaused = false;
		bTurnTimerEnabled = bInEnableTurnTimer;
		TurnTimeRemainingSeconds = kDefaultTurnTimerSeconds;

		Deck.clear();
		DiscardPile.clear();
		EventLog.clear();
		FinalResult = FMatchResult{};

		PlayerState = FPlayerState{};
		PlayerState.Side = ESide::Player;
		PlayerState.SwapsRemaining = kInitialSwaps;

		AIState = FPlayerState{};
		AIState.Side = ESide::AI;
		AIState.SwapsRemaining = kInitialSwaps;

		for (int32_t i = 0; i < kArenaCount; ++i)
		{
			Arenas[static_cast<size_t>(i)] = FArenaState{};
			Arenas[static_cast<size_t>(i)].ArenaIndex = i;
		}

		// 1. Create canonical 54-card deck and shuffle deterministically (G0-07)
		Deck.reserve(kDeckSize);
		for (int32_t Id = 0; Id < kDeckSize; ++Id)
		{
			Deck.push_back(MakeCanonicalCard(Id));
		}
		MatchRng.Shuffle(Deck);

		// 2. Deal 6 shared public cards: Left 2 -> Mid 2 -> Right 2 (Deck: 54 -> 48)
		auto PopDeckTop = [&]() -> FCardInstance
		{
			FCardInstance Top = Deck.front();
			Deck.erase(Deck.begin());
			return Top;
		};

		for (int32_t ArenaIdx = 0; ArenaIdx < kArenaCount; ++ArenaIdx)
		{
			for (int32_t k = 0; k < kPublicCardsPerArena; ++k)
			{
				Arenas[static_cast<size_t>(ArenaIdx)].PublicCards.push_back(PopDeckTop());
			}
		}

		// 3. Deal alternating initial hands: Player 1 -> AI 1 x 5 rounds (Deck: 48 -> 38)
		for (int32_t Round = 0; Round < kInitialHandSize; ++Round)
		{
			PlayerState.Hand.push_back(PopDeckTop());
			AIState.Hand.push_back(PopDeckTop());
		}

		// 4. Assign 3 unique arena effects without replacement from frozen 8-effect pool (S-03)
		if (OptionalFixedEffects != nullptr)
		{
			for (int32_t i = 0; i < kArenaCount; ++i)
			{
				Arenas[static_cast<size_t>(i)].EffectId = (*OptionalFixedEffects)[static_cast<size_t>(i)];
			}
		}
		else
		{
			const auto PoolArr = GetFrozenEffectPool();
			std::vector<EArenaEffectId> PoolVec(PoolArr.begin(), PoolArr.end());
			MatchRng.Shuffle(PoolVec);
			for (int32_t i = 0; i < kArenaCount; ++i)
			{
				Arenas[static_cast<size_t>(i)].EffectId = PoolVec[static_cast<size_t>(i)];
			}
		}

		// S-03 / G0-07: EFF_EXTRA_SWAP must NEVER land on Arena 0 (Turn 1); swap into Arena 1 if drawn at 0
		if (Arenas[0].EffectId == EArenaEffectId::ExtraSwap)
		{
			std::swap(Arenas[0].EffectId, Arenas[1].EffectId);
		}

		// 5. Turn 1 Start: Reveal Arena 0 effect BEFORE first play; no extra draw on Turn 1 (G0-07)
		TurnNumber = 1;
		EmitEvent(EMatchEventType::MatchStarted, ESide::Player, -1, -1, TurnNumber,
			EArenaEffectId::None, true, "Match initialized with 54-card shared deck");
		RevealArenaEffect(0);
		RecomputeAllArenaScores();

		Phase = EMatchPhase::PlayerAction;
		bTurnLocked = false;
		ResetTurnTimer();
	}

	int32_t FMatchEngine::GetTurnPlayLimitForSide(const FPlayerState& SideState) const
	{
		return kBasePlaysPerTurn + (SideState.bExtraPlayTriggeredThisTurn ? kExtraPlayBonus : 0);
	}

	int32_t FMatchEngine::CountStagedInArena(const FPlayerState& SideState, int32_t ArenaIndex) const
	{
		int32_t Count = 0;
		for (const FStagedPlacement& Staged : SideState.StagedPlays)
		{
			if (Staged.ArenaIndex == ArenaIndex)
			{
				Count++;
			}
		}
		return Count;
	}

	void FMatchEngine::UpdateExtraPlayTriggerStateForSide(
		FPlayerState& SideState, int32_t AffectedArenaIndex, bool bEmitEvents)
	{
		if (SideState.bExtraPlayConsumedInMatch)
		{
			return;
		}
		if (AffectedArenaIndex < 0 || AffectedArenaIndex >= kArenaCount)
		{
			return;
		}
		const FArenaState& Arena = Arenas[static_cast<size_t>(AffectedArenaIndex)];
		if (!Arena.bEffectRevealed || Arena.EffectId != EArenaEffectId::ExtraPlay)
		{
			return;
		}

		const int32_t StagedCount = CountStagedInArena(SideState, AffectedArenaIndex);
		if (!SideState.bExtraPlayTriggeredThisTurn && StagedCount > 0)
		{
			SideState.bExtraPlayTriggeredThisTurn = true;
			SideState.ExtraPlayTriggerArenaIndex = AffectedArenaIndex;
			if (bEmitEvents)
			{
				EmitEvent(EMatchEventType::ExtraPlayGranted, SideState.Side, AffectedArenaIndex, -1,
					kExtraPlayBonus, EArenaEffectId::ExtraPlay, SideState.Side == ESide::Player,
					"EFF_EXTRA_PLAY triggered: +1 play limit this turn");
			}
		}
		else if (SideState.bExtraPlayTriggeredThisTurn &&
			SideState.ExtraPlayTriggerArenaIndex == AffectedArenaIndex &&
			StagedCount == 0)
		{
			SideState.bExtraPlayTriggeredThisTurn = false;
			SideState.ExtraPlayTriggerArenaIndex = -1;
			if (bEmitEvents)
			{
				EmitEvent(EMatchEventType::ExtraPlayReclaimed, SideState.Side, AffectedArenaIndex, -1,
					-kExtraPlayBonus, EArenaEffectId::ExtraPlay, SideState.Side == ESide::Player,
					"EFF_EXTRA_PLAY reclaimed after undo");
			}
		}
	}

	FActionResult FMatchEngine::StageCardForSide(
		FPlayerState& SideState, int32_t CardId, int32_t ArenaIndex, bool bIsPlayer)
	{
		if (ArenaIndex < 0 || ArenaIndex >= kArenaCount)
		{
			return {false, EActionError::InvalidArenaIndex, "Invalid arena index"};
		}

		const int32_t Limit = GetTurnPlayLimitForSide(SideState);
		if (static_cast<int32_t>(SideState.StagedPlays.size()) >= Limit)
		{
			return {false, EActionError::PlayLimitReached, "Turn play limit reached"};
		}

		const FArenaState& Arena = Arenas[static_cast<size_t>(ArenaIndex)];
		const size_t CommittedCount = bIsPlayer ? Arena.PlayerCommitted.size() : Arena.AICommitted.size();
		const int32_t StagedInArena = CountStagedInArena(SideState, ArenaIndex);
		if (static_cast<int32_t>(CommittedCount) + StagedInArena >= kMaxCommittedPerArenaPerSide)
		{
			return {false, EActionError::ArenaCapacityReached, "Arena capacity (4 cards) reached"};
		}

		auto HandIt = std::find_if(SideState.Hand.begin(), SideState.Hand.end(),
			[CardId](const FCardInstance& C) { return C.CardId == CardId; });
		if (HandIt == SideState.Hand.end())
		{
			return {false, EActionError::CardNotInHand, "Card not in hand"};
		}

		const FCardInstance Card = *HandIt;
		SideState.Hand.erase(HandIt);
		SideState.StagedPlays.push_back(FStagedPlacement{CardId, ArenaIndex, Card});

		if (bIsPlayer)
		{
			EmitEvent(EMatchEventType::CardStaged, ESide::Player, ArenaIndex, CardId, 0,
				EArenaEffectId::None, true, "Player staged card");
		}

		UpdateExtraPlayTriggerStateForSide(SideState, ArenaIndex, true);
		return {true, EActionError::None, "Card staged"};
	}

	FActionResult FMatchEngine::SwapCardForSide(FPlayerState& SideState, int32_t CardId, bool bIsPlayer)
	{
		if (SideState.SwapsRemaining <= 0)
		{
			return {false, EActionError::NoSwapsRemaining, "No swaps remaining"};
		}
		if (Deck.empty())
		{
			return {false, EActionError::DeckEmpty, "Deck is empty; swap disabled"};
		}

		auto HandIt = std::find_if(SideState.Hand.begin(), SideState.Hand.end(),
			[CardId](const FCardInstance& C) { return C.CardId == CardId; });
		if (HandIt == SideState.Hand.end())
		{
			return {false, EActionError::CardNotInHand, "Card not in hand"};
		}

		// G0-09 Atomic irreversible swap: Swaps -= 1 -> Old card to public DiscardPile -> Draw deck top
		const FCardInstance Discarded = *HandIt;
		SideState.Hand.erase(HandIt);
		SideState.SwapsRemaining -= 1;
		DiscardPile.push_back(Discarded);

		const FCardInstance Drawn = Deck.front();
		Deck.erase(Deck.begin());
		SideState.Hand.push_back(Drawn);

		EmitEvent(EMatchEventType::CardSwapped, SideState.Side, -1, Discarded.CardId,
			SideState.SwapsRemaining, EArenaEffectId::None, true,
			bIsPlayer ? "Player swapped card (irreversible)" : "AI swapped card");

		return {true, EActionError::None, "Card swapped"};
	}

	FActionResult FMatchEngine::StagePlayerCard(int32_t CardId, int32_t ArenaIndex)
	{
		if (bPaused)
		{
			return {false, EActionError::MatchPaused, "Match is paused"};
		}
		if (Phase != EMatchPhase::PlayerAction || bTurnLocked)
		{
			return {false, EActionError::InvalidPhase, "Not in player action phase"};
		}
		return StageCardForSide(PlayerState, CardId, ArenaIndex, true);
	}

	FActionResult FMatchEngine::UndoStagedCard(int32_t CardId)
	{
		if (bPaused)
		{
			return {false, EActionError::MatchPaused, "Match is paused"};
		}
		if (Phase != EMatchPhase::PlayerAction || bTurnLocked)
		{
			return {false, EActionError::InvalidPhase, "Cannot undo after turn lock"};
		}

		auto It = std::find_if(PlayerState.StagedPlays.begin(), PlayerState.StagedPlays.end(),
			[CardId](const FStagedPlacement& P) { return P.CardId == CardId; });
		if (It == PlayerState.StagedPlays.end())
		{
			return {false, EActionError::NoStagedCardToUndo, "Specified card is not staged this turn"};
		}

		const int32_t AffectedArena = It->ArenaIndex;
		PlayerState.Hand.push_back(It->Card);
		PlayerState.StagedPlays.erase(It);

		EmitEvent(EMatchEventType::CardUndone, ESide::Player, AffectedArena, CardId, 0,
			EArenaEffectId::None, true, "Player undid staged card");

		UpdateExtraPlayTriggerStateForSide(PlayerState, AffectedArena, true);
		return {true, EActionError::None, "Staged card undone"};
	}

	FActionResult FMatchEngine::UndoLastStagedCard()
	{
		if (PlayerState.StagedPlays.empty())
		{
			if (bPaused) return {false, EActionError::MatchPaused, "Match is paused"};
			if (Phase != EMatchPhase::PlayerAction || bTurnLocked)
				return {false, EActionError::InvalidPhase, "Cannot undo after turn lock"};
			return {false, EActionError::NoStagedCardToUndo, "No staged card to undo"};
		}
		return UndoStagedCard(PlayerState.StagedPlays.back().CardId);
	}

	FActionResult FMatchEngine::SwapPlayerCard(int32_t CardId)
	{
		if (bPaused)
		{
			return {false, EActionError::MatchPaused, "Match is paused"};
		}
		if (Phase != EMatchPhase::PlayerAction || bTurnLocked)
		{
			return {false, EActionError::InvalidPhase, "Not in player action phase"};
		}
		return SwapCardForSide(PlayerState, CardId, true);
	}

	FActionResult FMatchEngine::SubmitPlayerTurn(bool bConfirmEmptyPass)
	{
		if (bPaused)
		{
			return {false, EActionError::MatchPaused, "Match is paused"};
		}
		// FR-008 / AT-04 Re-entry guard
		if (Phase != EMatchPhase::PlayerAction || bTurnLocked)
		{
			return {false, EActionError::TurnAlreadyLocked, "Turn already locked or match ended"};
		}

		// FR-006 Empty pass confirmation when player has remaining plays and playable cards
		const int32_t RemainingPlays = GetTurnPlayLimitForSide(PlayerState) - static_cast<int32_t>(PlayerState.StagedPlays.size());
		if (PlayerState.StagedPlays.empty() && RemainingPlays > 0 && !PlayerState.Hand.empty() && !bConfirmEmptyPass)
		{
			return {false, EActionError::EmptyPassConfirmationRequired, "Confirm empty turn pass"};
		}

		// Lock turn immediately (prevents re-entry)
		bTurnLocked = true;
		Phase = EMatchPhase::TurnResolving;
		EmitEvent(EMatchEventType::TurnSubmitted, ESide::Player, -1, -1, TurnNumber,
			EArenaEffectId::None, true, "Player submitted turn");

		// G0-08 / AT-12: AI runs STRICTLY from FAIObservationView BEFORE Player.StagedPlays are revealed
		ExecuteAITurnFromObservationOnly();

		// Simultaneously reveal and commit both sides' plays
		CommitAndRevealTurnPlays();

		// Recompute all 3 arenas using unified scorer
		RecomputeAllArenaScores();
		EmitEvent(EMatchEventType::TurnResolved, ESide::Player, -1, -1, TurnNumber,
			EArenaEffectId::None, true, "Turn resolved and revealed");

		// Check end-of-match (G0-01 / G0-02)
		if (TurnNumber >= kTotalTurns)
		{
			FinalResult = FHandEvaluator::EvaluateMatchOutcome(Arenas);
			Phase = EMatchPhase::MatchEnded;
			EmitEvent(EMatchEventType::MatchEnded, ESide::Player, -1, -1,
				static_cast<int32_t>(FinalResult.Outcome), EArenaEffectId::None, true, "Match ended");
			return {true, EActionError::None, "Match ended"};
		}

		// Advance to next turn (Turn 2, 3, or 4)
		TurnNumber += 1;

		// G0-07 / S-03 Strict Turn Start Sequence:
		// 1) Reveal next arena effect (Turn 2 -> Arena 1, Turn 3 -> Arena 2; Turn 4 -> none)
		if (TurnNumber == 2)
		{
			RevealArenaEffect(1);
		}
		else if (TurnNumber == 3)
		{
			RevealArenaEffect(2);
		}

		// 2) Draw alternating 2 cards per side (respecting MaxHandSize=7 no-burn & DeckEmpty)
		DrawTurnCards();

		// 3) Re-evaluate scores (since new arena effect may have been revealed!)
		RecomputeAllArenaScores();

		// 4) Unlock for next player turn
		Phase = EMatchPhase::PlayerAction;
		bTurnLocked = false;
		ResetTurnTimer();

		return {true, EActionError::None, "Turn resolved, advanced to next turn"};
	}

	void FMatchEngine::RevealArenaEffect(int32_t ArenaIndex)
	{
		if (ArenaIndex < 0 || ArenaIndex >= kArenaCount)
		{
			return;
		}
		FArenaState& Arena = Arenas[static_cast<size_t>(ArenaIndex)];
		if (Arena.bEffectRevealed)
		{
			return;
		}
		Arena.bEffectRevealed = true;
		EmitEvent(EMatchEventType::ArenaEffectRevealed, ESide::Player, ArenaIndex, -1, TurnNumber,
			Arena.EffectId, true, "Arena effect revealed");

		// S-03 EFF_EXTRA_SWAP triggers immediately OnArenaReveal in Player -> AI order, capped at kMaxSwaps (7)
		if (Arena.EffectId == EArenaEffectId::ExtraSwap)
		{
			auto GrantSwaps = [&](FPlayerState& SideState)
			{
				const int32_t Before = SideState.SwapsRemaining;
				const int32_t After = std::min(kMaxSwaps, Before + kExtraSwapGrant);
				const int32_t ActualDelta = After - Before;
				SideState.SwapsRemaining = After;
				if (ActualDelta > 0)
				{
					EmitEvent(EMatchEventType::ExtraSwapGranted, SideState.Side, ArenaIndex, -1, ActualDelta,
						EArenaEffectId::ExtraSwap, true, "EFF_EXTRA_SWAP granted swaps");
				}
				if (Before + kExtraSwapGrant > kMaxSwaps)
				{
					EmitEvent(EMatchEventType::ExtraSwapCapped, SideState.Side, ArenaIndex, -1, kMaxSwaps,
						EArenaEffectId::ExtraSwap, true, "EFF_EXTRA_SWAP capped at MaxSwaps");
				}
			};
			GrantSwaps(PlayerState);
			GrantSwaps(AIState);
		}
	}

	void FMatchEngine::DrawTurnCards()
	{
		for (int32_t i = 0; i < kDrawPerTurn; ++i)
		{
			DrawOneCardForSide(PlayerState);
			DrawOneCardForSide(AIState);
		}
	}

	void FMatchEngine::DrawOneCardForSide(FPlayerState& SideState)
	{
		// G0-01 / FR-023: Check MaxHandSize (7) FIRST — skip without burning card from deck
		if (static_cast<int32_t>(SideState.Hand.size()) >= kMaxHandSize)
		{
			EmitEvent(EMatchEventType::HandFullDrawSkipped, SideState.Side, -1, -1, kMaxHandSize,
				EArenaEffectId::None, SideState.Side == ESide::Player, "Hand full (7), draw skipped without burning");
			return;
		}
		// G0-07: Check DeckEmpty — do NOT reshuffle discard pile
		if (Deck.empty())
		{
			EmitEvent(EMatchEventType::DeckEmptyDrawSkipped, SideState.Side, -1, -1, 0,
				EArenaEffectId::None, true, "Deck empty, draw skipped");
			return;
		}

		const FCardInstance Top = Deck.front();
		Deck.erase(Deck.begin());
		SideState.Hand.push_back(Top);
		EmitEvent(EMatchEventType::CardDrawn, SideState.Side, -1,
			SideState.Side == ESide::Player ? Top.CardId : -1,
			static_cast<int32_t>(SideState.Hand.size()),
			EArenaEffectId::None, SideState.Side == ESide::Player, "Card drawn");
	}

	void FMatchEngine::ExecuteAITurnFromObservationOnly()
	{
		// Hard cap on AI loop iterations to prevent any accidental infinite loop
		constexpr int32_t kMaxAIStepsPerTurn = 12;
		for (int32_t Step = 0; Step < kMaxAIStepsPerTurn; ++Step)
		{
			const FAIObservationView Obs = BuildAIObservationView();
			const FAIDecisionAction Action = FFoolCardsAI::ChooseNextAction(Obs, AiRng, AIDifficulty);

			if (Action.Type == EAIActionType::EndTurn)
			{
				break;
			}
			if (Action.Type == EAIActionType::SwapCard)
			{
				const FActionResult SwapRes = SwapCardForSide(AIState, Action.CardId, false);
				if (!SwapRes.bSuccess)
				{
					break;
				}
			}
			else if (Action.Type == EAIActionType::StageCard)
			{
				const FActionResult StageRes = StageCardForSide(AIState, Action.CardId, Action.ArenaIndex, false);
				if (!StageRes.bSuccess)
				{
					break;
				}
			}
		}
	}

	void FMatchEngine::CommitAndRevealTurnPlays()
	{
		for (const FStagedPlacement& P : PlayerState.StagedPlays)
		{
			Arenas[static_cast<size_t>(P.ArenaIndex)].PlayerCommitted.push_back(P.Card);
		}
		PlayerState.StagedPlays.clear();
		if (PlayerState.bExtraPlayTriggeredThisTurn)
		{
			PlayerState.bExtraPlayConsumedInMatch = true;
			PlayerState.bExtraPlayTriggeredThisTurn = false;
			PlayerState.ExtraPlayTriggerArenaIndex = -1;
		}

		for (const FStagedPlacement& A : AIState.StagedPlays)
		{
			Arenas[static_cast<size_t>(A.ArenaIndex)].AICommitted.push_back(A.Card);
		}
		AIState.StagedPlays.clear();
		if (AIState.bExtraPlayTriggeredThisTurn)
		{
			AIState.bExtraPlayConsumedInMatch = true;
			AIState.bExtraPlayTriggeredThisTurn = false;
			AIState.ExtraPlayTriggerArenaIndex = -1;
		}
	}

	void FMatchEngine::RecomputeAllArenaScores()
	{
		for (FArenaState& Arena : Arenas)
		{
			// Single unified evaluation function for BOTH Player and AI (G0-03 / FR-010)
			Arena.PlayerScore = FHandEvaluator::EvaluateArenaScore(
				Arena.PublicCards, Arena.PlayerCommitted, Arena.EffectId, Arena.bEffectRevealed);
			Arena.AIScore = FHandEvaluator::EvaluateArenaScore(
				Arena.PublicCards, Arena.AICommitted, Arena.EffectId, Arena.bEffectRevealed);

			if (Arena.PlayerScore.TotalScore > Arena.AIScore.TotalScore)
			{
				Arena.Leader = EArenaWinner::Player;
			}
			else if (Arena.AIScore.TotalScore > Arena.PlayerScore.TotalScore)
			{
				Arena.Leader = EArenaWinner::AI;
			}
			else
			{
				Arena.Leader = EArenaWinner::Draw;
			}
		}
	}

	void FMatchEngine::SetPaused(bool bInPaused)
	{
		if (Phase == EMatchPhase::PlayerAction || Phase == EMatchPhase::TurnResolving)
		{
			bPaused = bInPaused;
		}
	}

	void FMatchEngine::SetTurnTimerEnabled(bool bEnabled)
	{
		bTurnTimerEnabled = bEnabled;
		if (bEnabled && TurnTimeRemainingSeconds <= 0.0f)
		{
			ResetTurnTimer();
		}
	}

	void FMatchEngine::ResetTurnTimer()
	{
		TurnTimeRemainingSeconds = kDefaultTurnTimerSeconds;
	}

	void FMatchEngine::TickTurnTimer(float DeltaSeconds)
	{
		if (!bTurnTimerEnabled || bPaused || Phase != EMatchPhase::PlayerAction || bTurnLocked || DeltaSeconds <= 0.0f)
		{
			return;
		}

		TurnTimeRemainingSeconds = std::max(0.0f, TurnTimeRemainingSeconds - DeltaSeconds);
		if (TurnTimeRemainingSeconds <= 0.0f)
		{
			EmitEvent(EMatchEventType::TurnTimerExpired, ESide::Player, -1, -1, TurnNumber,
				EArenaEffectId::None, true, "Turn timer expired; auto-submitting staged cards");
			SubmitPlayerTurn(/*bConfirmEmptyPass=*/true);
		}
	}

	FPlacementPreview FMatchEngine::SimulatePlacementPreview(int32_t CardId, int32_t ArenaIndex) const
	{
		FPlacementPreview Preview;
		Preview.CardId = CardId;
		Preview.ArenaIndex = ArenaIndex;

		if (bPaused)
		{
			Preview.Error = EActionError::MatchPaused;
			return Preview;
		}
		if (Phase != EMatchPhase::PlayerAction || bTurnLocked)
		{
			Preview.Error = EActionError::InvalidPhase;
			return Preview;
		}
		if (ArenaIndex < 0 || ArenaIndex >= kArenaCount)
		{
			Preview.Error = EActionError::InvalidArenaIndex;
			return Preview;
		}

		const int32_t Limit = GetTurnPlayLimitForSide(PlayerState);
		if (static_cast<int32_t>(PlayerState.StagedPlays.size()) >= Limit)
		{
			Preview.Error = EActionError::PlayLimitReached;
			return Preview;
		}

		const FArenaState& Arena = Arenas[static_cast<size_t>(ArenaIndex)];
		const int32_t CurrentArenaCards =
			static_cast<int32_t>(Arena.PlayerCommitted.size()) + CountStagedInArena(PlayerState, ArenaIndex);
		if (CurrentArenaCards >= kMaxCommittedPerArenaPerSide)
		{
			Preview.Error = EActionError::ArenaCapacityReached;
			return Preview;
		}

		auto HandIt = std::find_if(PlayerState.Hand.begin(), PlayerState.Hand.end(),
			[CardId](const FCardInstance& C) { return C.CardId == CardId; });
		if (HandIt == PlayerState.Hand.end())
		{
			Preview.Error = EActionError::CardNotInHand;
			return Preview;
		}

		// Pure const speculative evaluation using ONLY player-visible committed + staged cards & revealed effect!
		std::vector<FCardInstance> BeforeCards = Arena.PlayerCommitted;
		for (const FStagedPlacement& Staged : PlayerState.StagedPlays)
		{
			if (Staged.ArenaIndex == ArenaIndex)
			{
				BeforeCards.push_back(Staged.Card);
			}
		}

		std::vector<FCardInstance> AfterCards = BeforeCards;
		AfterCards.push_back(*HandIt);

		const EArenaEffectId VisibleEffect = Arena.bEffectRevealed ? Arena.EffectId : EArenaEffectId::None;
		Preview.BeforeScore = FHandEvaluator::EvaluateArenaScore(
			Arena.PublicCards, BeforeCards, VisibleEffect, Arena.bEffectRevealed);
		Preview.AfterScore = FHandEvaluator::EvaluateArenaScore(
			Arena.PublicCards, AfterCards, VisibleEffect, Arena.bEffectRevealed);
		Preview.ScoreDelta = Preview.AfterScore.TotalScore - Preview.BeforeScore.TotalScore;
		Preview.bLegal = true;
		Preview.Error = EActionError::None;
		return Preview;
	}

	FScoreBreakdown FMatchEngine::EvaluatePlayerArenaWithStaged(int32_t ArenaIndex) const
	{
		if (ArenaIndex < 0 || ArenaIndex >= kArenaCount)
		{
			return FScoreBreakdown{};
		}
		const FArenaState& Arena = Arenas[static_cast<size_t>(ArenaIndex)];
		std::vector<FCardInstance> Cards = Arena.PlayerCommitted;
		for (const FStagedPlacement& Staged : PlayerState.StagedPlays)
		{
			if (Staged.ArenaIndex == ArenaIndex)
			{
				Cards.push_back(Staged.Card);
			}
		}
		const EArenaEffectId VisibleEffect = Arena.bEffectRevealed ? Arena.EffectId : EArenaEffectId::None;
		return FHandEvaluator::EvaluateArenaScore(Arena.PublicCards, Cards, VisibleEffect, Arena.bEffectRevealed);
	}

	FDeckTrackerView FMatchEngine::BuildDeckTrackerView() const
	{
		FDeckTrackerView View;
		for (int32_t Id = 0; Id < kDeckSize; ++Id)
		{
			const FCardInstance Canon = MakeCanonicalCard(Id);
			View.Cards[static_cast<size_t>(Id)] = FDeckTrackerCardEntry{
				Id, Canon.Suit, Canon.Rank, ECardTrackerStatus::UnknownPool
			};
		}

		// S-02 / AT-11: Mark ONLY player-legally-visible cards; AI hidden hand stays UnknownPool (merged with Deck)
		for (const FCardInstance& C : PlayerState.Hand)
		{
			View.Cards[static_cast<size_t>(C.CardId)].Status = ECardTrackerStatus::PlayerHand;
		}
		for (const FStagedPlacement& S : PlayerState.StagedPlays)
		{
			View.Cards[static_cast<size_t>(S.CardId)].Status = ECardTrackerStatus::PlayerStaged;
		}
		for (const FArenaState& Arena : Arenas)
		{
			for (const FCardInstance& C : Arena.PublicCards)
			{
				View.Cards[static_cast<size_t>(C.CardId)].Status = ECardTrackerStatus::PublicCard;
			}
			for (const FCardInstance& C : Arena.PlayerCommitted)
			{
				View.Cards[static_cast<size_t>(C.CardId)].Status = ECardTrackerStatus::PlayerArena;
			}
			for (const FCardInstance& C : Arena.AICommitted)
			{
				View.Cards[static_cast<size_t>(C.CardId)].Status = ECardTrackerStatus::AIArena;
			}
		}
		for (const FCardInstance& C : DiscardPile)
		{
			View.Cards[static_cast<size_t>(C.CardId)].Status = ECardTrackerStatus::DiscardPile;
		}

		for (const FDeckTrackerCardEntry& Entry : View.Cards)
		{
			if (Entry.Status == ECardTrackerStatus::UnknownPool)
			{
				View.UnknownPoolCount++;
			}
			else
			{
				View.KnownVisibleCount++;
			}
		}
		return View;
	}

	FAIObservationView FMatchEngine::BuildAIObservationView() const
	{
		// G0-08 / AT-12: Strictly omit Player.Hand, Player.StagedPlays (unrevealed!), Deck order, and unrevealed effects!
		FAIObservationView Obs;
		Obs.TurnNumber = TurnNumber;
		Obs.TotalTurns = kTotalTurns;
		Obs.DeckRemainingCount = static_cast<int32_t>(Deck.size());
		// Important: Report player's pre-submission visible hand count (Hand + Staged) so AI doesn't even learn how many cards player staged this turn!
		Obs.OpponentHandCount = static_cast<int32_t>(PlayerState.Hand.size() + PlayerState.StagedPlays.size());
		Obs.AISwapsRemaining = AIState.SwapsRemaining;
		Obs.AICurrentTurnPlayLimit = GetTurnPlayLimitForSide(AIState);
		Obs.AIRemainingPlaysThisTurn = Obs.AICurrentTurnPlayLimit - static_cast<int32_t>(AIState.StagedPlays.size());
		Obs.bAIExtraPlayConsumedInMatch = AIState.bExtraPlayConsumedInMatch;
		Obs.bAIExtraPlayTriggeredThisTurn = AIState.bExtraPlayTriggeredThisTurn;
		Obs.AIHand = AIState.Hand;
		Obs.AIStagedPlays = AIState.StagedPlays;
		Obs.PublicDiscardPile = DiscardPile;

		for (int32_t i = 0; i < kArenaCount; ++i)
		{
			const FArenaState& Src = Arenas[static_cast<size_t>(i)];
			FPublicArenaView& Dst = Obs.Arenas[static_cast<size_t>(i)];
			Dst.ArenaIndex = Src.ArenaIndex;
			Dst.bEffectRevealed = Src.bEffectRevealed;
			Dst.RevealedEffectId = Src.bEffectRevealed ? Src.EffectId : EArenaEffectId::None;
			Dst.PublicCards = Src.PublicCards;
			Dst.PlayerCommitted = Src.PlayerCommitted; // ONLY already-revealed prior turns!
			Dst.AICommitted = Src.AICommitted;
			Dst.PlayerScore = Src.PlayerScore;
			Dst.AIScore = Src.AIScore;
			Dst.Leader = Src.Leader;
		}
		return Obs;
	}

	FPlayerVisibleView FMatchEngine::BuildPlayerVisibleView() const
	{
		FPlayerVisibleView View;
		View.MatchSeed = MatchSeed;
		View.AIDifficulty = AIDifficulty;
		View.TurnNumber = TurnNumber;
		View.TotalTurns = kTotalTurns;
		View.Phase = Phase;
		View.bPaused = bPaused;
		View.bTurnTimerEnabled = bTurnTimerEnabled;
		View.TurnTimeRemainingSeconds = TurnTimeRemainingSeconds;
		View.bLowTimeWarning = bTurnTimerEnabled && (TurnTimeRemainingSeconds <= kLowTimeWarningSeconds);
		View.DeckRemainingCount = static_cast<int32_t>(Deck.size());
		View.OpponentHandCount = static_cast<int32_t>(AIState.Hand.size());
		View.PlayerSwapsRemaining = PlayerState.SwapsRemaining;
		View.PlayerCurrentTurnPlayLimit = GetTurnPlayLimitForSide(PlayerState);
		View.PlayerRemainingPlays = View.PlayerCurrentTurnPlayLimit - static_cast<int32_t>(PlayerState.StagedPlays.size());
		View.bHasExtraPlayBonusActive = PlayerState.bExtraPlayTriggeredThisTurn;
		View.PlayerHand = PlayerState.Hand;
		View.PlayerStagedPlays = PlayerState.StagedPlays;
		View.PublicDiscardPile = DiscardPile;
		View.FinalResult = FinalResult;

		for (int32_t i = 0; i < kArenaCount; ++i)
		{
			const FArenaState& Src = Arenas[static_cast<size_t>(i)];
			FPublicArenaView& Dst = View.Arenas[static_cast<size_t>(i)];
			Dst.ArenaIndex = Src.ArenaIndex;
			Dst.bEffectRevealed = Src.bEffectRevealed;
			Dst.RevealedEffectId = Src.bEffectRevealed ? Src.EffectId : EArenaEffectId::None;
			Dst.PublicCards = Src.PublicCards;
			Dst.PlayerCommitted = Src.PlayerCommitted;
			Dst.AICommitted = Src.AICommitted;
			Dst.PlayerScore = Src.PlayerScore;
			Dst.AIScore = Src.AIScore;
			Dst.Leader = Src.Leader;
		}

		for (const FMatchEvent& Ev : EventLog)
		{
			if (Ev.bPubliclyVisible)
			{
				View.PublicLog.push_back(Ev);
			}
		}
		return View;
	}

	bool FMatchEngine::VerifyDeckConservation() const
	{
		uint64_t SeenMask = 0;
		int32_t TotalCount = 0;

		auto VisitCard = [&](const FCardInstance& Card) -> bool
		{
			if (Card.CardId < 0 || Card.CardId >= kDeckSize)
			{
				return false;
			}
			// Verify entity identity was never mutated (G0-06)
			const FCardInstance Canonical = MakeCanonicalCard(Card.CardId);
			if (!(Card == Canonical))
			{
				return false;
			}
			const uint64_t Bit = (1ULL << Card.CardId);
			if ((SeenMask & Bit) != 0)
			{
				return false; // Duplicate entity card!
			}
			SeenMask |= Bit;
			TotalCount++;
			return true;
		};

		for (const FCardInstance& C : Deck) { if (!VisitCard(C)) return false; }
		for (const FCardInstance& C : DiscardPile) { if (!VisitCard(C)) return false; }
		for (const FCardInstance& C : PlayerState.Hand) { if (!VisitCard(C)) return false; }
		for (const FStagedPlacement& S : PlayerState.StagedPlays) { if (!VisitCard(S.Card)) return false; }
		for (const FCardInstance& C : AIState.Hand) { if (!VisitCard(C)) return false; }
		for (const FStagedPlacement& S : AIState.StagedPlays) { if (!VisitCard(S.Card)) return false; }

		for (const FArenaState& Arena : Arenas)
		{
			for (const FCardInstance& C : Arena.PublicCards) { if (!VisitCard(C)) return false; }
			for (const FCardInstance& C : Arena.PlayerCommitted) { if (!VisitCard(C)) return false; }
			for (const FCardInstance& C : Arena.AICommitted) { if (!VisitCard(C)) return false; }
		}

		constexpr uint64_t All54Mask = (1ULL << kDeckSize) - 1ULL;
		return TotalCount == kDeckSize && SeenMask == All54Mask;
	}

	void FMatchEngine::EmitEvent(
		EMatchEventType Type,
		ESide Side,
		int32_t ArenaIndex,
		int32_t CardId,
		int32_t Value,
		EArenaEffectId EffectId,
		bool bPubliclyVisible,
		const std::string& Description)
	{
		EventLog.push_back(FMatchEvent{
			TurnNumber, Type, Side, ArenaIndex, CardId, Value, EffectId, bPubliclyVisible, Description
		});
	}

	bool FMatchEngine::DebugSwapCardsBetweenDeckAndPlayerHand(int32_t HandIdx, int32_t DeckIdx)
	{
		if (HandIdx < 0 || HandIdx >= static_cast<int32_t>(PlayerState.Hand.size()) ||
			DeckIdx < 0 || DeckIdx >= static_cast<int32_t>(Deck.size()))
		{
			return false;
		}
		std::swap(PlayerState.Hand[static_cast<size_t>(HandIdx)], Deck[static_cast<size_t>(DeckIdx)]);
		return true;
	}

	bool FMatchEngine::DebugSwapCardsBetweenDeckAndAIHand(int32_t HandIdx, int32_t DeckIdx)
	{
		if (HandIdx < 0 || HandIdx >= static_cast<int32_t>(AIState.Hand.size()) ||
			DeckIdx < 0 || DeckIdx >= static_cast<int32_t>(Deck.size()))
		{
			return false;
		}
		std::swap(AIState.Hand[static_cast<size_t>(HandIdx)], Deck[static_cast<size_t>(DeckIdx)]);
		return true;
	}

	void FMatchEngine::DebugShuffleRemainingDeck(uint64_t ExtraSeed)
	{
		FDeterministicRng TempRng(ExtraSeed);
		TempRng.Shuffle(Deck);
	}

	void FMatchEngine::DebugMoveDeckCardsToDiscard(int32_t Count)
	{
		for (int32_t i = 0; i < Count && !Deck.empty(); ++i)
		{
			DiscardPile.push_back(Deck.front());
			Deck.erase(Deck.begin());
		}
	}
}
