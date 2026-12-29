#include "Rules/FoolCardsHandEvaluator.h"

#include <algorithm>
#include <array>

namespace FoolCards::Core
{
	namespace
	{
		struct FConcreteCard
		{
			int32_t OriginalCardId = -1;
			ESuit EffectiveSuit = ESuit::Swords;
			ERank EffectiveRank = ERank::None;
			bool bFromJoker = false;
		};

		int32_t ComputePairFamilyEffectBonus(EHandRank HandRank, bool bPairFamilyEffectActive)
		{
			if (!bPairFamilyEffectActive)
			{
				return 0;
			}
			if (HandRank == EHandRank::OnePair ||
				HandRank == EHandRank::TwoPair ||
				HandRank == EHandRank::ThreeOfAKind)
			{
				return 20;
			}
			return 0;
		}

		// Compares lexicographically two integer vectors: >0 if A > B, <0 if A < B, 0 if equal
		int32_t CompareVectorsDesc(const std::vector<int32_t>& A, const std::vector<int32_t>& B)
		{
			const size_t Count = std::min(A.size(), B.size());
			for (size_t i = 0; i < Count; ++i)
			{
				if (A[i] != B[i])
				{
					return (A[i] > B[i]) ? 1 : -1;
				}
			}
			if (A.size() != B.size())
			{
				return (A.size() > B.size()) ? 1 : -1;
			}
			return 0;
		}

		int32_t CompareVectorsAsc(const std::vector<int32_t>& A, const std::vector<int32_t>& B)
		{
			const size_t Count = std::min(A.size(), B.size());
			for (size_t i = 0; i < Count; ++i)
			{
				if (A[i] != B[i])
				{
					return (A[i] < B[i]) ? 1 : -1;
				}
			}
			if (A.size() != B.size())
			{
				return (A.size() < B.size()) ? 1 : -1;
			}
			return 0;
		}

		FHandEvaluation MakeEvaluationFromCards(
			EHandRank Rank,
			const std::vector<FConcreteCard>& Contributing,
			const std::vector<int32_t>& CustomRanksDesc,
			const std::vector<int32_t>& SubsetCardIds,
			const std::vector<FWildcardAssignment>& Wildcards,
			bool bPairFamilyEffectActive)
		{
			FHandEvaluation Eval;
			Eval.HandRank = Rank;
			Eval.HandBaseBonus = GetHandBaseBonus(Rank);
			Eval.HandEffectBonus = ComputePairFamilyEffectBonus(Rank, bPairFamilyEffectActive);
			Eval.BestSubsetCardIds = SubsetCardIds;
			Eval.WildcardAssignments = Wildcards;
			Eval.TieBreakRanks = CustomRanksDesc;

			Eval.ContributingCardIds.reserve(Contributing.size());
			Eval.TieBreakSuitPrios.reserve(Contributing.size());
			Eval.TieBreakInstanceIds.reserve(Contributing.size());

			for (const FConcreteCard& Card : Contributing)
			{
				Eval.ContributingCardIds.push_back(Card.OriginalCardId);
				Eval.TieBreakSuitPrios.push_back(GetSuitPriority(Card.EffectiveSuit));
				Eval.TieBreakInstanceIds.push_back(Card.OriginalCardId);
			}
			std::sort(Eval.TieBreakInstanceIds.begin(), Eval.TieBreakInstanceIds.end());
			return Eval;
		}

		// Returns the best card in Concrete matching TargetRank (and optional TargetSuit if >= 0)
		// Ordered by highest suit priority, then lowest OriginalCardId.
		const FConcreteCard* FindBestCardByRank(
			const std::vector<FConcreteCard>& Concrete,
			int32_t TargetRank,
			int32_t RequiredSuit = -1)
		{
			const FConcreteCard* Best = nullptr;
			for (const FConcreteCard& C : Concrete)
			{
				if (static_cast<int32_t>(C.EffectiveRank) != TargetRank)
				{
					continue;
				}
				if (RequiredSuit >= 0 && static_cast<int32_t>(C.EffectiveSuit) != RequiredSuit)
				{
					continue;
				}
				if (!Best)
				{
					Best = &C;
				}
				else
				{
					const int32_t PrioC = GetSuitPriority(C.EffectiveSuit);
					const int32_t PrioB = GetSuitPriority(Best->EffectiveSuit);
					if (PrioC > PrioB || (PrioC == PrioB && C.OriginalCardId < Best->OriginalCardId))
					{
						Best = &C;
					}
				}
			}
			return Best;
		}

