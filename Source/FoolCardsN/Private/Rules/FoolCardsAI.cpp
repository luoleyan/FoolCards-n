#include "Rules/FoolCardsAI.h"
#include "Rules/FoolCardsHandEvaluator.h"

#include <algorithm>
#include <array>
#include <limits>

namespace FoolCards::Core
{
	namespace
	{
		int32_t CountAIStagedInArena(const FAIObservationView& Obs, int32_t ArenaIndex)
		{
			int32_t Count = 0;
			for (const FStagedPlacement& Staged : Obs.AIStagedPlays)
			{
				if (Staged.ArenaIndex == ArenaIndex)
				{
					Count++;
				}
			}
			return Count;
		}

		std::vector<FCardInstance> BuildAICurrentArenaCards(const FAIObservationView& Obs, int32_t ArenaIndex)
		{
			std::vector<FCardInstance> Cards = Obs.Arenas[static_cast<size_t>(ArenaIndex)].AICommitted;
			for (const FStagedPlacement& Staged : Obs.AIStagedPlays)
			{
				if (Staged.ArenaIndex == ArenaIndex)
				{
					Cards.push_back(Staged.Card);
				}
			}
			return Cards;
		}

		bool IsArenaAvailableForExtraPlay(const FAIObservationView& Obs, int32_t ArenaIndex, int32_t ExtraStagedInArena)
		{
			const FPublicArenaView& Arena = Obs.Arenas[static_cast<size_t>(ArenaIndex)];
			return Arena.bEffectRevealed &&
				Arena.RevealedEffectId == EArenaEffectId::ExtraPlay &&
				!Obs.bAIExtraPlayConsumedInMatch &&
				!Obs.bAIExtraPlayTriggeredThisTurn &&
				CountAIStagedInArena(Obs, ArenaIndex) == 0 &&
				ExtraStagedInArena == 0;
		}

		// =====================================================================
		// Casual AI (新星旅者 · 休闲 AI):
		// Relaxed beginner opponent: focuses on raw card points and obvious pairs,
		// does not optimize arena effects or tactical lane flips, rarely swaps.
		// =====================================================================
		int32_t ScoreCasualPlacement(
			const FAIObservationView& Obs,
			const FCardInstance& Card,
			int32_t ArenaIndex)
		{
			const FPublicArenaView& Arena = Obs.Arenas[static_cast<size_t>(ArenaIndex)];
			const std::vector<FCardInstance> BeforeCards = BuildAICurrentArenaCards(Obs, ArenaIndex);

			int32_t Val = IsJoker(Card) ? 140 : (GetBasePoints(Card.Rank) * 10);

			// Simple pair recognition with public or own cards (ignores complex straights/flushes/effects)
			bool bMatchesRank = false;
			if (!IsJoker(Card))
			{
				for (const FCardInstance& C : Arena.PublicCards)
				{
					if (!IsJoker(C) && C.Rank == Card.Rank) bMatchesRank = true;
				}
				for (const FCardInstance& C : BeforeCards)
				{
					if (!IsJoker(C) && C.Rank == Card.Rank) bMatchesRank = true;
				}
			}
			if (bMatchesRank)
			{
				Val += 95;
			}

			// Mild spread preference so Casual plays across multiple lanes naturally
			if (BeforeCards.empty())
			{
				Val += 35;
			}
			return Val;
		}

