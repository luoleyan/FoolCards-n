#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Rules/FoolCardsUETypes.h"
#include "FoolCardsTabletopStage.generated.h"

class UCameraComponent;
class UDirectionalLightComponent;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EFoolStageVisualMode : uint8
{
	MainMenu     = 0,
	Battle       = 1,
	MatchResult  = 2,
	CardShowroom = 3
};

USTRUCT()
struct FFoolAnimated3DCardSlot
{
	GENERATED_BODY()

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> MeshComp = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> FrontMID = nullptr;

	UPROPERTY()
	TObjectPtr<UMaterialInstanceDynamic> BackMID = nullptr;

	int32 CardId = -1;
	bool bActive = false;
	bool bFaceUp = true;
	bool bIdleSway = false;
	bool bHideOnSettle = false;
	float SwayPhaseOffset = 0.0f;

	FVector StartPos = FVector::ZeroVector;
	FVector TargetPos = FVector::ZeroVector;
	FRotator StartRot = FRotator::ZeroRotator;
	FRotator TargetRot = FRotator::ZeroRotator;
	FVector TargetScale = FVector::OneVector;

	float Elapsed = 0.0f;
	float Duration = 0.35f;
	float ArcHeight = 14.0f;
	bool bGlowHighlight = false;
	FLinearColor GlowColor = FLinearColor(0.41f, 0.94f, 0.87f, 1.0f);
};

/**
 * M4 2.5D Fate Theater 3D Tabletop Stage Actor.
 * Renders the Blender 5.3 imported SM_FoolTabletop, SM_FoolDeckShoe, SM_FoolDiscardTray,
 * 3x SM_ArenaPedestalPlaque, and pooled animated SM_FoolCard meshes synced to UFoolCardsMatchSubsystem.
 * Strictly visual-only (never computes or alters rules), supports Reduced Motion & instant skip.
 */
UCLASS()
class FOOLCARDSN_API AFoolCardsTabletopStage : public AActor
{
	GENERATED_BODY()

public:
	AFoolCardsTabletopStage();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Stage")
	void SetStageMode(EFoolStageVisualMode NewMode);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Stage")
	void SyncWithMatchView(const FFoolPlayerVisibleViewUE& View);

	/** v1.2/v1.3 Velvet Theater Lighting Theme (0=Midnight Teal, 1=Crimson Opera, 2=Emerald Sanctum; 0 new shaders/PSOs). */
	UFUNCTION(BlueprintCallable, Category = "FoolCards|Stage")
	void SetVisualTheme(int32 ThemeIndex);

	/** v1.3 Celebratory Victory (gold) vs Defeat (cool twilight) vs Draw lighting atmosphere on MatchResult. */
	UFUNCTION(BlueprintCallable, Category = "FoolCards|Stage")
	void SetMatchResultAtmosphere(EFoolMatchOutcome Outcome);

	/** v1.3 Smooth 0.65s warm spotlight sweep across the newly revealed arena lane (0, 1, or 2). */
	void TriggerTurnRevealSweep(int32 ArenaIndex);

	/** v1.4 Zero-PSO comet stardust trail arcing from deck shoe into the newly revealed arena lane. */
	void TriggerRevealComet(int32 ArenaIndex);

	/** v1.4 Low-Spec iGPU scalability tuning (0=iGPU Eco, 1=Balanced, 2=Ultra; zero new shaders/PSOs). */
	UFUNCTION(BlueprintCallable, Category = "FoolCards|Stage")
	void SetGraphicsQualityPreset(int32 PresetIndex);

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	int32 GetGraphicsQualityPreset() const { return CurrentGraphicsQualityPreset; }

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	int32 GetVisualTheme() const { return CurrentThemeIndex; }

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Stage")
	void SetReducedMotion(bool bInReducedMotion);

	/** Feeds normalized viewport cursor [-1, +1] for subtle zero-cost 2.5D camera parallax & hero card sheen. */
	void SetCursorNormalized(const FVector2D& InNormCursor);

	/** Highlights an arena's 3D pedestal plaque & spotlight when hovering or targeting with a selected card. */
	void SetInteractiveArenaFocus(int32 ArenaIndex, bool bHasSelectedCard);

	/** Emits a pooled single-draw-call golden/cyan stardust sparkle burst above an arena (0, 1, 2) or all (-1). */
	void TriggerArenaBurst(int32 ArenaIndex, bool bVictoryCelebration = false);

	/** v1.1 55-Card Showroom: showcases a single grand 3D Blender SM_FoolCard on the right viewport with 180° flip & 360° drag/zoom inspect. */
	UFUNCTION(BlueprintCallable, Category = "FoolCards|Stage")
	void SetShowroomInspectCard(int32 CardId, bool bShowBackFace);

	/** Interactive 360° drag turntable rotation & zoom for Showroom right viewport (zero rebuild, spring damped). */
	void AddShowroomDragRotation(float DeltaSpinDeg, float DeltaTiltDeg);
	void AddShowroomZoomDelta(float WheelDelta);
	void ResetShowroomInspectPose();