		// Evaluates a concrete set of 1..5 distinct standard cards (wildcards already resolved).
		FHandEvaluation EvaluateConcreteCards(
			const std::vector<FConcreteCard>& Concrete,
			const std::vector<int32_t>& SubsetCardIds,
			const std::vector<FWildcardAssignment>& Wildcards,
			bool bStraight4,
			bool bFlush4,
			bool bPairFamilyEffectActive)
		{
			const int32_t K = static_cast<int32_t>(Concrete.size());
			std::array<int32_t, 14> RankCount{};
			std::array<int32_t, 4> SuitCount{};
			std::array<uint32_t, 4> SuitMask{};
			uint32_t AllMask = 0;

			for (const FConcreteCard& C : Concrete)
			{
				const int32_t R = static_cast<int32_t>(C.EffectiveRank);
				const int32_t S = static_cast<int32_t>(C.EffectiveSuit);
				if (R < 1 || R > 13 || S < 0 || S > 3)
				{
					continue;
				}
				RankCount[static_cast<size_t>(R)]++;
				SuitCount[static_cast<size_t>(S)]++;
				SuitMask[static_cast<size_t>(S)] |= (1U << R);
				AllMask |= (1U << R);
				if (R == 1)
				{
					// High Ace bit (14) ONLY for 10-J-Q-K-A and J-Q-K-A (no wrap-around)
					SuitMask[static_cast<size_t>(S)] |= (1U << 14);
					AllMask |= (1U << 14);
				}
			}

			FHandEvaluation Best;
			Best.BestSubsetCardIds = SubsetCardIds;
			Best.WildcardAssignments = Wildcards;

			auto Consider = [&](const FHandEvaluation& Candidate)
			{
				if (FHandEvaluator::IsBetterHandEvaluation(Candidate, Best))
				{
					Best = Candidate;
				}
			};

			// Helper for scanning straights without wrap-around (High down to ReqLen)
			// Allowed sequences:
			//   ReqLen=5 -> 14(10-J-Q-K-A), 13(9-10-J-Q-K), ..., 5(A-2-3-4-5)
			//   ReqLen=4 -> 14(J-Q-K-A),    13(10-J-Q-K),   ..., 4(A-2-3-4)
			auto TryStraight = [&](EHandRank TargetHandRank, int32_t ReqLen, bool bRequireSameSuit, bool bRequireRoyalOnly)
			{
				if (K < ReqLen)
				{
					return;
				}
				const int32_t MinHigh = bRequireRoyalOnly ? 14 : ReqLen;
				for (int32_t High = 14; High >= MinHigh; --High)
				{
					uint32_t NeededMask = 0;
					for (int32_t Step = 0; Step < ReqLen; ++Step)
					{
						NeededMask |= (1U << (High - Step));
					}

					if (bRequireSameSuit)
					{
						for (int32_t SuitIdx = 0; SuitIdx < 4; ++SuitIdx)
						{
							if ((SuitMask[static_cast<size_t>(SuitIdx)] & NeededMask) == NeededMask)
							{
								std::vector<FConcreteCard> Contrib;
								std::vector<int32_t> RanksDesc;
								Contrib.reserve(static_cast<size_t>(ReqLen));
								RanksDesc.reserve(static_cast<size_t>(ReqLen));
								for (int32_t Step = 0; Step < ReqLen; ++Step)
								{
									const int32_t LogicalRank = High - Step;
									const int32_t CardRank = (LogicalRank == 14) ? 1 : LogicalRank;
									const FConcreteCard* CardPtr = FindBestCardByRank(Concrete, CardRank, SuitIdx);
									if (CardPtr)
									{
										Contrib.push_back(*CardPtr);
										RanksDesc.push_back(LogicalRank);
									}
								}
								if (static_cast<int32_t>(Contrib.size()) == ReqLen)
								{
									Consider(MakeEvaluationFromCards(
										TargetHandRank, Contrib, RanksDesc, SubsetCardIds, Wildcards, bPairFamilyEffectActive));
								}
							}
						}
					}
					else
					{
						if ((AllMask & NeededMask) == NeededMask)
						{
							std::vector<FConcreteCard> Contrib;
							std::vector<int32_t> RanksDesc;
							Contrib.reserve(static_cast<size_t>(ReqLen));
							RanksDesc.reserve(static_cast<size_t>(ReqLen));
							for (int32_t Step = 0; Step < ReqLen; ++Step)
							{
								const int32_t LogicalRank = High - Step;
								const int32_t CardRank = (LogicalRank == 14) ? 1 : LogicalRank;
								const FConcreteCard* CardPtr = FindBestCardByRank(Concrete, CardRank, -1);
								if (CardPtr)
								{
									Contrib.push_back(*CardPtr);
									RanksDesc.push_back(LogicalRank);
								}
							}
							if (static_cast<int32_t>(Contrib.size()) == ReqLen)
							{
								Consider(MakeEvaluationFromCards(
									TargetHandRank, Contrib, RanksDesc, SubsetCardIds, Wildcards, bPairFamilyEffectActive));
							}
						}
					}
				}
			};

			// 1. Perfect Same-Suit Straight (Fixed 5 cards: 10-J-Q-K-A same suit; NEVER reduced by EFF_STRAIGHT_4)
			TryStraight(EHandRank::PerfectSameSuitStraight, 5, true, true);

			// 2. Perfect Straight (Fixed 5 cards: 10-J-Q-K-A any suit; NEVER reduced by EFF_STRAIGHT_4)
			TryStraight(EHandRank::PerfectStraight, 5, false, true);

			// 3. Same-Suit Straight (5 cards, or 4 cards under EFF_STRAIGHT_4; NOT affected by EFF_FLUSH_4)
			TryStraight(EHandRank::SameSuitStraight, bStraight4 ? 4 : 5, true, false);

			// 4. Four of a Kind (4+ cards)
			if (K >= 4)
			{
				for (int32_t R = 13; R >= 1; --R)
				{
					if (RankCount[static_cast<size_t>(R)] >= 4)
					{
						std::vector<FConcreteCard> Contrib;
						for (const FConcreteCard& C : Concrete)
						{
							if (static_cast<int32_t>(C.EffectiveRank) == R)
							{
								Contrib.push_back(C);
							}
						}
						std::sort(Contrib.begin(), Contrib.end(), [](const FConcreteCard& A, const FConcreteCard& B)
						{
							const int32_t PA = GetSuitPriority(A.EffectiveSuit);
							const int32_t PB = GetSuitPriority(B.EffectiveSuit);
							return PA != PB ? PA > PB : A.OriginalCardId < B.OriginalCardId;
						});
						Contrib.resize(4);
						Consider(MakeEvaluationFromCards(
							EHandRank::FourOfAKind, Contrib, {R, R, R, R}, SubsetCardIds, Wildcards, bPairFamilyEffectActive));
						break;
					}
				}
			}

			// 5. Flush (5 cards, or 4 cards under EFF_FLUSH_4)
			{
				const int32_t FlushReqLen = bFlush4 ? 4 : 5;
				if (K >= FlushReqLen)
				{
					for (int32_t SuitIdx = 0; SuitIdx < 4; ++SuitIdx)
					{
						if (SuitCount[static_cast<size_t>(SuitIdx)] >= FlushReqLen)
						{
							std::vector<FConcreteCard> Contrib;
							for (const FConcreteCard& C : Concrete)
							{
								if (static_cast<int32_t>(C.EffectiveSuit) == SuitIdx)
								{
									Contrib.push_back(C);
								}
							}
							std::sort(Contrib.begin(), Contrib.end(), [](const FConcreteCard& A, const FConcreteCard& B)
							{
								const int32_t RA = static_cast<int32_t>(A.EffectiveRank);
								const int32_t RB = static_cast<int32_t>(B.EffectiveRank);
								return RA != RB ? RA > RB : A.OriginalCardId < B.OriginalCardId;
							});
							std::vector<int32_t> RanksDesc;
							RanksDesc.reserve(Contrib.size());
							for (const FConcreteCard& C : Contrib)
							{
								RanksDesc.push_back(static_cast<int32_t>(C.EffectiveRank));
							}
							Consider(MakeEvaluationFromCards(
								EHandRank::Flush, Contrib, RanksDesc, SubsetCardIds, Wildcards, bPairFamilyEffectActive));
						}
					}
				}
			}

			// 6. Straight (5 cards, or 4 cards under EFF_STRAIGHT_4)
			TryStraight(EHandRank::Straight, bStraight4 ? 4 : 5, false, false);

			// 7. Full House (Fixed 5 cards: 3 + 2)
			if (K == 5)
			{
				int32_t Rank3 = 0;
				int32_t Rank2 = 0;
				for (int32_t R = 13; R >= 1; --R)
				{
					if (RankCount[static_cast<size_t>(R)] == 3)
					{
						Rank3 = R;
					}
					else if (RankCount[static_cast<size_t>(R)] == 2)
					{
						Rank2 = R;
					}
				}
				if (Rank3 > 0 && Rank2 > 0)
				{
					std::vector<FConcreteCard> Contrib;
					auto AppendByRank = [&](int32_t TargetR)
					{
						std::vector<FConcreteCard> Bucket;
						for (const FConcreteCard& C : Concrete)
						{
							if (static_cast<int32_t>(C.EffectiveRank) == TargetR)
							{
								Bucket.push_back(C);
							}
						}
						std::sort(Bucket.begin(), Bucket.end(), [](const FConcreteCard& A, const FConcreteCard& B)
						{
							const int32_t PA = GetSuitPriority(A.EffectiveSuit);
							const int32_t PB = GetSuitPriority(B.EffectiveSuit);
							return PA != PB ? PA > PB : A.OriginalCardId < B.OriginalCardId;
						});
						Contrib.insert(Contrib.end(), Bucket.begin(), Bucket.end());
					};
					AppendByRank(Rank3);
					AppendByRank(Rank2);
					Consider(MakeEvaluationFromCards(
						EHandRank::FullHouse, Contrib, {Rank3, Rank3, Rank3, Rank2, Rank2},
						SubsetCardIds, Wildcards, bPairFamilyEffectActive));
				}
			}

			// 8. Three of a Kind (3+ cards)
			if (K >= 3)
			{
				for (int32_t R = 13; R >= 1; --R)
				{
					if (RankCount[static_cast<size_t>(R)] >= 3)
					{
						std::vector<FConcreteCard> Contrib;
						for (const FConcreteCard& C : Concrete)
						{
							if (static_cast<int32_t>(C.EffectiveRank) == R)
							{
								Contrib.push_back(C);
							}
						}
						std::sort(Contrib.begin(), Contrib.end(), [](const FConcreteCard& A, const FConcreteCard& B)
						{
							const int32_t PA = GetSuitPriority(A.EffectiveSuit);
							const int32_t PB = GetSuitPriority(B.EffectiveSuit);
							return PA != PB ? PA > PB : A.OriginalCardId < B.OriginalCardId;
						});
						Contrib.resize(3);
						Consider(MakeEvaluationFromCards(
							EHandRank::ThreeOfAKind, Contrib, {R, R, R}, SubsetCardIds, Wildcards, bPairFamilyEffectActive));
						break;
					}
				}
			}

			// 9. Two Pair (4+ cards)
			if (K >= 4)
			{
				std::vector<int32_t> Pairs;
				for (int32_t R = 13; R >= 1; --R)
				{
					if (RankCount[static_cast<size_t>(R)] >= 2)
					{
						Pairs.push_back(R);
					}
				}
				if (Pairs.size() >= 2)
				{
					const int32_t HighP = Pairs[0];
					const int32_t LowP = Pairs[1];
					std::vector<FConcreteCard> Contrib;
					auto AppendTop2 = [&](int32_t TargetR)
					{
						std::vector<FConcreteCard> Bucket;
						for (const FConcreteCard& C : Concrete)
						{
							if (static_cast<int32_t>(C.EffectiveRank) == TargetR)
							{
								Bucket.push_back(C);
							}
						}
						std::sort(Bucket.begin(), Bucket.end(), [](const FConcreteCard& A, const FConcreteCard& B)
						{
							const int32_t PA = GetSuitPriority(A.EffectiveSuit);
							const int32_t PB = GetSuitPriority(B.EffectiveSuit);
							return PA != PB ? PA > PB : A.OriginalCardId < B.OriginalCardId;
						});
						Bucket.resize(2);
						Contrib.insert(Contrib.end(), Bucket.begin(), Bucket.end());
					};
					AppendTop2(HighP);
					AppendTop2(LowP);
					Consider(MakeEvaluationFromCards(
						EHandRank::TwoPair, Contrib, {HighP, HighP, LowP, LowP}, SubsetCardIds, Wildcards, bPairFamilyEffectActive));
				}
			}

			// 10. One Pair (2+ cards)
			if (K >= 2)
			{
				for (int32_t R = 13; R >= 1; --R)
				{
					if (RankCount[static_cast<size_t>(R)] >= 2)
					{
						std::vector<FConcreteCard> Contrib;
						for (const FConcreteCard& C : Concrete)
						{
							if (static_cast<int32_t>(C.EffectiveRank) == R)
							{
								Contrib.push_back(C);
							}
						}
						std::sort(Contrib.begin(), Contrib.end(), [](const FConcreteCard& A, const FConcreteCard& B)
						{
							const int32_t PA = GetSuitPriority(A.EffectiveSuit);
							const int32_t PB = GetSuitPriority(B.EffectiveSuit);
							return PA != PB ? PA > PB : A.OriginalCardId < B.OriginalCardId;
						});
						Contrib.resize(2);
						Consider(MakeEvaluationFromCards(
							EHandRank::OnePair, Contrib, {R, R}, SubsetCardIds, Wildcards, bPairFamilyEffectActive));
						break;
					}
				}
			}

			return Best;
		}

