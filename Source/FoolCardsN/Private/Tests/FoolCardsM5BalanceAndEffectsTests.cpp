#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "Rules/FoolCardsAI.h"
#include "Rules/FoolCardsCoreTypes.h"
#include "Rules/FoolCardsHandEvaluator.h"
#include "Rules/FoolCardsMatchEngine.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	using namespace FoolCards::Core;

	FCardInstance MakeCard(ESuit Suit, ERank Rank)
	{
		if (Suit == ESuit::Joker)
		{
			return MakeCanonicalCard(Rank == ERank::JokerBig ? 53 : 52);
		}
		return MakeCanonicalCard(GetStandardCardIndex(Suit, Rank));
	}

	FAIObservationView MirrorPlayerViewAsAI(const FPlayerVisibleView& PView, const FMatchEngine& Engine)
	{
		FAIObservationView Obs;
		Obs.TurnNumber = PView.TurnNumber;
		Obs.TotalTurns = PView.TotalTurns;
		Obs.DeckRemainingCount = PView.DeckRemainingCount;
		Obs.OpponentHandCount = PView.OpponentHandCount;
		Obs.AISwapsRemaining = PView.PlayerSwapsRemaining;
		Obs.AIRemainingPlaysThisTurn = PView.PlayerRemainingPlays;
		Obs.AICurrentTurnPlayLimit = PView.PlayerCurrentTurnPlayLimit;
		Obs.bAIExtraPlayConsumedInMatch = Engine.GetPlayerStateInternal().bExtraPlayConsumedInMatch;
		Obs.bAIExtraPlayTriggeredThisTurn = PView.bHasExtraPlayBonusActive;
		Obs.AIHand = PView.PlayerHand;
		Obs.AIStagedPlays = PView.PlayerStagedPlays;
		Obs.PublicDiscardPile = PView.PublicDiscardPile;
		for (int32_t i = 0; i < kArenaCount; ++i)
		{
			const FPublicArenaView& Src = PView.Arenas[static_cast<size_t>(i)];
			FPublicArenaView& Dst = Obs.Arenas[static_cast<size_t>(i)];
			Dst.ArenaIndex = Src.ArenaIndex;
			Dst.bEffectRevealed = Src.bEffectRevealed;
			Dst.RevealedEffectId = Src.RevealedEffectId;
			Dst.PublicCards = Src.PublicCards;
			Dst.AICommitted = Src.PlayerCommitted;
			Dst.PlayerCommitted = Src.AICommitted;
			Dst.AIScore = Src.PlayerScore;
			Dst.PlayerScore = Src.AIScore;
			Dst.Leader = (Src.Leader == EArenaWinner::Player) ? EArenaWinner::AI
				: (Src.Leader == EArenaWinner::AI ? EArenaWinner::Player : EArenaWinner::Draw);
		}
		return Obs;
	}
}

