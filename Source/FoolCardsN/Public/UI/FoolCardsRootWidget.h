#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Rules/FoolCardsUETypes.h"
#include "Settings/FoolCardsSettingsSubsystem.h"
#include "FoolCardsRootWidget.generated.h"

class AFoolCardsTabletopStage;
class UFoolCardsAssetService;
class UFoolCardsAudioSubsystem;
class UFoolCardsCareerSubsystem;
class UFoolCardsMatchSubsystem;
class UFoolCardsSettingsSubsystem;
struct FFoolMatchHistoryRecord;
struct FSlateBrush;
class SOverlay;
class STextBlock;
class SBorder;
class SButton;

UENUM()
enum class EFoolUIScreen : uint8
{
	MainMenu = 0,
	Battle,
	MatchResult,
	CardShowroom
};

UENUM()
enum class EFoolUIModal : uint8
{
	None = 0,
	HandGuide,
	DeckTracker,
	StageEnvironment,
	BattleLog,
	PauseAndSettings,
	CareerVault,
	CardInspect
};

UENUM()
enum class EFoolUIConfirmKind : uint8
{
	None = 0,
	EmptyPass,
	RestartMatch,
	ReturnToMainMenu,
	ResetCareer
};

/**
 * Pure C++ UMG/Slate playable vertical slice UI (M3).
 * Renders all 55 original card textures, Main Menu, 3-lane Battle HUD with live read-only
 * placement preview, Hand Guide, Privacy-Safe Deck Tracker, Stage Environment, Battle Log,
 * Pause & Persisted Settings, Match Result, and P1 minimum keyboard main flow.
 * Strictly zero duplicated rule math — delegates 100% to UFoolCardsMatchSubsystem.
 */
UCLASS()
class FOOLCARDSN_API UFoolCardsRootWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UFoolCardsRootWidget(const FObjectInitializer& ObjectInitializer);

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

	void BindTabletopStage(AFoolCardsTabletopStage* InStage);
	void SkipAnimations();
	void RefreshTimerBannerIfNeeded(float DeltaSeconds);
	void RebuildUI();

	// Public hooks for automated vertical slice & acceptance verification
	EFoolUIScreen GetActiveScreen() const { return ActiveScreen; }
	EFoolUIModal GetActiveModal() const { return ActiveModal; }
	EFoolUIConfirmKind GetPendingConfirm() const { return PendingConfirm; }
	int32 GetSelectedHandCardId() const { return SelectedHandCardId; }
	FString GetCurrentToastText() const { return ToastText; }
	void OpenMainMenu();
	void StartNewMatchFromUI(bool bUseCustomSeed = false, int64 CustomSeed = 0, bool bAsDailyChallenge = false);
	void StartDailyChallengeFromUI();
	void StartFateTrialFromUI(int32 TrialIndex);
	void StartGuidedTutorialMatchFromUI();
	void OpenFateTrials() { OpenCareerVault(3); }
	void ToggleOnboardingCoach();
	void CycleHandSortMode();
	void ToggleShowroomAutoTurntable();
	void OpenCardShowroom(int32 InitialCardId = 53);
	void OpenCardInspectLoupe(int32 CardId);
	void SelectShowroomCard(int32 CardId);
	void ToggleShowroomFlip();
	void StepShowroomCard(int32 Delta);
	void OpenCareerVault(int32 TabIndex = 0);
	void ReplayMatchFromHistory(const FFoolMatchHistoryRecord& Record);
	void SetDeckTrackerFilterForTesting(int32 FilterIdx) { DeckTrackerFilterIndex = FMath::Clamp(FilterIdx, 0, 3); RebuildUI(); }
	void SetBattleLogTurnFilterForTesting(int32 TurnFilter) { BattleLogTurnFilter = FMath::Clamp(TurnFilter, 0, 4); RebuildUI(); }
	void OpenModalForTesting(EFoolUIModal Modal) { HandleOpenModal(Modal); }
	int32 GetShowroomSelectedCardId() const { return ShowroomSelectedCardId; }
	bool IsShowroomFlipped() const { return bShowroomFlipped; }
	int32 GetFocusedArenaIndex() const { return FocusedArenaIndex; }
	bool IsUsingGamepadHints() const { return bUsingGamepadInput; }
	void SetUsingGamepadForTesting(bool bInGamepad) { bUsingGamepadInput = bInGamepad; }
	int32 GetRumbleTriggerCountForTesting() const { return RumbleTriggerCount; }
	void TriggerGamepadRumble(float Intensity, float Duration, bool bLeftLarge = false, bool bRightSmall = true);
	bool IsCurrentMatchDailyChallenge() const { return bCurrentMatchIsDaily; }
	int32 GetActiveTrialIndex() const { return ActiveTrialIndex; }
	bool IsOnboardingCoachActive() const { return bOnboardingCoachActive; }
	int32 GetOnboardingStepIndex() const { return OnboardingStepIndex; }
	int32 GetDeckTrackerFilterIndex() const { return DeckTrackerFilterIndex; }
	int32 GetBattleLogTurnFilter() const { return BattleLogTurnFilter; }
	int32 GetInspectCardId() const { return InspectCardId; }
	FString BuildShareableMatchReport(const FFoolPlayerVisibleViewUE& FinalView) const;

	// v1.4 Presentation-only hand sort & dynamic FR-021 keybind label helpers (zero rule mutation!)
	static TArray<FFoolCardInstanceUE> SortPlayerHandForDisplay(const TArray<FFoolCardInstanceUE>& InHand, int32 SortMode);
	static FString GetHandSortModeLabel(int32 SortMode);
	static FString GetKeybindPresetLabel(int32 PresetIndex);
	static FString GetGraphicsQualityPresetLabel(int32 PresetIndex);
	static FString GetArenaKeyLabelForPreset(int32 PresetIndex, int32 ArenaIndex);
	static FString GetUndoKeyLabelForPreset(int32 PresetIndex);
	static FString GetSwapKeyLabelForPreset(int32 PresetIndex);
	static FString GetSortKeyLabelForPreset(int32 PresetIndex);
	static FString GetDeckKeyLabelForPreset(int32 PresetIndex);
	static FString GetLogKeyLabelForPreset(int32 PresetIndex);

