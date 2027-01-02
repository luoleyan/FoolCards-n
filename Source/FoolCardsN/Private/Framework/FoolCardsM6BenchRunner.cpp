#include "Framework/FoolCardsM6BenchRunner.h"

#include "Audio/FoolCardsAudioSubsystem.h"
#include "Data/FoolCardsAssetService.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "Framework/FoolCardsPlayerController.h"
#include "GameFramework/GameUserSettings.h"
#include "GenericPlatform/GenericPlatformMisc.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "ImageUtils.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Rules/FoolCardsAI.h"
#include "Rules/FoolCardsMatchEngine.h"
#include "Rules/FoolCardsMatchSubsystem.h"
#include "Scene/FoolCardsTabletopStage.h"
#include "Settings/FoolCardsCareerSubsystem.h"
#include "Sound/SoundWave.h"
#include "UI/FoolCardsRootWidget.h"
#include "UnrealClient.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SWindow.h"

namespace
{
	void DispatchBenchKey(UFoolCardsRootWidget* UI, const FKey& Key)
	{
		if (!UI) return;
		const FKeyEvent KeyEvent(Key, FModifierKeysState(), 0, false, 0, 0);
		UI->NativeOnKeyDown(UI->GetCachedGeometry(), KeyEvent);
	}
}

bool UFoolCardsM6BenchRunner::IsBenchOrSmokeRequested()
{
	return FParse::Param(FCommandLine::Get(), TEXT("FoolCardsM6Bench"))
		|| FParse::Param(FCommandLine::Get(), TEXT("FoolCardsM6SmokeExit"));
}

void UFoolCardsM6BenchRunner::Start(AFoolCardsPlayerController* InPC)
{
	OwnerPC = InPC;
	bSmokeModeOnly = FParse::Param(FCommandLine::Get(), TEXT("FoolCardsM6SmokeExit"));

	if (!FParse::Value(FCommandLine::Get(), TEXT("FoolCardsM6OutDir="), OutputDir) || OutputDir.IsEmpty())
	{
		OutputDir = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("M6Benchmarks")));
	}
	IFileManager::Get().MakeDirectory(*OutputDir, true);

	S1.SceneId = TEXT("S1_MainMenuIdle");
	S2.SceneId = TEXT("S2_FullBoard25Plus");
	S3.SceneId = TEXT("S3_TurnResolvePeak");
	S4.SceneId = TEXT("S4_DeckTrackerToggle");

	FrameCounter = 0;
	PhaseElapsed = 0.0;
	Phase = bSmokeModeOnly ? EBenchPhase::SmokeWaitFrames : EBenchPhase::Warmup;
	if (InPC && InPC->GetGameInstance())
	{
		if (UFoolCardsCareerSubsystem* CareerSub = InPC->GetGameInstance()->GetSubsystem<UFoolCardsCareerSubsystem>())
		{
			// Never pollute the player's real local career SaveGame during automated M6 benchmarks/smoke runs
			CareerSub->SetRecordingSuppressed(true);
		}
	}
	if (FParse::Param(FCommandLine::Get(), TEXT("FoolCardsLowSpecIGPU")))
	{
		if (GEngine && GEngine->GetGameUserSettings())
		{
			UGameUserSettings* US = GEngine->GetGameUserSettings();
			US->SetShadowQuality(0);
			US->SetPostProcessingQuality(0);
			US->SetAntiAliasingQuality(0);
			US->SetVisualEffectQuality(0);
			US->SetShadingQuality(0);
			US->SetResolutionScaleNormalized(0.85f);
			US->ApplyNonResolutionSettings();
		}
		if (InPC && InPC->GetTabletopStage())
		{
			InPC->GetTabletopStage()->SetGraphicsQualityPreset(0);
		}
		UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] Applied in-memory Low-Spec iGPU scalability preset (Q=0, ResScale=85%%)"));
	}
	UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] Runner started (SmokeOnly=%d, OutDir=%s)"), bSmokeModeOnly ? 1 : 0, *OutputDir);
}

double UFoolCardsM6BenchRunner::GetPhysicalMemoryMB() const
{
	const FPlatformMemoryStats Stats = FPlatformMemory::GetStats();
	return static_cast<double>(Stats.UsedPhysical) / (1024.0 * 1024.0);
}