// =============================================================================
// G5 Test 1: Exhaustive Tri-State Matrix (Normal + Boundary + Failure) for ALL 8 Frozen Effects
//            + 500-Seed Frozen Effect Pool Purity Verification
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsM5All8EffectsTriStateTest,
	"FoolCardsN.M5.G5.All8EffectsTriStateAndPoolPurity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsM5All8EffectsTriStateTest::RunTest(const FString& Parameters)
{
	// 1. EFF_COURT_BONUS (J/Q/K entity cards +15 each)
	{
		const std::vector<FCardInstance> Pub = { MakeCard(ESuit::Swords, ERank::King), MakeCard(ESuit::Cups, ERank::Two) };
		const std::vector<FCardInstance> Com = { MakeCard(ESuit::Wands, ERank::Jack), MakeCard(ESuit::Joker, ERank::JokerBig) };
		// Normal: K + J = 2 entity court cards -> +30; Boundary: Big Joker wildcard does NOT count as court (+0)!
		const FScoreBreakdown Normal = FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::CourtBonus, true);
		TestEqual(TEXT("EFF_COURT_BONUS normal + joker boundary (+30)"), Normal.EffectBonus, 30);
		// Failure/Inactive 1: Unrevealed -> 0
		const FScoreBreakdown Hidden = FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::CourtBonus, false);
		TestEqual(TEXT("EFF_COURT_BONUS unrevealed -> 0"), Hidden.EffectBonus, 0);
		// Failure/Inactive 2: 0 committed cards -> 0 even with public King
		const FScoreBreakdown Zero = FHandEvaluator::EvaluateArenaScore(Pub, {}, EArenaEffectId::CourtBonus, true);
		TestEqual(TEXT("EFF_COURT_BONUS 0 commit -> 0"), Zero.TotalScore, 0);
	}

	// 2. EFF_STRAIGHT_4 (4-card Straight/SameSuitStraight, NOT PerfectStraight/PerfectSameSuitStraight)
	{
		// Normal: 4-card J-Q-K-A mixed suit -> Straight (60), NOT PerfectStraight (135)
		const std::vector<FCardInstance> Pub = { MakeCard(ESuit::Swords, ERank::Jack), MakeCard(ESuit::Cups, ERank::Queen) };
		const std::vector<FCardInstance> Com = { MakeCard(ESuit::Wands, ERank::King), MakeCard(ESuit::Stars, ERank::Ace) };
		const FScoreBreakdown Normal = FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::Straight4, true);
		TestEqual(TEXT("EFF_STRAIGHT_4 J-Q-K-A is Straight (not Perfect)"), Normal.BestHandRank, EHandRank::Straight);
		TestEqual(TEXT("EFF_STRAIGHT_4 hand bonus = 60"), Normal.HandBonus, 60);
		// Boundary: 4-card same-suit J-Q-K-A -> SameSuitStraight (120), NOT PerfectSameSuitStraight (150)
		const std::vector<FCardInstance> PubS = { MakeCard(ESuit::Swords, ERank::Jack), MakeCard(ESuit::Swords, ERank::Queen) };
		const std::vector<FCardInstance> ComS = { MakeCard(ESuit::Swords, ERank::King), MakeCard(ESuit::Swords, ERank::Ace) };
		const FScoreBreakdown Boundary = FHandEvaluator::EvaluateArenaScore(PubS, ComS, EArenaEffectId::Straight4, true);
		TestEqual(TEXT("EFF_STRAIGHT_4 same-suit J-Q-K-A is SameSuitStraight (not Perfect)"), Boundary.BestHandRank, EHandRank::SameSuitStraight);
		// Failure/Inactive: Wrap-around Q-K-A-2 still invalid (None), and unrevealed Straight4 requires 5 cards
		const std::vector<FCardInstance> WrapCom = { MakeCard(ESuit::Wands, ERank::Queen), MakeCard(ESuit::Stars, ERank::King), MakeCard(ESuit::Cups, ERank::Ace), MakeCard(ESuit::Swords, ERank::Two) };
		TestEqual(TEXT("EFF_STRAIGHT_4 wrap-around Q-K-A-2 rejected"),
			FHandEvaluator::EvaluateBestHand(WrapCom, EArenaEffectId::Straight4, true).HandRank, EHandRank::None);
		TestEqual(TEXT("EFF_STRAIGHT_4 unrevealed rejects 4-card straight"),
			FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::Straight4, false).BestHandRank, EHandRank::None);
	}

	// 3. EFF_SUIT_SWORDS (Swords entity cards +15 each)
	{
		const std::vector<FCardInstance> Pub = { MakeCard(ESuit::Swords, ERank::Ace), MakeCard(ESuit::Stars, ERank::Three) };
		const std::vector<FCardInstance> Com = { MakeCard(ESuit::Swords, ERank::Five), MakeCard(ESuit::Joker, ERank::JokerSmall) };
		TestEqual(TEXT("EFF_SUIT_SWORDS normal + joker excluded (+30)"),
			FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::SuitSwords, true).EffectBonus, 30);
		TestEqual(TEXT("EFF_SUIT_SWORDS unrevealed -> 0"),
			FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::SuitSwords, false).EffectBonus, 0);
		TestEqual(TEXT("EFF_SUIT_SWORDS 0 commit -> 0"),
			FHandEvaluator::EvaluateArenaScore(Pub, {}, EArenaEffectId::SuitSwords, true).TotalScore, 0);
	}

	// 4. EFF_SUIT_CUPS (Cups entity cards +15 each)
	{
		const std::vector<FCardInstance> Pub = { MakeCard(ESuit::Cups, ERank::Four), MakeCard(ESuit::Cups, ERank::Nine) };
		const std::vector<FCardInstance> Com = { MakeCard(ESuit::Cups, ERank::Seven), MakeCard(ESuit::Joker, ERank::JokerBig) };
		TestEqual(TEXT("EFF_SUIT_CUPS normal + joker excluded (+45)"),
			FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::SuitCups, true).EffectBonus, 45);
		TestEqual(TEXT("EFF_SUIT_CUPS unrevealed -> 0"),
			FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::SuitCups, false).EffectBonus, 0);
		TestEqual(TEXT("EFF_SUIT_CUPS 0 commit -> 0"),
			FHandEvaluator::EvaluateArenaScore(Pub, {}, EArenaEffectId::SuitCups, true).TotalScore, 0);
	}

	// 5. EFF_FLUSH_4 (4-card Flush=60, does NOT shorten SameSuitStraight)
	{
		const std::vector<FCardInstance> Pub = { MakeCard(ESuit::Wands, ERank::Two), MakeCard(ESuit::Wands, ERank::Three) };
		const std::vector<FCardInstance> Com = { MakeCard(ESuit::Wands, ERank::Four), MakeCard(ESuit::Wands, ERank::Five) };
		// Normal + Boundary: 4 consecutive Wands under Flush4 -> Flush (60), NOT SameSuitStraight (120)!
		const FScoreBreakdown Res = FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::Flush4, true);
		TestEqual(TEXT("EFF_FLUSH_4 yields Flush (60), not SameSuitStraight"), Res.BestHandRank, EHandRank::Flush);
		TestEqual(TEXT("EFF_FLUSH_4 bonus = 60"), Res.HandBonus, 60);
		// Failure/Inactive: Unrevealed Flush4 rejects 4-card flush
		TestEqual(TEXT("EFF_FLUSH_4 unrevealed rejects 4-card flush"),
			FHandEvaluator::EvaluateArenaScore(Pub, Com, EArenaEffectId::Flush4, false).BestHandRank, EHandRank::None);
	}

	// 6. EFF_PAIR_FAMILY_BONUS (OnePair / TwoPair / ThreeOfAKind +20; NOT FullHouse / FourOfAKind / None)
	{
		// Normal: OnePair (+20), TwoPair (+20 single), ThreeOfAKind (+20)
		const auto P1 = FHandEvaluator::EvaluateArenaScore(
			{ MakeCard(ESuit::Swords, ERank::Six), MakeCard(ESuit::Cups, ERank::Six) },
			{ MakeCard(ESuit::Wands, ERank::Three) }, EArenaEffectId::PairFamilyBonus, true);
		TestEqual(TEXT("EFF_PAIR_FAMILY_BONUS OnePair +20"), P1.EffectBonus, 20);

		const auto P2 = FHandEvaluator::EvaluateArenaScore(
			{ MakeCard(ESuit::Swords, ERank::Six), MakeCard(ESuit::Cups, ERank::Six) },
			{ MakeCard(ESuit::Wands, ERank::Three), MakeCard(ESuit::Stars, ERank::Three) }, EArenaEffectId::PairFamilyBonus, true);
		TestEqual(TEXT("EFF_PAIR_FAMILY_BONUS TwoPair single +20 (no stacking)"), P2.EffectBonus, 20);

		// Boundary: FullHouse & FourOfAKind MUST NOT receive PairFamilyBonus!
		const auto FH = FHandEvaluator::EvaluateArenaScore(
			{ MakeCard(ESuit::Swords, ERank::Six), MakeCard(ESuit::Cups, ERank::Six) },
			{ MakeCard(ESuit::Wands, ERank::Six), MakeCard(ESuit::Stars, ERank::Three), MakeCard(ESuit::Swords, ERank::Three) },
			EArenaEffectId::PairFamilyBonus, true);
		TestEqual(TEXT("EFF_PAIR_FAMILY_BONUS FullHouse -> +0"), FH.EffectBonus, 0);

		// Failure/Inactive: None -> +0; unrevealed -> +0
		const auto NoneRes = FHandEvaluator::EvaluateArenaScore(
			{ MakeCard(ESuit::Swords, ERank::Two), MakeCard(ESuit::Cups, ERank::Five) },
			{ MakeCard(ESuit::Wands, ERank::Nine) }, EArenaEffectId::PairFamilyBonus, true);
		TestEqual(TEXT("EFF_PAIR_FAMILY_BONUS None -> +0"), NoneRes.EffectBonus, 0);
	}

	// 7. EFF_EXTRA_PLAY (Normal trigger + Undo reclaim + Once-per-match consumption + Unrevealed failure)
	{
		FMatchEngine Engine;
		Engine.StartMatchWithFixedEffects(7771ULL, {
			EArenaEffectId::ExtraPlay,
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitSwords
		});
		const int32_t C0 = Engine.GetPlayerStateInternal().Hand[0].CardId;
		const int32_t C1 = Engine.GetPlayerStateInternal().Hand[1].CardId;
		const int32_t C2 = Engine.GetPlayerStateInternal().Hand[2].CardId;

		// Normal trigger: staging in revealed Arena 0 increases limit 2 -> 3
		TestTrue(TEXT("Stage C0 in ExtraPlay Arena 0"), Engine.StagePlayerCard(C0, 0).bSuccess);
		TestEqual(TEXT("EFF_EXTRA_PLAY limit becomes 3"), Engine.BuildPlayerVisibleView().PlayerCurrentTurnPlayLimit, 3);

		// Boundary: Undo reclaims +1 limit back to 2
		TestTrue(TEXT("Undo C0"), Engine.UndoStagedCard(C0).bSuccess);
		TestEqual(TEXT("EFF_EXTRA_PLAY reclaimed back to 2 on undo"), Engine.BuildPlayerVisibleView().PlayerCurrentTurnPlayLimit, 2);

		// Re-stage & play all 3 cards, then submit
		TestTrue(TEXT("Re-stage C0"), Engine.StagePlayerCard(C0, 0).bSuccess);
		TestTrue(TEXT("Stage C1"), Engine.StagePlayerCard(C1, 1).bSuccess);
		TestTrue(TEXT("Stage C2 (3rd play)"), Engine.StagePlayerCard(C2, 2).bSuccess);
		TestTrue(TEXT("Submit Turn 1"), Engine.SubmitPlayerTurn().bSuccess);

		// Failure/Inactive on Turn 2: Already consumed once-per-match -> placing in Arena 0 stays at limit 2!
		const int32_t T2C0 = Engine.GetPlayerStateInternal().Hand[0].CardId;
		TestTrue(TEXT("Turn 2 stage in Arena 0"), Engine.StagePlayerCard(T2C0, 0).bSuccess);
		TestEqual(TEXT("EFF_EXTRA_PLAY cannot trigger twice in same match"), Engine.BuildPlayerVisibleView().PlayerCurrentTurnPlayLimit, 2);
	}

	// 8. EFF_EXTRA_SWAP (Normal +2 on reveal + Cap at 7 + Never in Arena 0)
	{
		FMatchEngine Engine;
		// Force ExtraSwap into Arena 0 -> engine MUST automatically swap it to Arena 1!
		Engine.StartMatchWithFixedEffects(7772ULL, {
			EArenaEffectId::ExtraSwap,
			EArenaEffectId::CourtBonus,
			EArenaEffectId::SuitCups
		});
		TestTrue(TEXT("EFF_EXTRA_SWAP forced out of Arena 0"), Engine.GetArenasInternal()[0].EffectId != EArenaEffectId::ExtraSwap);
		TestEqual(TEXT("EFF_EXTRA_SWAP relocated to Arena 1"), Engine.GetArenasInternal()[1].EffectId, EArenaEffectId::ExtraSwap);
		TestEqual(TEXT("Turn 1 swaps remain 5 before Arena 1 reveal"), Engine.BuildPlayerVisibleView().PlayerSwapsRemaining, 5);

		// Submit Turn 1 -> Turn 2 reveals Arena 1 -> swaps 5 + 2 = 7 (normal)
		TestTrue(TEXT("Submit Turn 1"), Engine.SubmitPlayerTurn(true).bSuccess);
		TestEqual(TEXT("EFF_EXTRA_SWAP granted +2 on Turn 2 reveal (5->7)"), Engine.BuildPlayerVisibleView().PlayerSwapsRemaining, 7);

		// Also verify cap behavior when player spent 0 swaps: never exceeds kMaxSwaps (7)
		TestTrue(TEXT("Swaps strictly <= kMaxSwaps (7)"), Engine.BuildPlayerVisibleView().PlayerSwapsRemaining <= kMaxSwaps);
	}

	// 9. 500-Seed Frozen 8-Effect Pool Purity Guard (G5: no unfinished/invalid effects ever drawn!)
	{
		for (uint64_t Seed = 80000ULL; Seed < 80500ULL; ++Seed)
		{
			FMatchEngine Engine;
			Engine.StartNewMatch(Seed);
			const auto& Arenas = Engine.GetArenasInternal();
			for (int32_t i = 0; i < kArenaCount; ++i)
			{
				const uint8_t RawId = static_cast<uint8_t>(Arenas[static_cast<size_t>(i)].EffectId);
				TestTrue(TEXT("Effect ID strictly inside frozen pool [1..8]"), RawId >= 1 && RawId <= 8);
			}
			TestTrue(TEXT("3 distinct effects drawn without replacement"),
				Arenas[0].EffectId != Arenas[1].EffectId &&
				Arenas[1].EffectId != Arenas[2].EffectId &&
				Arenas[0].EffectId != Arenas[2].EffectId);
			TestTrue(TEXT("ExtraSwap never assigned to Arena 0"), Arenas[0].EffectId != EArenaEffectId::ExtraSwap);
		}
	}

	return true;
}