		FAIDecisionAction ChooseCasualAction(const FAIObservationView& Obs, FDeterministicRng& AiRng)
		{
			// Rarely swaps: only on Turn 1 if hand has zero cards >= 9 pts and zero Jokers
			if (Obs.TurnNumber == 1 &&
				Obs.AIStagedPlays.empty() &&
				Obs.AISwapsRemaining >= 5 &&
				Obs.DeckRemainingCount > 0)
			{
				int32_t LowestCardId = -1;
				int32_t LowestPts = 999;
				int32_t HighestPts = 0;
				for (const FCardInstance& C : Obs.AIHand)
				{
					const int32_t Pts = IsJoker(C) ? 15 : GetBasePoints(C.Rank);
					HighestPts = std::max(HighestPts, Pts);
					if (!IsJoker(C) && Pts < LowestPts)
					{
						LowestPts = Pts;
						LowestCardId = C.CardId;
					}
				}
				if (LowestCardId >= 0 && HighestPts <= 8)
				{
					return FAIDecisionAction{EAIActionType::SwapCard, LowestCardId, -1};
				}
			}

			int32_t BestCardId = -1;
			int32_t BestArenaIdx = -1;
			int32_t BestScore = std::numeric_limits<int32_t>::min();

			for (const FCardInstance& Card : Obs.AIHand)
			{
				for (int32_t ArenaIdx = 0; ArenaIdx < kArenaCount; ++ArenaIdx)
				{
					const int32_t UsedSlots =
						static_cast<int32_t>(Obs.Arenas[static_cast<size_t>(ArenaIdx)].AICommitted.size()) +
						CountAIStagedInArena(Obs, ArenaIdx);
					if (UsedSlots >= kMaxCommittedPerArenaPerSide)
					{
						continue;
					}
					const int32_t Jitter = AiRng.NextIntRange(0, 165);
					const int32_t Candidate = ScoreCasualPlacement(Obs, Card, ArenaIdx) + Jitter;
					if (Candidate > BestScore ||
						(Candidate == BestScore &&
							(Card.CardId < BestCardId || (Card.CardId == BestCardId && ArenaIdx < BestArenaIdx))))
					{
						BestScore = Candidate;
						BestCardId = Card.CardId;
						BestArenaIdx = ArenaIdx;
					}
				}
			}

			return (BestCardId >= 0 && BestArenaIdx >= 0)
				? FAIDecisionAction{EAIActionType::StageCard, BestCardId, BestArenaIdx}
				: FAIDecisionAction{EAIActionType::EndTurn, -1, -1};
		}

		// =====================================================================
		// Standard AI (银星策士 · 标准 AI):
		// Solid tactical single-card heuristic with full arena-effect awareness,
		// lane-flip priority, overkill dampening, ExtraPlay capture, and active swapping.
		// =====================================================================
		int32_t ScoreSinglePlacementStandard(
			const FAIObservationView& Obs,
			const FCardInstance& Card,
			int32_t ArenaIndex,
			int32_t* OutRawGain = nullptr)
		{
			const FPublicArenaView& Arena = Obs.Arenas[static_cast<size_t>(ArenaIndex)];
			const std::vector<FCardInstance> BeforeCards = BuildAICurrentArenaCards(Obs, ArenaIndex);
			std::vector<FCardInstance> AfterCards = BeforeCards;
			AfterCards.push_back(Card);

			// Strictly unified evaluator using ONLY revealed effect info!
			const FScoreBreakdown Before = FHandEvaluator::EvaluateArenaScore(
				Arena.PublicCards, BeforeCards, Arena.RevealedEffectId, Arena.bEffectRevealed);
			const FScoreBreakdown After = FHandEvaluator::EvaluateArenaScore(
				Arena.PublicCards, AfterCards, Arena.RevealedEffectId, Arena.bEffectRevealed);

			const int32_t ScoreGain = After.TotalScore - Before.TotalScore;
			if (OutRawGain) *OutRawGain = ScoreGain;

			const int32_t OppScore = Arena.PlayerScore.TotalScore;
			int32_t StrategicValue = ScoreGain * 10;

			const bool bWasLeading = Before.TotalScore > OppScore;
			const bool bNowLeading = After.TotalScore > OppScore;
			if (!bWasLeading && bNowLeading)
			{
				StrategicValue += 190;
			}
			else if (Before.TotalScore < OppScore && After.TotalScore == OppScore)
			{
				StrategicValue += 65;
			}

			if (bWasLeading && (Before.TotalScore - OppScore) >= 60)
			{
				StrategicValue -= 95;
			}

			if (IsArenaAvailableForExtraPlay(Obs, ArenaIndex, 0))
			{
				StrategicValue += 135;
			}

			return StrategicValue;
		}

