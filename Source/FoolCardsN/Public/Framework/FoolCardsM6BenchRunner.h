#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "FoolCardsM6BenchRunner.generated.h"

class AFoolCardsPlayerController;

/**
 * M6 / G6 Standalone Packaged Acceptance & Performance Benchmark Runner.
 * Strictly dormant during normal play; activates ONLY when launched with
 * -FoolCardsM6Bench or -FoolCardsM6SmokeExit command-line flags.
 *
 * Implements the exact G0-11 / G6 objective benchmark specification:
 *  - Cooked .pak asset integrity + in-binary rule/AI verification
 *  - Entry latency (MainMenu -> Battle <= 3.0s)
 *  - S1 MainMenu idle, S2 Full-board >=25 cards + highlights, S3 >=10 Turn Resolves peak,
 *    S4 54-card Deck Tracker modal toggle (>= 60s continuous total per resolution)
 *  - Mem_Base + 5 consecutive matches with GC (Mem_5 - Mem_Base <= 32 MB, no 3 consecutive >10 MB rises)
 */
UCLASS()
class FOOLCARDSN_API UFoolCardsM6BenchRunner : public UObject
{
	GENERATED_BODY()

public:
	static bool IsBenchOrSmokeRequested();

	void Start(AFoolCardsPlayerController* InPC);
	void Tick(float DeltaSeconds);

private:
	enum class EBenchPhase : uint8
	{
		None = 0,
		SmokeWaitFrames,
		Warmup,
		AssetAndRuleVerify,
		S1_MainMenuIdle,
		EnterBattleMeasure,
		S2_SetupFullBoard,
		S2_CaptureWait,
		S2_FullBoardSample,
		S3_TurnResolvePeak,
		S3_PostCapture,
		S4_PrepareDeckTracker,
		S4_DeckTrackerToggle,
		V11_CaptureShowroom,
		V11_CaptureCareerVault,
		V11_CaptureCareerReplay,
		Mem_BaselineMatch,
		Mem_BaselineGCWait,
		Mem_EnduranceLoop,
		Mem_EnduranceGCWait,
		FinalizeAndExit
	};

	struct FSceneMetrics
	{
		FString SceneId;
		double TotalSeconds = 0.0;
		TArray<double> FrameMs;
		double AvgFps = 0.0;
		double OnePercentLowFps = 0.0;
		double P99Ms = 0.0;
		double MaxHitchMs = 0.0;
		int32 PeakCardsObserved = 0;
		int32 PeakResolvesCompleted = 0;
		bool bPassed = false;
	};

	void ComputeSceneStats(FSceneMetrics& Metrics, double MinAvgFps, double MinOnePercentLowFps, double MaxAllowedHitchMs);
	bool VerifyPackagedAssetsAndRules(FString& OutSummary);
	void CapturePackagedScreenshot(const FString& NamePrefix);
	int64 FindSeedWithArena0ExtraPlay() const;
	void PlayFullTurnFast(int32 TurnIdx, bool bTriggerArena0First, bool bDoOneSwap = false);
	double GetPhysicalMemoryMB() const;
	void WriteFinalReportAndExit();

	UPROPERTY(Transient)
	TWeakObjectPtr<AFoolCardsPlayerController> OwnerPC;

	EBenchPhase Phase = EBenchPhase::None;
	bool bSmokeModeOnly = false;
	FString OutputDir;

	int32 FrameCounter = 0;
	int32 SkipFramesRemaining = 0;
	double PhaseElapsed = 0.0;
	double ToggleTimer = 0.0;
	bool bToggleState = false;
	int32 SubStepCounter = 0;
	int32 SelectionCycleIdx = 0;

	int64 FullBoardSeed = 20261229LL;
	double BattleEntryStartWallTime = 0.0;
	double BattleEntryLatencyMs = 0.0;

	int32 ViewportW = 0;
	int32 ViewportH = 0;

	bool bAssetsAndRulesPassed = false;
	FString AssetRuleSummary;

	FSceneMetrics S1;
	FSceneMetrics S2;
	FSceneMetrics S3;
	FSceneMetrics S4;

	double MemBaseMB = 0.0;
	TArray<double> MemAfterMatchesMB;
	int32 EnduranceMatchIndex = 0;
};