void UFoolCardsM6BenchRunner::CapturePackagedScreenshot(const FString& NamePrefix)
{
	if (!OwnerPC.IsValid() || !OwnerPC->GetRootWidget() || !FSlateApplication::IsInitialized())
	{
		return;
	}
	TSharedPtr<SWidget> Target;
	if (GEngine && GEngine->GameViewport && GEngine->GameViewport->GetWindow().IsValid())
	{
		Target = GEngine->GameViewport->GetWindow();
	}
	else
	{
		Target = OwnerPC->GetRootWidget()->TakeWidget();
	}

	TArray<FColor> Pixels;
	FIntVector Size(0, 0, 0);
	if (!FSlateApplication::Get().TakeScreenshot(Target.ToSharedRef(), Pixels, Size) || Size.X <= 0 || Size.Y <= 0)
	{
		return;
	}

	ViewportW = Size.X;
	ViewportH = Size.Y;
	for (FColor& Px : Pixels) { Px.A = 255; }

	TArray64<uint8> PngBytes;
	FImageUtils::PNGCompressImageArray(Size.X, Size.Y, TArrayView64<const FColor>(Pixels.GetData(), Pixels.Num()), PngBytes);

	const FString FullPath = FPaths::Combine(
		OutputDir, FString::Printf(TEXT("%s_%dx%d.png"), *NamePrefix, Size.X, Size.Y));
	FFileHelper::SaveArrayToFile(PngBytes, *FullPath);
	// Exclude the CPU PNG-encode stall frame + 1 settle frame from gameplay FPS / hitch telemetry
	SkipFramesRemaining = 2;
}

bool UFoolCardsM6BenchRunner::VerifyPackagedAssetsAndRules(FString& OutSummary)
{
	bool bOk = true;
	int32 CookedCards = 0;
	int32 CookedAudio = 0;
	int32 CookedMeshes = 0;

	if (UGameInstance* GI = OwnerPC.IsValid() ? OwnerPC->GetGameInstance() : nullptr)
	{
		if (UFoolCardsAssetService* Assets = GI->GetSubsystem<UFoolCardsAssetService>())
		{
			for (int32 Id = 0; Id < 54; ++Id)
			{
				UTexture2D* Tex = Assets->GetCardTexture(Id);
				if (Tex && Tex->GetPathName().StartsWith(TEXT("/Game/Cards/Textures/")))
				{
					CookedCards++;
				}
			}
			if (UTexture2D* Back = Assets->GetCardBackTexture())
			{
				if (Back->GetPathName().StartsWith(TEXT("/Game/Cards/Textures/")))
				{
					CookedCards++;
				}
			}
		}

		if (UFoolCardsAudioSubsystem* Audio = GI->GetSubsystem<UFoolCardsAudioSubsystem>())
		{
			if (Audio->GetLoadedBgmWave()) CookedAudio++;
			for (uint8 i = 0; i <= static_cast<uint8>(EFoolAudioCue::UIButtonClick); ++i)
			{
				if (Audio->GetLoadedCueWave(static_cast<EFoolAudioCue>(i))) CookedAudio++;
			}
		}
	}

	const TArray<FString> MeshPaths = {
		TEXT("/Game/Meshes/SM_FoolCard.SM_FoolCard"),
		TEXT("/Game/Meshes/SM_FoolTabletop.SM_FoolTabletop"),
		TEXT("/Game/Meshes/SM_FoolDeckShoe.SM_FoolDeckShoe"),
		TEXT("/Game/Meshes/SM_FoolDiscardTray.SM_FoolDiscardTray"),
		TEXT("/Game/Meshes/SM_ArenaPedestalPlaque.SM_ArenaPedestalPlaque")
	};
	for (const FString& P : MeshPaths)
	{
		if (LoadObject<UStaticMesh>(nullptr, *P)) CookedMeshes++;
	}

	const bool bStageLoaded = OwnerPC.IsValid() && OwnerPC->GetTabletopStage() && OwnerPC->GetTabletopStage()->AreAllBlenderMeshesLoaded();

	// In-binary packaged rule & AT-12 sanity check across all 3 AI difficulties
	bool bRulesOk = true;
	using namespace FoolCards::Core;
	const EAIDifficulty Diffs[3] = { EAIDifficulty::Casual, EAIDifficulty::Standard, EAIDifficulty::Master };
	for (EAIDifficulty Diff : Diffs)
	{
		FMatchEngine EngA, EngB;
		EngA.StartNewMatch(20261229ULL, false, Diff);
		EngB.StartNewMatch(20261229ULL, false, Diff);
		EngB.DebugSwapCardsBetweenDeckAndPlayerHand(0, 4);
		EngB.DebugShuffleRemainingDeck(88888ULL);

		FDeterministicRng RngA(12345ULL), RngB(12345ULL);
		const FAIDecisionAction ActA = FFoolCardsAI::ChooseNextAction(EngA.BuildAIObservationView(), RngA, Diff);
		const FAIDecisionAction ActB = FFoolCardsAI::ChooseNextAction(EngB.BuildAIObservationView(), RngB, Diff);
		if (ActA.Type != ActB.Type || ActA.CardId != ActB.CardId || ActA.ArenaIndex != ActB.ArenaIndex)
		{
			bRulesOk = false;
		}
		for (int32 T = 1; T <= kTotalTurns; ++T)
		{
			const int32 Cid = EngA.GetPlayerStateInternal().Hand[0].CardId;
			if (!EngA.StagePlayerCard(Cid, T % 3).bSuccess) bRulesOk = false;
			if (!EngA.SubmitPlayerTurn().bSuccess) bRulesOk = false;
			if (!EngA.VerifyDeckConservation()) bRulesOk = false;
		}
		if (EngA.GetPhase() != EMatchPhase::MatchEnded) bRulesOk = false;
	}

	bOk = (CookedCards == 55) && (CookedAudio == 13) && (CookedMeshes == 5) && bStageLoaded && bRulesOk;
	OutSummary = FString::Printf(
		TEXT("CookedCards=%d/55, CookedMeshes=%d/5, CookedAudio=%d/13, Live3DStage=%d, InBinaryRuleAndAT12=%d"),
		CookedCards, CookedMeshes, CookedAudio, bStageLoaded ? 1 : 0, bRulesOk ? 1 : 0);
	UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] Asset/Rule Check (%s): %s"), bOk ? TEXT("PASS") : TEXT("FAIL"), *OutSummary);
	return bOk;
}