private:
	UFoolCardsMatchSubsystem* GetMatchSub() const;
	UFoolCardsAssetService* GetAssetSub() const;
	UFoolCardsSettingsSubsystem* GetSettingsSub() const;
	UFoolCardsAudioSubsystem* GetAudioSub() const;
	UFoolCardsCareerSubsystem* GetCareerSub() const;
	bool IsLive3DStageReady() const;
	TArray<int32> GetFilteredShowroomCardIds() const;
	int32 GetActiveKeybindPreset() const;
	int32 GetActiveHandSortMode() const;
	FString FormatWildcardTileBadge(int32 CardId, const FFoolScoreBreakdownUE& Score) const;
	void UpdateOnboardingCoachProgress(const FFoolPlayerVisibleViewUE& View);

	const FSlateBrush* GetCardBrush(int32 CardId, FVector2D Size);
	const FSlateBrush* GetArtBrush(const FString& RelativePath, FVector2D Size);
	const FSlateBrush* GetRoundedBrush(const FLinearColor& FillColor, float Radius, const FLinearColor& OutlineColor = FLinearColor::Transparent, float OutlineWidth = 0.0f);
	const FSlateBrush* GetWhiteRoundedBrush(float Radius);
	TSharedRef<SWidget> MakeArtDecoDivider(float VerticalMargin = 6.0f);
	TSharedRef<SWidget> WrapLuxuryModalFrame(TSharedRef<SWidget> InnerContent, float Radius = 12.0f);

	// v1.3 Theme-Linked Velvet Theater Palette (0 new shaders/PSOs, instant live preview)
	int32 GetActiveThemeIndex() const;
	FLinearColor GetThemePanelBg(float Alpha = 0.88f) const;
	FLinearColor GetThemeGlassDark(float Alpha = 0.88f) const;
	FLinearColor GetThemeModalBg() const;
	FLinearColor GetThemeArenaPlate() const;
	FLinearColor GetThemeArenaTarget() const;
	FLinearColor GetThemeAccent() const;
	FLinearColor GetThemeBorderSubtle() const;
	FLinearColor GetThemeGoldBorder(bool bBright = false) const;
	FLinearColor GetThemeScrim(float Alpha = 0.24f) const;
	FLinearColor GetThemeBackdropDim(float Alpha = 0.76f) const;
	FLinearColor GetThemePillLead() const;
	FLinearColor GetThemePillDark() const;
	FLinearColor GetThemeEndTurnIdleBg() const;
	FLinearColor GetThemeInputBg() const;
	FLinearColor GetThemeSwapBg() const;
	FLinearColor GetThemeUndoBg() const;

	// v1.4 Art-Deco Rounded Gilded Avatar Frame
	TSharedRef<SWidget> MakeGildedAvatarFrame(const FString& TexturePath, float Size, const FLinearColor& RimCol);

	// v1.3 Art-Deco Custom Controls & Motion Helpers
	TSharedRef<SWidget> MakeLuxuryToggleRow(
		const FString& Label,
		bool bIsOn,
		bool bEnabled,
		const FLinearColor& OnAccentCol,
		TFunction<void(bool)> OnToggle);
	TSharedRef<SWidget> MakeLuxurySliderRow(
		const FString& Label,
		float Value,
		TFunction<void(float)> OnChanged);
	TSharedRef<SWidget> MakePrimarySheenButton(
		const FString& Label,
		int32 FontSize,
		FMargin BtnPadding,
		FOnClicked OnClicked);
	void UpdateDragTetherDots(const FGeometry& RootGeo);

	// Screen builders
	TSharedRef<SWidget> BuildMainMenuScreen();
	TSharedRef<SWidget> BuildBattleScreen();
	TSharedRef<SWidget> BuildMatchResultScreen();
	TSharedRef<SWidget> BuildCardShowroomScreen();

	// Modal & Dialog builders
	TSharedRef<SWidget> BuildActiveModalOverlay();
	TSharedRef<SWidget> BuildHandGuideModal();
	TSharedRef<SWidget> BuildDeckTrackerModal();
	TSharedRef<SWidget> BuildStageEnvironmentModal();
	TSharedRef<SWidget> BuildBattleLogModal();
	TSharedRef<SWidget> BuildPauseAndSettingsModal();
	TSharedRef<SWidget> BuildCareerVaultModal();
	TSharedRef<SWidget> BuildCardInspectModal();
	TSharedRef<SWidget> BuildConfirmDialogOverlay();

	// Battle UI sub-components
	TSharedRef<SWidget> BuildArenaColumn(
		const FFoolPlayerVisibleViewUE& View,
		int32 ArenaIndex,
		const FFoolCardsUserSettingsData& Settings);
	TSharedRef<SWidget> BuildScorePill(
		const FFoolScoreBreakdownUE& Score,
		int32 DisplayedScoreValue,
		bool bIsLeading,
		bool bIsPlayerSide,
		bool bShowPendingTag,
		const FString& SidePrefix,
		TSharedPtr<STextBlock>* OutScoreTextPtr = nullptr,
		TSharedPtr<STextBlock>* OutDeltaTextPtr = nullptr,
		TSharedPtr<SBorder>* OutSheenPtr = nullptr);
	TSharedRef<SWidget> BuildCardVisualTile(
		int32 CardId,
		FVector2D CardSize,
		bool bHighlightCyan,
		bool bHighlightGold,
		bool bDimmed,
		bool bShowAccessibilityTag,
		const FString& TopBadge,
		const FString& BottomBadge);

	// Actions
	void HandleSelectHandCard(int32 CardId);
	void HandlePlaceSelectedCardInArena(int32 ArenaIndex);
	void HandleUndoSpecificCard(int32 CardId);
	void HandleUndoLastCard();
	void HandleSwapSelectedCard();
	void HandleEndTurnPressed(bool bConfirmedEmptyPass = false);
	void HandleOpenModal(EFoolUIModal Modal);
	void HandleCloseModal();
	void HandleRequestConfirm(EFoolUIConfirmKind Kind);
	void HandleConfirmAccepted();
	void HandleConfirmCancelled();

	void ShowToast(const FString& Message, const FLinearColor& Color);
	FString TranslateActionError(EFoolActionError Error) const;

	UFUNCTION()
	void OnMatchViewUpdatedCallback(const FFoolPlayerVisibleViewUE& NewView);

	UFUNCTION()
	void OnSettingsChangedCallback(const FFoolCardsUserSettingsData& NewSettings);

