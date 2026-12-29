#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "FoolCardsPlayerController.generated.h"

class AFoolCardsTabletopStage;
class UFoolCardsM6BenchRunner;
class UFoolCardsRootWidget;

/**
 * PlayerController owning the FoolCards-n 3D Tabletop Stage camera, root UMG widget,
 * mouse/keyboard input mode, audio BGM startup, and deterministic turn-timer ticking.
 */
UCLASS()
class FOOLCARDSN_API AFoolCardsPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AFoolCardsPlayerController();

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PlayerTick(float DeltaTime) override;

	UFUNCTION(BlueprintPure, Category = "FoolCards|UI")
	UFoolCardsRootWidget* GetRootWidget() const { return RootWidget; }

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	AFoolCardsTabletopStage* GetTabletopStage() const { return TabletopStage; }

private:
	UPROPERTY(Transient)
	TObjectPtr<UFoolCardsRootWidget> RootWidget;

	UPROPERTY(Transient)
	TObjectPtr<AFoolCardsTabletopStage> TabletopStage;

	UPROPERTY(Transient)
	TObjectPtr<UFoolCardsM6BenchRunner> M6BenchRunner;
};