		FAIDecisionAction ChooseStandardAction(const FAIObservationView& Obs, FDeterministicRng& AiRng)
		{
			// Active tactical swap before staging: trims weak filler cards (~1.5-2.2 swaps/match)
			if (Obs.AIStagedPlays.empty() &&
				Obs.AISwapsRemaining > 0 &&
				Obs.DeckRemainingCount > 0)
			{
				int32_t WeakestCardId = -1;
				int32_t LowestBestRawGain = std::numeric_limits<int32_t>::max();
				int32_t HighestRawGainAcrossHand = std::numeric_limits<int32_t>::min();

				for (const FCardInstance& Card : Obs.AIHand)
				{
					if (IsJoker(Card))
					{
						HighestRawGainAcrossHand = std::max(HighestRawGainAcrossHand, 60);
						continue;
					}
					int32_t CardBestRaw = std::numeric_limits<int32_t>::min();
					for (int32_t ArenaIdx = 0; ArenaIdx < kArenaCount; ++ArenaIdx)
					{
						const int32_t UsedSlots =
							static_cast<int32_t>(Obs.Arenas[static_cast<size_t>(ArenaIdx)].AICommitted.size()) +
							CountAIStagedInArena(Obs, ArenaIdx);
						if (UsedSlots >= kMaxCommittedPerArenaPerSide)
						{
							continue;
						}
						int32_t Raw = 0;
						ScoreSinglePlacementStandard(Obs, Card, ArenaIdx, &Raw);
						CardBestRaw = std::max(CardBestRaw, Raw);
					}
					HighestRawGainAcrossHand = std::max(HighestRawGainAcrossHand, CardBestRaw);
					if (CardBestRaw < LowestBestRawGain || (CardBestRaw == LowestBestRawGain && Card.CardId < WeakestCardId))
					{
						LowestBestRawGain = CardBestRaw;
						WeakestCardId = Card.CardId;
					}
				}

				const bool bHandCeilingWeak = (HighestRawGainAcrossHand < 24);
				const bool bTrimDeadFiller = (Obs.AISwapsRemaining >= 3 && LowestBestRawGain <= 7);
				if (WeakestCardId >= 0 && (bHandCeilingWeak || bTrimDeadFiller))
				{
					return FAIDecisionAction{EAIActionType::SwapCard, WeakestCardId, -1};
				}
			}

			int32_t BestCardId = -1;
			int32_t BestArenaIdx = -1;
			int32_t BestScore = std::numeric_limits<int32_t>::min();

			for (const FCardInstance& Card : Obs.AIHand)
			{
				for (int32_t ArenaIdx = 0; ArenaIdx < kArenaCount; ++ArenaIdx)
				{
					const int32_t UsedSlots =
						static_cast<int32_t>(Obs.Arenas[static_cast<size_t>(ArenaIdx)].AICommitted.size()) +
						CountAIStagedInArena(Obs, ArenaIdx);
					if (UsedSlots >= kMaxCommittedPerArenaPerSide)
					{
						continue;
					}

					const int32_t Jitter = AiRng.NextIntRange(0, 4);
					const int32_t CandidateScore = ScoreSinglePlacementStandard(Obs, Card, ArenaIdx) + Jitter;

					if (CandidateScore > BestScore ||
						(CandidateScore == BestScore &&
							(Card.CardId < BestCardId ||
								(Card.CardId == BestCardId && ArenaIdx < BestArenaIdx))))
					{
						BestScore = CandidateScore;
						BestCardId = Card.CardId;
						BestArenaIdx = ArenaIdx;
					}
				}
			}

			return (BestCardId >= 0 && BestArenaIdx >= 0)
				? FAIDecisionAction{EAIActionType::StageCard, BestCardId, BestArenaIdx}
				: FAIDecisionAction{EAIActionType::EndTurn, -1, -1};
		}