private:
	TSharedPtr<SOverlay> RootOverlay;
	TSharedPtr<SBorder> ActiveScreenWrapper;
	TSharedPtr<SBorder> ActiveModalWrapper;
	TSharedPtr<SBorder> MainMenuEmblemGlowBorder;
	TSharedPtr<SBorder> ToastStripBorder;
	TSharedPtr<SBorder> TurnBannerBorder;
	TSharedPtr<STextBlock> TurnBannerText;
	TSharedPtr<SBorder> EndTurnPulseBorder;
	TSharedPtr<STextBlock> TimerBannerText;
	TSharedPtr<SBorder> TimerBannerBorder;
	TSharedPtr<STextBlock> PlayerScoreTextBlocks[3];
	TSharedPtr<STextBlock> AIScoreTextBlocks[3];
	TSharedPtr<STextBlock> PlayerDeltaTextBlocks[3];
	TSharedPtr<STextBlock> AIDeltaTextBlocks[3];
	TSharedPtr<SBorder> ArenaPulseBorders[3];
	TSharedPtr<SBorder> ArenaImpactRings[3];
	TSharedPtr<SBorder> ArenaLeadSheens[3];
	TSharedPtr<SWidget> ArenaColumnWidgets[3];
	TSharedPtr<SBorder> ResultLaurelOuter;
	TSharedPtr<SBorder> ResultLaurelInner;
	TSharedPtr<SBorder> DragGhostBorder;
	TSharedPtr<STextBlock> DragGhostHintText;
	TSharedPtr<SBorder> DragTetherDots[8];
	TSharedPtr<SBorder> MainMenuAstrolabeOuter;
	TSharedPtr<SBorder> MainMenuAstrolabeInner;
	TSharedPtr<SBorder> ShowroomHaloRing;
	TSharedPtr<SBorder> PrimarySheenStrip;
	TSharedPtr<SBorder> InspectSheenStrip;
	TSharedPtr<SBorder> InspectCardFrame;
	FVector2D InspectCursorNorm = FVector2D::ZeroVector;
	TArray<TSharedPtr<SButton>> HandCardButtons;
	TArray<TSharedPtr<SBorder>> HandCardWrappers;
	TArray<float> HandCardHoverAnim;
	TArray<float> HandCardBaseAngleDeg;
	TArray<float> HandCardBaseArcY;
	TArray<bool> HandCardSelectedFlags;

	TWeakObjectPtr<AFoolCardsTabletopStage> TabletopStage;
	TMap<FString, TSharedPtr<FSlateBrush>> BrushCache;

	EFoolUIScreen ActiveScreen = EFoolUIScreen::MainMenu;
	EFoolUIScreen LastBuiltScreen = EFoolUIScreen::MainMenu;
	EFoolUIModal ActiveModal = EFoolUIModal::None;
	EFoolUIModal LastBuiltModal = EFoolUIModal::None;
	EFoolUIConfirmKind PendingConfirm = EFoolUIConfirmKind::None;

	int32 SelectedHandCardId = -1;
	int32 LastDisplayedTimerSecond = -1;
	FString CustomSeedText;

	// v1.1 Showroom & Career Archive state
	int32 MatchSessionCounter = 0;
	TArray<FString> LastMatchNewUnlocks;
	int32 ShowroomFilterIndex = 0;
	int32 ShowroomSelectedCardId = 53;
	bool bShowroomFlipped = false;
	bool bDraggingShowroomCard = false;
	FVector2D LastShowroomDragPos = FVector2D::ZeroVector;
	int32 CareerTabIndex = 0;
	int64 LastCopiedSeed = MIN_int64;

	// v1.2 Drag-and-Drop Card Play, Card Loupe Inspect, Daily Challenge, Deck Filter, Report Copy & Gamepad/Tab Focus
	bool bCurrentMatchIsDaily = false;
	int32 CurrentDailyDateKey = 0;
	bool bCopiedReportFeedback = false;
	int32 DeckTrackerFilterIndex = 0; // 0=All, 1=UnknownPool, 2=KnownVisible, 3=DiscardPile
	int32 InspectCardId = -1;
	EFoolUIModal ModalBeforeInspect = EFoolUIModal::None;
	int32 PendingDragHandCardId = -1;
	bool bDraggingHandCard = false;
	FVector2D DragStartScreenPos = FVector2D::ZeroVector;
	FVector2D DragCurrentScreenPos = FVector2D::ZeroVector;
	int32 DragHoverArenaIndex = -1;
	int32 FocusedArenaIndex = 0; // Used by Arrow/DPad/Tab keyboard & XInput gamepad focus
	int32 MenuFocusIndex = 0;
	bool bUsingGamepadInput = false;

	// v1.4 Curated Fate Trials, 4-Step Interactive Onboarding Coach, BattleLog Turn Filter & Live Audio Preview
	int32 ActiveTrialIndex = -1;
	int32 LastMatchEarnedTrialStars = 0;
	bool bOnboardingCoachActive = false;
	int32 OnboardingStepIndex = 0;
	int32 BattleLogTurnFilter = 0; // 0=All, 1..4=Turn 1..4
	float LastSfxPreviewTime = -10.0f;
	float AnalogStickRepeatCooldown = 0.0f;
	int32 RumbleTriggerCount = 0;
	float ArenaImpactTimers[3] = { 0.f, 0.f, 0.f };
	float ArenaLeadSheenTimers[3] = { 0.f, 0.f, 0.f };
	EFoolArenaWinner LastKnownArenaLeaders[3] = { EFoolArenaWinner::Draw, EFoolArenaWinner::Draw, EFoolArenaWinner::Draw };

	// Non-blocking UI micro-motion, turn banner & score delta pop state (zero RebuildUI per frame, never alters rules)
	float UiAmbientTime = 0.0f;
	float ScreenEntranceAlpha = 1.0f;
	float ModalEntranceAlpha = 1.0f;
	FString TurnBannerHeadline;
	float TurnBannerTimer = 0.0f;
	int32 LastSeenTurnNumber = -1;
	bool bShouldPulseEndTurn = false;
	bool ArenaTargetLegalFlags[3] = { false, false, false };
	float PlayerScorePopAnim[3] = { 0.f, 0.f, 0.f };
	float AIScorePopAnim[3] = { 0.f, 0.f, 0.f };
	float PlayerDeltaTimer[3] = { 0.f, 0.f, 0.f };
	float AIDeltaTimer[3] = { 0.f, 0.f, 0.f };
	int32 PlayerDeltaAmount[3] = { 0, 0, 0 };
	int32 AIDeltaAmount[3] = { 0, 0, 0 };
	float DisplayedPlayerScoreFloat[3] = { 0.f, 0.f, 0.f };
	float TargetPlayerScoreFloat[3]    = { 0.f, 0.f, 0.f };
	float DisplayedAIScoreFloat[3]     = { 0.f, 0.f, 0.f };
	float TargetAIScoreFloat[3]        = { 0.f, 0.f, 0.f };

	FString ToastText;
	FLinearColor ToastColor = FLinearColor(0.41f, 0.94f, 0.87f, 1.0f);
	float ToastSecondsRemaining = 0.0f;
};