int64 UFoolCardsM6BenchRunner::FindSeedWithArena0ExtraPlay() const
{
	using namespace FoolCards::Core;
	for (uint64_t S = 20260000ULL; S < 20261000ULL; ++S)
	{
		FMatchEngine Probe;
		Probe.StartNewMatch(S, false, EAIDifficulty::Standard);
		if (Probe.GetArenasInternal()[0].EffectId == EArenaEffectId::ExtraPlay)
		{
			return static_cast<int64>(S);
		}
	}
	return 20261229LL;
}

void UFoolCardsM6BenchRunner::PlayFullTurnFast(int32 TurnIdx, bool bTriggerArena0First, bool bDoOneSwap)
{
	if (!OwnerPC.IsValid() || !OwnerPC->GetRootWidget()) return;
	UFoolCardsRootWidget* UI = OwnerPC->GetRootWidget();
	UFoolCardsMatchSubsystem* MatchSub = OwnerPC->GetGameInstance()
		? OwnerPC->GetGameInstance()->GetSubsystem<UFoolCardsMatchSubsystem>() : nullptr;
	if (!MatchSub) return;

	if (bDoOneSwap)
	{
		const FFoolPlayerVisibleViewUE PreView = MatchSub->GetPlayerVisibleView();
		if (PreView.Phase == EFoolMatchPhase::PlayerAction && PreView.PlayerSwapsRemaining > 0 && PreView.PlayerHand.Num() > 0)
		{
			DispatchBenchKey(UI, EKeys::One);
			DispatchBenchKey(UI, EKeys::R);
		}
	}

	// Play up to full current turn play limit (2, or 3 when EFF_EXTRA_PLAY triggers!)
	for (int32 Safety = 0; Safety < 4; ++Safety)
	{
		const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
		if (View.Phase != EFoolMatchPhase::PlayerAction || View.PlayerRemainingPlays <= 0 || View.PlayerHand.Num() == 0)
		{
			break;
		}
		int32 TargetArena = -1;
		if (bTriggerArena0First && Safety == 0 && View.Arenas[0].PlayerCommitted.Num() < 4)
		{
			TargetArena = 0;
		}
		else
		{
			for (int32 Offset = 0; Offset < 3; ++Offset)
			{
				const int32 Candidate = (TurnIdx + Safety + Offset) % 3;
				int32 StagedHere = 0;
				for (const FFoolStagedPlacementUE& S : View.PlayerStagedPlays)
				{
					if (S.ArenaIndex == Candidate) StagedHere++;
				}
				if (View.Arenas[Candidate].PlayerCommitted.Num() + StagedHere < 4)
				{
					TargetArena = Candidate;
					break;
				}
			}
		}
		if (TargetArena < 0) break;

		DispatchBenchKey(UI, EKeys::One);
		DispatchBenchKey(UI, TargetArena == 0 ? EKeys::Q : (TargetArena == 1 ? EKeys::W : EKeys::E));
	}

	DispatchBenchKey(UI, EKeys::SpaceBar);
	if (UI->GetPendingConfirm() == EFoolUIConfirmKind::EmptyPass)
	{
		DispatchBenchKey(UI, EKeys::Enter);
	}
}

