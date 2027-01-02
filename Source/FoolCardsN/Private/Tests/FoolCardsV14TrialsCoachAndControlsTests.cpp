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
	FFoolPlayerVisibleViewUE MakeV14TrialResult(
		int64 Seed,
		EFoolAIDifficulty Diff,
		EFoolMatchOutcome Outcome,
		int32 PlayerArenaWins,
		int32 AIArenaWins,
		int32 PlayerTotal,
		int32 AITotal,
		EFoolHandRank BestRank)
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
		V.FinalResult.PlayerTotalScore = PlayerTotal;
		V.FinalResult.AITotalScore = AITotal;
		V.Arenas.SetNum(3);
		for (int32 i = 0; i < 3; ++i)
		{
			V.Arenas[i].ArenaIndex = i;
			V.Arenas[i].bEffectRevealed = true;
			V.Arenas[i].RevealedEffectId = EFoolArenaEffectId::CourtBonus;
			V.Arenas[i].Leader = (i < PlayerArenaWins) ? EFoolArenaWinner::Player : EFoolArenaWinner::AI;
			V.Arenas[i].PlayerScore.TotalScore = PlayerTotal / 3;
			V.Arenas[i].PlayerScore.BestHandRank = (i == 0) ? BestRank : EFoolHandRank::OnePair;
			V.Arenas[i].PlayerScore.HandBonus = (i == 0 && BestRank == EFoolHandRank::FullHouse) ? 55 : 15;
			V.Arenas[i].PlayerScore.BaseCardPoints = V.Arenas[i].PlayerScore.TotalScore - V.Arenas[i].PlayerScore.HandBonus;
			V.Arenas[i].AIScore.TotalScore = AITotal / 3;
		}
		return V;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsV14TrialsCoachAndControlsTest,
	"FoolCardsN.V14.FateTrialsCoachSortAndKeybinds",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsV14TrialsCoachAndControlsTest::RunTest(const FString& Parameters)
{
	const FString TempSlot = TEXT("FoolCardsN_TestCareer_V14_Isolated");
	if (UGameplayStatics::DoesSaveGameExist(TempSlot, UFoolCardsCareerSubsystem::kUserIndex))
	{
		UGameplayStatics::DeleteGameInSlot(TempSlot, UFoolCardsCareerSubsystem::kUserIndex);
	}

	// 1. Verify all 6 Curated Deterministic Fate Trials have valid definitions & unique seeds
	TestEqual(TEXT("Fate Trial count = 6"), UFoolCardsCareerSubsystem::GetFateTrialCount(), 6);
	TestEqual(TEXT("Max Trial stars = 18"), UFoolCardsCareerSubsystem::GetMaxTrialStars(), 18);
	TSet<int64> SeenSeeds;
	for (int32 i = 0; i < UFoolCardsCareerSubsystem::GetFateTrialCount(); ++i)
	{
		const FFoolFateTrialDefinition Def = UFoolCardsCareerSubsystem::GetFateTrialDefinition(i);
		TestEqual(TEXT("TrialIndex matches slot"), Def.TrialIndex, i);
		TestFalse(TEXT("Trial title non-empty"), Def.Title.IsEmpty());
		TestFalse(TEXT("Trial subtitle non-empty"), Def.Subtitle.IsEmpty());
		TestFalse(TEXT("Trial 3-star description non-empty"), Def.ThreeStarDescription.IsEmpty());
		TestTrue(TEXT("Trial 2-star threshold >= 200"), Def.TwoStarTargetScore >= 200);
		TestFalse(TEXT("Trial seed is unique"), SeenSeeds.Contains(Def.Seed));
		SeenSeeds.Add(Def.Seed);
	}

	// 2. Verify read-only 0/1/2/3 star evaluation across mastery rule types
	// Trial 0: Casual, 2* >= 220, 3* Sweep 3:0
	TestEqual(TEXT("Trial 0 loss -> 0 stars"),
		UFoolCardsCareerSubsystem::EvaluateTrialStars(0, MakeV14TrialResult(20261229LL, EFoolAIDifficulty::Casual, EFoolMatchOutcome::AIWin, 1, 2, 230, 240, EFoolHandRank::OnePair)), 0);
	TestEqual(TEXT("Trial 0 win below 220 -> 1 star"),
		UFoolCardsCareerSubsystem::EvaluateTrialStars(0, MakeV14TrialResult(20261229LL, EFoolAIDifficulty::Casual, EFoolMatchOutcome::PlayerWin, 2, 1, 205, 180, EFoolHandRank::OnePair)), 1);
	TestEqual(TEXT("Trial 0 win 2:1 >= 220 -> 2 stars"),
		UFoolCardsCareerSubsystem::EvaluateTrialStars(0, MakeV14TrialResult(20261229LL, EFoolAIDifficulty::Casual, EFoolMatchOutcome::PlayerWin, 2, 1, 230, 190, EFoolHandRank::TwoPair)), 2);
	TestEqual(TEXT("Trial 0 win 3:0 >= 220 -> 3 stars"),
		UFoolCardsCareerSubsystem::EvaluateTrialStars(0, MakeV14TrialResult(20261229LL, EFoolAIDifficulty::Casual, EFoolMatchOutcome::PlayerWin, 3, 0, 240, 160, EFoolHandRank::TwoPair)), 3);

	// Trial 1: 3* HighHand FullHouse+
	TestEqual(TEXT("Trial 1 win >= 235 with FullHouse -> 3 stars"),
		UFoolCardsCareerSubsystem::EvaluateTrialStars(1, MakeV14TrialResult(20261238LL, EFoolAIDifficulty::Casual, EFoolMatchOutcome::PlayerWin, 2, 1, 245, 200, EFoolHandRank::FullHouse)), 3);
	// Trial 2: 3* Margin >= 35
	TestEqual(TEXT("Trial 2 win >= 245 with +40 margin -> 3 stars"),
		UFoolCardsCareerSubsystem::EvaluateTrialStars(2, MakeV14TrialResult(20270101LL, EFoolAIDifficulty::Standard, EFoolMatchOutcome::PlayerWin, 2, 1, 250, 210, EFoolHandRank::TwoPair)), 3);
	// Trial 5: 3* Score >= 270
	TestEqual(TEXT("Trial 5 win >= 270 -> 3 stars"),
		UFoolCardsCareerSubsystem::EvaluateTrialStars(5, MakeV14TrialResult(20270122LL, EFoolAIDifficulty::Master, EFoolMatchOutcome::PlayerWin, 2, 1, 276, 240, EFoolHandRank::Straight)), 3);

	// 3. Verify CareerSubsystem star monotonicity (never downgrades best stars) & SaveGame round-trip
	UGameInstance* DummyGI = NewObject<UGameInstance>();
	UFoolCardsCareerSubsystem* Career = NewObject<UFoolCardsCareerSubsystem>(DummyGI);
	Career->SetSaveSlotNameOverride(TempSlot);
	Career->ResetCareerData(false);

	TArray<FString> Notes;
	TestTrue(TEXT("Record Trial 0 2-star finish"),
		Career->RecordCompletedMatch(MakeV14TrialResult(20261229LL, EFoolAIDifficulty::Casual, EFoolMatchOutcome::PlayerWin, 2, 1, 230, 180, EFoolHandRank::TwoPair), 100, Notes, false, false, 0, 0));
	TestEqual(TEXT("Trial 0 best stars = 2"), Career->GetTrialBestStars(0), 2);
	TestEqual(TEXT("History records TrialIndex = 0"), Career->GetCareerData().RecentMatches[0].TrialIndex, 0);

	// Re-run with 1 star should keep best = 2
	TestTrue(TEXT("Record Trial 0 1-star rerun"),
		Career->RecordCompletedMatch(MakeV14TrialResult(20261229LL, EFoolAIDifficulty::Casual, EFoolMatchOutcome::PlayerWin, 2, 1, 195, 180, EFoolHandRank::OnePair), 101, Notes, false, false, 0, 0));
	TestEqual(TEXT("Trial 0 best stars stays 2"), Career->GetTrialBestStars(0), 2);

	// Upgrade to 3 stars & persist to disk
	TestTrue(TEXT("Record Trial 0 3-star upgrade"),
		Career->RecordCompletedMatch(MakeV14TrialResult(20261229LL, EFoolAIDifficulty::Casual, EFoolMatchOutcome::PlayerWin, 3, 0, 260, 170, EFoolHandRank::FullHouse), 102, Notes, true, false, 0, 0));
	TestEqual(TEXT("Trial 0 best stars upgraded to 3"), Career->GetTrialBestStars(0), 3);
	TestEqual(TEXT("Total trial stars = 3"), Career->GetTotalTrialStars(), 3);

	UFoolCardsCareerSubsystem* Reloaded = NewObject<UFoolCardsCareerSubsystem>(DummyGI);
	Reloaded->SetSaveSlotNameOverride(TempSlot);
	Reloaded->LoadCareerFromDisk();
	TestEqual(TEXT("Reloaded Trial 0 best stars = 3"), Reloaded->GetTrialBestStars(0), 3);
	TestEqual(TEXT("Reloaded history TrialIndex = 0"), Reloaded->GetCareerData().RecentMatches[0].TrialIndex, 0);
	UGameplayStatics::DeleteGameInSlot(TempSlot, UFoolCardsCareerSubsystem::kUserIndex);

	// 4. Verify presentation-only Hand Sort preserves exact card multiset across all 3 modes
	TArray<FFoolCardInstanceUE> RawHand;
	auto MakeCard = [](int32 Id, EFoolCardSuit Suit, EFoolCardRank Rank)
	{
		FFoolCardInstanceUE C; C.CardId = Id; C.Suit = Suit; C.Rank = Rank; return C;
	};
	RawHand.Add(MakeCard(15, EFoolCardSuit::Cups, EFoolCardRank::Three));
	RawHand.Add(MakeCard(53, EFoolCardSuit::Joker, EFoolCardRank::JokerBig));
	RawHand.Add(MakeCard(12, EFoolCardSuit::Swords, EFoolCardRank::King));
	RawHand.Add(MakeCard(0,  EFoolCardSuit::Swords, EFoolCardRank::Ace));
	RawHand.Add(MakeCard(38, EFoolCardSuit::Wands, EFoolCardRank::King));

	const TArray<FFoolCardInstanceUE> Mode0 = UFoolCardsRootWidget::SortPlayerHandForDisplay(RawHand, 0);
	const TArray<FFoolCardInstanceUE> Mode1 = UFoolCardsRootWidget::SortPlayerHandForDisplay(RawHand, 1);
	const TArray<FFoolCardInstanceUE> Mode2 = UFoolCardsRootWidget::SortPlayerHandForDisplay(RawHand, 2);
	TestEqual(TEXT("Sort Mode 0 preserves exact draw order"), Mode0[0].CardId, 15);
	TestEqual(TEXT("Sort Mode 1 puts Grand Joker first"), Mode1[0].CardId, 53);
	TestEqual(TEXT("Sort Mode 1 breaks King tie by Suit (Swords before Wands)"), Mode1[1].CardId, 12);
	TestEqual(TEXT("Sort Mode 1 puts Ace last"), Mode1.Last().CardId, 0);
	TestEqual(TEXT("Sort Mode 2 groups Swords first (King then Ace)"), Mode2[0].CardId, 12);
	TestEqual(TEXT("Sort Mode 2 second card is Swords Ace"), Mode2[1].CardId, 0);
	TestEqual(TEXT("Sort Mode 2 puts Joker last"), Mode2.Last().CardId, 53);

	// 5. Verify FR-021 Dynamic Keybind Presets across all 3 layouts
	TestEqual(TEXT("Preset 0 Arena 0 = Q"), UFoolCardsRootWidget::GetArenaKeyLabelForPreset(0, 0), FString(TEXT("Q")));
	TestEqual(TEXT("Preset 1 Arena 0 = A"), UFoolCardsRootWidget::GetArenaKeyLabelForPreset(1, 0), FString(TEXT("A")));
	TestEqual(TEXT("Preset 2 Arena 2 = O"), UFoolCardsRootWidget::GetArenaKeyLabelForPreset(2, 2), FString(TEXT("O")));
	TestEqual(TEXT("Preset 1 Undo = X"),    UFoolCardsRootWidget::GetUndoKeyLabelForPreset(1), FString(TEXT("X")));
	TestEqual(TEXT("Preset 2 Swap = K"),    UFoolCardsRootWidget::GetSwapKeyLabelForPreset(2), FString(TEXT("K")));
	TestEqual(TEXT("Preset 0 Sort = S"),    UFoolCardsRootWidget::GetSortKeyLabelForPreset(0), FString(TEXT("S")));

	// 6. Verify 3D Showroom Auto-Turntable toggle & reset behavior
	AFoolCardsTabletopStage* Stage = NewObject<AFoolCardsTabletopStage>();
	TestFalse(TEXT("Auto-turntable defaults OFF"), Stage->IsShowroomAutoTurntableEnabled());
	Stage->SetShowroomAutoTurntable(true);
	TestTrue(TEXT("Auto-turntable toggles ON"), Stage->IsShowroomAutoTurntableEnabled());
	Stage->ResetShowroomInspectPose();
	TestFalse(TEXT("ResetShowroomInspectPose stops auto-turntable"), Stage->IsShowroomAutoTurntableEnabled());

	// 7. Verify v1.4 Markdown battle report header
	UFoolCardsRootWidget* Widget = NewObject<UFoolCardsRootWidget>();
	const FString Report = Widget->BuildShareableMatchReport(MakeV14TrialResult(20261229LL, EFoolAIDifficulty::Standard, EFoolMatchOutcome::PlayerWin, 2, 1, 270, 180, EFoolHandRank::FullHouse));
	TestTrue(TEXT("Report includes v1.4.0-rc1 tag"), Report.Contains(TEXT("v1.4.0-rc1")));
	TestTrue(TEXT("Report includes seed 20261229"), Report.Contains(TEXT("20261229")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsV14PolishGamepadAndIGPUTest,
	"FoolCardsN.V14.PolishGamepadAndIGPU",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsV14PolishGamepadAndIGPUTest::RunTest(const FString& Parameters)
{
	// 1. Low-Spec iGPU Graphics Quality Preset clamping & 3D stage integration (0 new shaders/PSOs)
	AFoolCardsTabletopStage* Stage = NewObject<AFoolCardsTabletopStage>();
	Stage->SetGraphicsQualityPreset(0);
	TestEqual(TEXT("Stage iGPU preset = 0"), Stage->GetGraphicsQualityPreset(), 0);
	Stage->SetGraphicsQualityPreset(1);
	TestEqual(TEXT("Stage Balanced preset = 1"), Stage->GetGraphicsQualityPreset(), 1);
	Stage->SetGraphicsQualityPreset(99);
	TestEqual(TEXT("Stage preset clamped at 2"), Stage->GetGraphicsQualityPreset(), 2);
	Stage->SetGraphicsQualityPreset(-5);
	TestEqual(TEXT("Stage preset clamped at 0"), Stage->GetGraphicsQualityPreset(), 0);
	// TriggerRevealComet & SetMatchResultAtmosphere safe on non-world object
	Stage->TriggerRevealComet(0);
	Stage->TriggerRevealComet(2);
	Stage->SetMatchResultAtmosphere(EFoolMatchOutcome::PlayerWin);
	Stage->SetMatchResultAtmosphere(EFoolMatchOutcome::AIWin);

	// 2. Quality Preset Display Labels
	TestEqual(TEXT("Quality label 0"), UFoolCardsRootWidget::GetGraphicsQualityPresetLabel(0), FString(TEXT("极速核显")));
	TestEqual(TEXT("Quality label 1"), UFoolCardsRootWidget::GetGraphicsQualityPresetLabel(1), FString(TEXT("剧场均衡")));
	TestEqual(TEXT("Quality label 2"), UFoolCardsRootWidget::GetGraphicsQualityPresetLabel(2), FString(TEXT("旗舰光影")));

	// 3. XInput Rumble Gating & Analog Stick Deadzone Verification
	UFoolCardsRootWidget* Widget = NewObject<UFoolCardsRootWidget>();
	Widget->SetUsingGamepadForTesting(false);
	Widget->TriggerGamepadRumble(0.5f, 0.1f, true, true);
	TestEqual(TEXT("Rumble suppressed in keyboard/mouse mode"), Widget->GetRumbleTriggerCountForTesting(), 0);

	Widget->SetUsingGamepadForTesting(true);
	Widget->TriggerGamepadRumble(0.5f, 0.1f, true, true);
	TestEqual(TEXT("Rumble dispatched in gamepad mode"), Widget->GetRumbleTriggerCountForTesting(), 1);

	// Analog stick within deadzone (0.20 < 0.52) should not consume input
	const FAnalogInputEvent SmallStick(EKeys::Gamepad_LeftX, FModifierKeysState(), 0, false, 0, 0, 0.20f);
	const FReply SmallReply = Widget->NativeOnAnalogValueChanged(FGeometry(), SmallStick);
	TestFalse(TEXT("Small analog deflection ignored inside deadzone"), SmallReply.IsEventHandled());

	// Analog stick beyond deadzone (0.85 >= 0.52) triggers gamepad navigation & sets cooldown
	const FAnalogInputEvent LargeStick(EKeys::Gamepad_LeftY, FModifierKeysState(), 0, false, 0, 0, -0.85f);
	const FReply LargeReply = Widget->NativeOnAnalogValueChanged(FGeometry(), LargeStick);
	TestTrue(TEXT("Large analog stick deflection handled"), LargeReply.IsEventHandled());
	TestTrue(TEXT("Analog stick activates gamepad input hints"), Widget->IsUsingGamepadHints());

	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
