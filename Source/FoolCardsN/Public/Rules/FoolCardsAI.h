#pragma once

#include "FoolCardsCoreTypes.h"

namespace FoolCards::Core
{
	enum class EAIActionType : uint8_t
	{
		EndTurn = 0,
		StageCard = 1,
		SwapCard = 2
	};

	struct FAIDecisionAction
	{
		EAIActionType Type = EAIActionType::EndTurn;
		int32_t CardId = -1;
		int32_t ArenaIndex = -1;
	};

	// Deterministic legal-observation AI supporting 3 M5 difficulty tiers (G0-08 / FR-014 / AT-12).
	// Architectural invariant: AI NEVER receives FMatchState — ONLY const FAIObservationView&.
	class FFoolCardsAI
	{
	public:
		static FAIDecisionAction ChooseNextAction(
			const FAIObservationView& Observation,
			FDeterministicRng& AiRng,
			EAIDifficulty Difficulty = EAIDifficulty::Standard);
	};
}