void UFoolCardsM6BenchRunner::ComputeSceneStats(
	FSceneMetrics& M, double MinAvgFps, double MinOnePercentLowFps, double MaxAllowedHitchMs)
{
	if (M.FrameMs.Num() == 0 || M.TotalSeconds <= 0.0)
	{
		M.bPassed = false;
		return;
	}

	TArray<double> Sorted = M.FrameMs;
	Sorted.Sort();

	double SumMs = 0.0;
	for (double Ms : Sorted) { SumMs += Ms; }
	const double AvgMs = SumMs / static_cast<double>(Sorted.Num());
	M.AvgFps = (AvgMs > 0.001) ? (1000.0 / AvgMs) : 0.0;
	M.MaxHitchMs = Sorted.Last();

	const int32 P99Idx = FMath::Clamp(FMath::FloorToInt(Sorted.Num() * 0.99), 0, Sorted.Num() - 1);
	M.P99Ms = Sorted[P99Idx];

	// Standard 1% Low FPS = average FPS of the slowest 1% of frames
	const int32 SlowCount = FMath::Max(1, FMath::CeilToInt(Sorted.Num() * 0.01));
	double SlowSumMs = 0.0;
	for (int32 i = Sorted.Num() - SlowCount; i < Sorted.Num(); ++i)
	{
		SlowSumMs += Sorted[i];
	}
	const double SlowAvgMs = SlowSumMs / static_cast<double>(SlowCount);
	M.OnePercentLowFps = (SlowAvgMs > 0.001) ? (1000.0 / SlowAvgMs) : 0.0;

	const bool bAvgOk = (M.AvgFps >= MinAvgFps);
	const bool bLowOk = (MinOnePercentLowFps <= 0.0) || (M.OnePercentLowFps >= MinOnePercentLowFps);
	const bool bHitchOk = (MaxAllowedHitchMs <= 0.0) || (M.MaxHitchMs <= MaxAllowedHitchMs);
	M.bPassed = bAvgOk && bLowOk && bHitchOk;
}

