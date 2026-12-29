#pragma once

#include "FoolCardsCoreTypes.h"

namespace FoolCards::Core
{
	class FHandEvaluator
	{
	public:
		// Evaluates the best single applicable hand from Pool (PublicCards + CommittedCards)
		// Obeys G0-04 (5-card subset enumeration, short hands, Straight4/Flush4 boundaries, 4-level total order),
		// G0-05 (A=1, A-2-3-4-5 & 10-J-Q-K-A, J-Q-K-A under Straight4, no wrap-around),
		// and G0-06 (Jokers 0 base pts, non-duplicating wildcard substitution, zero entity mutation).
		static FHandEvaluation EvaluateBestHand(
			const std::vector<FCardInstance>& Pool,
			EArenaEffectId ArenaEffect,
			bool bEffectRevealed);

		// Single unified arena scoring function shared by Player, AI, and Read-Only Preview (G0-03 / FR-010).
		// Returns 0 across all fields if CommittedCards is empty.
		static FScoreBreakdown EvaluateArenaScore(
			const std::vector<FCardInstance>& PublicCards,
			const std::vector<FCardInstance>& CommittedCards,
			EArenaEffectId ArenaEffect,
			bool bEffectRevealed);

		// Strict 3-step match outcome evaluator (G0-02):
		// Step 1: Arena wins (covers 3:0, 2:1, 2:0, 1:0 with 2 ties)
		// Step 2: Total score across 3 arenas when arena wins are equal (1:1 or 0:0)
		// Step 3: Draw when both arena wins and total score are equal
		static FMatchResult EvaluateMatchOutcome(const std::array<FArenaState, kArenaCount>& Arenas);

		// Returns true if Candidate strictly beats Best under G0-04's 4-level total order.
		static bool IsBetterHandEvaluation(const FHandEvaluation& Candidate, const FHandEvaluation& Best);
	};
}
