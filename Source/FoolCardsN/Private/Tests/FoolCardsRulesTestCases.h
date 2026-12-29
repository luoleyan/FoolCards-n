#pragma once

#include "Rules/FoolCardsAI.h"
#include "Rules/FoolCardsCoreTypes.h"
#include "Rules/FoolCardsHandEvaluator.h"
#include "Rules/FoolCardsMatchEngine.h"

#include <functional>
#include <sstream>
#include <string>
#include <vector>

namespace FoolCards::Tests
{
	using namespace FoolCards::Core;

	struct FTestCaseResult
	{
		std::string TestId;
		bool bPassed = true;
		std::vector<std::string> Errors;
	};

	struct FTestContext
	{
		FTestCaseResult Result;

		void Check(bool bCond, const std::string& Msg)
		{
			if (!bCond)
			{
				Result.bPassed = false;
				Result.Errors.push_back(Msg);
			}
		}

		template <typename T>
		void CheckEq(const T& Actual, const T& Expected, const std::string& Label)
		{
			if (!(Actual == Expected))
			{
				std::ostringstream Oss;
				Oss << Label << " mismatch";
				Result.bPassed = false;
				Result.Errors.push_back(Oss.str());
			}
		}
	};

	inline FCardInstance Card(ESuit Suit, ERank Rank)
	{
		if (Suit == ESuit::Joker)
		{
			return MakeCanonicalCard(Rank == ERank::JokerBig ? 53 : 52);
		}
		return MakeCanonicalCard(GetStandardCardIndex(Suit, Rank));
	}