void UFoolCardsM6BenchRunner::Tick(float DeltaSeconds)
{
	if (Phase == EBenchPhase::None || !OwnerPC.IsValid() || !OwnerPC->GetRootWidget())
	{
		return;
	}

	UFoolCardsRootWidget* UI = OwnerPC->GetRootWidget();
	UFoolCardsMatchSubsystem* MatchSub = OwnerPC->GetGameInstance()
		? OwnerPC->GetGameInstance()->GetSubsystem<UFoolCardsMatchSubsystem>() : nullptr;
	if (!MatchSub) return;

	const double FrameMs = static_cast<double>(DeltaSeconds) * 1000.0;

	switch (Phase)
	{
	case EBenchPhase::SmokeWaitFrames:
		FrameCounter++;
		if (FrameCounter >= 20)
		{
			bAssetsAndRulesPassed = VerifyPackagedAssetsAndRules(AssetRuleSummary);
			UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] M6_SMOKE_BOOT_%s (%s)"),
				bAssetsAndRulesPassed ? TEXT("OK") : TEXT("FAIL"), *AssetRuleSummary);
			Phase = EBenchPhase::None;
			FPlatformMisc::RequestExitWithStatus(false, bAssetsAndRulesPassed ? 0 : 1);
		}
		break;

	case EBenchPhase::Warmup:
		FrameCounter++;
		PhaseElapsed += DeltaSeconds;
		if (FrameCounter >= 120 && PhaseElapsed >= 2.0)
		{
			Phase = EBenchPhase::AssetAndRuleVerify;
		}
		break;

	case EBenchPhase::AssetAndRuleVerify:
		if (GEngine && GEngine->GameViewport && GEngine->GameViewport->Viewport)
		{
			const FIntPoint VpSize = GEngine->GameViewport->Viewport->GetSizeXY();
			if (VpSize.X > 0 && VpSize.Y > 0)
			{
				ViewportW = VpSize.X;
				ViewportH = VpSize.Y;
			}
		}
		bAssetsAndRulesPassed = VerifyPackagedAssetsAndRules(AssetRuleSummary);
		FullBoardSeed = FindSeedWithArena0ExtraPlay();
		if (AFoolCardsTabletopStage* Stage = OwnerPC->GetTabletopStage())
		{
			Stage->SkipActiveAnimations();
		}
		CapturePackagedScreenshot(TEXT("Packaged_01_MainMenu"));
		PhaseElapsed = 0.0;
		Phase = EBenchPhase::S1_MainMenuIdle;
		break;

	case EBenchPhase::S1_MainMenuIdle:
		if (SkipFramesRemaining > 0)
		{
			SkipFramesRemaining--;
			break;
		}
		S1.TotalSeconds += DeltaSeconds;
		S1.FrameMs.Add(FrameMs);
		if (S1.TotalSeconds >= 16.0)
		{
			BattleEntryStartWallTime = FPlatformTime::Seconds();
			UI->StartNewMatchFromUI(true, FullBoardSeed);
			FrameCounter = 0;
			Phase = EBenchPhase::EnterBattleMeasure;
		}
		break;

	case EBenchPhase::EnterBattleMeasure:
		if (FrameCounter == 0)
		{
			BattleEntryLatencyMs = (FPlatformTime::Seconds() - BattleEntryStartWallTime) * 1000.0;
			UI->SkipAnimations();
		}
		FrameCounter++;
		if (FrameCounter >= 4)
		{
			CapturePackagedScreenshot(TEXT("Packaged_02_Battle_Turn1"));
			SubStepCounter = 1;
			Phase = EBenchPhase::S2_SetupFullBoard;
		}
		break;

	case EBenchPhase::S2_SetupFullBoard:
		// Advance Turns 1, 2, 3 (doing 1 swap on Turn 1 so 3D Discard Tray is populated, and triggering ExtraPlay in Arena 0!)
		if (SubStepCounter <= 3)
		{
			PlayFullTurnFast(SubStepCounter, SubStepCounter == 1, SubStepCounter == 1);
			SubStepCounter++;
		}
		else
		{
			// Stage 1 card on Turn 4 and select another hand card to show full board + live preview highlights
			DispatchBenchKey(UI, EKeys::One);
			const FFoolPlayerVisibleViewUE PreStage = MatchSub->GetPlayerVisibleView();
			for (int32 ArenaIdx = 0; ArenaIdx < 3; ++ArenaIdx)
			{
				if (PreStage.Arenas[ArenaIdx].PlayerCommitted.Num() < 4)
				{
					DispatchBenchKey(UI, ArenaIdx == 0 ? EKeys::Q : (ArenaIdx == 1 ? EKeys::W : EKeys::E));
					break;
				}
			}
			DispatchBenchKey(UI, EKeys::One); // Highlight next hand card & live 3-arena preview

			const FFoolPlayerVisibleViewUE V = MatchSub->GetPlayerVisibleView();
			int32 BoardAndHandCards = V.PlayerHand.Num() + V.PlayerStagedPlays.Num();
			for (const FFoolArenaViewUE& A : V.Arenas)
			{
				BoardAndHandCards += A.PublicCards.Num() + A.PlayerCommitted.Num() + A.AICommitted.Num();
			}
			// Include live 3D tabletop deck shoe top card + discard tray top card rendered simultaneously on screen
			const int32 Tabletop3DCards = (V.DeckRemainingCount > 0 ? 1 : 0) + (V.PublicDiscardPile.Num() > 0 ? 1 : 0);
			S2.PeakCardsObserved = BoardAndHandCards + Tabletop3DCards;
			UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] S2 FullBoard cards: BoardAndHand=%d + 3DDeckDiscard=%d => TotalOnScreen=%d"),
				BoardAndHandCards, Tabletop3DCards, S2.PeakCardsObserved);

			FrameCounter = 0;
			Phase = EBenchPhase::S2_CaptureWait;
		}
		break;

	case EBenchPhase::S2_CaptureWait:
		FrameCounter++;
		if (FrameCounter >= 4)
		{
			CapturePackagedScreenshot(TEXT("Packaged_03_Battle_FullBoard"));
			ToggleTimer = 0.0;
			SelectionCycleIdx = 0;
			Phase = EBenchPhase::S2_FullBoardSample;
		}
		break;

	case EBenchPhase::S2_FullBoardSample:
		if (SkipFramesRemaining > 0)
		{
			SkipFramesRemaining--;
			break;
		}
		S2.TotalSeconds += DeltaSeconds;
		S2.FrameMs.Add(FrameMs);
		ToggleTimer += DeltaSeconds;
		if (ToggleTimer >= 1.2)
		{
			ToggleTimer = 0.0;
			static const FKey NumKeys[5] = { EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five };
			SelectionCycleIdx = (SelectionCycleIdx + 1) % 5;
			DispatchBenchKey(UI, NumKeys[SelectionCycleIdx]);
		}
		if (S2.TotalSeconds >= 20.0)
		{
			// Start S3: Turn Resolution Peak (3 full 4-turn matches = 12 complete turn resolutions >= 5!)
			UI->StartNewMatchFromUI(true, 20261229LL);
			SubStepCounter = 0;
			ToggleTimer = 0.0;
			SkipFramesRemaining = 2;
			Phase = EBenchPhase::S3_TurnResolvePeak;
		}
		break;

	case EBenchPhase::S3_TurnResolvePeak:
		if (SkipFramesRemaining > 0)
		{
			SkipFramesRemaining--;
			break;
		}
		S3.TotalSeconds += DeltaSeconds;
		S3.FrameMs.Add(FrameMs);
		ToggleTimer += DeltaSeconds;
		// Trigger one full turn resolution every 0.85s so 3D flip/flight + score roll-up animations run live!
		if (ToggleTimer >= 0.85)
		{
			ToggleTimer = 0.0;
			const FFoolPlayerVisibleViewUE V = MatchSub->GetPlayerVisibleView();
			if (V.Phase == EFoolMatchPhase::MatchEnded)
			{
				if (S3.PeakResolvesCompleted >= 12 && S3.TotalSeconds >= 12.0)
				{
					// Leave S3 BEFORE taking Packaged_05_MatchResult screenshot so PNG encode never hits S3 MaxHitchMs
					FrameCounter = 0;
					Phase = EBenchPhase::S3_PostCapture;
					break;
				}
				UI->StartNewMatchFromUI(true, 20261230LL + S3.PeakResolvesCompleted);
			}
			else
			{
				PlayFullTurnFast(V.TurnNumber, false, false);
				S3.PeakResolvesCompleted++;
			}
		}
		break;

	case EBenchPhase::S3_PostCapture:
		if (FrameCounter == 0)
		{
			UI->SkipAnimations();
		}
		FrameCounter++;
		if (FrameCounter == 3)
		{
			CapturePackagedScreenshot(TEXT("Packaged_05_MatchResult"));
			UI->StartNewMatchFromUI(true, 20261229LL);
			DispatchBenchKey(UI, EKeys::D);
			FrameCounter = 0;
			Phase = EBenchPhase::S4_PrepareDeckTracker;
		}
		break;

	case EBenchPhase::S4_PrepareDeckTracker:
		if (FrameCounter == 0)
		{
			UI->SkipAnimations();
		}
		FrameCounter++;
		if (FrameCounter == 3)
		{
			CapturePackagedScreenshot(TEXT("Packaged_04_DeckTracker"));
			DispatchBenchKey(UI, EKeys::Escape);
			ToggleTimer = 0.0;
			bToggleState = false;
			Phase = EBenchPhase::S4_DeckTrackerToggle;
		}
		break;

	case EBenchPhase::S4_DeckTrackerToggle:
		if (SkipFramesRemaining > 0)
		{
			SkipFramesRemaining--;
			break;
		}
		S4.TotalSeconds += DeltaSeconds;
		S4.FrameMs.Add(FrameMs);
		ToggleTimer += DeltaSeconds;
		if (ToggleTimer >= 0.75)
		{
			ToggleTimer = 0.0;
			if (!bToggleState)
			{
				DispatchBenchKey(UI, EKeys::D);
				bToggleState = true;
			}
			else
			{
				DispatchBenchKey(UI, EKeys::Escape);
				bToggleState = false;
			}
		}
		if (S4.TotalSeconds >= 16.0)
		{
			if (bToggleState)
			{
				DispatchBenchKey(UI, EKeys::Escape);
				bToggleState = false;
			}
			// Capture v1.1 55-Card Showroom & Career Vault live packaged screenshots cleanly outside timed FPS windows
			UI->OpenCardShowroom(53);
			UI->SkipAnimations();
			FrameCounter = 0;
			Phase = EBenchPhase::V11_CaptureShowroom;
		}
		break;

	case EBenchPhase::V11_CaptureShowroom:
		FrameCounter++;
		if (FrameCounter == 4)
		{
			CapturePackagedScreenshot(TEXT("Packaged_06_CardShowroom"));
			// Briefly record 1 deterministic finished match in-memory only (bPersistToDisk=false) to showcase real populated Career Vault UI
			if (UFoolCardsCareerSubsystem* CareerSub = OwnerPC->GetGameInstance() ? OwnerPC->GetGameInstance()->GetSubsystem<UFoolCardsCareerSubsystem>() : nullptr)
			{
				UI->StartNewMatchFromUI(true, 20261229LL);
				for (int32 T = 1; T <= 4; ++T) { PlayFullTurnFast(T, false); }
				const FFoolPlayerVisibleViewUE EndV = MatchSub->GetPlayerVisibleView();
				CareerSub->SetRecordingSuppressed(false);
				TArray<FString> DummyNotes;
				CareerSub->RecordCompletedMatch(EndV, 999001, DummyNotes, /*bPersistToDisk=*/false);
				CareerSub->SetRecordingSuppressed(true);
			}
			UI->OpenMainMenu();
			UI->OpenCareerVault(0);
			UI->SkipAnimations();
			FrameCounter = 0;
			Phase = EBenchPhase::V11_CaptureCareerVault;
		}
		break;

	case EBenchPhase::V11_CaptureCareerVault:
		FrameCounter++;
		if (FrameCounter == 4)
		{
			CapturePackagedScreenshot(TEXT("Packaged_07_CareerVault"));
			UI->OpenCareerVault(2);
			UI->SkipAnimations();
			FrameCounter = 0;
			Phase = EBenchPhase::V11_CaptureCareerReplay;
		}
		break;

	case EBenchPhase::V11_CaptureCareerReplay:
		FrameCounter++;
		if (FrameCounter == 4)
		{
			CapturePackagedScreenshot(TEXT("Packaged_08_CareerReplay"));
			// Restore clean on-disk career data before starting Mem_BaselineMatch
			if (UFoolCardsCareerSubsystem* CareerSub = OwnerPC->GetGameInstance() ? OwnerPC->GetGameInstance()->GetSubsystem<UFoolCardsCareerSubsystem>() : nullptr)
			{
				CareerSub->LoadCareerFromDisk();
			}
			UI->OpenMainMenu();
			// Begin G0-11 Memory Growth Endurance: Baseline Match 0 -> Return MainMenu -> Full GC -> Mem_Base
			Phase = EBenchPhase::Mem_BaselineMatch;
		}
		break;

	case EBenchPhase::Mem_BaselineMatch:
		UI->StartNewMatchFromUI(true, 300000LL);
		for (int32 T = 1; T <= 4; ++T) { PlayFullTurnFast(T, false); }
		UI->OpenMainMenu();
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
		FrameCounter = 0;
		Phase = EBenchPhase::Mem_BaselineGCWait;
		break;

	case EBenchPhase::Mem_BaselineGCWait:
		FrameCounter++;
		if (FrameCounter >= 15)
		{
			MemBaseMB = GetPhysicalMemoryMB();
			UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] Mem_Base = %.2f MB"), MemBaseMB);
			MemAfterMatchesMB.Empty();
			EnduranceMatchIndex = 1;
			Phase = EBenchPhase::Mem_EnduranceLoop;
		}
		break;

	case EBenchPhase::Mem_EnduranceLoop:
		UI->StartNewMatchFromUI(true, 300000LL + EnduranceMatchIndex);
		for (int32 T = 1; T <= 4; ++T) { PlayFullTurnFast(T, false); }
		UI->OpenMainMenu();
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS, true);
		FrameCounter = 0;
		Phase = EBenchPhase::Mem_EnduranceGCWait;
		break;

	case EBenchPhase::Mem_EnduranceGCWait:
		FrameCounter++;
		if (FrameCounter >= 15)
		{
			const double MemMB = GetPhysicalMemoryMB();
			MemAfterMatchesMB.Add(MemMB);
			UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] Mem_%d = %.2f MB (Delta vs Base = %+.2f MB)"),
				EnduranceMatchIndex, MemMB, MemMB - MemBaseMB);

			EnduranceMatchIndex++;
			if (EnduranceMatchIndex <= 5)
			{
				Phase = EBenchPhase::Mem_EnduranceLoop;
			}
			else
			{
				Phase = EBenchPhase::FinalizeAndExit;
			}
		}
		break;

	case EBenchPhase::FinalizeAndExit:
		WriteFinalReportAndExit();
		Phase = EBenchPhase::None;
		break;

	default:
		break;
	}
}