		// Evaluates one subset of size <= 5, exhaustively searching all legal non-duplicating wildcard targets.
		FHandEvaluation EvaluateSubset(
			const std::vector<FCardInstance>& Subset,
			bool bStraight4,
			bool bFlush4,
			bool bPairFamilyEffectActive)
		{
			std::vector<FConcreteCard> Normals;
			std::vector<FCardInstance> Jokers;
			std::vector<int32_t> SubsetCardIds;
			SubsetCardIds.reserve(Subset.size());

			uint64_t UsedStandardMask = 0;

			for (const FCardInstance& Card : Subset)
			{
				SubsetCardIds.push_back(Card.CardId);
				if (IsJoker(Card))
				{
					Jokers.push_back(Card);
				}
				else
				{
					Normals.push_back(FConcreteCard{Card.CardId, Card.Suit, Card.Rank, false});
					const int32_t Idx = GetStandardCardIndex(Card.Suit, Card.Rank);
					if (Idx >= 0)
					{
						UsedStandardMask |= (1ULL << Idx);
					}
				}
			}

			std::sort(SubsetCardIds.begin(), SubsetCardIds.end());
			std::sort(Jokers.begin(), Jokers.end(), [](const FCardInstance& A, const FCardInstance& B)
			{
				return A.CardId < B.CardId;
			});

			// 0 Jokers
			if (Jokers.empty())
			{
				return EvaluateConcreteCards(Normals, SubsetCardIds, {}, bStraight4, bFlush4, bPairFamilyEffectActive);
			}

			// Precompute all unused standard cards (0..51) sorted by (Rank desc, SuitPriority desc)
			std::vector<int32_t> AvailableStandardIds;
			AvailableStandardIds.reserve(kStandardCardCount);
			for (int32_t R = 13; R >= 1; --R)
			{
				for (int32_t S = 0; S < 4; ++S)
				{
					const int32_t Idx = S * 13 + (R - 1);
					if ((UsedStandardMask & (1ULL << Idx)) == 0)
					{
						AvailableStandardIds.push_back(Idx);
					}
				}
			}

			FHandEvaluation Best;
			Best.BestSubsetCardIds = SubsetCardIds;

			// 1 Joker
			if (Jokers.size() == 1)
			{
				std::vector<FConcreteCard> Work = Normals;
				Work.push_back(FConcreteCard{Jokers[0].CardId, ESuit::Swords, ERank::Ace, true});
				std::vector<FWildcardAssignment> Wilds(1);
				Wilds[0].OriginalCardId = Jokers[0].CardId;

				for (const int32_t StdIdx : AvailableStandardIds)
				{
					const ESuit TargetSuit = static_cast<ESuit>(StdIdx / 13);
					const ERank TargetRank = static_cast<ERank>((StdIdx % 13) + 1);
					Work.back().EffectiveSuit = TargetSuit;
					Work.back().EffectiveRank = TargetRank;
					Wilds[0].AssignedSuit = TargetSuit;
					Wilds[0].AssignedRank = TargetRank;

					FHandEvaluation Candidate = EvaluateConcreteCards(
						Work, SubsetCardIds, Wilds, bStraight4, bFlush4, bPairFamilyEffectActive);
					if (FHandEvaluator::IsBetterHandEvaluation(Candidate, Best))
					{
						Best = std::move(Candidate);
					}
				}
				return Best;
			}

			// 2 Jokers (G0-06: both jokers active, strictly distinct targets, zero duplication with existing entity cards)
			std::vector<FConcreteCard> Work = Normals;
			Work.push_back(FConcreteCard{Jokers[0].CardId, ESuit::Swords, ERank::Ace, true});
			Work.push_back(FConcreteCard{Jokers[1].CardId, ESuit::Swords, ERank::Ace, true});
			std::vector<FWildcardAssignment> Wilds(2);
			Wilds[0].OriginalCardId = Jokers[0].CardId;
			Wilds[1].OriginalCardId = Jokers[1].CardId;

			const size_t AvailCount = AvailableStandardIds.size();
			for (size_t i = 0; i < AvailCount; ++i)
			{
				const int32_t IdxA = AvailableStandardIds[i];
				const ESuit SuitA = static_cast<ESuit>(IdxA / 13);
				const ERank RankA = static_cast<ERank>((IdxA % 13) + 1);
				Work[Normals.size()].EffectiveSuit = SuitA;
				Work[Normals.size()].EffectiveRank = RankA;
				Wilds[0].AssignedSuit = SuitA;
				Wilds[0].AssignedRank = RankA;

				for (size_t j = i + 1; j < AvailCount; ++j)
				{
					const int32_t IdxB = AvailableStandardIds[j];
					const ESuit SuitB = static_cast<ESuit>(IdxB / 13);
					const ERank RankB = static_cast<ERank>((IdxB % 13) + 1);
					Work[Normals.size() + 1].EffectiveSuit = SuitB;
					Work[Normals.size() + 1].EffectiveRank = RankB;
					Wilds[1].AssignedSuit = SuitB;
					Wilds[1].AssignedRank = RankB;

					FHandEvaluation Candidate = EvaluateConcreteCards(
						Work, SubsetCardIds, Wilds, bStraight4, bFlush4, bPairFamilyEffectActive);
					if (FHandEvaluator::IsBetterHandEvaluation(Candidate, Best))
					{
						Best = std::move(Candidate);
					}
				}
			}

			return Best;
		}
	} // namespace