	inline FTestCaseResult Run_T01_DeckConservationAndInit()
	{
		FTestContext Ctx{{"T01_G0-07_AT-01_AT-06_DeckConservationAndInit"}};
		FMatchEngine Engine;
		Engine.StartNewMatch(20261229ULL);

		Ctx.Check(Engine.VerifyDeckConservation(), "Initial 54-card conservation failed");
		Ctx.CheckEq(Engine.GetTurnNumber(), 1, "Initial turn must be 1");
		Ctx.CheckEq(Engine.GetDeckRemainingCount(), 38, "54 - 6 public - 10 hands = 38 remaining");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetPlayerStateInternal().Hand.size()), 5, "Player initial hand = 5");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetAIStateInternal().Hand.size()), 5, "AI initial hand = 5");

		for (int32_t i = 0; i < kArenaCount; ++i)
		{
			Ctx.CheckEq(static_cast<int32_t>(Engine.GetArenasInternal()[static_cast<size_t>(i)].PublicCards.size()), 2, "2 public cards/arena");
		}
		// S-03: 3 distinct effects drawn without replacement, ExtraSwap never at Arena 0
		const auto& Arenas = Engine.GetArenasInternal();
		Ctx.Check(Arenas[0].EffectId != Arenas[1].EffectId &&
			Arenas[1].EffectId != Arenas[2].EffectId &&
			Arenas[0].EffectId != Arenas[2].EffectId, "3 arena effects must be distinct");
		Ctx.Check(Arenas[0].EffectId != EArenaEffectId::ExtraSwap, "EFF_EXTRA_SWAP must never land on Arena 0");
		Ctx.Check(Arenas[0].bEffectRevealed, "Turn 1 must reveal Arena 0 before first play");
		Ctx.Check(!Arenas[1].bEffectRevealed && !Arenas[2].bEffectRevealed, "Arena 1 & 2 hidden on Turn 1");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T02_TurnRevealAndDrawOrder()
	{
		FTestContext Ctx{{"T02_G0-01_G0-07_S-03_TurnRevealAndDrawOrder"}};
		FMatchEngine Engine;
		Engine.StartMatchWithFixedEffects(1001ULL, {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::ExtraSwap,
			EArenaEffectId::SuitSwords
		});

		// Turn 1: Arena 0 revealed, hand = 5
		Ctx.Check(Engine.GetArenasInternal()[0].bEffectRevealed, "Turn 1 Arena 0 revealed");
		Ctx.Check(!Engine.GetArenasInternal()[1].bEffectRevealed, "Turn 1 Arena 1 hidden");
		Ctx.Check(!Engine.GetArenasInternal()[2].bEffectRevealed, "Turn 1 Arena 2 hidden");

		// Play 2 cards on Turn 1 -> submit
		const int32_t C0 = Engine.GetPlayerStateInternal().Hand[0].CardId;
		const int32_t C1 = Engine.GetPlayerStateInternal().Hand[1].CardId;
		Ctx.Check(Engine.StagePlayerCard(C0, 0).bSuccess, "Stage card 0");
		Ctx.Check(Engine.StagePlayerCard(C1, 1).bSuccess, "Stage card 1");
		Ctx.Check(Engine.VerifyDeckConservation(), "Conservation after staging");
		Ctx.Check(Engine.SubmitPlayerTurn().bSuccess, "Submit Turn 1");

		// Turn 2: Arena 1 revealed BEFORE drawing 2 cards; EFF_EXTRA_SWAP granted +2 (5 -> 7)
		Ctx.CheckEq(Engine.GetTurnNumber(), 2, "Advanced to Turn 2");
		Ctx.Check(Engine.GetArenasInternal()[1].bEffectRevealed, "Turn 2 Arena 1 revealed");
		Ctx.Check(!Engine.GetArenasInternal()[2].bEffectRevealed, "Turn 2 Arena 2 still hidden");
		Ctx.CheckEq(Engine.GetPlayerStateInternal().SwapsRemaining, 7, "EFF_EXTRA_SWAP 5+2=7 on Turn 2 reveal");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetPlayerStateInternal().Hand.size()), 5, "3 + 2 drawn = 5 hand");

		// Verify event order on Turn 2: ArenaEffectRevealed(Arena 1) precedes CardDrawn(Turn 2)
		int32_t RevealIdx = -1;
		int32_t FirstT2DrawIdx = -1;
		const auto& Events = Engine.GetAllEventsInternal();
		for (int32_t i = 0; i < static_cast<int32_t>(Events.size()); ++i)
		{
			if (Events[static_cast<size_t>(i)].TurnNumber == 2 &&
				Events[static_cast<size_t>(i)].Type == EMatchEventType::ArenaEffectRevealed &&
				Events[static_cast<size_t>(i)].ArenaIndex == 1 && RevealIdx < 0)
			{
				RevealIdx = i;
			}
			if (Events[static_cast<size_t>(i)].TurnNumber == 2 &&
				Events[static_cast<size_t>(i)].Type == EMatchEventType::CardDrawn && FirstT2DrawIdx < 0)
			{
				FirstT2DrawIdx = i;
			}
		}
		Ctx.Check(RevealIdx >= 0 && FirstT2DrawIdx > RevealIdx, "Turn 2 Arena 1 reveal must happen BEFORE Turn 2 draw");

		// Finish Turns 2, 3, 4
		Ctx.Check(Engine.SubmitPlayerTurn(true).bSuccess, "Submit Turn 2 empty pass");
		Ctx.CheckEq(Engine.GetTurnNumber(), 3, "Advanced to Turn 3");
		Ctx.Check(Engine.GetArenasInternal()[2].bEffectRevealed, "Turn 3 Arena 2 revealed");

		Ctx.Check(Engine.SubmitPlayerTurn(true).bSuccess, "Submit Turn 3 empty pass");
		Ctx.CheckEq(Engine.GetTurnNumber(), 4, "Advanced to Turn 4");

		Ctx.Check(Engine.SubmitPlayerTurn(true).bSuccess, "Submit Turn 4 final");
		Ctx.CheckEq(Engine.GetPhase(), EMatchPhase::MatchEnded, "Match ended after Turn 4");
		Ctx.Check(Engine.VerifyDeckConservation(), "Conservation holds at match end");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T03_MatchOutcomeFullMatrix()
	{
		FTestContext Ctx{{"T03_G0-02_AT-08_MatchOutcomeFullMatrix"}};

		auto EvalCase = [](std::array<int32_t, 3> P, std::array<int32_t, 3> A) -> FMatchResult
		{
			std::array<FArenaState, kArenaCount> Arenas;
			for (int32_t i = 0; i < 3; ++i)
			{
				Arenas[static_cast<size_t>(i)].ArenaIndex = i;
				Arenas[static_cast<size_t>(i)].PlayerScore.TotalScore = P[static_cast<size_t>(i)];
				Arenas[static_cast<size_t>(i)].AIScore.TotalScore = A[static_cast<size_t>(i)];
			}
			return FHandEvaluator::EvaluateMatchOutcome(Arenas);
		};

		// 3:0
		Ctx.CheckEq(EvalCase({50, 50, 50}, {10, 10, 10}).Outcome, EMatchOutcome::PlayerWin, "3:0 PlayerWin");
		// 2:1 (even if AI total score is higher!)
		Ctx.CheckEq(EvalCase({50, 50, 10}, {40, 40, 200}).Outcome, EMatchOutcome::PlayerWin, "2:1 PlayerWin despite lower total");
		// 2:0 with 1 tie
		Ctx.CheckEq(EvalCase({50, 50, 30}, {40, 40, 30}).Outcome, EMatchOutcome::PlayerWin, "2:0 (1 tie) PlayerWin");
		// 1:0 with 2 ties (Explicit G0-02 requirement!)
		const FMatchResult OneZero = EvalCase({45, 30, 30}, {40, 30, 30});
		Ctx.CheckEq(OneZero.PlayerArenaWins, 1, "1:0 PlayerArenaWins");
		Ctx.CheckEq(OneZero.AIArenaWins, 0, "1:0 AIArenaWins");
		Ctx.CheckEq(OneZero.TiedArenas, 2, "1:0 TiedArenas");
		Ctx.CheckEq(OneZero.Outcome, EMatchOutcome::PlayerWin, "1:0 with 2 ties -> PlayerWin");
		// Symmetric 0:1 with 2 ties -> AIWin
		Ctx.CheckEq(EvalCase({40, 30, 30}, {45, 30, 30}).Outcome, EMatchOutcome::AIWin, "0:1 with 2 ties -> AIWin");
		// 1:1 with 1 tie -> Total score tiebreak (Player higher)
		Ctx.CheckEq(EvalCase({100, 20, 30}, {50, 40, 30}).Outcome, EMatchOutcome::PlayerWin, "1:1 total score PlayerWin");
		// 1:1 with 1 tie -> Total score tiebreak (AI higher)
		Ctx.CheckEq(EvalCase({60, 20, 30}, {50, 40, 30}).Outcome, EMatchOutcome::AIWin, "1:1 total score AIWin");
		// 1:1 with 1 tie -> Total score equal -> Draw
		Ctx.CheckEq(EvalCase({60, 30, 30}, {50, 40, 30}).Outcome, EMatchOutcome::Draw, "1:1 equal total -> Draw");
		// 0:0 (3 ties) -> Draw
		Ctx.CheckEq(EvalCase({30, 40, 50}, {30, 40, 50}).Outcome, EMatchOutcome::Draw, "0:0 three ties -> Draw");
		// 0:3, 1:2, 0:2 -> AIWin
		Ctx.CheckEq(EvalCase({10, 10, 10}, {20, 20, 20}).Outcome, EMatchOutcome::AIWin, "0:3 AIWin");
		Ctx.CheckEq(EvalCase({200, 10, 10}, {10, 20, 20}).Outcome, EMatchOutcome::AIWin, "1:2 AIWin");
		Ctx.CheckEq(EvalCase({30, 10, 10}, {30, 20, 20}).Outcome, EMatchOutcome::AIWin, "0:2 AIWin");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T04_ScoringFormulaAndZeroCommit()
	{
		FTestContext Ctx{{"T04_G0-03_AT-07_ScoringFormulaAndZeroCommit"}};
		const std::vector<FCardInstance> PublicPair = {
			Card(ESuit::Swords, ERank::King),
			Card(ESuit::Cups, ERank::King)
		};

		// Zero committed cards -> MUST be 0 (no free-riding public pair or arena effect!)
		const FScoreBreakdown ZeroCommit = FHandEvaluator::EvaluateArenaScore(
			PublicPair, {}, EArenaEffectId::CourtBonus, true);
		Ctx.Check(!ZeroCommit.bActivated, "0 commit must not activate");
		Ctx.CheckEq(ZeroCommit.TotalScore, 0, "0 commit total score = 0");
		Ctx.CheckEq(ZeroCommit.BaseCardPoints, 0, "0 commit base points = 0");
		Ctx.CheckEq(ZeroCommit.HandBonus, 0, "0 commit hand bonus = 0");
		Ctx.CheckEq(ZeroCommit.EffectBonus, 0, "0 commit effect bonus = 0");

		// 5-card Same-Suit Straight (5-6-7-8-9 Swords): MUST NOT stack Straight(60) + Flush(60) + SameSuitStraight(120)
		const std::vector<FCardInstance> Pub = {
			Card(ESuit::Swords, ERank::Five),
			Card(ESuit::Swords, ERank::Six)
		};
		const std::vector<FCardInstance> Com = {
			Card(ESuit::Swords, ERank::Seven),
			Card(ESuit::Swords, ERank::Eight),
			Card(ESuit::Swords, ERank::Nine)
		};
		const FScoreBreakdown SF = FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::None, true);
		Ctx.CheckEq(SF.BaseCardPoints, 5 + 6 + 7 + 8 + 9, "Base points = 35");
		Ctx.CheckEq(SF.BestHandRank, EHandRank::SameSuitStraight, "SameSuitStraight");
		Ctx.CheckEq(SF.HandBonus, 120, "Single highest hand bonus = 120 (no double stacking!)");
		Ctx.CheckEq(SF.EffectBonus, 0, "No effect bonus");
		Ctx.CheckEq(SF.TotalScore, 155, "Total = 35 + 120 + 0 = 155");
		Ctx.CheckEq(SF.BaseCardPoints + SF.HandBonus + SF.EffectBonus, SF.TotalScore, "Breakdown sum invariant");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T05_AllTenHandRanksAndShortHands()
	{
		FTestContext Ctx{{"T05_G0-04_AT-05_AllTenHandRanksAndShortHands"}};

		auto EvalRank = [](const std::vector<FCardInstance>& Pool) -> EHandRank
		{
			return FHandEvaluator::EvaluateBestHand(Pool, EArenaEffectId::None, true).HandRank;
		};

		// 10. PerfectSameSuitStraight (150)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Swords, ERank::Ten), Card(ESuit::Swords, ERank::Jack),
			Card(ESuit::Swords, ERank::Queen), Card(ESuit::Swords, ERank::King),
			Card(ESuit::Swords, ERank::Ace)
		}), EHandRank::PerfectSameSuitStraight, "PerfectSameSuitStraight");

		// 9. PerfectStraight (135)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Swords, ERank::Ten), Card(ESuit::Cups, ERank::Jack),
			Card(ESuit::Wands, ERank::Queen), Card(ESuit::Stars, ERank::King),
			Card(ESuit::Swords, ERank::Ace)
		}), EHandRank::PerfectStraight, "PerfectStraight");

		// 8. SameSuitStraight (120)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Cups, ERank::Two), Card(ESuit::Cups, ERank::Three),
			Card(ESuit::Cups, ERank::Four), Card(ESuit::Cups, ERank::Five),
			Card(ESuit::Cups, ERank::Six)
		}), EHandRank::SameSuitStraight, "SameSuitStraight");

		// 7. FourOfAKind (80, short hand 4 cards)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Swords, ERank::Nine), Card(ESuit::Cups, ERank::Nine),
			Card(ESuit::Wands, ERank::Nine), Card(ESuit::Stars, ERank::Nine)
		}), EHandRank::FourOfAKind, "FourOfAKind (4 cards)");

		// 6. Flush (60)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Wands, ERank::Ace), Card(ESuit::Wands, ERank::Four),
			Card(ESuit::Wands, ERank::Seven), Card(ESuit::Wands, ERank::Ten),
			Card(ESuit::Wands, ERank::King)
		}), EHandRank::Flush, "Flush");

		// 5. Straight (60)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Swords, ERank::Four), Card(ESuit::Cups, ERank::Five),
			Card(ESuit::Wands, ERank::Six), Card(ESuit::Stars, ERank::Seven),
			Card(ESuit::Swords, ERank::Eight)
		}), EHandRank::Straight, "Straight");

		// 4. FullHouse (55)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Swords, ERank::Queen), Card(ESuit::Cups, ERank::Queen),
			Card(ESuit::Wands, ERank::Queen), Card(ESuit::Swords, ERank::Three),
			Card(ESuit::Stars, ERank::Three)
		}), EHandRank::FullHouse, "FullHouse");

		// 3. ThreeOfAKind (30, short hand 3 cards)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Swords, ERank::Seven), Card(ESuit::Cups, ERank::Seven),
			Card(ESuit::Wands, ERank::Seven)
		}), EHandRank::ThreeOfAKind, "ThreeOfAKind (3 cards)");

		// 2. TwoPair (30, short hand 4 cards)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Swords, ERank::Jack), Card(ESuit::Cups, ERank::Jack),
			Card(ESuit::Wands, ERank::Four), Card(ESuit::Stars, ERank::Four)
		}), EHandRank::TwoPair, "TwoPair (4 cards)");

		// 1. OnePair (15, short hand 2 cards)
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Swords, ERank::Ace), Card(ESuit::Stars, ERank::Ace)
		}), EHandRank::OnePair, "OnePair (2 cards)");

		// 0. None
		Ctx.CheckEq(EvalRank({
			Card(ESuit::Swords, ERank::Ace), Card(ESuit::Cups, ERank::Four),
			Card(ESuit::Wands, ERank::Eight)
		}), EHandRank::None, "None");

		return Ctx.Result;
	}

	inline FTestCaseResult Run_T06_AceStraightAndNoWrapAround()
	{
		FTestContext Ctx{{"T06_G0-05_AT-05_AceStraightAndNoWrapAround"}};

		// A=1, J=11, Q=12, K=13
		Ctx.CheckEq(GetBasePoints(ERank::Ace), 1, "Ace base points = 1");
		Ctx.CheckEq(GetBasePoints(ERank::Jack), 11, "Jack base points = 11");
		Ctx.CheckEq(GetBasePoints(ERank::Queen), 12, "Queen base points = 12");
		Ctx.CheckEq(GetBasePoints(ERank::King), 13, "King base points = 13");

		// Low Ace straight A-2-3-4-5
		const auto LowS = FHandEvaluator::EvaluateBestHand({
			Card(ESuit::Swords, ERank::Ace), Card(ESuit::Cups, ERank::Two),
			Card(ESuit::Wands, ERank::Three), Card(ESuit::Stars, ERank::Four),
			Card(ESuit::Swords, ERank::Five)
		}, EArenaEffectId::None, true);
		Ctx.CheckEq(LowS.HandRank, EHandRank::Straight, "A-2-3-4-5 is Straight");

		// Wrap-around Q-K-A-2-3 MUST be rejected
		const auto Wrap1 = FHandEvaluator::EvaluateBestHand({
			Card(ESuit::Swords, ERank::Queen), Card(ESuit::Cups, ERank::King),
			Card(ESuit::Wands, ERank::Ace), Card(ESuit::Stars, ERank::Two),
			Card(ESuit::Swords, ERank::Three)
		}, EArenaEffectId::None, true);
		Ctx.CheckEq(Wrap1.HandRank, EHandRank::None, "Q-K-A-2-3 wrap-around rejected");

		// Wrap-around K-A-2-3-4 MUST be rejected
		const auto Wrap2 = FHandEvaluator::EvaluateBestHand({
			Card(ESuit::Swords, ERank::King), Card(ESuit::Cups, ERank::Ace),
			Card(ESuit::Wands, ERank::Two), Card(ESuit::Stars, ERank::Three),
			Card(ESuit::Swords, ERank::Four)
		}, EArenaEffectId::None, true);
		Ctx.CheckEq(Wrap2.HandRank, EHandRank::None, "K-A-2-3-4 wrap-around rejected");

		// 4-card high straight J-Q-K-A under EFF_STRAIGHT_4 -> Straight (60), NOT PerfectStraight (135)!
		const auto High4 = FHandEvaluator::EvaluateBestHand({
			Card(ESuit::Swords, ERank::Jack), Card(ESuit::Cups, ERank::Queen),
			Card(ESuit::Wands, ERank::King), Card(ESuit::Stars, ERank::Ace)
		}, EArenaEffectId::Straight4, true);
		Ctx.CheckEq(High4.HandRank, EHandRank::Straight, "J-Q-K-A under Straight4 is Straight, NOT PerfectStraight");
		Ctx.CheckEq(High4.HandBaseBonus, 60, "J-Q-K-A under Straight4 bonus = 60");

		// Same-suit J-Q-K-A under EFF_STRAIGHT_4 -> SameSuitStraight (120), NOT PerfectSameSuitStraight (150)!
		const auto High4SF = FHandEvaluator::EvaluateBestHand({
			Card(ESuit::Swords, ERank::Jack), Card(ESuit::Swords, ERank::Queen),
			Card(ESuit::Swords, ERank::King), Card(ESuit::Swords, ERank::Ace)
		}, EArenaEffectId::Straight4, true);
		Ctx.CheckEq(High4SF.HandRank, EHandRank::SameSuitStraight, "Same-suit J-Q-K-A under Straight4 is SameSuitStraight, NOT Perfect");
		Ctx.CheckEq(High4SF.HandBaseBonus, 120, "Same-suit J-Q-K-A bonus = 120");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T07_SixCardSubsetAndDeterministicTieBreak()
	{
		FTestContext Ctx{{"T07_G0-04_AT-05_SixCardSubsetAndDeterministicTieBreak"}};

		// 6 cards containing BOTH a Flush (60) and a Straight (60) -> Level 2 tier picks Flush over Straight!
		// Pool: Swords 2, 4, 6, 8, 10 (Flush) + Cups 3, 5 -> let's construct 6 cards:
		// Swords 3, 4, 5, 7, 9 (Flush 60) + Cups 6 (makes 3-4-5-6-7 Straight 60!)
		const std::vector<FCardInstance> Pub = {
			Card(ESuit::Swords, ERank::Three), Card(ESuit::Swords, ERank::Four)
		};
		const std::vector<FCardInstance> Com = {
			Card(ESuit::Swords, ERank::Five), Card(ESuit::Swords, ERank::Seven),
			Card(ESuit::Swords, ERank::Nine), Card(ESuit::Cups, ERank::Six)
		};
		const FScoreBreakdown Score = FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::None, true);
		Ctx.CheckEq(Score.BestHandRank, EHandRank::Flush, "Flush (tier 6) beats Straight (tier 5) on 60==60 tie");
		// Base points cover ALL 6 entity cards in arena (G0-03)!
		Ctx.CheckEq(Score.BaseCardPoints, 3 + 4 + 5 + 7 + 9 + 6, "Base points include all 6 cards = 34");
		Ctx.CheckEq(Score.TotalScore, 34 + 60, "Total = 94");

		// Order-independence test: reverse input order must yield identical evaluation
		std::vector<FCardInstance> ReversedPool = {
			Com[3], Com[2], Com[1], Com[0], Pub[1], Pub[0]
		};
		const FHandEvaluation EvalForward = FHandEvaluator::EvaluateBestHand(
			{Pub[0], Pub[1], Com[0], Com[1], Com[2], Com[3]}, EArenaEffectId::None, true);
		const FHandEvaluation EvalReverse = FHandEvaluator::EvaluateBestHand(
			ReversedPool, EArenaEffectId::None, true);
		Ctx.CheckEq(EvalForward.HandRank, EvalReverse.HandRank, "Order-independent HandRank");
		Ctx.Check(EvalForward.ContributingCardIds == EvalReverse.ContributingCardIds, "Order-independent contributing IDs");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T08_WildcardSemanticsAndNoEntityDuplication()
	{
		FTestContext Ctx{{"T08_G0-06_AT-05_AT-07_WildcardSemanticsAndNoEntityDuplication"}};

		const FCardInstance SmallJ = Card(ESuit::Joker, ERank::JokerSmall);
		const FCardInstance BigJ = Card(ESuit::Joker, ERank::JokerBig);
		Ctx.CheckEq(GetBasePoints(SmallJ.Rank), 0, "Small Joker base points = 0");
		Ctx.CheckEq(GetBasePoints(BigJ.Rank), 0, "Big Joker base points = 0");

		// 1. Single Joker completes Royal Flush, never mutating Joker entity
		const std::vector<FCardInstance> RoyalPub = {
			Card(ESuit::Swords, ERank::Ten), Card(ESuit::Swords, ERank::Jack)
		};
		const std::vector<FCardInstance> RoyalCom = {
			Card(ESuit::Swords, ERank::Queen), Card(ESuit::Swords, ERank::Ace), BigJ
		};
		const FScoreBreakdown RoyalScore = FHandEvaluator::EvaluateArenaScore(
			RoyalPub, RoyalCom, EArenaEffectId::SuitSwords, true);
		Ctx.CheckEq(RoyalScore.BestHandRank, EHandRank::PerfectSameSuitStraight, "Joker completes Royal Flush");
		Ctx.CheckEq(RoyalScore.HandBonus, 150, "Royal Flush = 150");
		Ctx.CheckEq(RoyalScore.BaseCardPoints, 10 + 11 + 12 + 1 + 0, "Joker contributes 0 base points -> 34");
		// G0-06: EFF_SUIT_SWORDS only counts 4 REAL Swords cards (NOT the Joker substituting as Swords K!)
		Ctx.CheckEq(RoyalScore.EffectBonus, 4 * 15, "Joker does NOT trigger EFF_SUIT_SWORDS -> 60");
		Ctx.CheckEq(RoyalScore.HandEvaluation.WildcardAssignments.size(), static_cast<size_t>(1), "1 wildcard assignment");
		Ctx.CheckEq(RoyalScore.HandEvaluation.WildcardAssignments[0].AssignedSuit, ESuit::Swords, "Assigned Swords");
		Ctx.CheckEq(RoyalScore.HandEvaluation.WildcardAssignments[0].AssignedRank, ERank::King, "Assigned King");
		// Verify original Joker instance was not mutated
		Ctx.Check(RoyalCom[2] == MakeCanonicalCard(53), "Original Big Joker CardInstance immutable");

		// 2. Double Joker completes Royal Flush with TWO distinct targets (10 & A of Swords)
		const auto DoubleJ = FHandEvaluator::EvaluateBestHand({
			Card(ESuit::Swords, ERank::Jack), Card(ESuit::Swords, ERank::Queen),
			Card(ESuit::Swords, ERank::King), SmallJ, BigJ
		}, EArenaEffectId::None, true);
		Ctx.CheckEq(DoubleJ.HandRank, EHandRank::PerfectSameSuitStraight, "Double Joker completes Royal Flush");
		Ctx.CheckEq(DoubleJ.WildcardAssignments.size(), static_cast<size_t>(2), "2 wildcard assignments");
		Ctx.Check(!(DoubleJ.WildcardAssignments[0].AssignedSuit == DoubleJ.WildcardAssignments[1].AssignedSuit &&
			DoubleJ.WildcardAssignments[0].AssignedRank == DoubleJ.WildcardAssignments[1].AssignedRank),
			"Two jokers must never assign identical (suit, rank)");

		// 3. 4 Kings + Big Joker -> MUST NOT duplicate any King or create Five-of-a-Kind!
		const auto FourKPlusJ = FHandEvaluator::EvaluateBestHand({
			Card(ESuit::Swords, ERank::King), Card(ESuit::Cups, ERank::King),
			Card(ESuit::Wands, ERank::King), Card(ESuit::Stars, ERank::King),
			BigJ
		}, EArenaEffectId::CourtBonus, true);
		Ctx.CheckEq(FourKPlusJ.HandRank, EHandRank::FourOfAKind, "4 Kings + Joker remains FourOfAKind (no Five-of-a-Kind)");
		Ctx.Check(FourKPlusJ.WildcardAssignments[0].AssignedRank != ERank::King,
			"Joker cannot duplicate any existing King when all 4 suits are occupied");

		// 4. Swords K + Big Joker -> Pair of Kings, Joker picks Cups K (NOT Swords K!)
		const auto PairWithJ = FHandEvaluator::EvaluateBestHand({
			Card(ESuit::Swords, ERank::King), BigJ
		}, EArenaEffectId::None, true);
		Ctx.CheckEq(PairWithJ.HandRank, EHandRank::OnePair, "Swords K + Joker = OnePair");
		Ctx.CheckEq(PairWithJ.WildcardAssignments[0].AssignedRank, ERank::King, "Assigned King");
		Ctx.CheckEq(PairWithJ.WildcardAssignments[0].AssignedSuit, ESuit::Cups,
			"Must pick Cups K (highest unused suit), NEVER duplicate Swords K");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T09_Straight4AndFlush4StrictBoundaries()
	{
		FTestContext Ctx{{"T09_G0-04_S-03_AT-18_Straight4AndFlush4StrictBoundaries"}};

		// 4-card same-suit straight 5-6-7-8
		const std::vector<FCardInstance> FourSameSuitStraight = {
			Card(ESuit::Cups, ERank::Five), Card(ESuit::Cups, ERank::Six),
			Card(ESuit::Cups, ERank::Seven), Card(ESuit::Cups, ERank::Eight)
		};

		// Unrevealed Straight4 -> must be None!
		Ctx.CheckEq(FHandEvaluator::EvaluateBestHand(FourSameSuitStraight, EArenaEffectId::Straight4, false).HandRank,
			EHandRank::None, "Unrevealed Straight4 has zero effect");

		// Revealed Straight4 -> SameSuitStraight (120)
		Ctx.CheckEq(FHandEvaluator::EvaluateBestHand(FourSameSuitStraight, EArenaEffectId::Straight4, true).HandRank,
			EHandRank::SameSuitStraight, "Revealed Straight4 turns 4-card same-suit straight into SameSuitStraight");

		// Revealed Flush4 -> ONLY Flush (60), MUST NOT trigger SameSuitStraight (120)!
		Ctx.CheckEq(FHandEvaluator::EvaluateBestHand(FourSameSuitStraight, EArenaEffectId::Flush4, true).HandRank,
			EHandRank::Flush, "Flush4 grants Flush ONLY, never SameSuitStraight");

		// Revealed Straight4 does NOT turn 4 non-straight same-suit cards into Flush
		const std::vector<FCardInstance> FourSameSuitNonStraight = {
			Card(ESuit::Cups, ERank::Two), Card(ESuit::Cups, ERank::Five),
			Card(ESuit::Cups, ERank::Nine), Card(ESuit::Cups, ERank::King)
		};
		Ctx.CheckEq(FHandEvaluator::EvaluateBestHand(FourSameSuitNonStraight, EArenaEffectId::Straight4, true).HandRank,
			EHandRank::None, "Straight4 does not grant 4-card Flush");
		Ctx.CheckEq(FHandEvaluator::EvaluateBestHand(FourSameSuitNonStraight, EArenaEffectId::Flush4, true).HandRank,
			EHandRank::Flush, "Flush4 grants 4-card Flush");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T10_ScoringEffectsAndPairFamilyBonus()
	{
		FTestContext Ctx{{"T10_S-03_AT-18_ScoringEffectsAndPairFamilyBonus"}};

		// EFF_COURT_BONUS (+15 per J/Q/K entity)
		const FScoreBreakdown Court = FHandEvaluator::EvaluateArenaScore(
			{Card(ESuit::Swords, ERank::Jack), Card(ESuit::Cups, ERank::Two)},
			{Card(ESuit::Wands, ERank::King)},
			EArenaEffectId::CourtBonus, true);
		Ctx.CheckEq(Court.EffectBonus, 30, "2 J/Q/K cards = +30");

		// EFF_SUIT_CUPS (+15 per Cups entity)
		const FScoreBreakdown Cups = FHandEvaluator::EvaluateArenaScore(
			{Card(ESuit::Cups, ERank::Three), Card(ESuit::Stars, ERank::Four)},
			{Card(ESuit::Cups, ERank::Nine)},
			EArenaEffectId::SuitCups, true);
		Ctx.CheckEq(Cups.EffectBonus, 30, "2 Cups cards = +30");

		// EFF_PAIR_FAMILY_BONUS: +20 on TwoPair (once, not per pair!), +0 on FullHouse
		const FScoreBreakdown TwoPairRes = FHandEvaluator::EvaluateArenaScore(
			{Card(ESuit::Swords, ERank::Five), Card(ESuit::Cups, ERank::Five)},
			{Card(ESuit::Wands, ERank::Eight), Card(ESuit::Stars, ERank::Eight)},
			EArenaEffectId::PairFamilyBonus, true);
		Ctx.CheckEq(TwoPairRes.BestHandRank, EHandRank::TwoPair, "TwoPair");
		Ctx.CheckEq(TwoPairRes.EffectBonus, 20, "EFF_PAIR_FAMILY_BONUS = +20 once for TwoPair");

		const FScoreBreakdown FullHouseRes = FHandEvaluator::EvaluateArenaScore(
			{Card(ESuit::Swords, ERank::Five), Card(ESuit::Cups, ERank::Five)},
			{Card(ESuit::Wands, ERank::Five), Card(ESuit::Stars, ERank::Eight), Card(ESuit::Swords, ERank::Eight)},
			EArenaEffectId::PairFamilyBonus, true);
		Ctx.CheckEq(FullHouseRes.BestHandRank, EHandRank::FullHouse, "FullHouse");
		Ctx.CheckEq(FullHouseRes.EffectBonus, 0, "EFF_PAIR_FAMILY_BONUS = 0 for FullHouse");

		// EFF_EXTRA_SWAP forced into Arena 0 is automatically relocated to Arena 1 and caps at 7
		FMatchEngine Engine;
		Engine.StartMatchWithFixedEffects(777ULL, {
			EArenaEffectId::ExtraSwap,
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitCups
		});
		Ctx.CheckEq(Engine.GetArenasInternal()[0].EffectId, EArenaEffectId::CourtBonus, "ExtraSwap relocated off Arena 0");
		Ctx.CheckEq(Engine.GetArenasInternal()[1].EffectId, EArenaEffectId::ExtraSwap, "ExtraSwap moved to Arena 1");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T11_ExtraPlayGrantUndoReclaimAndPreReveal()
	{
		FTestContext Ctx{{"T11_S-03_AT-03_AT-18_ExtraPlayGrantUndoReclaimAndPreReveal"}};

		// Case 1: EFF_EXTRA_PLAY at Arena 0 (revealed Turn 1)
		FMatchEngine Engine;
		Engine.StartMatchWithFixedEffects(42ULL, {
			EArenaEffectId::ExtraPlay,
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitSwords
		});

		const auto Hand = Engine.GetPlayerStateInternal().Hand;
		// Stage card 0 in Arena 0 -> triggers +1 play (limit 2 -> 3)
		Ctx.Check(Engine.StagePlayerCard(Hand[0].CardId, 0).bSuccess, "Stage card 0 in ExtraPlay arena");
		Ctx.CheckEq(Engine.BuildPlayerVisibleView().PlayerCurrentTurnPlayLimit, 3, "Play limit raised to 3");
		Ctx.Check(Engine.StagePlayerCard(Hand[1].CardId, 1).bSuccess, "Stage card 1 in Arena 1");
		Ctx.Check(Engine.StagePlayerCard(Hand[2].CardId, 2).bSuccess, "Stage card 2 in Arena 2 (3rd play)");
		// 4th card blocked
		Ctx.CheckEq(Engine.StagePlayerCard(Hand[3].CardId, 1).Error, EActionError::PlayLimitReached, "4th play blocked");

		// Undo card 0 from Arena 0 -> reclaims +1 bonus (limit 3 -> 2), staged count = 2 (no deadlock!)
		Ctx.Check(Engine.UndoStagedCard(Hand[0].CardId).bSuccess, "Undo trigger card 0");
		Ctx.CheckEq(Engine.BuildPlayerVisibleView().PlayerCurrentTurnPlayLimit, 2, "Play limit reclaimed to 2");
		Ctx.CheckEq(Engine.StagePlayerCard(Hand[3].CardId, 1).Error, EActionError::PlayLimitReached, "3rd play now blocked");
		Ctx.CheckEq(Engine.StagePlayerCard(Hand[0].CardId, 0).Error, EActionError::PlayLimitReached,
			"Cannot stage 3rd card while 2 cards already staged and limit reclaimed to 2");
		// Undo card 2 -> re-stage card 0 into Arena 0 -> triggers +1 again -> stage card 2 -> submit locks & consumes!
		Ctx.Check(Engine.UndoStagedCard(Hand[2].CardId).bSuccess, "Undo card 2");
		Ctx.Check(Engine.StagePlayerCard(Hand[0].CardId, 0).bSuccess, "Re-stage card 0 in Arena 0 -> triggers +1");
		Ctx.CheckEq(Engine.BuildPlayerVisibleView().PlayerCurrentTurnPlayLimit, 3, "Limit = 3 again");
		Ctx.Check(Engine.StagePlayerCard(Hand[2].CardId, 2).bSuccess, "Stage card 2 as 3rd play");
		Ctx.Check(Engine.SubmitPlayerTurn().bSuccess, "Submit Turn 1 consuming ExtraPlay");

		// Turn 2: ExtraPlay already consumed -> staging in Arena 0 must keep limit == 2
		const auto H2T2 = Engine.GetPlayerStateInternal().Hand;
		Ctx.Check(Engine.StagePlayerCard(H2T2[0].CardId, 0).bSuccess, "Turn 2 stage in Arena 0");
		Ctx.CheckEq(Engine.BuildPlayerVisibleView().PlayerCurrentTurnPlayLimit, 2, "ExtraPlay consumed once/match");

		// Case 2: EFF_EXTRA_PLAY at Arena 1 (unrevealed Turn 1 -> does NOT trigger Turn 1; triggers Turn 2 post-reveal)
		FMatchEngine E3;
		E3.StartMatchWithFixedEffects(99ULL, {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::ExtraPlay,
			EArenaEffectId::SuitSwords
		});
		const auto H3 = E3.GetPlayerStateInternal().Hand;
		Ctx.Check(E3.StagePlayerCard(H3[0].CardId, 1).bSuccess, "Turn 1 stage in unrevealed Arena 1");
		Ctx.CheckEq(E3.BuildPlayerVisibleView().PlayerCurrentTurnPlayLimit, 2, "Unrevealed ExtraPlay does NOT trigger");
		Ctx.Check(E3.SubmitPlayerTurn().bSuccess, "Submit Turn 1");
		// Now Turn 2: Arena 1 is revealed -> first post-reveal placement triggers +1!
		const auto H3T2 = E3.GetPlayerStateInternal().Hand;
		Ctx.Check(E3.StagePlayerCard(H3T2[0].CardId, 1).bSuccess, "Turn 2 post-reveal stage in Arena 1");
		Ctx.CheckEq(E3.BuildPlayerVisibleView().PlayerCurrentTurnPlayLimit, 3, "Post-reveal ExtraPlay triggers +1 on Turn 2");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T12_SwapIrreversibilityAndEmptyDeck()
	{
		FTestContext Ctx{{"T12_G0-09_AT-15_SwapIrreversibilityAndEmptyDeck"}};
		FMatchEngine Engine;
		Engine.StartMatchWithFixedEffects(555ULL, {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitSwords,
			EArenaEffectId::SuitCups
		});

		Ctx.CheckEq(Engine.GetPlayerStateInternal().SwapsRemaining, 5, "Initial swaps = 5");
		const int32_t OldCardId = Engine.GetPlayerStateInternal().Hand[0].CardId;
		const int32_t DeckTopId = Engine.GetDeckInternal()[0].CardId;

		Ctx.Check(Engine.SwapPlayerCard(OldCardId).bSuccess, "Swap succeeds");
		Ctx.CheckEq(Engine.GetPlayerStateInternal().SwapsRemaining, 4, "Swaps decremented to 4");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetDiscardPileInternal().size()), 1, "Old card moved to DiscardPile");
		Ctx.CheckEq(Engine.GetDiscardPileInternal()[0].CardId, OldCardId, "Discarded card matches OldCardId");
		Ctx.CheckEq(Engine.GetPlayerStateInternal().Hand.back().CardId, DeckTopId, "Drew top card from Deck");
		Ctx.Check(Engine.VerifyDeckConservation(), "Conservation holds after swap");

		// Undo must NOT revert swap
		Ctx.CheckEq(Engine.UndoLastStagedCard().Error, EActionError::NoStagedCardToUndo, "Swap is irreversible");

		// Swap works AFTER staging a card too
		const int32_t StageId = Engine.GetPlayerStateInternal().Hand[0].CardId;
		const int32_t SwapId2 = Engine.GetPlayerStateInternal().Hand[1].CardId;
		Ctx.Check(Engine.StagePlayerCard(StageId, 0).bSuccess, "Stage card before swap");
		Ctx.Check(Engine.SwapPlayerCard(SwapId2).bSuccess, "Swap allowed after staging card");
		Ctx.CheckEq(Engine.GetPlayerStateInternal().SwapsRemaining, 3, "Swaps = 3");

		// Advance to Turn 2 -> PerTurnRegen = 0 (swaps MUST stay 3, no auto-regen!)
		Ctx.Check(Engine.SubmitPlayerTurn().bSuccess, "Submit Turn 1");
		Ctx.CheckEq(Engine.GetPlayerStateInternal().SwapsRemaining, 3, "No per-turn auto-regen (G0-09)");

		// Exhaust remaining 3 swaps -> 4th attempt rejected with NoSwapsRemaining
		for (int32_t i = 0; i < 3; ++i)
		{
			Ctx.Check(Engine.SwapPlayerCard(Engine.GetPlayerStateInternal().Hand[0].CardId).bSuccess, "Use swap");
		}
		Ctx.CheckEq(Engine.SwapPlayerCard(Engine.GetPlayerStateInternal().Hand[0].CardId).Error,
			EActionError::NoSwapsRemaining, "0 swaps remaining rejects swap");
		Ctx.Check(Engine.VerifyDeckConservation(), "Conservation after exhausting swaps");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T13_HandCapNoBurnAndArenaCapacity()
	{
		FTestContext Ctx{{"T13_G0-01_FR-023_AT-14_HandCapNoBurnAndArenaCapacity"}};
		FMatchEngine Engine;
		Engine.StartMatchWithFixedEffects(321ULL, {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitSwords,
			EArenaEffectId::SuitCups
		});

		// Turn 1: empty pass (hand stays 5) -> Turn 2 draws +2 -> hand = 7
		Ctx.Check(Engine.SubmitPlayerTurn(true).bSuccess, "Turn 1 empty pass");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetPlayerStateInternal().Hand.size()), 7, "Turn 2 hand = 7 (max)");

		// Turn 2: empty pass while hand == 7 -> Turn 3 player draws 0, NO cards burned from deck!
		const int32_t DeckBeforeT3 = Engine.GetDeckRemainingCount();
		const int32_t AIHandBeforeT3 = static_cast<int32_t>(Engine.GetAIStateInternal().Hand.size());
		Ctx.Check(Engine.SubmitPlayerTurn(true).bSuccess, "Turn 2 empty pass");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetPlayerStateInternal().Hand.size()), 7, "Hand capped at 7");
		const int32_t ExpectedAIDraw = std::min(kDrawPerTurn, std::max(0, kMaxHandSize - AIHandBeforeT3));
		// Note: AI played/swapped during Turn 2 so check conservation + HandFullDrawSkipped event directly
		Ctx.Check(Engine.VerifyDeckConservation(), "No cards burned/lost on full hand draw skip");
		bool bSawHandFullEvent = false;
		for (const FMatchEvent& Ev : Engine.GetAllEventsInternal())
		{
			if (Ev.TurnNumber == 3 && Ev.Side == ESide::Player && Ev.Type == EMatchEventType::HandFullDrawSkipped)
			{
				bSawHandFullEvent = true;
				break;
			}
		}
		Ctx.Check(bSawHandFullEvent, "HandFullDrawSkipped event emitted when hand == 7");
		(void)DeckBeforeT3;
		(void)ExpectedAIDraw;

		// Single arena capacity cap = 4 cards/side
		FMatchEngine CapEng;
		CapEng.StartMatchWithFixedEffects(654ULL, {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitSwords,
			EArenaEffectId::SuitCups
		});
		// Turn 1: put 2 cards into Arena 0
		Ctx.Check(CapEng.StagePlayerCard(CapEng.GetPlayerStateInternal().Hand[0].CardId, 0).bSuccess, "T1 A0 #1");
		Ctx.Check(CapEng.StagePlayerCard(CapEng.GetPlayerStateInternal().Hand[0].CardId, 0).bSuccess, "T1 A0 #2");
		Ctx.Check(CapEng.SubmitPlayerTurn().bSuccess, "Submit T1");
		// Turn 2: put 2 more cards into Arena 0 (total 4)
		Ctx.Check(CapEng.StagePlayerCard(CapEng.GetPlayerStateInternal().Hand[0].CardId, 0).bSuccess, "T2 A0 #3");
		Ctx.Check(CapEng.StagePlayerCard(CapEng.GetPlayerStateInternal().Hand[0].CardId, 0).bSuccess, "T2 A0 #4");
		Ctx.Check(CapEng.SubmitPlayerTurn().bSuccess, "Submit T2");
		// Turn 3: 5th card in Arena 0 MUST be rejected!
		Ctx.CheckEq(CapEng.StagePlayerCard(CapEng.GetPlayerStateInternal().Hand[0].CardId, 0).Error,
			EActionError::ArenaCapacityReached, "5th card in single arena rejected");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T14_ReentryGuardAndEmptyPass()
	{
		FTestContext Ctx{{"T14_FR-006_FR-008_AT-04_ReentryGuardAndEmptyPass"}};
		FMatchEngine Engine;
		Engine.StartNewMatch(888ULL);

		// Empty pass without confirmation rejected
		Ctx.CheckEq(Engine.SubmitPlayerTurn(false).Error,
			EActionError::EmptyPassConfirmationRequired, "Unconfirmed empty pass requires confirmation");
		Ctx.CheckEq(Engine.GetTurnNumber(), 1, "Turn did not advance on rejected empty pass");

		// Confirmed empty pass advances through all 4 turns
		for (int32_t t = 1; t <= 4; ++t)
		{
			Ctx.Check(Engine.SubmitPlayerTurn(true).bSuccess, "Confirmed submit succeeds");
		}
		Ctx.CheckEq(Engine.GetPhase(), EMatchPhase::MatchEnded, "Match ended");

		// Duplicate submit after MatchEnded rejected with zero mutation
		const size_t EventsAtEnd = Engine.GetAllEventsInternal().size();
		Ctx.CheckEq(Engine.SubmitPlayerTurn(true).Error, EActionError::TurnAlreadyLocked, "Post-end submit rejected");
		Ctx.CheckEq(Engine.GetAllEventsInternal().size(), EventsAtEnd, "No extra events emitted on rejected submit");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T15_PauseAndOptionalTimer()
	{
		FTestContext Ctx{{"T15_G0-10_FR-019_FR-025_AT-09_PauseAndOptionalTimer"}};
		FMatchEngine Engine;
		Engine.StartNewMatch(999ULL, false); // Default OFF

		// Default OFF: ticking 120s does NOT expire
		Engine.TickTurnTimer(120.0f);
		Ctx.CheckEq(Engine.GetTurnNumber(), 1, "Timer OFF never expires");

		// Enable 60s timer
		Engine.SetTurnTimerEnabled(true);
		const int32_t CardId = Engine.GetPlayerStateInternal().Hand[0].CardId;
		Ctx.Check(Engine.StagePlayerCard(CardId, 0).bSuccess, "Stage 1 card before pause");
		Engine.TickTurnTimer(52.0f);
		const auto ViewWarn = Engine.BuildPlayerVisibleView();
		Ctx.Check(ViewWarn.bLowTimeWarning, "Low time warning active at <= 10s");

		// Pause freezes timer and blocks inputs while keeping staged card intact
		Engine.SetPaused(true);
		const float TimeAtPause = Engine.BuildPlayerVisibleView().TurnTimeRemainingSeconds;
		Engine.TickTurnTimer(30.0f);
		Ctx.CheckEq(Engine.BuildPlayerVisibleView().TurnTimeRemainingSeconds, TimeAtPause, "Paused timer frozen");
		Ctx.CheckEq(Engine.StagePlayerCard(Engine.GetPlayerStateInternal().Hand[0].CardId, 1).Error,
			EActionError::MatchPaused, "Input blocked while paused");

		// Resume and let timer expire -> auto-submits staged card and advances to Turn 2
		Engine.SetPaused(false);
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetPlayerStateInternal().StagedPlays.size()), 1, "Staged card preserved");
		Engine.TickTurnTimer(10.0f);
		Ctx.CheckEq(Engine.GetTurnNumber(), 2, "Timer expiry auto-submitted Turn 1 -> Turn 2");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetArenasInternal()[0].PlayerCommitted.size()), 1,
			"Staged card was committed on timeout auto-submit");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T16_DeckTrackerPrivacyIndistinguishability()
	{
		FTestContext Ctx{{"T16_S-02_FR-030_AT-11_DeckTrackerPrivacyIndistinguishability"}};
		FMatchEngine Engine;
		Engine.StartNewMatch(202601ULL);

		const FDeckTrackerView ViewBefore = Engine.BuildDeckTrackerView();
		Ctx.CheckEq(ViewBefore.UnknownPoolCount + ViewBefore.KnownVisibleCount, kDeckSize, "54 total in tracker");
		// Visible = 6 public + 5 player hand = 11; Unknown = 38 deck + 5 AI hidden hand = 43
		Ctx.CheckEq(ViewBefore.KnownVisibleCount, 11, "11 known visible cards at Turn 1 start");
		Ctx.CheckEq(ViewBefore.UnknownPoolCount, 43, "43 unknown cards (38 deck + 5 AI hand merged)");

		// Completely replace all 5 AI hidden hand cards with different cards from Deck!
		for (int32_t i = 0; i < 5; ++i)
		{
			Ctx.Check(Engine.DebugSwapCardsBetweenDeckAndAIHand(i, i * 3), "Swap AI hidden hand with Deck");
		}
		Ctx.Check(Engine.VerifyDeckConservation(), "Conservation after hidden hand swap");

		const FDeckTrackerView ViewAfter = Engine.BuildDeckTrackerView();
		Ctx.CheckEq(ViewBefore.UnknownPoolCount, ViewAfter.UnknownPoolCount, "UnknownPoolCount unchanged");
		Ctx.CheckEq(ViewBefore.KnownVisibleCount, ViewAfter.KnownVisibleCount, "KnownVisibleCount unchanged");
		for (int32_t Id = 0; Id < kDeckSize; ++Id)
		{
			Ctx.CheckEq(ViewBefore.Cards[static_cast<size_t>(Id)].Status,
				ViewAfter.Cards[static_cast<size_t>(Id)].Status,
				"Every card tracker status MUST be indistinguishable when AI hidden hand changes");
		}
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T17_AIObservationPrivacyIndistinguishability()
	{
		FTestContext Ctx{{"T17_G0-08_FR-014_FR-024_AT-12_AIObservationPrivacyIndistinguishability"}};
		FMatchEngine EngA;
		FMatchEngine EngB;
		EngA.StartMatchWithFixedEffects(40404ULL, {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitSwords,
			EArenaEffectId::Flush4
		});
		EngB.StartMatchWithFixedEffects(40404ULL, {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitSwords,
			EArenaEffectId::Flush4
		});

		// On EngB ONLY: alter Player's hidden hand, reshuffle remaining Deck, AND stage 2 unrevealed player cards!
		for (int32_t i = 0; i < 5; ++i)
		{
			Ctx.Check(EngB.DebugSwapCardsBetweenDeckAndPlayerHand(i, i * 2 + 1), "Alter EngB player hand");
		}
		EngB.DebugShuffleRemainingDeck(999999ULL);
		Ctx.Check(EngB.StagePlayerCard(EngB.GetPlayerStateInternal().Hand[0].CardId, 0).bSuccess, "EngB stage 1");
		Ctx.Check(EngB.StagePlayerCard(EngB.GetPlayerStateInternal().Hand[0].CardId, 2).bSuccess, "EngB stage 2");

		// Verify FAIObservationView is identical across EngA and EngB BEFORE Turn 1 resolves!
		const FAIObservationView ObsA = EngA.BuildAIObservationView();
		const FAIObservationView ObsB = EngB.BuildAIObservationView();
		Ctx.CheckEq(ObsA.OpponentHandCount, ObsB.OpponentHandCount, "AI does not even see how many cards Player staged");
		Ctx.Check(ObsA.AIHand == ObsB.AIHand, "AI hand identical");
		Ctx.CheckEq(ObsA.Arenas[1].RevealedEffectId, EArenaEffectId::None, "Unrevealed Arena 1 hidden from AI");
		Ctx.CheckEq(ObsA.Arenas[2].RevealedEffectId, EArenaEffectId::None, "Unrevealed Arena 2 hidden from AI");

		// Submit Turn 1 on both engines (EngA empty pass vs EngB 2 staged cards)
		Ctx.Check(EngA.SubmitPlayerTurn(true).bSuccess, "EngA submit T1");
		Ctx.Check(EngB.SubmitPlayerTurn(false).bSuccess, "EngB submit T1");

		// Assert AI committed the EXACT SAME cards to the EXACT SAME arenas on Turn 1!
		for (int32_t i = 0; i < kArenaCount; ++i)
		{
			Ctx.Check(EngA.GetArenasInternal()[static_cast<size_t>(i)].AICommitted ==
				EngB.GetArenasInternal()[static_cast<size_t>(i)].AICommitted,
				"AI decision must be 100% invariant to Player hidden hand, Deck order, and unrevealed staged plays");
		}
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T18_ReadOnlyPreviewZeroMutationAndExactMatch()
	{
		FTestContext Ctx{{"T18_G0-08_FR-032_AT-13_ReadOnlyPreviewZeroMutationAndExactMatch"}};
		FMatchEngine Engine;
		Engine.StartMatchWithFixedEffects(123456ULL, {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitSwords,
			EArenaEffectId::Straight4
		});

		const uint64_t RngBefore = Engine.GetMatchRngState();
		const uint64_t AiRngBefore = Engine.GetAiRngState();
		const size_t EventsBefore = Engine.GetAllEventsInternal().size();
		const auto HandBefore = Engine.GetPlayerStateInternal().Hand;

		const int32_t CardId = HandBefore[0].CardId;
		const FPlacementPreview Preview0 = Engine.SimulatePlacementPreview(CardId, 0);
		const FPlacementPreview Preview1 = Engine.SimulatePlacementPreview(CardId, 1);
		const FPlacementPreview Preview2 = Engine.SimulatePlacementPreview(CardId, 2);

		// Assert ZERO state or RNG mutation
		Ctx.CheckEq(Engine.GetMatchRngState(), RngBefore, "Preview did not mutate MatchRng");
		Ctx.CheckEq(Engine.GetAiRngState(), AiRngBefore, "Preview did not mutate AiRng");
		Ctx.CheckEq(Engine.GetAllEventsInternal().size(), EventsBefore, "Preview did not mutate EventLog");
		Ctx.Check(Engine.GetPlayerStateInternal().Hand == HandBefore, "Preview did not mutate Hand");
		Ctx.Check(Preview0.bLegal && Preview1.bLegal && Preview2.bLegal, "All 3 arena previews legal");

		// Preview on unrevealed Arena 1 MUST NOT leak Arena 1's unrevealed SuitSwords effect!
		const FScoreBreakdown ExpectedNoEffect = FHandEvaluator::EvaluateArenaScore(
			Engine.GetArenasInternal()[1].PublicCards, {HandBefore[0]}, EArenaEffectId::None, false);
		Ctx.CheckEq(Preview1.AfterScore.TotalScore, ExpectedNoEffect.TotalScore,
			"Preview on unrevealed arena does not peek at hidden effect");

		// Actually stage CardId to Arena 0 and submit -> Arena 0 PlayerScore must match Preview0.AfterScore 100%!
		Ctx.Check(Engine.StagePlayerCard(CardId, 0).bSuccess, "Stage card 0 in Arena 0");
		Ctx.Check(Engine.SubmitPlayerTurn().bSuccess, "Submit Turn 1");
		const FScoreBreakdown& RealScore = Engine.GetArenasInternal()[0].PlayerScore;
		Ctx.CheckEq(RealScore.TotalScore, Preview0.AfterScore.TotalScore, "Real TotalScore == Preview TotalScore");
		Ctx.CheckEq(RealScore.BaseCardPoints, Preview0.AfterScore.BaseCardPoints, "Real BasePoints == Preview");
		Ctx.CheckEq(RealScore.HandBonus, Preview0.AfterScore.HandBonus, "Real HandBonus == Preview");
		Ctx.CheckEq(RealScore.EffectBonus, Preview0.AfterScore.EffectBonus, "Real EffectBonus == Preview");
		Ctx.CheckEq(RealScore.BestHandRank, Preview0.AfterScore.BestHandRank, "Real BestHandRank == Preview");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T19_SameSeedFullMatchDeterminism()
	{
		FTestContext Ctx{{"T19_FR-013_G2_SameSeedFullMatchDeterminism"}};

		auto PlayDeterministicScript = [](uint64_t Seed) -> FMatchEngine
		{
			FMatchEngine Eng;
			Eng.StartNewMatch(Seed);
			for (int32_t Turn = 1; Turn <= kTotalTurns; ++Turn)
			{
				const auto& Hand = Eng.GetPlayerStateInternal().Hand;
				if (Turn == 2 && Eng.GetPlayerStateInternal().SwapsRemaining > 0 && !Hand.empty())
				{
					Eng.SwapPlayerCard(Hand[0].CardId);
				}
				const auto HandAfterSwap = Eng.GetPlayerStateInternal().Hand;
				if (HandAfterSwap.size() >= 1)
				{
					Eng.StagePlayerCard(HandAfterSwap[0].CardId, (Turn - 1) % 3);
				}
				if (HandAfterSwap.size() >= 2)
				{
					Eng.StagePlayerCard(HandAfterSwap[1].CardId, Turn % 3);
				}
				Eng.SubmitPlayerTurn(true);
			}
			return Eng;
		};

		const std::array<uint64_t, 5> Seeds = {1ULL, 42ULL, 20261229ULL, 987654321ULL, 13371337ULL};
		for (uint64_t Seed : Seeds)
		{
			const FMatchEngine Run1 = PlayDeterministicScript(Seed);
			const FMatchEngine Run2 = PlayDeterministicScript(Seed);

			Ctx.Check(Run1.VerifyDeckConservation(), "Run1 conservation");
			Ctx.Check(Run2.VerifyDeckConservation(), "Run2 conservation");
			Ctx.CheckEq(Run1.GetPhase(), EMatchPhase::MatchEnded, "Run1 ended");
			Ctx.CheckEq(Run1.GetMatchResult().Outcome, Run2.GetMatchResult().Outcome, "Outcome deterministic");
			Ctx.CheckEq(Run1.GetMatchResult().PlayerTotalScore, Run2.GetMatchResult().PlayerTotalScore, "PlayerTotal deterministic");
			Ctx.CheckEq(Run1.GetMatchResult().AITotalScore, Run2.GetMatchResult().AITotalScore, "AITotal deterministic");
			Ctx.Check(Run1.GetDeckInternal() == Run2.GetDeckInternal(), "Remaining Deck identical");
			Ctx.Check(Run1.GetDiscardPileInternal() == Run2.GetDiscardPileInternal(), "DiscardPile identical");
			for (int32_t i = 0; i < kArenaCount; ++i)
			{
				Ctx.CheckEq(Run1.GetArenasInternal()[static_cast<size_t>(i)].PlayerScore.TotalScore,
					Run2.GetArenasInternal()[static_cast<size_t>(i)].PlayerScore.TotalScore, "Arena player score deterministic");
				Ctx.CheckEq(Run1.GetArenasInternal()[static_cast<size_t>(i)].AIScore.TotalScore,
					Run2.GetArenasInternal()[static_cast<size_t>(i)].AIScore.TotalScore, "Arena AI score deterministic");
			}
		}
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T20_EmptyDeckDisablesSwapAndNoReshuffle()
	{
		FTestContext Ctx{{"T20_G0-07_G0-09_AT-14_AT-15_EmptyDeckDisablesSwapAndNoReshuffle"}};
		FMatchEngine Engine;
		Engine.StartMatchWithFixedEffects(707ULL, {
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitSwords,
			EArenaEffectId::SuitCups
		});

		// Move all 38 deck cards to DiscardPile (conservation preserved: 54 unique cards)
		Engine.DebugMoveDeckCardsToDiscard(38);
		Ctx.CheckEq(Engine.GetDeckRemainingCount(), 0, "Deck drained to 0");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetDiscardPileInternal().size()), 38, "DiscardPile holds 38 cards");
		Ctx.Check(Engine.VerifyDeckConservation(), "Conservation holds when deck empty");

		// Swap must be rejected with DeckEmpty (despite 5 swaps remaining!)
		const int32_t SwapsBefore = Engine.GetPlayerStateInternal().SwapsRemaining;
		Ctx.CheckEq(Engine.SwapPlayerCard(Engine.GetPlayerStateInternal().Hand[0].CardId).Error,
			EActionError::DeckEmpty, "Empty deck disables swap");
		Ctx.CheckEq(Engine.GetPlayerStateInternal().SwapsRemaining, SwapsBefore, "Swaps not deducted on failure");

		// Submit Turn 1 -> Turn 2 draws must be skipped WITHOUT reshuffling DiscardPile!
		Ctx.Check(Engine.SubmitPlayerTurn(true).bSuccess, "Submit Turn 1 with empty deck");
		Ctx.CheckEq(Engine.GetDeckRemainingCount(), 0, "Deck remains 0 (no reshuffle)");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetDiscardPileInternal().size()), 38, "DiscardPile untouched");
		Ctx.CheckEq(static_cast<int32_t>(Engine.GetPlayerStateInternal().Hand.size()), 5, "No cards drawn on empty deck");
		Ctx.Check(Engine.VerifyDeckConservation(), "Conservation holds after empty-deck turn transition");
		bool bSawEmptyEvent = false;
		for (const FMatchEvent& Ev : Engine.GetAllEventsInternal())
		{
			if (Ev.Type == EMatchEventType::DeckEmptyDrawSkipped)
			{
				bSawEmptyEvent = true;
				break;
			}
		}
		Ctx.Check(bSawEmptyEvent, "DeckEmptyDrawSkipped event emitted");
		return Ctx.Result;
	}

	inline FTestCaseResult Run_T21_HundredSeedFullMatchStressAndInvariants()
	{
		FTestContext Ctx{{"T21_G2_HundredSeedFullMatchStressAndInvariants"}};
		int32_t PlayerWins = 0;
		int32_t AIWins = 0;
		int32_t Draws = 0;

		for (uint64_t Seed = 1; Seed <= 100; ++Seed)
		{
			FMatchEngine Engine;
			Engine.StartNewMatch(Seed * 7919ULL + 17ULL);
			Ctx.Check(Engine.VerifyDeckConservation(), "Init conservation");

			FDeterministicRng PlayerSimRng(Seed * 104729ULL + 3ULL);
			for (int32_t Turn = 1; Turn <= kTotalTurns; ++Turn)
			{
				// Occasionally swap 1 card if swaps & deck available
				if (PlayerSimRng.NextIntRange(0, 2) == 0 &&
					Engine.GetPlayerStateInternal().SwapsRemaining > 0 &&
					Engine.GetDeckRemainingCount() > 0 &&
					!Engine.GetPlayerStateInternal().Hand.empty())
				{
					const auto& Hand = Engine.GetPlayerStateInternal().Hand;
					const int32_t Idx = PlayerSimRng.NextIntRange(0, static_cast<int32_t>(Hand.size()) - 1);
					Ctx.Check(Engine.SwapPlayerCard(Hand[static_cast<size_t>(Idx)].CardId).bSuccess, "Fuzz swap");
					Ctx.Check(Engine.VerifyDeckConservation(), "Conservation after fuzz swap");
				}

				// Stage cards up to current play limit (occasionally testing undo)
				for (int32_t Attempt = 0; Attempt < 3; ++Attempt)
				{
					const auto View = Engine.BuildPlayerVisibleView();
					if (View.PlayerRemainingPlays <= 0 || View.PlayerHand.empty())
					{
						break;
					}
					const int32_t CardIdx = PlayerSimRng.NextIntRange(0, static_cast<int32_t>(View.PlayerHand.size()) - 1);
					const int32_t CardId = View.PlayerHand[static_cast<size_t>(CardIdx)].CardId;
					const int32_t ArenaIdx = PlayerSimRng.NextIntRange(0, kArenaCount - 1);

					// Verify read-only preview never mutates RNG
					const uint64_t RngSnap = Engine.GetMatchRngState();
					const FPlacementPreview Preview = Engine.SimulatePlacementPreview(CardId, ArenaIdx);
					Ctx.CheckEq(Engine.GetMatchRngState(), RngSnap, "Preview zero RNG mutation in fuzz");

					const FActionResult StageRes = Engine.StagePlayerCard(CardId, ArenaIdx);
					Ctx.CheckEq(StageRes.bSuccess, Preview.bLegal, "Preview legality == Stage legality");
					if (StageRes.bSuccess)
					{
						Ctx.Check(Engine.VerifyDeckConservation(), "Conservation after fuzz stage");
						if (Attempt == 0 && PlayerSimRng.NextIntRange(0, 3) == 0)
						{
							Ctx.Check(Engine.UndoLastStagedCard().bSuccess, "Fuzz undo");
							Ctx.Check(Engine.VerifyDeckConservation(), "Conservation after fuzz undo");
						}
					}
				}

				// Verify DeckTracker total conservation
				const FDeckTrackerView Tracker = Engine.BuildDeckTrackerView();
				Ctx.CheckEq(Tracker.KnownVisibleCount + Tracker.UnknownPoolCount, kDeckSize, "DeckTracker 54 invariant");

				// Submit turn
				Ctx.Check(Engine.SubmitPlayerTurn(true).bSuccess, "Fuzz submit turn");
				Ctx.Check(Engine.VerifyDeckConservation(), "Conservation after turn resolve");

				// Verify ScoreBreakdown additive invariant for both Player and AI on all 3 arenas
				for (const FArenaState& Arena : Engine.GetArenasInternal())
				{
					Ctx.CheckEq(Arena.PlayerScore.BaseCardPoints + Arena.PlayerScore.HandBonus + Arena.PlayerScore.EffectBonus,
						Arena.PlayerScore.TotalScore, "Player breakdown sum invariant");
					Ctx.CheckEq(Arena.AIScore.BaseCardPoints + Arena.AIScore.HandBonus + Arena.AIScore.EffectBonus,
						Arena.AIScore.TotalScore, "AI breakdown sum invariant");
				}
			}

			Ctx.CheckEq(Engine.GetPhase(), EMatchPhase::MatchEnded, "Fuzz match ended after Turn 4");
			const EMatchOutcome Outcome = Engine.GetMatchResult().Outcome;
			if (Outcome == EMatchOutcome::PlayerWin) PlayerWins++;
			else if (Outcome == EMatchOutcome::AIWin) AIWins++;
			else if (Outcome == EMatchOutcome::Draw) Draws++;
			else Ctx.Check(false, "Undecided outcome at match end");
		}

		Ctx.Check(PlayerWins > 0 && AIWins > 0, "Both PlayerWin and AIWin occurred across 100 seeds");
		Ctx.CheckEq(PlayerWins + AIWins + Draws, 100, "All 100 matches resolved cleanly");
		return Ctx.Result;
	}

	inline std::vector<FTestCaseResult> RunAllG2RuleTests()
	{
		return {
			Run_T01_DeckConservationAndInit(),
			Run_T02_TurnRevealAndDrawOrder(),
			Run_T03_MatchOutcomeFullMatrix(),
			Run_T04_ScoringFormulaAndZeroCommit(),
			Run_T05_AllTenHandRanksAndShortHands(),
			Run_T06_AceStraightAndNoWrapAround(),
			Run_T07_SixCardSubsetAndDeterministicTieBreak(),
			Run_T08_WildcardSemanticsAndNoEntityDuplication(),
			Run_T09_Straight4AndFlush4StrictBoundaries(),
			Run_T10_ScoringEffectsAndPairFamilyBonus(),
			Run_T11_ExtraPlayGrantUndoReclaimAndPreReveal(),
			Run_T12_SwapIrreversibilityAndEmptyDeck(),
			Run_T13_HandCapNoBurnAndArenaCapacity(),
			Run_T14_ReentryGuardAndEmptyPass(),
			Run_T15_PauseAndOptionalTimer(),
			Run_T16_DeckTrackerPrivacyIndistinguishability(),
			Run_T17_AIObservationPrivacyIndistinguishability(),
			Run_T18_ReadOnlyPreviewZeroMutationAndExactMatch(),
			Run_T19_SameSeedFullMatchDeterminism(),
			Run_T20_EmptyDeckDisablesSwapAndNoReshuffle(),
			Run_T21_HundredSeedFullMatchStressAndInvariants()
		};
	}
}