void UFoolCardsM6BenchRunner::WriteFinalReportAndExit()
{
	// G0-11 exact thresholds:
	// S1/S2/S4: Avg >= 60 FPS, 1% Low >= 45 FPS
	// S3:       Avg >= 55 FPS, Max Hitch <= 50 ms
	// Entry:    <= 3000 ms
	// Memory:   Mem_5 - Mem_Base <= 32.0 MB AND no 3 consecutive rises > 10.0 MB/match
	ComputeSceneStats(S1, 60.0, 45.0, 0.0);
	ComputeSceneStats(S2, 60.0, 45.0, 0.0);
	ComputeSceneStats(S3, 55.0, 0.0, 50.0);
	ComputeSceneStats(S4, 60.0, 45.0, 0.0);

	const double TotalContinuousSec = S1.TotalSeconds + S2.TotalSeconds + S3.TotalSeconds + S4.TotalSeconds;
	const bool bEntryOk = (BattleEntryLatencyMs <= 3000.0);
	const bool bDurationOk = (TotalContinuousSec >= 60.0);
	const bool bS2CardsOk = (S2.PeakCardsObserved >= 25);
	const bool bS3ResolvesOk = (S3.PeakResolvesCompleted >= 5);

	const double Mem5 = (MemAfterMatchesMB.Num() >= 5) ? MemAfterMatchesMB[4] : MemBaseMB;
	const double MemDeltaMB = Mem5 - MemBaseMB;
	bool bNoThreeConsecutiveSpikes = true;
	int32 ConsecutiveSpikes = 0;
	double PrevMem = MemBaseMB;
	for (double Cur : MemAfterMatchesMB)
	{
		if ((Cur - PrevMem) > 10.0)
		{
			ConsecutiveSpikes++;
			if (ConsecutiveSpikes >= 3) bNoThreeConsecutiveSpikes = false;
		}
		else
		{
			ConsecutiveSpikes = 0;
		}
		PrevMem = Cur;
	}
	const bool bMemoryOk = (MemDeltaMB <= 32.0) && bNoThreeConsecutiveSpikes;

	const bool bAllPassed = bAssetsAndRulesPassed && bEntryOk && bDurationOk && bS2CardsOk && bS3ResolvesOk
		&& S1.bPassed && S2.bPassed && S3.bPassed && S4.bPassed && bMemoryOk;

	auto FormatSceneJson = [](const FSceneMetrics& M) -> FString
	{
		return FString::Printf(
			TEXT("{\"scene\":\"%s\",\"seconds\":%.2f,\"frames\":%d,\"avg_fps\":%.2f,\"one_percent_low_fps\":%.2f,\"p99_ms\":%.2f,\"max_hitch_ms\":%.2f,\"peak_cards\":%d,\"resolves\":%d,\"passed\":%s}"),
			*M.SceneId, M.TotalSeconds, M.FrameMs.Num(), M.AvgFps, M.OnePercentLowFps, M.P99Ms, M.MaxHitchMs,
			M.PeakCardsObserved, M.PeakResolvesCompleted, M.bPassed ? TEXT("true") : TEXT("false"));
	};

	FString MemArrayJson;
	for (int32 i = 0; i < MemAfterMatchesMB.Num(); ++i)
	{
		if (i > 0) MemArrayJson += TEXT(", ");
		MemArrayJson += FString::Printf(TEXT("%.2f"), MemAfterMatchesMB[i]);
	}

	const FString Json = FString::Printf(TEXT(
		"{\n"
		"  \"resolution\": \"%dx%d\",\n"
		"  \"overall_passed\": %s,\n"
		"  \"assets_and_rules_passed\": %s,\n"
		"  \"assets_and_rules_summary\": \"%s\",\n"
		"  \"battle_entry_latency_ms\": %.2f,\n"
		"  \"total_continuous_seconds\": %.2f,\n"
		"  \"scenes\": [\n"
		"    %s,\n"
		"    %s,\n"
		"    %s,\n"
		"    %s\n"
		"  ],\n"
		"  \"memory\": {\n"
		"    \"mem_base_mb\": %.2f,\n"
		"    \"mem_matches_mb\": [%s],\n"
		"    \"mem5_minus_base_mb\": %.2f,\n"
		"    \"no_3_consecutive_10mb_rises\": %s,\n"
		"    \"passed\": %s\n"
		"  }\n"
		"}\n"),
		ViewportW, ViewportH,
		bAllPassed ? TEXT("true") : TEXT("false"),
		bAssetsAndRulesPassed ? TEXT("true") : TEXT("false"),
		*AssetRuleSummary,
		BattleEntryLatencyMs,
		TotalContinuousSec,
		*FormatSceneJson(S1),
		*FormatSceneJson(S2),
		*FormatSceneJson(S3),
		*FormatSceneJson(S4),
		MemBaseMB,
		*MemArrayJson,
		MemDeltaMB,
		bNoThreeConsecutiveSpikes ? TEXT("true") : TEXT("false"),
		bMemoryOk ? TEXT("true") : TEXT("false"));

	const FString JsonPath = FPaths::Combine(OutputDir, FString::Printf(TEXT("m6_perf_%dx%d.json"), ViewportW, ViewportH));
	FFileHelper::SaveStringToFile(Json, *JsonPath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);

	UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] === BENCHMARK SUMMARY (%dx%d) ==="), ViewportW, ViewportH);
	UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] Overall=%s | Entry=%.2fms | TotalSec=%.2fs | S2Cards=%d | S3Resolves=%d"),
		bAllPassed ? TEXT("PASS") : TEXT("FAIL"), BattleEntryLatencyMs, TotalContinuousSec, S2.PeakCardsObserved, S3.PeakResolvesCompleted);
	UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] S1 Avg=%.1f 1%%Low=%.1f | S2 Avg=%.1f 1%%Low=%.1f | S3 Avg=%.1f MaxHitch=%.2fms | S4 Avg=%.1f 1%%Low=%.1f"),
		S1.AvgFps, S1.OnePercentLowFps, S2.AvgFps, S2.OnePercentLowFps,
		S3.AvgFps, S3.MaxHitchMs, S4.AvgFps, S4.OnePercentLowFps);
	UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] Mem_Base=%.2fMB -> Mem_5=%.2fMB (Delta=%+.2fMB, Passed=%d)"),
		MemBaseMB, Mem5, MemDeltaMB, bMemoryOk ? 1 : 0);

	auto LogTopSlowFrames = [](const FSceneMetrics& M)
	{
		TArray<double> Sorted = M.FrameMs;
		Sorted.Sort([](double A, double B) { return A > B; });
		FString TopStr;
		const int32 ShowN = FMath::Min(8, Sorted.Num());
		for (int32 i = 0; i < ShowN; ++i)
		{
			if (i > 0) TopStr += TEXT(", ");
			TopStr += FString::Printf(TEXT("%.2fms"), Sorted[i]);
		}
		UE_LOG(LogTemp, Display, TEXT("[FoolCards-M6] %s Top8SlowFrames: [%s]"), *M.SceneId, *TopStr);
	};
	LogTopSlowFrames(S1);
	LogTopSlowFrames(S2);
	LogTopSlowFrames(S3);
	LogTopSlowFrames(S4);

	FPlatformMisc::RequestExitWithStatus(false, bAllPassed ? 0 : 1);
}