		// =====================================================================
		// Master AI (命运首席 · 专家 AI):
		// Fast incremental multi-card joint turn planner (2-card + ExtraPlay 3-card),
		// strategic lane concession, Joker timing, and targeted swap — 100% legal obs!
		// =====================================================================
		struct FMasterBoardEval
		{
			int32_t StrategicScore = std::numeric_limits<int32_t>::min();
			int32_t RawPointGain = 0;
			int32_t FirstCardId = -1;
			int32_t FirstArenaIdx = -1;
			std::array<bool, kMaxHandSize> UsedHandMask = {};
		};

		int32_t EvaluateMasterFromArenaScores(
			const FAIObservationView& Obs,
			const std::array<FScoreBreakdown, kArenaCount>& CandidateScores,
			const std::array<int32_t, kArenaCount>& CandidateCardCounts,
			const std::array<FScoreBreakdown, kArenaCount>& BaseScores,
			const std::array<std::vector<FCardInstance>, kArenaCount>& CandidateCards,
			int32_t JokersSpentThisTurn,
			bool bTriggeredExtraPlay,
			int32_t& OutRawGain)
		{
			const bool bFinalTurn = (Obs.TurnNumber >= Obs.TotalTurns);
			const int32_t TurnsLeftAfterThis = std::max(0, Obs.TotalTurns - Obs.TurnNumber);

			int32_t LanesWon = 0;
			int32_t LanesLost = 0;
			int32_t TotalAIScore = 0;
			int32_t TotalOppScore = 0;
			int32_t RawGain = 0;
			int32_t Value = 0;

			for (int32_t i = 0; i < kArenaCount; ++i)
			{
				const FPublicArenaView& Arena = Obs.Arenas[static_cast<size_t>(i)];
				const FScoreBreakdown& After = CandidateScores[static_cast<size_t>(i)];
				const int32_t Gain = After.TotalScore - BaseScores[static_cast<size_t>(i)].TotalScore;
				RawGain += Gain;
				TotalAIScore += After.TotalScore;
				TotalOppScore += Arena.PlayerScore.TotalScore;

				const int32_t OppCommitted = static_cast<int32_t>(Arena.PlayerCommitted.size());
				const int32_t AICommittedNew = CandidateCardCounts[static_cast<size_t>(i)];
				const int32_t OppScore = Arena.PlayerScore.TotalScore;
				const int32_t Margin = After.TotalScore - OppScore;

				const int32_t OppSlotsLeft = kMaxCommittedPerArenaPerSide - OppCommitted;
				const int32_t SafeMarginCap = bFinalTurn
					? (OppSlotsLeft == 0 ? 1 : (OppSlotsLeft == 1 ? 35 : 65))
					: (45 + OppSlotsLeft * 12);

				if (Margin > 0)
				{
					LanesWon++;
					const int32_t UsefulMargin = std::min(Margin, SafeMarginCap);
					const int32_t Overkill = std::max(0, Margin - SafeMarginCap);
					Value += UsefulMargin * 7 + Overkill * 2;
				}
				else if (Margin < 0)
				{
					LanesLost++;
					const int32_t Deficit = -Margin;
					if (OppCommitted >= 3 && Deficit > 70 && Gain > 0)
					{
						Value -= 140;
					}
					else
					{
						Value -= std::min(Deficit, 60) * 3;
					}
				}

				Value += Gain * 9;

				if (After.HandBonus >= 55 && BaseScores[static_cast<size_t>(i)].HandBonus < After.HandBonus)
				{
					Value += (After.HandBonus - BaseScores[static_cast<size_t>(i)].HandBonus) * 4;
				}

				if (!Arena.bEffectRevealed && AICommittedNew >= kMaxCommittedPerArenaPerSide && TurnsLeftAfterThis >= 2)
				{
					Value -= 95;
				}

				if (TurnsLeftAfterThis >= 2 && AICommittedNew == kMaxCommittedPerArenaPerSide && After.HandBonus < 60)
				{
					Value -= 45;
				}

				if (TurnsLeftAfterThis >= 1 && AICommittedNew > static_cast<int32_t>(Arena.AICommitted.size()))
				{
					std::array<int32_t, 4> SuitCounts = {0, 0, 0, 0};
					for (const FCardInstance& C : Arena.PublicCards)
					{
						if (!IsJoker(C)) SuitCounts[static_cast<size_t>(C.Suit)]++;
					}
					for (const FCardInstance& C : CandidateCards[static_cast<size_t>(i)])
					{
						if (!IsJoker(C)) SuitCounts[static_cast<size_t>(C.Suit)]++;
					}
					int32_t SameSuitMax = 0;
					for (int32_t sc : SuitCounts) SameSuitMax = std::max(SameSuitMax, sc);
					const int32_t FlushTarget = (Arena.bEffectRevealed && Arena.RevealedEffectId == EArenaEffectId::Flush4) ? 4 : 5;
					if (SameSuitMax == FlushTarget - 1 && AICommittedNew < kMaxCommittedPerArenaPerSide)
					{
						Value += 42;
					}
				}
			}

			const int32_t MajorityWeight = bFinalTurn ? 720 : 380;
			if (LanesWon > LanesLost)
			{
				Value += MajorityWeight + (LanesWon >= 2 ? 220 : 0);
			}
			else if (LanesWon == LanesLost)
			{
				if (TotalAIScore > TotalOppScore) Value += bFinalTurn ? 420 : 180;
				else if (TotalAIScore < TotalOppScore) Value -= bFinalTurn ? 320 : 120;
			}
			else
			{
				Value -= (bFinalTurn ? 480 : 200);
			}

			Value += (TotalAIScore - TotalOppScore) * 2;
			if (bTriggeredExtraPlay) Value += 130;

			if (JokersSpentThisTurn > 0 && TurnsLeftAfterThis >= 2 && RawGain < 48 * JokersSpentThisTurn)
			{
				Value -= 175 * JokersSpentThisTurn;
			}

			OutRawGain = RawGain;
			return Value;
		}