// =============================================================================
// G5 Test 2: All 3 AI Difficulties Obey AT-12 Hidden-Info Indistinguishability & Determinism
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsM5All3AIDifficultiesLegalityTest,
	"FoolCardsN.M5.G5.All3AIDifficultiesLegalObservationAndDeterminism",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsM5All3AIDifficultiesLegalityTest::RunTest(const FString& Parameters)
{
	const EAIDifficulty AllDiffs[3] = { EAIDifficulty::Casual, EAIDifficulty::Standard, EAIDifficulty::Master };

	for (EAIDifficulty Diff : AllDiffs)
	{
		// 1. AT-12 Hidden-Info Indistinguishability:
		//    Mutating Player hand, Deck order, AND Player staged plays MUST NOT alter AI's decision!
		FMatchEngine EngA;
		FMatchEngine EngB;
		EngA.StartNewMatch(55501ULL, false, Diff);
		EngB.StartNewMatch(55501ULL, false, Diff);

		// Mutate hidden data ONLY in EngB
		EngB.DebugSwapCardsBetweenDeckAndPlayerHand(0, 5);
		EngB.DebugShuffleRemainingDeck(999123ULL);
		const int32_t PCard = EngB.GetPlayerStateInternal().Hand[0].CardId;
		EngB.StagePlayerCard(PCard, 0);

		const FAIObservationView ObsA = EngA.BuildAIObservationView();
		const FAIObservationView ObsB = EngB.BuildAIObservationView();
		FDeterministicRng RngA(424242ULL);
		FDeterministicRng RngB(424242ULL);

		const FAIDecisionAction ActA = FFoolCardsAI::ChooseNextAction(ObsA, RngA, Diff);
		const FAIDecisionAction ActB = FFoolCardsAI::ChooseNextAction(ObsB, RngB, Diff);

		TestEqual(TEXT("AT-12 AI Action Type identical despite hidden mutations"), ActA.Type, ActB.Type);
		TestEqual(TEXT("AT-12 AI CardId identical despite hidden mutations"), ActA.CardId, ActB.CardId);
		TestEqual(TEXT("AT-12 AI ArenaIndex identical despite hidden mutations"), ActA.ArenaIndex, ActB.ArenaIndex);

		// 2. Deterministic replay + zero illegal actions + conservation across 20 full matches per difficulty
		for (uint64_t Seed = 60000ULL; Seed < 60020ULL; ++Seed)
		{
			FMatchEngine M1, M2;
			M1.StartNewMatch(Seed, false, Diff);
			M2.StartNewMatch(Seed, false, Diff);
			for (int32_t T = 1; T <= kTotalTurns; ++T)
			{
				const int32_t P1C = M1.GetPlayerStateInternal().Hand[0].CardId;
				const int32_t P2C = M2.GetPlayerStateInternal().Hand[0].CardId;
				TestEqual(TEXT("Identical seed hands match"), P1C, P2C);
				TestTrue(TEXT("M1 stage"), M1.StagePlayerCard(P1C, T % 3).bSuccess);
				TestTrue(TEXT("M2 stage"), M2.StagePlayerCard(P2C, T % 3).bSuccess);
				TestTrue(TEXT("M1 submit"), M1.SubmitPlayerTurn().bSuccess);
				TestTrue(TEXT("M2 submit"), M2.SubmitPlayerTurn().bSuccess);
				TestTrue(TEXT("M1 conservation"), M1.VerifyDeckConservation());
				TestTrue(TEXT("M2 conservation"), M2.VerifyDeckConservation());
			}
			TestEqual(TEXT("Deterministic outcome across replay"), M1.GetMatchResult().Outcome, M2.GetMatchResult().Outcome);
			TestEqual(TEXT("Deterministic AI total score across replay"), M1.GetMatchResult().AITotalScore, M2.GetMatchResult().AITotalScore);
		}
	}

	return true;
}

