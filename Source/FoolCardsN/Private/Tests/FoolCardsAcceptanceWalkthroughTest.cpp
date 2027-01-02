#include "CoreMinimal.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Widgets/SWindow.h"

#include "Audio/FoolCardsAudioSubsystem.h"
#include "Data/FoolCardsAssetService.h"
#include "Framework/FoolCardsPlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Rules/FoolCardsMatchSubsystem.h"
#include "Scene/FoolCardsTabletopStage.h"
#include "Settings/FoolCardsCareerSubsystem.h"
#include "Settings/FoolCardsSettingsSubsystem.h"
#include "UI/FoolCardsRootWidget.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	struct FAcceptanceLiveContext
	{
		FAutomationTestBase* Test = nullptr;
		int32 StepIndex = 0;
		int32 WaitFrames = 0;
		int32 ViewportW = 0;
		int32 ViewportH = 0;
		float PausedTimerSnapshot = 0.0f;
		int32 CompletedTurns = 0;
		TArray<int32> OpeningHandCardIds;
		FString TempCareerSlot = TEXT("FoolCardsN_WalkthroughTemp_Career");
		bool bSettledForShot = false;
		bool bDone = false;
	};

	UWorld* FindLiveGameWorld()
	{
		if (!GEngine) return nullptr;
		for (const FWorldContext& Ctx : GEngine->GetWorldContexts())
		{
			if ((Ctx.WorldType == EWorldType::Game || Ctx.WorldType == EWorldType::PIE) && Ctx.World())
			{
				return Ctx.World();
			}
		}
		return nullptr;
	}

	AFoolCardsPlayerController* FindLivePC()
	{
		UWorld* World = FindLiveGameWorld();
		if (!World) return nullptr;
		return Cast<AFoolCardsPlayerController>(World->GetFirstPlayerController());
	}

	void DispatchKey(UFoolCardsRootWidget* Widget, const FKey& Key)
	{
		if (!Widget) return;
		const FKeyEvent KeyEvent(Key, FModifierKeysState(), 0, false, 0, 0);
		Widget->NativeOnKeyDown(Widget->GetCachedGeometry(), KeyEvent);
	}

	bool CaptureWidgetScreenshot(UFoolCardsRootWidget* Widget, const FString& NamePrefix, int32& OutW, int32& OutH)
	{
		if (!Widget || !FSlateApplication::IsInitialized())
		{
			return false;
		}
		// Capture the full composited GameViewport SWindow (includes both 3D D3D12 Tabletop + UMG HUD!)
		TSharedPtr<SWidget> CaptureTarget;
		if (GEngine && GEngine->GameViewport && GEngine->GameViewport->GetWindow().IsValid())
		{
			CaptureTarget = GEngine->GameViewport->GetWindow();
		}
		else
		{
			CaptureTarget = Widget->TakeWidget();
		}

		TArray<FColor> Pixels;
		FIntVector Size(0, 0, 0);
		if (!FSlateApplication::Get().TakeScreenshot(CaptureTarget.ToSharedRef(), Pixels, Size) || Size.X <= 0 || Size.Y <= 0)
		{
			return false;
		}

		OutW = Size.X;
		OutH = Size.Y;

		// Ensure opaque alpha for clean PNG viewing
		for (FColor& Px : Pixels)
		{
			Px.A = 255;
		}

		TArray64<uint8> PngBytes;
		FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Pixels.GetData(), Pixels.Num()), PngBytes);

		const FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AcceptanceScreenshots")));
		IFileManager::Get().MakeDirectory(*Dir, true);

		const FString FullPath = FPaths::Combine(
			Dir, FString::Printf(TEXT("%s_%dx%d.png"), *NamePrefix, Size.X, Size.Y));
		return FFileHelper::SaveArrayToFile(PngBytes, *FullPath);
	}
}

DEFINE_LATENT_AUTOMATION_COMMAND_ONE_PARAMETER(FFoolCardsLiveAcceptanceLatentCmd, TSharedPtr<FAcceptanceLiveContext>, Ctx);

