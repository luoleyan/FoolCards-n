#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Rules/FoolCardsUETypes.h"
#include "Settings/FoolCardsSettingsSubsystem.h"
#include "FoolCardsRootWidget.generated.h"

class AFoolCardsTabletopStage;
class UFoolCardsAssetService;
class UFoolCardsAudioSubsystem;
class UFoolCardsMatchSubsystem;
class UFoolCardsSettingsSubsystem;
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
	MatchResult
};

UENUM()
enum class EFoolUIModal : uint8
{
	None = 0,
	HandGuide,
	DeckTracker,
	StageEnvironment,
	BattleLog,
	PauseAndSettings
};

UENUM()
enum class EFoolUIConfirmKind : uint8
{
	None = 0,
	EmptyPass,
	RestartMatch,
	ReturnToMainMenu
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
	void StartNewMatchFromUI(bool bUseCustomSeed = false, int64 CustomSeed = 0);
	void OpenModalForTesting(EFoolUIModal Modal) { HandleOpenModal(Modal); }

private:
	UFoolCardsMatchSubsystem* GetMatchSub() const;
	UFoolCardsAssetService* GetAssetSub() const;
	UFoolCardsSettingsSubsystem* GetSettingsSub() const;
	UFoolCardsAudioSubsystem* GetAudioSub() const;
	bool IsLive3DStageReady() const;

	const FSlateBrush* GetCardBrush(int32 CardId, FVector2D Size);
	const FSlateBrush* GetArtBrush(const FString& RelativePath, FVector2D Size);

	// Screen builders
	TSharedRef<SWidget> BuildMainMenuScreen();
	TSharedRef<SWidget> BuildBattleScreen();
	TSharedRef<SWidget> BuildMatchResultScreen();

	// Modal & Dialog builders
	TSharedRef<SWidget> BuildActiveModalOverlay();
	TSharedRef<SWidget> BuildHandGuideModal();
	TSharedRef<SWidget> BuildDeckTrackerModal();
	TSharedRef<SWidget> BuildStageEnvironmentModal();
	TSharedRef<SWidget> BuildBattleLogModal();
	TSharedRef<SWidget> BuildPauseAndSettingsModal();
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
		bool bShowPendingTag,
		const FString& SidePrefix,
		TSharedPtr<STextBlock>* OutScoreTextPtr = nullptr);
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
	TSharedPtr<STextBlock> TimerBannerText;
	TSharedPtr<SBorder> TimerBannerBorder;
	TSharedPtr<STextBlock> PlayerScoreTextBlocks[3];
	TSharedPtr<STextBlock> AIScoreTextBlocks[3];
	TSharedPtr<SWidget> ArenaColumnWidgets[3];
	TArray<TSharedPtr<SButton>> HandCardButtons;
	TArray<TSharedPtr<SBorder>> HandCardWrappers;
	TArray<float> HandCardHoverAnim;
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

	// Non-blocking UI micro-motion & score roll-up state (zero RebuildUI per frame, never alters rules)
	float UiAmbientTime = 0.0f;
	float ScreenEntranceAlpha = 1.0f;
	float ModalEntranceAlpha = 1.0f;
	float PlayerScorePopAnim[3] = { 0.f, 0.f, 0.f };
	float AIScorePopAnim[3] = { 0.f, 0.f, 0.f };
	float DisplayedPlayerScoreFloat[3] = { 0.f, 0.f, 0.f };
	float TargetPlayerScoreFloat[3]    = { 0.f, 0.f, 0.f };
	float DisplayedAIScoreFloat[3]     = { 0.f, 0.f, 0.f };
	float TargetAIScoreFloat[3]        = { 0.f, 0.f, 0.f };

	FString ToastText;
	FLinearColor ToastColor = FLinearColor(0.41f, 0.94f, 0.87f, 1.0f);
	float ToastSecondsRemaining = 0.0f;
};