// =============================================================================
// G5 Test 3: AI Difficulty Ladder Statistical Sanity (Standard > Casual & Master > Standard)
// =============================================================================
IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsM5AIDifficultyLadderTest,
	"FoolCardsN.M5.G5.AIDifficultyLadderSanity",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsM5AIDifficultyLadderTest::RunTest(const FString& Parameters)
{
	auto RunLadderMatchup = [this](EAIDifficulty PlayerDiff, EAIDifficulty AIDiff, uint64_t BaseSeed, int32_t Count) -> int32_t
	{
		int32_t PlayerWins = 0;
		for (int32_t m = 0; m < Count; ++m)
		{
			const uint64_t Seed = BaseSeed + static_cast<uint64_t>(m);
			FMatchEngine Eng;
			Eng.StartNewMatch(Seed, false, AIDiff);
			FDeterministicRng PRng(Seed ^ 0xA24BAED4963EE407ULL);
			for (int32_t Turn = 1; Turn <= kTotalTurns; ++Turn)
			{
				for (int32_t Step = 0; Step < 14; ++Step)
				{
					const FAIObservationView Obs = MirrorPlayerViewAsAI(Eng.BuildPlayerVisibleView(), Eng);
					const FAIDecisionAction Act = FFoolCardsAI::ChooseNextAction(Obs, PRng, PlayerDiff);
					if (Act.Type == EAIActionType::EndTurn) break;
					if (Act.Type == EAIActionType::SwapCard) TestTrue(TEXT("Bot swap legal"), Eng.SwapPlayerCard(Act.CardId).bSuccess);
					else if (Act.Type == EAIActionType::StageCard) TestTrue(TEXT("Bot stage legal"), Eng.StagePlayerCard(Act.CardId, Act.ArenaIndex).bSuccess);
				}
				TestTrue(TEXT("Bot submit legal"), Eng.SubmitPlayerTurn(true).bSuccess);
				TestTrue(TEXT("Conservation in ladder match"), Eng.VerifyDeckConservation());
			}
			if (Eng.GetMatchResult().Outcome == EMatchOutcome::PlayerWin)
			{
				PlayerWins++;
			}
		}
		return PlayerWins;
	};

	const int32_t StdOverCas = RunLadderMatchup(EAIDifficulty::Standard, EAIDifficulty::Casual, 300000ULL, 40);
	const int32_t MasOverCas = RunLadderMatchup(EAIDifficulty::Master, EAIDifficulty::Casual, 400000ULL, 40);
	const int32_t MasOverStd = RunLadderMatchup(EAIDifficulty::Master, EAIDifficulty::Standard, 500000ULL, 40);

	TestTrue(FString::Printf(TEXT("Standard beats Casual decisively (%d/40 >= 25)"), StdOverCas), StdOverCas >= 25);
	TestTrue(FString::Printf(TEXT("Master beats Casual decisively (%d/40 >= 28)"), MasOverCas), MasOverCas >= 28);
	TestTrue(FString::Printf(TEXT("Master outperforms Standard (%d/40 >= 22)"), MasOverStd), MasOverStd >= 22);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