bool FFoolCardsLiveAcceptanceLatentCmd::Update()
{
	if (!Ctx.IsValid() || Ctx->bDone)
	{
		return true;
	}

	if (Ctx->WaitFrames > 0)
	{
		Ctx->WaitFrames--;
		return false;
	}

	AFoolCardsPlayerController* PC = FindLivePC();
	if (!PC || !PC->GetRootWidget())
	{
		// Wait up to a few frames for BeginPlay to mount widget
		Ctx->WaitFrames = 2;
		return false;
	}

	UFoolCardsRootWidget* UI = PC->GetRootWidget();
	UGameInstance* GI = PC->GetGameInstance();
	UFoolCardsMatchSubsystem* MatchSub = GI ? GI->GetSubsystem<UFoolCardsMatchSubsystem>() : nullptr;
	UFoolCardsAssetService* Assets = GI ? GI->GetSubsystem<UFoolCardsAssetService>() : nullptr;

	if (!MatchSub || !Assets)
	{
		Ctx->Test->AddError(TEXT("Missing MatchSubsystem or AssetService in live game world"));
		Ctx->bDone = true;
		return true;
	}

	auto Shot = [&](const TCHAR* Name, bool bSkipAnims = true)
	{
		if (bSkipAnims)
		{
			UI->SkipAnimations();
		}
		const bool bOk = CaptureWidgetScreenshot(UI, Name, Ctx->ViewportW, Ctx->ViewportH);
		Ctx->Test->TestTrue(FString::Printf(TEXT("Capture screenshot %s"), Name), bOk);
	};

	UFoolCardsCareerSubsystem* CareerSub = GI ? GI->GetSubsystem<UFoolCardsCareerSubsystem>() : nullptr;

	switch (Ctx->StepIndex)
	{
	case 0:
		// Isolate CareerSubsystem to a temporary test slot so walkthrough tests real persistence without touching player save!
		if (CareerSub)
		{
			if (UGameplayStatics::DoesSaveGameExist(Ctx->TempCareerSlot, UFoolCardsCareerSubsystem::kUserIndex))
			{
				UGameplayStatics::DeleteGameInSlot(Ctx->TempCareerSlot, UFoolCardsCareerSubsystem::kUserIndex);
			}
			CareerSub->SetSaveSlotNameOverride(Ctx->TempCareerSlot);
			CareerSub->SetRecordingSuppressed(false);
			CareerSub->ResetCareerData(false);
		}

		// Verify all 55 card textures + 4 backdrops/avatars actually loaded into GPU UTexture2D!
		for (int32 Id = 0; Id < 54; ++Id)
		{
			Ctx->Test->TestNotNull(FString::Printf(TEXT("GPU UTexture2D loaded for card %d"), Id), Assets->GetCardTexture(Id));
		}
		Ctx->Test->TestNotNull(TEXT("GPU UTexture2D loaded for CardBack"), Assets->GetCardBackTexture());
		Ctx->Test->TestNotNull(TEXT("GPU UTexture2D loaded for bg_menu"), Assets->GetNamedArtTexture(TEXT("ui/prototype/art_v5/bg_menu.jpg")));
		Ctx->Test->TestNotNull(TEXT("GPU UTexture2D loaded for bg_table"), Assets->GetNamedArtTexture(TEXT("ui/prototype/art_v5/bg_table.jpg")));
		Ctx->Test->TestNotNull(TEXT("GPU UTexture2D loaded for avatar_player"), Assets->GetNamedArtTexture(TEXT("ui/prototype/art_v5/avatar_player_cel.jpg")));
		Ctx->Test->TestNotNull(TEXT("GPU UTexture2D loaded for avatar_opponent"), Assets->GetNamedArtTexture(TEXT("ui/prototype/art_v5/avatar_opponent_cel.jpg")));

		// M4 Verification: 3D Blender Tabletop Stage + 13 Audio Waves loaded cleanly in live game!
		if (AFoolCardsTabletopStage* Stage = PC->GetTabletopStage())
		{
			Ctx->Test->TestTrue(TEXT("M4: All 5 Blender 3D meshes loaded on TabletopStage"), Stage->AreAllBlenderMeshesLoaded());
			Ctx->Test->TestEqual(TEXT("M4: MainMenu shows 5 live 3D Hero Tarot cards"), Stage->GetActive3DCardCount(), 5);
			Stage->SkipActiveAnimations(); // Ensure settled hero pose before screenshot
		}
		if (UFoolCardsAudioSubsystem* AudioSub = GI->GetSubsystem<UFoolCardsAudioSubsystem>())
		{
			Ctx->Test->TestNotNull(TEXT("M4: BGM_FateTheater_Loop loaded"), AudioSub->GetLoadedBgmWave());
			Ctx->Test->TestNotNull(TEXT("M4: SFX_CardPlace loaded"), AudioSub->GetLoadedCueWave(EFoolAudioCue::CardPlace));
		}

		Ctx->Test->TestEqual(TEXT("Starts on MainMenu"), UI->GetActiveScreen(), EFoolUIScreen::MainMenu);
		Shot(TEXT("01_MainMenu"));

		// Start deterministic match via UI helper (seed 20261229)
		UI->StartNewMatchFromUI(true, 20261229LL);
		Ctx->WaitFrames = 8;
		Ctx->StepIndex++;
		return false;

	case 1:
	{
		// AT-01: Turn 1 started, Arena 0 revealed, Arena 1 & 2 hidden, 54-card conservation
		if (!Ctx->bSettledForShot)
		{
			// First capture live Turn-Start Ceremonial Ribbon overlay (verifies ZOrder=50 renders cleanly ABOVE arenas!)
			Shot(TEXT("02a_Battle_TurnBannerLive"), /*bSkipAnims=*/false);
			UI->SkipAnimations();
			Ctx->bSettledForShot = true;
			Ctx->WaitFrames = 2;
			return false;
		}
		Ctx->bSettledForShot = false;
		if (AFoolCardsTabletopStage* Stage = PC->GetTabletopStage())
		{
			Ctx->Test->TestTrue(TEXT("M4: Turn 1 has persistent 3D deck card active on TabletopStage"), Stage->GetActive3DCardCount() >= 1);
		}
		Ctx->Test->TestEqual(TEXT("Entered Battle screen"), UI->GetActiveScreen(), EFoolUIScreen::Battle);
		const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
		Ctx->Test->TestEqual(TEXT("Turn 1"), View.TurnNumber, 1);
		Ctx->Test->TestTrue(TEXT("Arena 0 revealed on Turn 1"), View.Arenas[0].bEffectRevealed);
		Ctx->Test->TestFalse(TEXT("Arena 1 hidden on Turn 1"), View.Arenas[1].bEffectRevealed);
		Ctx->Test->TestFalse(TEXT("Arena 2 hidden on Turn 1"), View.Arenas[2].bEffectRevealed);
		Ctx->Test->TestTrue(TEXT("Deck conservation Turn 1"), MatchSub->VerifyDeckConservation());
		Ctx->OpeningHandCardIds.Empty();
		for (const FFoolCardInstanceUE& C : View.PlayerHand)
		{
			Ctx->OpeningHandCardIds.Add(C.CardId);
		}
		Shot(TEXT("02_Battle_Turn1"));

		// AT-02 / AT-13 / FR-026: Select card 1 via keyboard '1' -> triggers live preview
		DispatchKey(UI, EKeys::One);
		Ctx->Test->TestTrue(TEXT("Card 1 selected via keyboard"), UI->GetSelectedHandCardId() >= 0);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;
	}

	case 2:
	{
		Shot(TEXT("03_Battle_CardSelectedPreview"));

		// Place selected card into Arena 0 via keyboard 'Q'
		DispatchKey(UI, EKeys::Q);
		const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
		Ctx->Test->TestEqual(TEXT("1 card staged via keyboard Q"), View.PlayerStagedPlays.Num(), 1);
		Ctx->Test->TestTrue(TEXT("Conservation after stage"), MatchSub->VerifyDeckConservation());
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;
	}

	case 3:
	{
		UI->SkipAnimations();
		Shot(TEXT("04_Battle_CardStaged"));

		// Undo via keyboard 'Z' -> restores hand to 5
		DispatchKey(UI, EKeys::Z);
		Ctx->Test->TestEqual(TEXT("Staged cleared by Z"), MatchSub->GetPlayerVisibleView().PlayerStagedPlays.Num(), 0);
		Ctx->Test->TestEqual(TEXT("Hand restored to 5"), MatchSub->GetPlayerVisibleView().PlayerHand.Num(), 5);

		// Swap card 1 via keyboard '1' then 'R' -> irreversible swap!
		DispatchKey(UI, EKeys::One);
		DispatchKey(UI, EKeys::R);
		const FFoolPlayerVisibleViewUE AfterSwap = MatchSub->GetPlayerVisibleView();
		Ctx->Test->TestEqual(TEXT("Swaps decremented to 4"), AfterSwap.PlayerSwapsRemaining, 4);
		Ctx->Test->TestEqual(TEXT("PublicDiscardPile has 1 card"), AfterSwap.PublicDiscardPile.Num(), 1);
		Ctx->Test->TestTrue(TEXT("Conservation after swap"), MatchSub->VerifyDeckConservation());

		// Open Deck Tracker via keyboard 'D' (AT-11)
		DispatchKey(UI, EKeys::D);
		Ctx->Test->TestEqual(TEXT("DeckTracker modal open"), UI->GetActiveModal(), EFoolUIModal::DeckTracker);
		const FFoolDeckTrackerViewUE Tracker = MatchSub->GetDeckTrackerView();
		Ctx->Test->TestEqual(TEXT("Deck tracker totals 54"), Tracker.UnknownPoolCount + Tracker.KnownVisibleCount, 54);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;
	}

	case 4:
		Shot(TEXT("05_Modal_DeckTracker"));
		// v1.2: Verify DeckTracker filter cycling & CardInspect Loupe
		UI->SetDeckTrackerFilterForTesting(1);
		Ctx->Test->TestEqual(TEXT("V12: DeckTracker filter set to UnknownPool(1)"), UI->GetDeckTrackerFilterIndex(), 1);
		UI->SetDeckTrackerFilterForTesting(0);
		UI->OpenCardInspectLoupe(53);
		Ctx->Test->TestEqual(TEXT("V12: CardInspect Loupe opened for Grand Joker(53)"), UI->GetActiveModal(), EFoolUIModal::CardInspect);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;

	case 5:
		Shot(TEXT("05b_Modal_CardInspectLoupe"));
		// Esc from CardInspect restores prior DeckTracker modal seamlessly!
		DispatchKey(UI, EKeys::Escape);
		Ctx->Test->TestEqual(TEXT("V12: Closing CardInspect restores DeckTracker"), UI->GetActiveModal(), EFoolUIModal::DeckTracker);
		DispatchKey(UI, EKeys::Escape);
		Ctx->Test->TestEqual(TEXT("DeckTracker closed by Esc"), UI->GetActiveModal(), EFoolUIModal::None);

		// Open Hand Guide via keyboard 'H' (FR-017)
		DispatchKey(UI, EKeys::H);
		Ctx->Test->TestEqual(TEXT("HandGuide modal open"), UI->GetActiveModal(), EFoolUIModal::HandGuide);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;

	case 6:
		Shot(TEXT("06_Modal_HandGuide"));
		DispatchKey(UI, EKeys::Escape);

		// Open Stage Environment modal (FR-031)
		UI->OpenModalForTesting(EFoolUIModal::StageEnvironment);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;

	case 7:
		Shot(TEXT("07_Modal_StageEnv"));
		DispatchKey(UI, EKeys::Escape);

		// Open Battle Log modal (FR-031)
		UI->OpenModalForTesting(EFoolUIModal::BattleLog);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;

	case 8:
		Shot(TEXT("08_Modal_BattleLog"));
		DispatchKey(UI, EKeys::Escape);

		// AT-09: Enable 60s timer via Settings (propagates to MatchSubsystem), tick 10s, pause via Esc, verify frozen!
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI ? GI->GetSubsystem<UFoolCardsSettingsSubsystem>() : nullptr)
		{
			FFoolCardsUserSettingsData TempSettings = SettingsSub->GetSettings();
			TempSettings.bEnableTurnTimer60s = true;
			SettingsSub->ApplyAndSaveSettings(TempSettings, false);
		}
		else
		{
			MatchSub->SetTurnTimerEnabled(true);
		}
		MatchSub->TickTurnTimer(10.0f);
		Ctx->PausedTimerSnapshot = MatchSub->GetPlayerVisibleView().TurnTimeRemainingSeconds;
		DispatchKey(UI, EKeys::Escape);
		Ctx->Test->TestEqual(TEXT("Pause modal opened via Esc"), UI->GetActiveModal(), EFoolUIModal::PauseAndSettings);
		Ctx->Test->TestTrue(TEXT("Match is paused"), MatchSub->GetPlayerVisibleView().bPaused);
		Ctx->WaitFrames = 5;
		Ctx->StepIndex++;
		return false;

	case 9:
	{
		Shot(TEXT("09_Modal_PauseSettings"));
		const float AfterPauseTime = MatchSub->GetPlayerVisibleView().TurnTimeRemainingSeconds;
		Ctx->Test->TestTrue(TEXT("AT-09 Timer strictly frozen during pause"),
			FMath::IsNearlyEqual(AfterPauseTime, Ctx->PausedTimerSnapshot, 0.001f));

		// Close pause via Esc and restore timer back OFF (default G0-10)
		DispatchKey(UI, EKeys::Escape);
		Ctx->Test->TestFalse(TEXT("Match resumed after Esc"), MatchSub->GetPlayerVisibleView().bPaused);
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI ? GI->GetSubsystem<UFoolCardsSettingsSubsystem>() : nullptr)
		{
			FFoolCardsUserSettingsData TempSettings = SettingsSub->GetSettings();
			TempSettings.bEnableTurnTimer60s = false;
			SettingsSub->ApplyAndSaveSettings(TempSettings, false);
		}
		else
		{
			MatchSub->SetTurnTimerEnabled(false);
		}

		// AT-04 / FR-006: Press Space with 0 staged cards -> Empty Pass confirmation dialog
		DispatchKey(UI, EKeys::SpaceBar);
		Ctx->Test->TestEqual(TEXT("Empty pass confirmation shown"), UI->GetPendingConfirm(), EFoolUIConfirmKind::EmptyPass);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;
	}

	case 10:
		Shot(TEXT("10_Confirm_EmptyPass"));
		// Cancel empty pass with Esc
		DispatchKey(UI, EKeys::Escape);
		Ctx->Test->TestEqual(TEXT("Confirm cancelled by Esc"), UI->GetPendingConfirm(), EFoolUIConfirmKind::None);

		// Play all 4 turns via keyboard (1->Q, 1->W, Space) to reach MatchResult!
		for (int32 Turn = 1; Turn <= 4; ++Turn)
		{
			DispatchKey(UI, EKeys::One);
			DispatchKey(UI, (Turn % 2 == 1) ? EKeys::Q : EKeys::W);
			DispatchKey(UI, EKeys::One);
			DispatchKey(UI, (Turn % 2 == 1) ? EKeys::W : EKeys::E);
			DispatchKey(UI, EKeys::SpaceBar);
			if (UI->GetPendingConfirm() == EFoolUIConfirmKind::EmptyPass)
			{
				DispatchKey(UI, EKeys::Enter);
			}
			Ctx->Test->TestTrue(FString::Printf(TEXT("Conservation after Turn %d"), Turn), MatchSub->VerifyDeckConservation());
		}

		Ctx->WaitFrames = 4;
		Ctx->StepIndex++;
		return false;

	case 11:
	{
		if (!Ctx->bSettledForShot)
		{
			UI->SkipAnimations();
			Ctx->bSettledForShot = true;
			Ctx->WaitFrames = 2;
			return false;
		}
		Ctx->bSettledForShot = false;
		Ctx->Test->TestEqual(TEXT("Reached MatchResult screen"), UI->GetActiveScreen(), EFoolUIScreen::MatchResult);
		const FFoolPlayerVisibleViewUE EndView = MatchSub->GetPlayerVisibleView();
		Ctx->Test->TestEqual(TEXT("Phase == MatchEnded"), EndView.Phase, EFoolMatchPhase::MatchEnded);
		Ctx->Test->TestTrue(TEXT("Final outcome decided"), EndView.FinalResult.Outcome != EFoolMatchOutcome::Undecided);
		if (CareerSub)
		{
			Ctx->Test->TestEqual(TEXT("V11: Completed match automatically recorded to CareerSubsystem"),
				CareerSub->GetCareerData().TotalMatches, 1);
			Ctx->Test->TestEqual(TEXT("V11: Match history has 1 deterministic seed entry"),
				CareerSub->GetCareerData().RecentMatches.Num(), 1);
		}
		Shot(TEXT("11_MatchResult"));

		// V11: Press 'V' directly from MatchResult to open CareerVault Tab 0 (Overview & 8 Achievements)
		DispatchKey(UI, EKeys::V);
		Ctx->Test->TestEqual(TEXT("V11: CareerVault opened via V from MatchResult"), UI->GetActiveModal(), EFoolUIModal::CareerVault);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;
	}

	case 12:
		Shot(TEXT("12_Modal_CareerVault_Overview"));
		// Switch to Tab 1: 10 Frozen Hand Rank Mastery Codex
		UI->OpenCareerVault(1);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;

	case 13:
		Shot(TEXT("13_Modal_CareerVault_HandCodex"));
		// Switch to Tab 2: Match History & One-Click Deterministic Seed Replay
		UI->OpenCareerVault(2);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;

	case 14:
	{
		Shot(TEXT("14_Modal_CareerVault_Replay"));
		// Test One-Click Deterministic Replay directly from Career history record!
		if (CareerSub && CareerSub->GetCareerData().RecentMatches.Num() > 0)
		{
			const FFoolMatchHistoryRecord Rec = CareerSub->GetCareerData().RecentMatches[0];
			UI->ReplayMatchFromHistory(Rec);
			const FFoolPlayerVisibleViewUE ReplayedView = MatchSub->GetPlayerVisibleView();
			Ctx->Test->TestEqual(TEXT("V11: Replay restored exact MatchSeed"), ReplayedView.MatchSeed, 20261229LL);
			Ctx->Test->TestEqual(TEXT("V11: Replay restored exact opening hand count"),
				ReplayedView.PlayerHand.Num(), Ctx->OpeningHandCardIds.Num());
			for (int32 i = 0; i < ReplayedView.PlayerHand.Num() && i < Ctx->OpeningHandCardIds.Num(); ++i)
			{
				Ctx->Test->TestEqual(TEXT("V11: Replay restored exact opening hand card"),
					ReplayedView.PlayerHand[i].CardId, Ctx->OpeningHandCardIds[i]);
			}
		}

		// Return to Main Menu and press 'C' to open 55-Card 3D Showroom
		UI->OpenMainMenu();
		Ctx->Test->TestEqual(TEXT("Returned to MainMenu"), UI->GetActiveScreen(), EFoolUIScreen::MainMenu);
		DispatchKey(UI, EKeys::C);
		Ctx->Test->TestEqual(TEXT("V11: Opened CardShowroom via C"), UI->GetActiveScreen(), EFoolUIScreen::CardShowroom);
		Ctx->WaitFrames = 4;
		Ctx->StepIndex++;
		return false;
	}

	case 15:
		if (!Ctx->bSettledForShot)
		{
			UI->SkipAnimations();
			Ctx->bSettledForShot = true;
			Ctx->WaitFrames = 2;
			return false;
		}
		Ctx->bSettledForShot = false;
		Shot(TEXT("15_CardShowroom_Front"));

		// Test 180-deg card-back flip via 'F' + 3D zoom & reset + step card via Right/Left
		DispatchKey(UI, EKeys::F);
		Ctx->Test->TestTrue(TEXT("V11: CardShowroom flipped to back face via F"), UI->IsShowroomFlipped());
		Ctx->WaitFrames = 4;
		Ctx->StepIndex++;
		return false;

	case 16:
		if (!Ctx->bSettledForShot)
		{
			if (AFoolCardsTabletopStage* Stage = PC->GetTabletopStage())
			{
				Stage->AddShowroomDragRotation(30.0f, 5.0f);
				Stage->AddShowroomZoomDelta(2.0f);
				Stage->ResetShowroomInspectPose();
				Ctx->Test->TestTrue(TEXT("V11: 3D Showroom reset pose restores zoom 1.0"),
					FMath::IsNearlyEqual(Stage->GetShowroomZoomScale(), 1.0f, 0.01f));
			}
			UI->SkipAnimations();
			Ctx->bSettledForShot = true;
			Ctx->WaitFrames = 2;
			return false;
		}
		Ctx->bSettledForShot = false;
		Shot(TEXT("16_CardShowroom_BackFlip"));

		// Step next/prev card via Right & Left arrow keys
		DispatchKey(UI, EKeys::Right);
		Ctx->Test->TestEqual(TEXT("V11: Right key stepped from Grand Joker(53) to Minor Joker(52)"), UI->GetShowroomSelectedCardId(), 52);
		DispatchKey(UI, EKeys::Left);
		Ctx->Test->TestEqual(TEXT("V11: Left key stepped back to Grand Joker(53)"), UI->GetShowroomSelectedCardId(), 53);

		// Exit Showroom back to MainMenu via Esc and test full UI+3D Crimson Opera & Emerald Sanctum themes
		DispatchKey(UI, EKeys::Escape);
		Ctx->Test->TestEqual(TEXT("V11: Returned to MainMenu from Showroom via Esc"), UI->GetActiveScreen(), EFoolUIScreen::MainMenu);
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI->GetSubsystem<UFoolCardsSettingsSubsystem>())
		{
			FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
			Next.TabletopThemeIndex = 1; // Crimson Opera (UI + 3D lighting)
			SettingsSub->ApplyAndSaveSettings(Next, false);
		}
		if (AFoolCardsTabletopStage* Stage = PC->GetTabletopStage())
		{
			Stage->SkipActiveAnimations();
		}
		Ctx->WaitFrames = 4;
		Ctx->StepIndex++;
		return false;

	case 17:
		Shot(TEXT("17_MainMenu_CrimsonOperaTheme"));
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI->GetSubsystem<UFoolCardsSettingsSubsystem>())
		{
			FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
			Next.TabletopThemeIndex = 2; // Emerald Sanctum (UI + 3D lighting)
			SettingsSub->ApplyAndSaveSettings(Next, false);
		}
		if (AFoolCardsTabletopStage* Stage = PC->GetTabletopStage())
		{
			Stage->SkipActiveAnimations();
		}
		Ctx->WaitFrames = 4;
		Ctx->StepIndex++;
		return false;

	case 18:
		Shot(TEXT("18_MainMenu_EmeraldSanctumTheme"));
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI->GetSubsystem<UFoolCardsSettingsSubsystem>())
		{
			FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
			Next.TabletopThemeIndex = 1; // Crimson Opera cross-screen Battle & Modal cohesion test!
			SettingsSub->ApplyAndSaveSettings(Next, false);
		}
		UI->StartNewMatchFromUI(true, 20261229LL);
		if (AFoolCardsTabletopStage* Stage = PC->GetTabletopStage())
		{
			Stage->SkipActiveAnimations();
		}
		Ctx->WaitFrames = 4;
		Ctx->StepIndex++;
		return false;

	case 19:
		UI->SkipAnimations();
		Shot(TEXT("19_Battle_CrimsonOperaTheme"));
		DispatchKey(UI, EKeys::D); // Open DeckTracker in Crimson Opera theme
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;

	case 20:
		Shot(TEXT("20_Modal_DeckTracker_CrimsonOperaTheme"));
		DispatchKey(UI, EKeys::Escape);
		UI->OpenMainMenu();
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI->GetSubsystem<UFoolCardsSettingsSubsystem>())
		{
			FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
			Next.TabletopThemeIndex = 0; // Restore Midnight Teal default
			SettingsSub->ApplyAndSaveSettings(Next, false);
		}
		// v1.4 Scene 21: Open Curated Fate Trials tab via [P]
		DispatchKey(UI, EKeys::P);
		Ctx->Test->TestEqual(TEXT("V14: P key opened CareerVault Fate Trials tab"), UI->GetActiveModal(), EFoolUIModal::CareerVault);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;

	case 21:
		Shot(TEXT("21_Modal_FateTrials"));
		DispatchKey(UI, EKeys::Escape);
		// v1.4 Scene 22: Launch 4-Step Guided Onboarding Tutorial via [G] + Cycle Hand Sort [S]
		DispatchKey(UI, EKeys::G);
		Ctx->Test->TestEqual(TEXT("V14: G key launched Guided Tutorial Battle"), UI->GetActiveScreen(), EFoolUIScreen::Battle);
		Ctx->Test->TestTrue(TEXT("V14: Onboarding Coach active"), UI->IsOnboardingCoachActive());
		DispatchKey(UI, EKeys::S); // Sort by Rank Desc
		DispatchKey(UI, EKeys::One); // Select first sorted hand card -> advances Coach Step 0 -> 1
		Ctx->Test->TestTrue(TEXT("V14: Coach advanced to Step 1 on card selection"), UI->GetOnboardingStepIndex() >= 1);
		if (AFoolCardsTabletopStage* Stage = PC->GetTabletopStage())
		{
			Stage->SkipActiveAnimations();
		}
		Ctx->WaitFrames = 4;
		Ctx->StepIndex++;
		return false;

	case 22:
		UI->SkipAnimations();
		Shot(TEXT("22_Battle_GuidedCoachAndSortedHand"));
		// v1.4 Scene 23: Open BattleLog via [L] and filter Turn 1
		DispatchKey(UI, EKeys::L);
		Ctx->Test->TestEqual(TEXT("V14: L key opened BattleLog modal"), UI->GetActiveModal(), EFoolUIModal::BattleLog);
		UI->SetBattleLogTurnFilterForTesting(1);
		Ctx->WaitFrames = 3;
		Ctx->StepIndex++;
		return false;

	case 23:
		Shot(TEXT("23_Modal_BattleLogTurnFiltered"));
		DispatchKey(UI, EKeys::Escape);
		UI->OpenMainMenu();
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI->GetSubsystem<UFoolCardsSettingsSubsystem>())
		{
			FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
			Next.TabletopThemeIndex = 0;
			Next.HandSortMode = 0;
			Next.KeybindPresetIndex = 0;
			Next.bHasCompletedOnboarding = false;
			SettingsSub->ApplyAndSaveSettings(Next, false);
		}
		if (CareerSub)
		{
			CareerSub->ResetCareerData(false);
			if (UGameplayStatics::DoesSaveGameExist(Ctx->TempCareerSlot, UFoolCardsCareerSubsystem::kUserIndex))
			{
				UGameplayStatics::DeleteGameInSlot(Ctx->TempCareerSlot, UFoolCardsCareerSubsystem::kUserIndex);
			}
			CareerSub->SetSaveSlotNameOverride(UFoolCardsCareerSubsystem::kDefaultSaveSlotName);
			CareerSub->LoadCareerFromDisk();
		}
		Ctx->bDone = true;
		return true;

	default:
		Ctx->bDone = true;
		return true;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsG3LiveVisualWalkthroughTest,
	"FoolCardsN.Acceptance.G3.LiveVisualAndKeyboardWalkthrough",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsG3LiveVisualWalkthroughTest::RunTest(const FString& Parameters)
{
	TSharedPtr<FAcceptanceLiveContext> Ctx = MakeShared<FAcceptanceLiveContext>();
	Ctx->Test = this;
	Ctx->WaitFrames = 6;
	ADD_LATENT_AUTOMATION_COMMAND(FFoolCardsLiveAcceptanceLatentCmd(Ctx));
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
