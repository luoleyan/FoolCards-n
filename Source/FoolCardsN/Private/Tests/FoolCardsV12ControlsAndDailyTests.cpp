#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Rules/FoolCardsMatchSubsystem.h"
#include "Scene/FoolCardsTabletopStage.h"
#include "Settings/FoolCardsCareerSubsystem.h"
#include "Settings/FoolCardsSettingsSubsystem.h"
#include "UI/FoolCardsRootWidget.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	FFoolPlayerVisibleViewUE MakeV12FinishedMatch(
		int64 Seed,
		EFoolMatchOutcome Outcome,
		int32 PlayerTotal,
		int32 AITotal)
	{
		FFoolPlayerVisibleViewUE V;
		V.MatchSeed = Seed;
		V.AIDifficulty = EFoolAIDifficulty::Standard;
		V.TurnNumber = 4;
		V.TotalTurns = 4;
		V.Phase = EFoolMatchPhase::MatchEnded;
		V.FinalResult.Outcome = Outcome;
		V.FinalResult.PlayerArenaWins = (Outcome == EFoolMatchOutcome::PlayerWin) ? 2 : 1;
		V.FinalResult.AIArenaWins = (Outcome == EFoolMatchOutcome::PlayerWin) ? 1 : 2;
		V.FinalResult.TiedArenas = 0;
		V.FinalResult.PlayerTotalScore = PlayerTotal;
		V.FinalResult.AITotalScore = AITotal;
		V.Arenas.SetNum(3);
		for (int32 i = 0; i < 3; ++i)
		{
			V.Arenas[i].ArenaIndex = i;
			V.Arenas[i].bEffectRevealed = true;
			V.Arenas[i].RevealedEffectId = EFoolArenaEffectId::CourtBonus;
			V.Arenas[i].Leader = (i < V.FinalResult.PlayerArenaWins) ? EFoolArenaWinner::Player : EFoolArenaWinner::AI;
			V.Arenas[i].PlayerScore.TotalScore = PlayerTotal / 3;
			V.Arenas[i].PlayerScore.BestHandRank = EFoolHandRank::TwoPair;
			V.Arenas[i].PlayerScore.HandBonus = 30;
			V.Arenas[i].PlayerScore.BaseCardPoints = (PlayerTotal / 3) - 30;
			V.Arenas[i].AIScore.TotalScore = AITotal / 3;
		}
		return V;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsV12DailyAndThemeTest,
	"FoolCardsN.V12.DailyChallengeAndThemePersistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsV12DailyAndThemeTest::RunTest(const FString& Parameters)
{
	const FString TempSlot = TEXT("FoolCardsN_TestCareer_V12_Isolated");
	if (UGameplayStatics::DoesSaveGameExist(TempSlot, UFoolCardsCareerSubsystem::kUserIndex))
	{
		UGameplayStatics::DeleteGameInSlot(TempSlot, UFoolCardsCareerSubsystem::kUserIndex);
	}

	// 1. Deterministic offline Daily Fate Seed helper
	const int32 KeyDay1 = 20261230;
	const int32 KeyDay2 = 20261231;
	const int32 KeyGap  = 20270102;
	TestEqual(TEXT("Daily seed matches date key deterministically"),
		UFoolCardsCareerSubsystem::GetDailyChallengeSeedForDateKey(KeyDay2), 20261231LL);
	TestTrue(TEXT("Today date key is valid YYYYMMDD"),
		UFoolCardsCareerSubsystem::GetTodayDailyChallengeDateKey() >= 20260101);

	UGameInstance* DummyGI = NewObject<UGameInstance>();
	UFoolCardsCareerSubsystem* Career = NewObject<UFoolCardsCareerSubsystem>(DummyGI);
	Career->SetSaveSlotNameOverride(TempSlot);
	Career->ResetCareerData(false);

	// 2. Day 1 win -> completed=1, wins=1, streak=1, best=240
	TArray<FString> Notes;
	TestTrue(TEXT("Record Day 1 daily win"),
		Career->RecordCompletedMatch(MakeV12FinishedMatch(KeyDay1, EFoolMatchOutcome::PlayerWin, 240, 180), 10, Notes, false, true, KeyDay1));
	TestEqual(TEXT("Daily completed = 1"), Career->GetCareerData().TotalDailyCompleted, 1);
	TestEqual(TEXT("Daily wins = 1"), Career->GetCareerData().TotalDailyWins, 1);
	TestEqual(TEXT("Daily streak = 1"), Career->GetCareerData().CurrentDailyStreak, 1);
	TestEqual(TEXT("Best daily score = 240"), Career->GetCareerData().BestDailyScore, 240);
	TestTrue(TEXT("History entry flagged as DailyChallenge"), Career->GetCareerData().RecentMatches[0].bIsDailyChallenge);
	TestTrue(TEXT("HasCompletedDailyChallenge Day 1"), Career->HasCompletedDailyChallenge(KeyDay1));
	TestTrue(TEXT("HasWonDailyChallenge Day 1"), Career->HasWonDailyChallenge(KeyDay1));

	// 3. Replaying same day improves BestDailyScore without double-counting completions/streak
	TestTrue(TEXT("Record same-day replay win"),
		Career->RecordCompletedMatch(MakeV12FinishedMatch(KeyDay1, EFoolMatchOutcome::PlayerWin, 276, 180), 11, Notes, false, true, KeyDay1));
	TestEqual(TEXT("Same-day completion not double counted"), Career->GetCareerData().TotalDailyCompleted, 1);
	TestEqual(TEXT("Same-day streak stays 1"), Career->GetCareerData().CurrentDailyStreak, 1);
	TestEqual(TEXT("Best daily score updated to 276"), Career->GetCareerData().BestDailyScore, 276);

	// 4. Consecutive Day 2 win increments streak to 2
	TestTrue(TEXT("Record consecutive Day 2 daily win"),
		Career->RecordCompletedMatch(MakeV12FinishedMatch(KeyDay2, EFoolMatchOutcome::PlayerWin, 255, 190), 12, Notes, false, true, KeyDay2));
	TestEqual(TEXT("Consecutive day streak = 2"), Career->GetCareerData().CurrentDailyStreak, 2);
	TestEqual(TEXT("TotalDailyCompleted = 2"), Career->GetCareerData().TotalDailyCompleted, 2);

	// 5. Gap day (skipped 2027-01-01) resets streak to 1 & round-trips through disk SaveGame
	TestTrue(TEXT("Record gap day daily win"),
		Career->RecordCompletedMatch(MakeV12FinishedMatch(KeyGap, EFoolMatchOutcome::PlayerWin, 210, 180), 13, Notes, true, true, KeyGap));
	TestEqual(TEXT("Gap day resets streak to 1"), Career->GetCareerData().CurrentDailyStreak, 1);

	UFoolCardsCareerSubsystem* Reloaded = NewObject<UFoolCardsCareerSubsystem>(DummyGI);
	Reloaded->SetSaveSlotNameOverride(TempSlot);
	Reloaded->LoadCareerFromDisk();
	TestEqual(TEXT("Reloaded TotalDailyCompleted = 3"), Reloaded->GetCareerData().TotalDailyCompleted, 3);
	TestEqual(TEXT("Reloaded BestDailyScore = 276"), Reloaded->GetCareerData().BestDailyScore, 276);
	TestTrue(TEXT("Reloaded history preserves bIsDailyChallenge"), Reloaded->GetCareerData().RecentMatches[0].bIsDailyChallenge);
	UGameplayStatics::DeleteGameInSlot(TempSlot, UFoolCardsCareerSubsystem::kUserIndex);

	// 6. TabletopThemeIndex clamping & live stage transition (0 new shaders/PSOs)
	AFoolCardsTabletopStage* Stage = NewObject<AFoolCardsTabletopStage>();
	Stage->SetVisualTheme(1);
	TestEqual(TEXT("Stage theme = 1 (Crimson Opera)"), Stage->GetVisualTheme(), 1);
	Stage->SetVisualTheme(2);
	TestEqual(TEXT("Stage theme = 2 (Emerald Sanctum)"), Stage->GetVisualTheme(), 2);
	Stage->SetVisualTheme(99);
	TestEqual(TEXT("Stage theme clamped at 2"), Stage->GetVisualTheme(), 2);
	Stage->SetVisualTheme(-4);
	TestEqual(TEXT("Stage theme clamped at 0"), Stage->GetVisualTheme(), 0);

	// 7. MatchReport Markdown generator integrity
	UFoolCardsRootWidget* Widget = NewObject<UFoolCardsRootWidget>();
	const FString Report = Widget->BuildShareableMatchReport(MakeV12FinishedMatch(20261231LL, EFoolMatchOutcome::PlayerWin, 270, 180));
	TestTrue(TEXT("Report contains exact seed"), Report.Contains(TEXT("20261231")));
	TestTrue(TEXT("Report contains outcome"), Report.Contains(TEXT("VICTORY")));
	TestTrue(TEXT("Report contains score breakdown"), Report.Contains(TEXT("270 : 180")));
	TestTrue(TEXT("Report contains Arena 1 name"), Report.Contains(TEXT("星月庭")));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
