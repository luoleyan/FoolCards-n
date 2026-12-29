#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"

#include "Data/FoolCardsCardDataAsset.h"
#include "Engine/GameInstance.h"
#include "Rules/FoolCardsMatchSubsystem.h"
#include "Settings/FoolCardsSettingsSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsM3CardCatalogTest,
	"FoolCardsN.VerticalSlice.M3.CardCatalog55Assets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsM3CardCatalogTest::RunTest(const FString& Parameters)
{
	UFoolCardsCardDataAsset* Catalog = NewObject<UFoolCardsCardDataAsset>();
	Catalog->PopulateCanonical55Entries();

	TestEqual(TEXT("54 canonical match cards in catalog"), Catalog->Cards.Num(), 54);
	TestEqual(TEXT("Card back asset key"), Catalog->CardBackEntry.AssetKey, FString(TEXT("card_back")));

	// Verify all 54 card PNGs + 1 card back PNG + 4 art_v5 JPGs exist on disk
	for (int32 Id = 0; Id < 54; ++Id)
	{
		FFoolCardVisualEntry Entry;
		TestTrue(FString::Printf(TEXT("Find card %d"), Id), Catalog->FindCardEntry(Id, Entry));
		const FString FullPath = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectDir(), Entry.FallbackRelativePngPath));
		TestTrue(FString::Printf(TEXT("PNG exists: %s"), *Entry.FallbackRelativePngPath),
			FPaths::FileExists(FullPath));
	}

	const TArray<FString> ExtraArtPaths = {
		Catalog->CardBackEntry.FallbackRelativePngPath,
		TEXT("ui/prototype/art_v5/bg_menu.jpg"),
		TEXT("ui/prototype/art_v5/bg_table.jpg"),
		TEXT("ui/prototype/art_v5/avatar_player_cel.jpg"),
		TEXT("ui/prototype/art_v5/avatar_opponent_cel.jpg")
	};
	for (const FString& Rel : ExtraArtPaths)
	{
		const FString FullPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), Rel));
		TestTrue(FString::Printf(TEXT("Art file exists: %s"), *Rel), FPaths::FileExists(FullPath));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsM3SettingsPersistenceTest,
	"FoolCardsN.VerticalSlice.M3.SettingsPersistence",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsM3SettingsPersistenceTest::RunTest(const FString& Parameters)
{
	UGameInstance* DummyGI = NewObject<UGameInstance>();
	UFoolCardsSettingsSubsystem* SubA = NewObject<UFoolCardsSettingsSubsystem>(DummyGI);
	SubA->ResetToDefaults(false);
	const FFoolCardsUserSettingsData OrigSettings = SubA->GetSettings();

	FFoolCardsUserSettingsData Custom;
	Custom.MasterVolume = 0.65f;
	Custom.MusicVolume = 0.40f;
	Custom.SfxVolume = 0.80f;
	Custom.ResolutionIndex = 1; // 1280x720
	Custom.bReducedMotion = true;
	Custom.bShowSuitTextAndShapeHints = false;
	Custom.bEnableTurnTimer60s = true;

	TestTrue(TEXT("Save settings to local slot"), SubA->ApplyAndSaveSettings(Custom, false));

	UFoolCardsSettingsSubsystem* SubB = NewObject<UFoolCardsSettingsSubsystem>(DummyGI);
	SubB->LoadSettingsFromDisk();
	const FFoolCardsUserSettingsData Loaded = SubB->GetSettings();

	TestTrue(TEXT("MasterVolume persisted"), FMath::IsNearlyEqual(Loaded.MasterVolume, 0.65f, 0.001f));
	TestTrue(TEXT("MusicVolume persisted"), FMath::IsNearlyEqual(Loaded.MusicVolume, 0.40f, 0.001f));
	TestTrue(TEXT("SfxVolume persisted"), FMath::IsNearlyEqual(Loaded.SfxVolume, 0.80f, 0.001f));
	TestEqual(TEXT("ResolutionIndex persisted"), Loaded.ResolutionIndex, 1);
	TestEqual(TEXT("bReducedMotion persisted"), Loaded.bReducedMotion, true);
	TestEqual(TEXT("bShowSuitTextAndShapeHints persisted"), Loaded.bShowSuitTextAndShapeHints, false);
	TestEqual(TEXT("bEnableTurnTimer60s persisted"), Loaded.bEnableTurnTimer60s, true);

	// Restore clean defaults (timer OFF per G0-10)
	SubB->ApplyAndSaveSettings(OrigSettings, false);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsM3SubsystemPlaythroughTest,
	"FoolCardsN.VerticalSlice.M3.SubsystemFullPlaythrough",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsM3SubsystemPlaythroughTest::RunTest(const FString& Parameters)
{
	UGameInstance* DummyGI = NewObject<UGameInstance>();
	UFoolCardsMatchSubsystem* Sub = NewObject<UFoolCardsMatchSubsystem>(DummyGI);

	int32 Wins = 0;
	int32 Losses = 0;

	// Run 30 complete 4-turn matches via the UE Blueprint subsystem facade
	for (int64 Seed = 100; Seed < 130; ++Seed)
	{
		Sub->StartNewMatch(Seed, false);
		TestTrue(TEXT("Conservation at match start"), Sub->VerifyDeckConservation());

		const FFoolDeckTrackerViewUE Tracker0 = Sub->GetDeckTrackerView();
		TestEqual(TEXT("Deck tracker totals 54"), Tracker0.UnknownPoolCount + Tracker0.KnownVisibleCount, 54);

		for (int32 Turn = 1; Turn <= 4; ++Turn)
		{
			FFoolPlayerVisibleViewUE View = Sub->GetPlayerVisibleView();
			TestEqual(TEXT("Current turn matches"), View.TurnNumber, Turn);

			// Exercise preview -> stage -> undo -> re-stage -> swap -> submit
			if (Turn == 1 && View.PlayerHand.Num() >= 3)
			{
				const int32 C0 = View.PlayerHand[0].CardId;
				const FFoolPlacementPreviewUE Preview = Sub->SimulatePlacementPreview(C0, 0);
				TestTrue(TEXT("Preview legal"), Preview.bLegal);

				TestTrue(TEXT("Stage card 0"), Sub->StagePlayerCard(C0, 0).bSuccess);
				const FFoolScoreBreakdownUE StagedScore = Sub->GetPlayerArenaScoreWithStaged(0);
				TestEqual(TEXT("Live staged score matches preview"), StagedScore.TotalScore, Preview.AfterScore.TotalScore);

				TestTrue(TEXT("Undo card 0"), Sub->UndoLastStagedCard().bSuccess);
				TestTrue(TEXT("Swap card 2"), Sub->SwapPlayerCard(View.PlayerHand[2].CardId).bSuccess);
				View = Sub->GetPlayerVisibleView();
			}

			// Stage up to 2 cards greedily using SimulatePlacementPreview
			for (int32 p = 0; p < 2; ++p)
			{
				View = Sub->GetPlayerVisibleView();
				if (View.PlayerRemainingPlays <= 0 || View.PlayerHand.Num() == 0) break;

				int32 BestCard = -1;
				int32 BestArena = -1;
				int32 BestGain = -99999;
				for (const FFoolCardInstanceUE& C : View.PlayerHand)
				{
					for (int32 a = 0; a < 3; ++a)
					{
						const FFoolPlacementPreviewUE Pr = Sub->SimulatePlacementPreview(C.CardId, a);
						if (Pr.bLegal && Pr.ScoreDelta > BestGain)
						{
							BestGain = Pr.ScoreDelta;
							BestCard = C.CardId;
							BestArena = a;
						}
					}
				}
				if (BestCard >= 0 && BestArena >= 0)
				{
					TestTrue(TEXT("Greedy stage legal"), Sub->StagePlayerCard(BestCard, BestArena).bSuccess);
				}
			}

			TestTrue(TEXT("Submit turn"), Sub->SubmitPlayerTurn(true).bSuccess);
			TestTrue(TEXT("Conservation after turn"), Sub->VerifyDeckConservation());
		}

		const FFoolPlayerVisibleViewUE EndView = Sub->GetPlayerVisibleView();
		TestEqual(TEXT("Match ended after Turn 4"), EndView.Phase, EFoolMatchPhase::MatchEnded);
		TestTrue(TEXT("PublicLog recorded events"), EndView.PublicLog.Num() > 0);
		if (EndView.FinalResult.Outcome == EFoolMatchOutcome::PlayerWin) Wins++;
		else if (EndView.FinalResult.Outcome == EFoolMatchOutcome::AIWin) Losses++;
	}

	TestTrue(TEXT("Automated playthrough produced both PlayerWin and AIWin"), Wins > 0 && Losses > 0);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