	bool FHandEvaluator::IsBetterHandEvaluation(const FHandEvaluation& Candidate, const FHandEvaluation& Best)
	{
		// Level 1: Total hand contribution (Base hand bonus + hand-linked arena effect bonus) descending
		const int32_t CandContrib = Candidate.HandBaseBonus + Candidate.HandEffectBonus;
		const int32_t BestContrib = Best.HandBaseBonus + Best.HandEffectBonus;
		if (CandContrib != BestContrib)
		{
			return CandContrib > BestContrib;
		}

		// Level 2: Fixed 10-hand tier rank descending (PerfectSameSuitStraight=10 > ... > OnePair=1 > None=0)
		const uint8_t CandTier = static_cast<uint8_t>(Candidate.HandRank);
		const uint8_t BestTier = static_cast<uint8_t>(Best.HandRank);
		if (CandTier != BestTier)
		{
			return CandTier > BestTier;
		}

		// If both are None, prefer lexicographically smallest subset for determinism
		if (Candidate.HandRank == EHandRank::None)
		{
			if (Best.BestSubsetCardIds.empty() && !Candidate.BestSubsetCardIds.empty())
			{
				return true;
			}
			return CompareVectorsAsc(Candidate.BestSubsetCardIds, Best.BestSubsetCardIds) > 0;
		}

		// Level 3: Contributing card ranks descending (high straights use A=14)
		const int32_t RankCmp = CompareVectorsDesc(Candidate.TieBreakRanks, Best.TieBreakRanks);
		if (RankCmp != 0)
		{
			return RankCmp > 0;
		}

		// Level 4a: Suit priority order (Swords > Cups > Wands > Stars) descending
		const int32_t SuitCmp = CompareVectorsDesc(Candidate.TieBreakSuitPrios, Best.TieBreakSuitPrios);
		if (SuitCmp != 0)
		{
			return SuitCmp > 0;
		}

		// Level 4b: Contributing CardInstanceIds ascending (absolute total determinism)
		const int32_t IdCmp = CompareVectorsAsc(Candidate.TieBreakInstanceIds, Best.TieBreakInstanceIds);
		if (IdCmp != 0)
		{
			return IdCmp > 0;
		}

		// Level 4c: Fallback on subset IDs ascending
		return CompareVectorsAsc(Candidate.BestSubsetCardIds, Best.BestSubsetCardIds) > 0;
	}

