#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Rules/FoolCardsMatchEngine.h"
#include "Rules/FoolCardsUETypes.h"
#include "FoolCardsMatchSubsystem.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFoolCardsViewUpdated, const FFoolPlayerVisibleViewUE&, NewView);

/**
 * Thin UE 5.9 GameInstanceSubsystem facade over FoolCards::Core::FMatchEngine.
 * Architectural boundary: UMG and Blueprint call ONLY this subsystem and NEVER duplicate rule calculations.
 */
UCLASS()
class FOOLCARDSN_API UFoolCardsMatchSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintAssignable, Category = "FoolCards|Events")
	FOnFoolCardsViewUpdated OnMatchViewUpdated;

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Match")
	void StartNewMatch(
		int64 Seed,
		bool bEnableTurnTimer = false,
		EFoolAIDifficulty AIDifficulty = EFoolAIDifficulty::Standard);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Match")
	FFoolActionResultUE StagePlayerCard(int32 CardId, int32 ArenaIndex);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Match")
	FFoolActionResultUE UndoStagedCard(int32 CardId);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Match")
	FFoolActionResultUE UndoLastStagedCard();

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Match")
	FFoolActionResultUE SwapPlayerCard(int32 CardId);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Match")
	FFoolActionResultUE SubmitPlayerTurn(bool bConfirmEmptyPass = false);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Match")
	void SetPaused(bool bPaused);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Match")
	void SetTurnTimerEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Match")
	void TickTurnTimer(float DeltaSeconds);

	// Pure read-only speculative placement preview (G0-08 / FR-032 / AT-13)
	UFUNCTION(BlueprintPure, Category = "FoolCards|Preview")
	FFoolPlacementPreviewUE SimulatePlacementPreview(int32 CardId, int32 ArenaIndex) const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Preview")
	FFoolScoreBreakdownUE GetPlayerArenaScoreWithStaged(int32 ArenaIndex) const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|View")
	FFoolPlayerVisibleViewUE GetPlayerVisibleView() const;

	// Privacy-safe 54-card deck tracker view (S-02 / AT-11)
	UFUNCTION(BlueprintPure, Category = "FoolCards|View")
	FFoolDeckTrackerViewUE GetDeckTrackerView() const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Debug")
	bool VerifyDeckConservation() const;

private:
	void BroadcastViewUpdate();

	FoolCards::Core::FMatchEngine Engine;
};