	/** v1.4 Zero-cost slow 3D museum auto-turntable toggle (automatically pauses when ReducedMotion is enabled). */
	UFUNCTION(BlueprintCallable, Category = "FoolCards|Stage")
	void SetShowroomAutoTurntable(bool bEnabled);

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	bool IsShowroomAutoTurntableEnabled() const { return bShowroomAutoTurntable; }

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	int32 GetShowroomInspectCardId() const { return ShowroomCardId; }

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	bool IsShowroomShowingBack() const { return bShowroomBackFace; }

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	float GetShowroomZoomScale() const { return ShowroomTargetZoomScale; }

	/** Immediately snaps any in-flight card flip/move animations to final pose (never blocks input). */
	UFUNCTION(BlueprintCallable, Category = "FoolCards|Stage")
	void SkipActiveAnimations();

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	bool HasActiveCardAnimations() const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	bool AreAllBlenderMeshesLoaded() const;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Stage")
	int32 GetActive3DCardCount() const;

	UCameraComponent* GetStageCamera() const { return StageCamera; }

private:
	void LoadStageAssets();
	void BuildMainMenuHeroCards();
	void ConfigureCardSlot(
		int32 SlotIdx,
		int32 CardId,
		const FVector& FromPos,
		const FRotator& FromRot,
		const FVector& ToPos,
		const FRotator& ToRot,
		const FVector& Scale,
		bool bAnimateFlight,
		bool bGlow,
		const FLinearColor& GlowCol,
		bool bIdleSway,
		float SwayOffset,
		bool bHideOnSettle = false);
	void HideUnusedSlotsFrom(int32 FirstUnusedIndex);
	void UpdateArenaPlaqueVisuals(const FFoolPlayerVisibleViewUE& View);
	void InitStardustPool();
	void UpdateStardustAndAtmosphere(float DeltaTime);

	struct FStardustMote
	{
		FVector BasePos = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		float Phase = 0.0f;
		float Speed = 1.0f;
		float Scale = 0.012f;
		float Age = 0.0f;
		float Lifetime = 0.0f; // <= 0 means ambient continuous loop; > 0 means transient burst particle
		bool bActive = false;
	};

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USceneComponent> RootScene;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UCameraComponent> StageCamera;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UDirectionalLightComponent> KeyMoonLight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> WarmCenterLight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> LeftCandleLight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UPointLightComponent> RightCandleLight;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> TabletopMeshComp;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> DeckShoeMeshComp;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> DiscardTrayMeshComp;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> ArenaPlaqueComps;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> StardustISM;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> StardustCubeMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> StardustGoldMID;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> ArenaPlaqueGlowMIDs;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> CardStaticMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> CardFaceMasterMat;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> CardGoldRimMat;

	UPROPERTY(Transient)
	TArray<FFoolAnimated3DCardSlot> CardPool;

	TArray<FStardustMote> StardustMotes;
	TArray<FTransform> CachedStardustTransforms;
	float BasePlaqueGlowStrength[3] = { 0.16f, 0.16f, 0.16f };
	FLinearColor BasePlaqueGlowColors[3] = {
		FLinearColor(0.24f, 0.62f, 0.66f, 1.0f),
		FLinearColor(0.24f, 0.62f, 0.66f, 1.0f),
		FLinearColor(0.24f, 0.62f, 0.66f, 1.0f)
	};

	FVector BaseCamLocation = FVector(-162.0f, 0.0f, 118.0f);
	FRotator BaseCamRotation = FRotator(-34.0f, 0.0f, 0.0f);
	FVector2D TargetNormCursor = FVector2D::ZeroVector;
	FVector2D SmoothedNormCursor = FVector2D::ZeroVector;
	int32 InteractiveFocusArena = -1;
	bool bInteractiveHasSelectedCard = false;
	int32 NextBurstSlot = 24;
	uint8 LastRevealedMaskForBurst = 0;

	TMap<int32, FVector> KnownCardWorldPositions;
	EFoolStageVisualMode CurrentMode = EFoolStageVisualMode::MainMenu;
	int32 ShowroomCardId = 53;
	int32 CurrentThemeIndex = 0;
	int32 CurrentGraphicsQualityPreset = 2;
	EFoolMatchOutcome LastResultOutcome = EFoolMatchOutcome::Draw;
	bool bHasResultAtmosphere = false;
	float ResultAmbientBurstCooldown = 0.0f;
	int32 SweepArenaIndex = -1;
	float SweepTimer = 0.0f;
	float ThemeWarmBaseIntensity = 24500.0f;
	float ThemeLeftBaseIntensity = 7500.0f;
	float ThemeRightBaseIntensity = 8500.0f;
	bool bShowroomBackFace = false;
	bool bShowroomAutoTurntable = false;
	float ShowroomOrbitSpin = 0.0f;
	float ShowroomTargetOrbitSpin = 0.0f;
	float ShowroomOrbitTilt = 0.0f;
	float ShowroomTargetOrbitTilt = 0.0f;
	float ShowroomZoomScale = 1.0f;
	float ShowroomTargetZoomScale = 1.0f;
	bool bReducedMotion = false;
	float AmbientTime = 0.0f;
	int64 LastSyncedSeed = MIN_int64;
};