	FHandEvaluation FHandEvaluator::EvaluateBestHand(
		const std::vector<FCardInstance>& Pool,
		EArenaEffectId ArenaEffect,
		bool bEffectRevealed)
	{
		if (Pool.empty())
		{
			return FHandEvaluation{};
		}

		const bool bStraight4 = bEffectRevealed && (ArenaEffect == EArenaEffectId::Straight4);
		const bool bFlush4 = bEffectRevealed && (ArenaEffect == EArenaEffectId::Flush4);
		const bool bPairFamily = bEffectRevealed && (ArenaEffect == EArenaEffectId::PairFamilyBonus);

		if (Pool.size() <= 5)
		{
			return EvaluateSubset(Pool, bStraight4, bFlush4, bPairFamily);
		}

		// G0-04: Enumerate all 5-card subsets when |Pool| > 5
		const size_t N = Pool.size();
		FHandEvaluation Best;
		bool bHasBest = false;
		std::vector<FCardInstance> Subset(5);

		for (size_t a = 0; a + 4 < N; ++a)
		{
			Subset[0] = Pool[a];
			for (size_t b = a + 1; b + 3 < N; ++b)
			{
				Subset[1] = Pool[b];
				for (size_t c = b + 1; c + 2 < N; ++c)
				{
					Subset[2] = Pool[c];
					for (size_t d = c + 1; d + 1 < N; ++d)
					{
						Subset[3] = Pool[d];
						for (size_t e = d + 1; e < N; ++e)
						{
							Subset[4] = Pool[e];
							FHandEvaluation Candidate = EvaluateSubset(Subset, bStraight4, bFlush4, bPairFamily);
							if (!bHasBest || IsBetterHandEvaluation(Candidate, Best))
							{
								Best = std::move(Candidate);
								bHasBest = true;
							}
						}
					}
				}
			}
		}

		return Best;
	}

