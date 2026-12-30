#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "Data/FoolCardsCardDataAsset.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Rules/FoolCardsMatchSubsystem.h"
#include "Scene/FoolCardsTabletopStage.h"
#include "Settings/FoolCardsCareerSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FFoolPlayerVisibleViewUE MakeSyntheticFinishedMatch(
		int64 Seed,
		EFoolAIDifficulty Diff,
		EFoolMatchOutcome Outcome,
		int32 PlayerArenaWins,
		int32 AIArenaWins,
		int32 PlayerTotalScore,
		int32 AITotalScore,
		EFoolHandRank Rank0,
		EFoolHandRank Rank1,
		EFoolHandRank Rank2,
		const TArray<int32>& PlayedCardIds)
	{
		FFoolPlayerVisibleViewUE V;
		V.MatchSeed = Seed;
		V.AIDifficulty = Diff;
		V.TurnNumber = 4;
		V.TotalTurns = 4;
		V.Phase = EFoolMatchPhase::MatchEnded;
		V.FinalResult.Outcome = Outcome;
		V.FinalResult.PlayerArenaWins = PlayerArenaWins;
		V.FinalResult.AIArenaWins = AIArenaWins;
		V.FinalResult.TiedArenas = FMath::Max(0, 3 - PlayerArenaWins - AIArenaWins);
		V.FinalResult.PlayerTotalScore = PlayerTotalScore;
		V.FinalResult.AITotalScore = AITotalScore;

		V.Arenas.SetNum(3);
		const EFoolHandRank Ranks[3] = { Rank0, Rank1, Rank2 };
		const EFoolArenaEffectId Effects[3] = {
			EFoolArenaEffectId::CourtBonus,
			EFoolArenaEffectId::SuitSwords,
			EFoolArenaEffectId::ExtraPlay
		};
		for (int32 i = 0; i < 3; ++i)
		{
			V.Arenas[i].ArenaIndex = i;
			V.Arenas[i].bEffectRevealed = true;
			V.Arenas[i].RevealedEffectId = Effects[i];
			V.Arenas[i].PlayerScore.BestHandRank = Ranks[i];
			V.Arenas[i].PlayerScore.TotalScore = (i == 0) ? (PlayerTotalScore / 2) : (PlayerTotalScore / 4);
			V.Arenas[i].AIScore.TotalScore = AITotalScore / 3;
		}
		for (int32 CId : PlayedCardIds)
		{
			FFoolCardInstanceUE Card;
			Card.CardId = CId;
			V.Arenas[0].PlayerCommitted.Add(Card);
		}
		return V;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsV11CareerPersistenceTest,
	"FoolCardsN.V11.CareerPersistenceAndAchievements",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsV11CareerPersistenceTest::RunTest(const FString& Parameters)
{
	const FString TempSlot = TEXT("FoolCardsN_TestCareer_V11_Isolated");
	if (UGameplayStatics::DoesSaveGameExist(TempSlot, UFoolCardsCareerSubsystem::kUserIndex))
	{
		UGameplayStatics::DeleteGameInSlot(TempSlot, UFoolCardsCareerSubsystem::kUserIndex);
	}

	UGameInstance* DummyGI = NewObject<UGameInstance>();
	UFoolCardsCareerSubsystem* CareerA = NewObject<UFoolCardsCareerSubsystem>(DummyGI);
	CareerA->SetSaveSlotNameOverride(TempSlot);
	CareerA->ResetCareerData(false);

	// 1. Suppression guard must skip recording completely (protects player save during benchmarks)
	CareerA->SetRecordingSuppressed(true);
	TArray<FString> Unlocks;
	const FFoolPlayerVisibleViewUE Match1 = MakeSyntheticFinishedMatch(
		20261101LL, EFoolAIDifficulty::Master, EFoolMatchOutcome::PlayerWin,
		3, 0, 295, 160,
		EFoolHandRank::SameSuitStraight, EFoolHandRank::FourOfAKind, EFoolHandRank::OnePair,
		{ 53, 12, 0 });
	TestFalse(TEXT("Suppressed recording returns false"), CareerA->RecordCompletedMatch(Match1, 1, Unlocks, false));
	TestEqual(TEXT("Zero matches recorded while suppressed"), CareerA->GetCareerData().TotalMatches, 0);

	// 2. Enable recording: 3:0 Master Win with 295 pts + SameSuitStraight/FourOfAKind/OnePair
	CareerA->SetRecordingSuppressed(false);
	TestTrue(TEXT("Record Match 1"), CareerA->RecordCompletedMatch(Match1, 1, Unlocks, true));
	TestTrue(TEXT("Unlocks populated on Match 1"), Unlocks.Num() >= 5);
	// Idempotent duplicate session guard
	TestFalse(TEXT("Duplicate MatchSessionId ignored"), CareerA->RecordCompletedMatch(Match1, 1, Unlocks, false));
	TestEqual(TEXT("TotalMatches remains 1 after duplicate call"), CareerA->GetCareerData().TotalMatches, 1);
	TestEqual(TEXT("Grand Joker play count = 1"), CareerA->GetCardPlayCount(53), 1);

	// 3. Record 2 more wins to hit WinStreak3 + 6 distinct hand ranks (HandMastery6)
	const FFoolPlayerVisibleViewUE Match2 = MakeSyntheticFinishedMatch(
		20261102LL, EFoolAIDifficulty::Standard, EFoolMatchOutcome::PlayerWin,
		2, 1, 220, 190,
		EFoolHandRank::Flush, EFoolHandRank::Straight, EFoolHandRank::FullHouse,
		{ 53, 25 });
	const FFoolPlayerVisibleViewUE Match3 = MakeSyntheticFinishedMatch(
		20261103LL, EFoolAIDifficulty::Casual, EFoolMatchOutcome::PlayerWin,
		2, 1, 210, 180,
		EFoolHandRank::ThreeOfAKind, EFoolHandRank::TwoPair, EFoolHandRank::None,
		{ 12 });
	TestTrue(TEXT("Record Match 2"), CareerA->RecordCompletedMatch(Match2, 2, Unlocks, false));
	TestTrue(TEXT("Record Match 3"), CareerA->RecordCompletedMatch(Match3, 3, Unlocks, false));

	const FFoolCardsCareerData& After3 = CareerA->GetCareerData();
	TestEqual(TEXT("BestWinStreak = 3"), After3.BestWinStreak, 3);
	TestEqual(TEXT("Unlocked hand ranks = 8"), CareerA->GetUnlockedHandRankCount(), 8);
	TestTrue(TEXT("FirstVictory unlocked"), After3.UnlockedAchievements[static_cast<int32>(EFoolCareerAchievementId::FirstVictory)]);
	TestTrue(TEXT("WinStreak3 unlocked"), After3.UnlockedAchievements[static_cast<int32>(EFoolCareerAchievementId::WinStreak3)]);
	TestTrue(TEXT("Sweep3To0 unlocked"), After3.UnlockedAchievements[static_cast<int32>(EFoolCareerAchievementId::Sweep3To0)]);
	TestTrue(TEXT("BeatMasterAI unlocked"), After3.UnlockedAchievements[static_cast<int32>(EFoolCareerAchievementId::BeatMasterAI)]);
	TestTrue(TEXT("HighScore280 unlocked"), After3.UnlockedAchievements[static_cast<int32>(EFoolCareerAchievementId::HighScore280)]);
	TestTrue(TEXT("HighHandAchieved unlocked"), After3.UnlockedAchievements[static_cast<int32>(EFoolCareerAchievementId::HighHandAchieved)]);
	TestTrue(TEXT("HandMastery6 unlocked"), After3.UnlockedAchievements[static_cast<int32>(EFoolCareerAchievementId::HandMastery6)]);
	TestFalse(TEXT("Veteran10 not yet unlocked at 3 matches"), After3.UnlockedAchievements[static_cast<int32>(EFoolCareerAchievementId::Veteran10)]);

	// 4. Record 22 more matches (total 25) to verify Veteran10 unlock and 20-match FIFO history cap
	for (int32 k = 4; k <= 25; ++k)
	{
		const EFoolMatchOutcome Out = (k % 3 == 0) ? EFoolMatchOutcome::AIWin : EFoolMatchOutcome::PlayerWin;
		const FFoolPlayerVisibleViewUE Mk = MakeSyntheticFinishedMatch(
			20261100LL + k, EFoolAIDifficulty::Standard, Out,
			Out == EFoolMatchOutcome::PlayerWin ? 2 : 1,
			Out == EFoolMatchOutcome::PlayerWin ? 1 : 2,
			190 + k, 185,
			EFoolHandRank::OnePair, EFoolHandRank::None, EFoolHandRank::None,
			{ 0 });
		TestTrue(TEXT("Record batch match"), CareerA->RecordCompletedMatch(Mk, k, Unlocks, false));
	}

	TestEqual(TEXT("TotalMatches = 25"), CareerA->GetCareerData().TotalMatches, 25);
	TestEqual(TEXT("All 8 achievements unlocked"), CareerA->GetUnlockedAchievementCount(), 8);
	TestEqual(TEXT("RecentMatches capped at 20"), CareerA->GetCareerData().RecentMatches.Num(), UFoolCardsCareerSubsystem::kMaxHistoryRecords);
	TestEqual(TEXT("Newest match is index 0 (Seed 20261125)"), CareerA->GetCareerData().RecentMatches[0].MatchSeed, 20261125LL);
	TestEqual(TEXT("Oldest retained match is index 19 (Seed 20261106)"), CareerA->GetCareerData().RecentMatches[19].MatchSeed, 20261106LL);

	// 5. Full SaveGame disk round-trip persistence test
	TestTrue(TEXT("SaveCareerToDisk succeeds"), CareerA->SaveCareerToDisk());

	UFoolCardsCareerSubsystem* CareerB = NewObject<UFoolCardsCareerSubsystem>(DummyGI);
	CareerB->SetSaveSlotNameOverride(TempSlot);
	CareerB->LoadCareerFromDisk();

	TestEqual(TEXT("Loaded TotalMatches = 25"), CareerB->GetCareerData().TotalMatches, 25);
	TestEqual(TEXT("Loaded BestWinStreak >= 3"), CareerB->GetCareerData().BestWinStreak >= 3, true);
	TestEqual(TEXT("Loaded HighestMatchScore = 295"), CareerB->GetCareerData().HighestMatchScore, 295);
	TestEqual(TEXT("Loaded Grand Joker play count = 2"), CareerB->GetCardPlayCount(53), 2);
	TestEqual(TEXT("Loaded RecentMatches = 20"), CareerB->GetCareerData().RecentMatches.Num(), 20);
	TestEqual(TEXT("Loaded Achievement count = 8"), CareerB->GetUnlockedAchievementCount(), 8);

	// Clean up isolated temp save slot
	CareerB->ResetCareerData(false);
	TestEqual(TEXT("Reset clears TotalMatches to 0"), CareerB->GetCareerData().TotalMatches, 0);
	UGameplayStatics::DeleteGameInSlot(TempSlot, UFoolCardsCareerSubsystem::kUserIndex);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsV11CardShowroomAndLoreTest,
	"FoolCardsN.V11.CardShowroomAndAll55Lore",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsV11CardShowroomAndLoreTest::RunTest(const FString& Parameters)
{
	UFoolCardsCardDataAsset* Catalog = NewObject<UFoolCardsCardDataAsset>();
	Catalog->PopulateCanonical55Entries();

	// 1. Verify all 55 cards (-1 card back + 0..53 match cards) have rich non-empty Showroom lore
	const FText BackLore = UFoolCardsCareerSubsystem::GetCardShowroomLore(-1, EFoolCardSuit::Joker, EFoolCardRank::None);
	TestFalse(TEXT("Card back lore non-empty"), BackLore.IsEmpty());

	for (int32 CardId = 0; CardId < 54; ++CardId)
	{
		FFoolCardVisualEntry Entry;
		TestTrue(FString::Printf(TEXT("Catalog contains card %d"), CardId), Catalog->FindCardEntry(CardId, Entry));
		const FText Lore = UFoolCardsCareerSubsystem::GetCardShowroomLore(CardId, Entry.Suit, Entry.Rank);
		TestFalse(FString::Printf(TEXT("Card %d lore non-empty"), CardId), Lore.IsEmpty());
	}

	// 2. Verify all 8 achievement titles and descriptions are populated
	for (int32 i = 0; i < static_cast<int32>(EFoolCareerAchievementId::Count); ++i)
	{
		const EFoolCareerAchievementId Id = static_cast<EFoolCareerAchievementId>(i);
		TestFalse(FString::Printf(TEXT("Achievement %d title non-empty"), i),
			UFoolCardsCareerSubsystem::GetAchievementTitle(Id).IsEmpty());
		TestFalse(FString::Printf(TEXT("Achievement %d description non-empty"), i),
			UFoolCardsCareerSubsystem::GetAchievementDescription(Id).IsEmpty());
	}

	// 3. Verify 3D TabletopStage CardShowroom mode & 180-deg flip state transitions cleanly
	AFoolCardsTabletopStage* Stage = NewObject<AFoolCardsTabletopStage>();
	Stage->SetStageMode(EFoolStageVisualMode::CardShowroom);
	Stage->SetShowroomInspectCard(53, false);
	TestEqual(TEXT("Showroom card id = 53"), Stage->GetShowroomInspectCardId(), 53);
	TestFalse(TEXT("Showroom front face"), Stage->IsShowroomShowingBack());

	Stage->SetShowroomInspectCard(53, true);
	TestTrue(TEXT("Showroom flipped to back face"), Stage->IsShowroomShowingBack());

	Stage->SetShowroomInspectCard(-1, false);
	TestEqual(TEXT("Showroom universal card back id = -1"), Stage->GetShowroomInspectCardId(), -1);
	TestFalse(TEXT("Showroom front face reset on card switch"), Stage->IsShowroomShowingBack());

	// 3B. Verify interactive 360-deg drag & wheel zoom clamp/reset
	Stage->AddShowroomDragRotation(145.0f, -15.0f);
	Stage->AddShowroomZoomDelta(5.0f);
	TestTrue(TEXT("Showroom zoom clamped at upper bound 1.32"), FMath::IsNearlyEqual(Stage->GetShowroomZoomScale(), 1.32f, 0.01f));
	Stage->AddShowroomZoomDelta(-20.0f);
	TestTrue(TEXT("Showroom zoom clamped at lower bound 0.78"), FMath::IsNearlyEqual(Stage->GetShowroomZoomScale(), 0.78f, 0.01f));
	Stage->ResetShowroomInspectPose();
	TestTrue(TEXT("Showroom reset restores zoom to 1.0"), FMath::IsNearlyEqual(Stage->GetShowroomZoomScale(), 1.0f, 0.01f));

	// 4. Verify G0 v1.0 deterministic seed replay consistency via MatchSubsystem
	UGameInstance* DummyGI = NewObject<UGameInstance>();
	UFoolCardsMatchSubsystem* Sub = NewObject<UFoolCardsMatchSubsystem>(DummyGI);
	Sub->StartNewMatch(20261229LL, false, EFoolAIDifficulty::Master);
	const FFoolPlayerVisibleViewUE RunA = Sub->GetPlayerVisibleView();
	Sub->StartNewMatch(20261229LL, false, EFoolAIDifficulty::Master);
	const FFoolPlayerVisibleViewUE RunB = Sub->GetPlayerVisibleView();

	TestEqual(TEXT("Replay produces identical PlayerHand count"), RunA.PlayerHand.Num(), RunB.PlayerHand.Num());
	for (int32 i = 0; i < RunA.PlayerHand.Num() && i < RunB.PlayerHand.Num(); ++i)
	{
		TestEqual(TEXT("Replay produces identical opening hand card"), RunA.PlayerHand[i].CardId, RunB.PlayerHand[i].CardId);
	}
	TestEqual(TEXT("Replay produces identical Arena 0 revealed effect"),
		static_cast<int32>(RunA.Arenas[0].RevealedEffectId),
		static_cast<int32>(RunB.Arenas[0].RevealedEffectId));

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