		FMasterBoardEval SearchBestMasterPlan(const FAIObservationView& Obs)
		{
			const int32_t HandSize = static_cast<int32_t>(Obs.AIHand.size());
			const int32_t PlaysLeft = Obs.AIRemainingPlaysThisTurn;

			std::array<std::vector<FCardInstance>, kArenaCount> BaseArenaCards;
			std::array<FScoreBreakdown, kArenaCount> BaseScores;
			std::array<int32_t, kArenaCount> BaseSlotCounts;
			for (int32_t i = 0; i < kArenaCount; ++i)
			{
				BaseArenaCards[static_cast<size_t>(i)] = BuildAICurrentArenaCards(Obs, i);
				BaseSlotCounts[static_cast<size_t>(i)] = static_cast<int32_t>(BaseArenaCards[static_cast<size_t>(i)].size());
				const FPublicArenaView& A = Obs.Arenas[static_cast<size_t>(i)];
				BaseScores[static_cast<size_t>(i)] = FHandEvaluator::EvaluateArenaScore(
					A.PublicCards, BaseArenaCards[static_cast<size_t>(i)], A.RevealedEffectId, A.bEffectRevealed);
			}

			// Precompute all single-card arena evaluations [HandIdx][ArenaIdx] to avoid redundant recomputation!
			std::array<std::array<FScoreBreakdown, kArenaCount>, kMaxHandSize> SingleEvalCache;
			for (int32_t i = 0; i < HandSize && i < kMaxHandSize; ++i)
			{
				for (int32_t a = 0; a < kArenaCount; ++a)
				{
					if (BaseSlotCounts[static_cast<size_t>(a)] < kMaxCommittedPerArenaPerSide)
					{
						auto Temp = BaseArenaCards[static_cast<size_t>(a)];
						Temp.push_back(Obs.AIHand[static_cast<size_t>(i)]);
						const FPublicArenaView& Arena = Obs.Arenas[static_cast<size_t>(a)];
						SingleEvalCache[static_cast<size_t>(i)][static_cast<size_t>(a)] =
							FHandEvaluator::EvaluateArenaScore(Arena.PublicCards, Temp, Arena.RevealedEffectId, Arena.bEffectRevealed);
					}
				}
			}

			FMasterBoardEval BestPlan;

			auto ConsiderCandidate = [&](
				const std::array<FScoreBreakdown, kArenaCount>& CandScores,
				const std::array<int32_t, kArenaCount>& CandCounts,
				const std::array<std::vector<FCardInstance>, kArenaCount>& CandCards,
				int32_t FirstCardId,
				int32_t FirstArenaIdx,
				int32_t JokersSpent,
				bool bExtraPlayTriggered,
				const std::array<bool, kMaxHandSize>& UsedMask)
			{
				int32_t RawGain = 0;
				const int32_t Score = EvaluateMasterFromArenaScores(
					Obs, CandScores, CandCounts, BaseScores, CandCards, JokersSpent, bExtraPlayTriggered, RawGain);

				const bool bBetter = (Score > BestPlan.StrategicScore) ||
					(Score == BestPlan.StrategicScore &&
						(FirstCardId < BestPlan.FirstCardId ||
							(FirstCardId == BestPlan.FirstCardId && FirstArenaIdx < BestPlan.FirstArenaIdx)));
				if (bBetter)
				{
					BestPlan.StrategicScore = Score;
					BestPlan.RawPointGain = RawGain;
					BestPlan.FirstCardId = FirstCardId;
					BestPlan.FirstArenaIdx = FirstArenaIdx;
					BestPlan.UsedHandMask = UsedMask;
				}
			};

			for (int32_t i1 = 0; i1 < HandSize && i1 < kMaxHandSize; ++i1)
			{
				const FCardInstance& C1 = Obs.AIHand[static_cast<size_t>(i1)];
				const int32_t J1 = IsJoker(C1) ? 1 : 0;

				for (int32_t a1 = 0; a1 < kArenaCount; ++a1)
				{
					if (BaseSlotCounts[static_cast<size_t>(a1)] >= kMaxCommittedPerArenaPerSide)
					{
						continue;
					}

					auto Cards1 = BaseArenaCards;
					Cards1[static_cast<size_t>(a1)].push_back(C1);
					auto Counts1 = BaseSlotCounts;
					Counts1[static_cast<size_t>(a1)]++;
					auto Scores1 = BaseScores;
					Scores1[static_cast<size_t>(a1)] = SingleEvalCache[static_cast<size_t>(i1)][static_cast<size_t>(a1)];

					const bool bEP1 = IsArenaAvailableForExtraPlay(Obs, a1, 0);
					const int32_t EffectivePlays = PlaysLeft + (bEP1 ? kExtraPlayBonus : 0);

					std::array<bool, kMaxHandSize> Mask1 = {};
					Mask1[static_cast<size_t>(i1)] = true;

					if (EffectivePlays == 1 || HandSize == 1)
					{
						ConsiderCandidate(Scores1, Counts1, Cards1, C1.CardId, a1, J1, bEP1, Mask1);
						continue;
					}

					bool bFoundSecond = false;
					for (int32_t i2 = 0; i2 < HandSize && i2 < kMaxHandSize; ++i2)
					{
						if (i2 == i1) continue;
						if (i2 < i1 && !bEP1) continue;

						const FCardInstance& C2 = Obs.AIHand[static_cast<size_t>(i2)];
						const int32_t J2 = J1 + (IsJoker(C2) ? 1 : 0);

						for (int32_t a2 = 0; a2 < kArenaCount; ++a2)
						{
							if (Counts1[static_cast<size_t>(a2)] >= kMaxCommittedPerArenaPerSide)
							{
								continue;
							}
							bFoundSecond = true;

							auto Cards2 = Cards1;
							Cards2[static_cast<size_t>(a2)].push_back(C2);
							auto Counts2 = Counts1;
							Counts2[static_cast<size_t>(a2)]++;
							auto Scores2 = Scores1;

							// Fast incremental reuse! If a2 != a1, simply reuse SingleEvalCache[i2][a2]!
							if (a2 != a1)
							{
								Scores2[static_cast<size_t>(a2)] = SingleEvalCache[static_cast<size_t>(i2)][static_cast<size_t>(a2)];
							}
							else
							{
								const FPublicArenaView& A2 = Obs.Arenas[static_cast<size_t>(a2)];
								Scores2[static_cast<size_t>(a2)] = FHandEvaluator::EvaluateArenaScore(
									A2.PublicCards, Cards2[static_cast<size_t>(a2)], A2.RevealedEffectId, A2.bEffectRevealed);
							}

							const bool bEP2 = bEP1 || IsArenaAvailableForExtraPlay(Obs, a2, (a2 == a1) ? 1 : 0);
							const int32_t EffectivePlays2 = PlaysLeft + (bEP2 ? kExtraPlayBonus : 0);

							auto Mask2 = Mask1;
							Mask2[static_cast<size_t>(i2)] = true;

							if (EffectivePlays2 >= 3 && HandSize >= 3)
							{
								int32_t BestC3Delta = std::numeric_limits<int32_t>::min();
								int32_t BestI3 = -1;
								int32_t BestA3 = -1;
								FScoreBreakdown BestScore3;

								for (int32_t i3 = 0; i3 < HandSize && i3 < kMaxHandSize; ++i3)
								{
									if (i3 == i1 || i3 == i2) continue;
									const FCardInstance& C3 = Obs.AIHand[static_cast<size_t>(i3)];
									for (int32_t a3 = 0; a3 < kArenaCount; ++a3)
									{
										if (Counts2[static_cast<size_t>(a3)] >= kMaxCommittedPerArenaPerSide) continue;
										FScoreBreakdown After3;
										if (a3 != a1 && a3 != a2)
										{
											After3 = SingleEvalCache[static_cast<size_t>(i3)][static_cast<size_t>(a3)];
										}
										else
										{
											auto Temp3 = Cards2[static_cast<size_t>(a3)];
											Temp3.push_back(C3);
											const FPublicArenaView& A3 = Obs.Arenas[static_cast<size_t>(a3)];
											After3 = FHandEvaluator::EvaluateArenaScore(
												A3.PublicCards, Temp3, A3.RevealedEffectId, A3.bEffectRevealed);
										}
										const int32_t Delta3 = After3.TotalScore - Scores2[static_cast<size_t>(a3)].TotalScore;
										if (Delta3 > BestC3Delta)
										{
											BestC3Delta = Delta3;
											BestI3 = i3;
											BestA3 = a3;
											BestScore3 = After3;
										}
									}
								}

								if (BestI3 >= 0 && BestA3 >= 0)
								{
									auto Cards3 = Cards2;
									Cards3[static_cast<size_t>(BestA3)].push_back(Obs.AIHand[static_cast<size_t>(BestI3)]);
									auto Counts3 = Counts2;
									Counts3[static_cast<size_t>(BestA3)]++;
									auto Scores3 = Scores2;
									Scores3[static_cast<size_t>(BestA3)] = BestScore3;
									auto Mask3 = Mask2;
									Mask3[static_cast<size_t>(BestI3)] = true;
									const int32_t J3 = J2 + (IsJoker(Obs.AIHand[static_cast<size_t>(BestI3)]) ? 1 : 0);
									ConsiderCandidate(Scores3, Counts3, Cards3, C1.CardId, a1, J3, true, Mask3);
									continue;
								}
							}

							ConsiderCandidate(Scores2, Counts2, Cards2, C1.CardId, a1, J2, bEP2, Mask2);
						}
					}

					if (!bFoundSecond)
					{
						ConsiderCandidate(Scores1, Counts1, Cards1, C1.CardId, a1, J1, bEP1, Mask1);
					}
				}
			}

			return BestPlan;
		}