	FScoreBreakdown FHandEvaluator::EvaluateArenaScore(
		const std::vector<FCardInstance>& PublicCards,
		const std::vector<FCardInstance>& CommittedCards,
		EArenaEffectId ArenaEffect,
		bool bEffectRevealed)
	{
		FScoreBreakdown Result;

		// G0-03: Side must commit >= 1 card to activate scoring in this arena
		if (CommittedCards.empty())
		{
			Result.bActivated = false;
			return Result;
		}

		Result.bActivated = true;

		std::vector<FCardInstance> Pool;
		Pool.reserve(PublicCards.size() + CommittedCards.size());
		Pool.insert(Pool.end(), PublicCards.begin(), PublicCards.end());
		Pool.insert(Pool.end(), CommittedCards.begin(), CommittedCards.end());

		// 1. Base Card Points across ALL entity cards in Pool (G0-03, G0-05, G0-06)
		std::vector<int32_t> PointCardIds;
		PointCardIds.reserve(Pool.size());
		for (const FCardInstance& Card : Pool)
		{
			const int32_t Pts = GetBasePoints(Card.Rank);
			Result.BaseCardPoints += Pts;
			if (Pts > 0)
			{
				PointCardIds.push_back(Card.CardId);
			}
		}
		if (Result.BaseCardPoints > 0)
		{
			Result.Items.push_back(FScoreBreakdownItem{"BasePoints", Result.BaseCardPoints, PointCardIds});
		}

		// 2. Highest Single Applicable Hand Bonus (G0-03, G0-04)
		Result.HandEvaluation = EvaluateBestHand(Pool, ArenaEffect, bEffectRevealed);
		Result.BestHandRank = Result.HandEvaluation.HandRank;
		Result.HandBonus = Result.HandEvaluation.HandBaseBonus;
		if (Result.HandBonus > 0)
		{
			Result.Items.push_back(FScoreBreakdownItem{
				"HandBonus", Result.HandBonus, Result.HandEvaluation.ContributingCardIds
			});
		}

		// 3. Frozen Arena Effects (G0-06: Jokers do NOT trigger entity suit/rank arena effects)
		if (bEffectRevealed)
		{
			switch (ArenaEffect)
			{
			case EArenaEffectId::CourtBonus:
			{
				std::vector<int32_t> MatchedIds;
				for (const FCardInstance& Card : Pool)
				{
					if (!IsJoker(Card) &&
						(Card.Rank == ERank::Jack || Card.Rank == ERank::Queen || Card.Rank == ERank::King))
					{
						MatchedIds.push_back(Card.CardId);
					}
				}
				const int32_t Bonus = static_cast<int32_t>(MatchedIds.size()) * 15;
				if (Bonus > 0)
				{
					Result.EffectBonus += Bonus;
					Result.Items.push_back(FScoreBreakdownItem{"EFF_COURT_BONUS", Bonus, MatchedIds});
				}
				break;
			}
			case EArenaEffectId::SuitSwords:
			{
				std::vector<int32_t> MatchedIds;
				for (const FCardInstance& Card : Pool)
				{
					if (!IsJoker(Card) && Card.Suit == ESuit::Swords)
					{
						MatchedIds.push_back(Card.CardId);
					}
				}
				const int32_t Bonus = static_cast<int32_t>(MatchedIds.size()) * 15;
				if (Bonus > 0)
				{
					Result.EffectBonus += Bonus;
					Result.Items.push_back(FScoreBreakdownItem{"EFF_SUIT_SWORDS", Bonus, MatchedIds});
				}
				break;
			}
			case EArenaEffectId::SuitCups:
			{
				std::vector<int32_t> MatchedIds;
				for (const FCardInstance& Card : Pool)
				{
					if (!IsJoker(Card) && Card.Suit == ESuit::Cups)
					{
						MatchedIds.push_back(Card.CardId);
					}
				}
				const int32_t Bonus = static_cast<int32_t>(MatchedIds.size()) * 15;
				if (Bonus > 0)
				{
					Result.EffectBonus += Bonus;
					Result.Items.push_back(FScoreBreakdownItem{"EFF_SUIT_CUPS", Bonus, MatchedIds});
				}
				break;
			}
			case EArenaEffectId::PairFamilyBonus:
			{
				if (Result.HandEvaluation.HandEffectBonus > 0)
				{
					Result.EffectBonus += Result.HandEvaluation.HandEffectBonus;
					Result.Items.push_back(FScoreBreakdownItem{
						"EFF_PAIR_FAMILY_BONUS",
						Result.HandEvaluation.HandEffectBonus,
						Result.HandEvaluation.ContributingCardIds
					});
				}
				break;
			}
			default:
				break;
			}
		}

		// Single additive total invariant: Total == Base + Hand + Effect
		Result.TotalScore = Result.BaseCardPoints + Result.HandBonus + Result.EffectBonus;
		return Result;
	}

	FMatchResult FHandEvaluator::EvaluateMatchOutcome(const std::array<FArenaState, kArenaCount>& Arenas)
	{
		FMatchResult Res;

		// Step 0: Determine per-arena winners and sum total scores
		for (int32_t i = 0; i < kArenaCount; ++i)
		{
			const int32_t P = Arenas[static_cast<size_t>(i)].PlayerScore.TotalScore;
			const int32_t A = Arenas[static_cast<size_t>(i)].AIScore.TotalScore;
			Res.PlayerTotalScore += P;
			Res.AITotalScore += A;

			if (P > A)
			{
				Res.ArenaWinners[static_cast<size_t>(i)] = EArenaWinner::Player;
				Res.PlayerArenaWins++;
			}
			else if (A > P)
			{
				Res.ArenaWinners[static_cast<size_t>(i)] = EArenaWinner::AI;
				Res.AIArenaWins++;
			}
			else
			{
				Res.ArenaWinners[static_cast<size_t>(i)] = EArenaWinner::Draw;
				Res.TiedArenas++;
			}
		}

		// Step 1: Compare arena win counts (covers 3:0, 2:1, 2:0, 1:0 with 2 ties, and symmetric losses)
		if (Res.PlayerArenaWins > Res.AIArenaWins)
		{
			Res.Outcome = EMatchOutcome::PlayerWin;
			return Res;
		}
		if (Res.AIArenaWins > Res.PlayerArenaWins)
		{
			Res.Outcome = EMatchOutcome::AIWin;
			return Res;
		}

		// Step 2: Arena wins tied (1:1 with 1 tie, or 0:0 all tied) -> compare total score across all 3 arenas
		if (Res.PlayerTotalScore > Res.AITotalScore)
		{
			Res.Outcome = EMatchOutcome::PlayerWin;
			return Res;
		}
		if (Res.AITotalScore > Res.PlayerTotalScore)
		{
			Res.Outcome = EMatchOutcome::AIWin;
			return Res;
		}

		// Step 3: Both arena wins and total score equal -> Draw
		Res.Outcome = EMatchOutcome::Draw;
		return Res;
	}
}