		FAIDecisionAction ChooseMasterAction(const FAIObservationView& Obs)
		{
			const FMasterBoardEval BestPlan = SearchBestMasterPlan(Obs);

			if (Obs.AIStagedPlays.empty() &&
				Obs.AISwapsRemaining > 0 &&
				Obs.DeckRemainingCount > 0 &&
				Obs.AIHand.size() >= 2)
			{
				const int32_t SwapCeilingThreshold = (Obs.TurnNumber >= 3) ? 46 : 36;
				const bool bComboIsWeak = (BestPlan.RawPointGain < SwapCeilingThreshold);

				int32_t DeadCardId = -1;
				int32_t LowestUtility = std::numeric_limits<int32_t>::max();

				for (int32_t idx = 0; idx < static_cast<int32_t>(Obs.AIHand.size()); ++idx)
				{
					const FCardInstance& Card = Obs.AIHand[static_cast<size_t>(idx)];
					if (IsJoker(Card)) continue;

					int32_t BestSingleDelta = 0;
					for (int32_t a = 0; a < kArenaCount; ++a)
					{
						const auto& Arena = Obs.Arenas[static_cast<size_t>(a)];
						auto Cards = BuildAICurrentArenaCards(Obs, a);
						if (static_cast<int32_t>(Cards.size()) >= kMaxCommittedPerArenaPerSide) continue;
						const int32_t B = FHandEvaluator::EvaluateArenaScore(Arena.PublicCards, Cards, Arena.RevealedEffectId, Arena.bEffectRevealed).TotalScore;
						Cards.push_back(Card);
						const int32_t A = FHandEvaluator::EvaluateArenaScore(Arena.PublicCards, Cards, Arena.RevealedEffectId, Arena.bEffectRevealed).TotalScore;
						BestSingleDelta = std::max(BestSingleDelta, A - B);
					}

					const bool bUsedInBest = (idx < kMaxHandSize) && BestPlan.UsedHandMask[static_cast<size_t>(idx)];
					const int32_t Utility = BestSingleDelta + (bUsedInBest ? 30 : 0);
					if (Utility < LowestUtility || (Utility == LowestUtility && Card.CardId < DeadCardId))
					{
						LowestUtility = Utility;
						DeadCardId = Card.CardId;
					}
				}

				const bool bAbundantSwaps = (Obs.AISwapsRemaining >= std::max(2, Obs.TotalTurns - Obs.TurnNumber + 1));
				if (DeadCardId >= 0 && (bComboIsWeak || (bAbundantSwaps && LowestUtility <= 8)))
				{
					return FAIDecisionAction{EAIActionType::SwapCard, DeadCardId, -1};
				}
			}

			if (BestPlan.FirstCardId >= 0 && BestPlan.FirstArenaIdx >= 0)
			{
				return FAIDecisionAction{EAIActionType::StageCard, BestPlan.FirstCardId, BestPlan.FirstArenaIdx};
			}
			return FAIDecisionAction{EAIActionType::EndTurn, -1, -1};
		}
	} // namespace

	FAIDecisionAction FFoolCardsAI::ChooseNextAction(
		const FAIObservationView& Observation,
		FDeterministicRng& AiRng,
		EAIDifficulty Difficulty)
	{
		if (Observation.AIRemainingPlaysThisTurn <= 0 || Observation.AIHand.empty())
		{
			return FAIDecisionAction{EAIActionType::EndTurn, -1, -1};
		}

		switch (Difficulty)
		{
		case EAIDifficulty::Casual:
			return ChooseCasualAction(Observation, AiRng);
		case EAIDifficulty::Master:
			return ChooseMasterAction(Observation);
		case EAIDifficulty::Standard:
		default:
			return ChooseStandardAction(Observation, AiRng);
		}
	}
}
