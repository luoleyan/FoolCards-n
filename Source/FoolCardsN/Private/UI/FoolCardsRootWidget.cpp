#include "UI/FoolCardsRootWidget.h"

#include "Audio/FoolCardsAudioSubsystem.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Data/FoolCardsAssetService.h"
#include "Data/FoolCardsCardDataAsset.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Rules/FoolCardsMatchSubsystem.h"
#include "Scene/FoolCardsTabletopStage.h"
#include "Settings/FoolCardsCareerSubsystem.h"
#include "Settings/FoolCardsSettingsSubsystem.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SSpacer.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	// Confirmed Fate Theater Luxury Art-Deco Palette Tokens (high contrast velvet + warm champagne gold)
	const FLinearColor kColBgDeep(0.018f, 0.060f, 0.092f, 1.0f);         // #051017
	const FLinearColor kColGlassDark(0.022f, 0.082f, 0.125f, 0.90f);     // Rich midnight HUD glass
	const FLinearColor kColGlassPanel(0.020f, 0.070f, 0.110f, 0.84f);    // Deep velvet arena column
	const FLinearColor kColModalPanel(0.028f, 0.094f, 0.142f, 0.96f);    // Luxury modal glass
	const FLinearColor kColShadowAura(0.004f, 0.015f, 0.026f, 0.56f);    // Elevated drop shadow
	const FLinearColor kColBackdropDim(0.010f, 0.034f, 0.056f, 0.76f);   // Modal backdrop dim
	const FLinearColor kColArenaPlate(0.036f, 0.135f, 0.188f, 0.86f);    // Center arena cartouche
	const FLinearColor kColArenaTarget(0.065f, 0.255f, 0.325f, 0.94f);   // Highlighted drop slot
	const FLinearColor kColPillDark(0.022f, 0.074f, 0.114f, 0.94f);      // Normal score pill
	const FLinearColor kColPillLead(0.075f, 0.295f, 0.365f, 0.96f);      // Player leading pill (Celestial Teal)
	const FLinearColor kColPillAILead(0.260f, 0.095f, 0.120f, 0.95f);    // AI leading pill (Velvet Crimson)
	const FLinearColor kColCyan(0.412f, 0.941f, 0.875f, 1.0f);           // #69F0DF
	const FLinearColor kColGold(0.961f, 0.863f, 0.608f, 1.0f);           // #F5DC9B
	const FLinearColor kColGoldBtn(0.845f, 0.665f, 0.335f, 1.0f);        // Primary gold CTA
	const FLinearColor kColWarning(0.949f, 0.553f, 0.463f, 1.0f);        // #F28D76
	const FLinearColor kColDanger(0.580f, 0.185f, 0.220f, 0.95f);        // Crimson button
	const FLinearColor kColTextMain(0.980f, 0.973f, 0.949f, 1.0f);       // #FAF8F2
	const FLinearColor kColTextMuted(0.663f, 0.776f, 0.816f, 1.0f);      // #A9C6D0
	const FLinearColor kColBorderSubtle(0.240f, 0.480f, 0.540f, 0.52f);
	const FLinearColor kColDimOverlay(0.02f, 0.05f, 0.09f, 0.68f);

	const FSlateBrush* WhiteBrush()
	{
		return FCoreStyle::Get().GetBrush("WhiteBrush");
	}

	FSlateFontInfo FontRegular(int32 Size)
	{
		return FCoreStyle::GetDefaultFontStyle("Regular", Size);
	}

	FSlateFontInfo FontBold(int32 Size)
	{
		return FCoreStyle::GetDefaultFontStyle("Bold", Size);
	}

	const TCHAR* GetArenaName(int32 ArenaIndex)
	{
		switch (ArenaIndex)
		{
		case 0: return TEXT("01 · 星月庭（左场）");
		case 1: return TEXT("02 · 潮汐庭（中场）");
		case 2: return TEXT("03 · 赤曜庭（右场）");
		default: return TEXT("场地");
		}
	}

	const TCHAR* GetArenaHotkey(int32 ArenaIndex)
	{
		switch (ArenaIndex)
		{
		case 0: return TEXT("Q");
		case 1: return TEXT("W");
		case 2: return TEXT("E");
		default: return TEXT("");
		}
	}

	FString FormatCardNameForLog(int32 CardId, const UFoolCardsCardDataAsset* Catalog)
	{
		if (CardId < 0 || !Catalog)
		{
			return TEXT("未知卡牌");
		}
		FFoolCardVisualEntry Entry;
		if (!Catalog->FindCardEntry(CardId, Entry))
		{
			return FString::Printf(TEXT("卡牌#%d"), CardId);
		}
		if (Entry.Suit == EFoolCardSuit::Joker)
		{
			return UFoolCardsCardDataAsset::GetRankShortText(Entry.Rank).ToString();
		}
		return FString::Printf(TEXT("%s%s"),
			*UFoolCardsCardDataAsset::GetSuitDisplayName(Entry.Suit).ToString(),
			*UFoolCardsCardDataAsset::GetRankShortText(Entry.Rank).ToString());
	}

	FString LocalizeMatchEvent(const FFoolMatchEventUE& Ev, const UFoolCardsCardDataAsset* Catalog)
	{
		const FString& Desc = Ev.Description;
		const FString CardName = (Ev.CardId >= 0) ? FormatCardNameForLog(Ev.CardId, Catalog) : FString();

		if (Desc.Contains(TEXT("Match initialized")))
		{
			return TEXT("对局初始化完成：使用单一共享 54 张塔罗牌库");
		}
		if (Desc.Contains(TEXT("Arena effect revealed")))
		{
			return FString::Printf(TEXT("%s 场地效果已揭晓：【%s】"),
				GetArenaName(Ev.ArenaIndex),
				*UFoolCardsCardDataAsset::GetEffectDisplayName(Ev.EffectId).ToString());
		}
		if (Desc.Contains(TEXT("Player staged card")))
		{
			return FString::Printf(TEXT("我方暂存投入 1 张卡牌至 %s（%s）"), GetArenaName(Ev.ArenaIndex), *CardName);
		}
		if (Desc.Contains(TEXT("Player undid staged card")))
		{
			return FString::Printf(TEXT("我方撤回了 %s 的暂存卡牌（%s）"), GetArenaName(Ev.ArenaIndex), *CardName);
		}
		if (Desc.Contains(TEXT("Player swapped card")))
		{
			return FString::Printf(TEXT("我方执行换牌（不可撤回）：弃置 %s 进入公开弃牌堆，剩余换牌 %d 次"), *CardName, Ev.Value);
		}
		if (Desc.Contains(TEXT("AI swapped card")))
		{
			return FString::Printf(TEXT("对手执行换牌：弃置 %s 进入公开弃牌堆"), *CardName);
		}
		if (Desc.Contains(TEXT("EFF_EXTRA_PLAY triggered")))
		{
			return FString::Printf(TEXT("%s 触发【疾速落子】：本回合出牌上限 +1"), GetArenaName(Ev.ArenaIndex));
		}
		if (Desc.Contains(TEXT("EFF_EXTRA_PLAY reclaimed")))
		{
			return FString::Printf(TEXT("撤回后收回 %s 的【疾速落子】额外出牌次数"), GetArenaName(Ev.ArenaIndex));
		}
		if (Desc.Contains(TEXT("EFF_EXTRA_SWAP granted")))
		{
			return FString::Printf(TEXT("%s 触发【命运再铸】：换牌次数 +%d"), GetArenaName(Ev.ArenaIndex), Ev.Value);
		}
		if (Desc.Contains(TEXT("EFF_EXTRA_SWAP capped")))
		{
			return FString::Printf(TEXT("【命运再铸】换牌次数已达上限（%d 次），溢出部分不累计"), Ev.Value);
		}
		if (Desc.Contains(TEXT("Player submitted turn")))
		{
			return FString::Printf(TEXT("我方确认提交第 %d 回合出牌"), Ev.TurnNumber);
		}
		if (Desc.Contains(TEXT("Turn resolved")))
		{
			return FString::Printf(TEXT("第 %d 回合双方同步摊牌结算完成"), Ev.TurnNumber);
		}
		if (Desc.Contains(TEXT("Turn timer expired")))
		{
			return TEXT("60 秒挑战计时到期，系统已自动提交当前已摆卡牌");
		}
		if (Desc.Contains(TEXT("Hand full")))
		{
			return TEXT("手牌已达上限（7 张），本次跳过补牌且不烧牌");
		}
		if (Desc.Contains(TEXT("Deck empty")))
		{
			return TEXT("共享牌库已空，跳过补牌");
		}
		if (Desc.Contains(TEXT("Card drawn")))
		{
			return (Ev.CardId >= 0)
				? FString::Printf(TEXT("我方从牌库补牌：%s（当前手牌 %d 张）"), *CardName, Ev.Value)
				: TEXT("从共享牌库补牌 1 张");
		}
		if (Desc.Contains(TEXT("Match ended")))
		{
			return TEXT("4 回合全部结算完毕，对局结束");
		}
		return Desc;
	}

	const FLinearColor kColGoldBorder(0.84f, 0.68f, 0.36f, 0.46f);
	const FLinearColor kColGoldBorderBright(0.96f, 0.84f, 0.54f, 0.88f);

	TSharedRef<SWidget> MakeStyledButton(
		const FString& Label,
		const FLinearColor& BgColor,
		const FLinearColor& TextColor,
		int32 FontSize,
		FMargin Padding,
		bool bEnabled,
		FOnClicked OnClicked)
	{
		const FLinearColor EffectiveBg = bEnabled
			? BgColor
			: FLinearColor(BgColor.R * 0.45f, BgColor.G * 0.45f, BgColor.B * 0.45f, 0.55f);
		const FLinearColor HoverBg = FLinearColor(
			FMath::Clamp(EffectiveBg.R * 1.18f + 0.04f, 0.0f, 1.0f),
			FMath::Clamp(EffectiveBg.G * 1.18f + 0.04f, 0.0f, 1.0f),
			FMath::Clamp(EffectiveBg.B * 1.18f + 0.04f, 0.0f, 1.0f),
			FMath::Clamp(EffectiveBg.A + 0.06f, 0.0f, 1.0f));
		const FLinearColor PressedBg = FLinearColor(
			EffectiveBg.R * 0.88f, EffectiveBg.G * 0.88f, EffectiveBg.B * 0.88f, EffectiveBg.A);
		const FLinearColor EffectiveText = bEnabled
			? TextColor
			: FLinearColor(0.55f, 0.60f, 0.64f, 0.75f);
		const FLinearColor RimIdle = bEnabled
			? FLinearColor(0.84f, 0.70f, 0.40f, 0.40f)
			: FLinearColor(0.30f, 0.36f, 0.40f, 0.22f);
		const FLinearColor RimHover = FLinearColor(0.98f, 0.88f, 0.58f, 0.95f);

		// Single-draw-call GPU SDF rounded button brushes (anti-aliased 7px corners + integrated gilded hairline!)
		TSharedRef<FSlateRoundedBoxBrush> IdleBrush = MakeShared<FSlateRoundedBoxBrush>(EffectiveBg, 7.0f, RimIdle, 1.2f);
		TSharedRef<FSlateRoundedBoxBrush> HoverBrush = MakeShared<FSlateRoundedBoxBrush>(HoverBg, 7.0f, RimHover, 1.6f);
		TSharedRef<FSlateRoundedBoxBrush> PressedBrush = MakeShared<FSlateRoundedBoxBrush>(PressedBg, 7.0f, RimHover, 1.2f);

		TSharedPtr<SButton> BtnRef;
		SAssignNew(BtnRef, SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.IsEnabled(bEnabled)
			.ContentPadding(FMargin(0))
			.OnClicked(OnClicked);

		TWeakPtr<SButton> WeakBtn(BtnRef);
		BtnRef->SetContent(
			SNew(SBorder)
			.BorderImage_Lambda([WeakBtn, bEnabled, IdleBrush, HoverBrush, PressedBrush]() -> const FSlateBrush*
			{
				if (!bEnabled) return &IdleBrush.Get();
				const TSharedPtr<SButton> Pinned = WeakBtn.Pin();
				if (!Pinned.IsValid()) return &IdleBrush.Get();
				if (Pinned->IsPressed()) return &PressedBrush.Get();
				if (Pinned->IsHovered()) return &HoverBrush.Get();
				return &IdleBrush.Get();
			})
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(Padding)
			.RenderTransformPivot(FVector2D(0.5f, 0.5f))
			.RenderTransform_Lambda([WeakBtn, bEnabled]() -> TOptional<FSlateRenderTransform>
			{
				if (!bEnabled) return TOptional<FSlateRenderTransform>();
				const TSharedPtr<SButton> Pinned = WeakBtn.Pin();
				if (!Pinned.IsValid()) return TOptional<FSlateRenderTransform>();
				if (Pinned->IsPressed()) return FSlateRenderTransform(FScale2D(0.985f, 0.985f), FVector2D(0.0f, 1.0f));
				if (Pinned->IsHovered()) return FSlateRenderTransform(FScale2D(1.015f, 1.015f), FVector2D(0.0f, -1.5f));
				return TOptional<FSlateRenderTransform>();
			})
			[
				SNew(STextBlock)
				.Text(FText::FromString(Label))
				.Font(FontBold(FontSize))
				.ColorAndOpacity(EffectiveText)
				.Justification(ETextJustify::Center)
			]
		);

		return BtnRef.ToSharedRef();
	}
}

UFoolCardsRootWidget::UFoolCardsRootWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UFoolCardsRootWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
	{
		MatchSub->OnMatchViewUpdated.AddUniqueDynamic(this, &UFoolCardsRootWidget::OnMatchViewUpdatedCallback);
	}
	if (UFoolCardsSettingsSubsystem* SettingsSub = GetSettingsSub())
	{
		SettingsSub->OnSettingsChanged.AddUniqueDynamic(this, &UFoolCardsRootWidget::OnSettingsChangedCallback);
	}

	RebuildUI();
}

void UFoolCardsRootWidget::NativeDestruct()
{
	if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
	{
		MatchSub->OnMatchViewUpdated.RemoveDynamic(this, &UFoolCardsRootWidget::OnMatchViewUpdatedCallback);
	}
	if (UFoolCardsSettingsSubsystem* SettingsSub = GetSettingsSub())
	{
		SettingsSub->OnSettingsChanged.RemoveDynamic(this, &UFoolCardsRootWidget::OnSettingsChangedCallback);
	}
	BrushCache.Empty();
	Super::NativeDestruct();
}

TSharedRef<SWidget> UFoolCardsRootWidget::RebuildWidget()
{
	RootOverlay = SNew(SOverlay);
	RebuildUI();
	return RootOverlay.ToSharedRef();
}

UFoolCardsMatchSubsystem* UFoolCardsRootWidget::GetMatchSub() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UFoolCardsMatchSubsystem>();
	}
	return nullptr;
}

UFoolCardsAssetService* UFoolCardsRootWidget::GetAssetSub() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UFoolCardsAssetService>();
	}
	return nullptr;
}

UFoolCardsSettingsSubsystem* UFoolCardsRootWidget::GetSettingsSub() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UFoolCardsSettingsSubsystem>();
	}
	return nullptr;
}

UFoolCardsAudioSubsystem* UFoolCardsRootWidget::GetAudioSub() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UFoolCardsAudioSubsystem>();
	}
	return nullptr;
}

UFoolCardsCareerSubsystem* UFoolCardsRootWidget::GetCareerSub() const
{
	if (UGameInstance* GI = GetGameInstance())
	{
		return GI->GetSubsystem<UFoolCardsCareerSubsystem>();
	}
	return nullptr;
}

void UFoolCardsRootWidget::BindTabletopStage(AFoolCardsTabletopStage* InStage)
{
	TabletopStage = InStage;
	if (TabletopStage.IsValid())
	{
		if (ActiveScreen == EFoolUIScreen::MainMenu)
		{
			TabletopStage->SetStageMode(EFoolStageVisualMode::MainMenu);
		}
		else if (ActiveScreen == EFoolUIScreen::CardShowroom)
		{
			TabletopStage->SetStageMode(EFoolStageVisualMode::CardShowroom);
			TabletopStage->SetShowroomInspectCard(ShowroomSelectedCardId, bShowroomFlipped);
		}
		else if (ActiveScreen == EFoolUIScreen::Battle)
		{
			TabletopStage->SetStageMode(EFoolStageVisualMode::Battle);
		}
		else
		{
			TabletopStage->SetStageMode(EFoolStageVisualMode::MatchResult);
		}
	}
}

bool UFoolCardsRootWidget::IsLive3DStageReady() const
{
	return TabletopStage.IsValid() && TabletopStage->AreAllBlenderMeshesLoaded();
}

void UFoolCardsRootWidget::SkipAnimations()
{
	if (TabletopStage.IsValid())
	{
		TabletopStage->SkipActiveAnimations();
	}
	ScreenEntranceAlpha = 1.0f;
	ModalEntranceAlpha = 1.0f;
	TurnBannerTimer = 0.0f;
	if (TurnBannerBorder.IsValid())
	{
		TurnBannerBorder->SetVisibility(EVisibility::Collapsed);
	}
	if (ActiveScreenWrapper.IsValid())
	{
		ActiveScreenWrapper->SetRenderOpacity(1.0f);
		ActiveScreenWrapper->SetRenderTransform(TOptional<FSlateRenderTransform>());
	}
	if (ActiveModalWrapper.IsValid())
	{
		ActiveModalWrapper->SetRenderOpacity(1.0f);
		ActiveModalWrapper->SetRenderTransform(TOptional<FSlateRenderTransform>());
	}
	for (int32 i = 0; i < 3; ++i)
	{
		PlayerScorePopAnim[i] = 0.0f;
		AIScorePopAnim[i] = 0.0f;
		PlayerDeltaTimer[i] = 0.0f;
		AIDeltaTimer[i] = 0.0f;
		DisplayedPlayerScoreFloat[i] = TargetPlayerScoreFloat[i];
		DisplayedAIScoreFloat[i] = TargetAIScoreFloat[i];
		if (PlayerScoreTextBlocks[i].IsValid())
		{
			PlayerScoreTextBlocks[i]->SetText(FText::AsNumber(FMath::RoundToInt32(DisplayedPlayerScoreFloat[i])));
			PlayerScoreTextBlocks[i]->SetRenderTransform(TOptional<FSlateRenderTransform>());
		}
		if (AIScoreTextBlocks[i].IsValid())
		{
			AIScoreTextBlocks[i]->SetText(FText::AsNumber(FMath::RoundToInt32(DisplayedAIScoreFloat[i])));
			AIScoreTextBlocks[i]->SetRenderTransform(TOptional<FSlateRenderTransform>());
		}
		if (PlayerDeltaTextBlocks[i].IsValid())
		{
			PlayerDeltaTextBlocks[i]->SetRenderOpacity(0.0f);
		}
		if (AIDeltaTextBlocks[i].IsValid())
		{
			AIDeltaTextBlocks[i]->SetRenderOpacity(0.0f);
		}
	}
}

const FSlateBrush* UFoolCardsRootWidget::GetCardBrush(int32 CardId, FVector2D Size)
{
	const FString Key = FString::Printf(TEXT("Card_%d_%dx%d"), CardId, FMath::RoundToInt32(Size.X), FMath::RoundToInt32(Size.Y));
	if (TSharedPtr<FSlateBrush>* Found = BrushCache.Find(Key))
	{
		return Found->Get();
	}

	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
	Brush->ImageSize = Size;
	Brush->DrawAs = ESlateBrushDrawType::Image;

	if (UFoolCardsAssetService* Assets = GetAssetSub())
	{
		UTexture2D* Tex = (CardId < 0) ? Assets->GetCardBackTexture() : Assets->GetCardTexture(CardId);
		if (Tex)
		{
			Brush->SetResourceObject(Tex);
		}
		else
		{
			Brush->TintColor = FSlateColor(FLinearColor(0.10f, 0.24f, 0.32f, 1.0f));
		}
	}

	BrushCache.Add(Key, Brush);
	return Brush.Get();
}

const FSlateBrush* UFoolCardsRootWidget::GetArtBrush(const FString& RelativePath, FVector2D Size)
{
	const FString Key = FString::Printf(TEXT("Art_%s_%dx%d"), *RelativePath, FMath::RoundToInt32(Size.X), FMath::RoundToInt32(Size.Y));
	if (TSharedPtr<FSlateBrush>* Found = BrushCache.Find(Key))
	{
		return Found->Get();
	}

	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
	Brush->ImageSize = Size;
	Brush->DrawAs = ESlateBrushDrawType::Image;

	if (UFoolCardsAssetService* Assets = GetAssetSub())
	{
		if (UTexture2D* Tex = Assets->GetNamedArtTexture(RelativePath))
		{
			Brush->SetResourceObject(Tex);
		}
		else
		{
			Brush->TintColor = FSlateColor(kColBgDeep);
		}
	}

	BrushCache.Add(Key, Brush);
	return Brush.Get();
}

const FSlateBrush* UFoolCardsRootWidget::GetRoundedBrush(
	const FLinearColor& FillColor, float Radius, const FLinearColor& OutlineColor, float OutlineWidth)
{
	const FColor F = FillColor.ToFColor(true);
	const FColor O = OutlineColor.ToFColor(true);
	const FString Key = FString::Printf(TEXT("RB_%08X_%08X_%d_%d"),
		F.DWColor(), O.DWColor(), FMath::RoundToInt32(Radius * 10.f), FMath::RoundToInt32(OutlineWidth * 10.f));
	if (TSharedPtr<FSlateBrush>* Found = BrushCache.Find(Key))
	{
		return Found->Get();
	}

	TSharedPtr<FSlateBrush> Brush;
	if (OutlineWidth > KINDA_SMALL_NUMBER)
	{
		Brush = MakeShared<FSlateRoundedBoxBrush>(FillColor, Radius, OutlineColor, OutlineWidth);
	}
	else
	{
		Brush = MakeShared<FSlateRoundedBoxBrush>(FillColor, Radius);
	}
	BrushCache.Add(Key, Brush);
	return Brush.Get();
}

const FSlateBrush* UFoolCardsRootWidget::GetWhiteRoundedBrush(float Radius)
{
	const FString Key = FString::Printf(TEXT("WRB_%d"), FMath::RoundToInt32(Radius * 10.f));
	if (TSharedPtr<FSlateBrush>* Found = BrushCache.Find(Key))
	{
		return Found->Get();
	}
	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateRoundedBoxBrush>(FLinearColor::White, Radius);
	BrushCache.Add(Key, Brush);
	return Brush.Get();
}

TSharedRef<SWidget> UFoolCardsRootWidget::MakeArtDecoDivider(float VerticalMargin)
{
	return SNew(SBorder)
		.BorderImage(WhiteBrush())
		.BorderBackgroundColor(FLinearColor::Transparent)
		.Padding(FMargin(0.f, VerticalMargin))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SBox).HeightOverride(1.0f)
				[
					SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(0.84f, 0.70f, 0.40f, 0.34f))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10.f, 0.f))
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("✦"))).Font(FontRegular(10)).ColorAndOpacity(FLinearColor(0.96f, 0.85f, 0.56f, 0.65f))
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SBox).HeightOverride(1.0f)
				[
					SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(0.84f, 0.70f, 0.40f, 0.34f))
				]
			]
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::WrapLuxuryModalFrame(TSharedRef<SWidget> InnerContent, float Radius)
{
	return SNew(SBorder)
		.BorderImage(GetRoundedBrush(kColShadowAura, Radius + 6.f))
		.BorderBackgroundColor(FLinearColor::White)
		.Padding(FMargin(8.f, 8.f, 8.f, 12.f))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(kColModalPanel, Radius, kColGoldBorder, 1.5f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(0))
			[
				InnerContent
			]
		];
}

void UFoolCardsRootWidget::OpenMainMenu()
{
	if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
	{
		MatchSub->SetPaused(false);
	}
	ActiveScreen = EFoolUIScreen::MainMenu;
	ActiveModal = EFoolUIModal::None;
	PendingConfirm = EFoolUIConfirmKind::None;
	SelectedHandCardId = -1;
	ToastText.Empty();
	ToastSecondsRemaining = 0.0f;
	for (int32 i = 0; i < 3; ++i)
	{
		DisplayedPlayerScoreFloat[i] = TargetPlayerScoreFloat[i] = 0.f;
		DisplayedAIScoreFloat[i] = TargetAIScoreFloat[i] = 0.f;
	}
	if (TabletopStage.IsValid())
	{
		TabletopStage->SetStageMode(EFoolStageVisualMode::MainMenu);
	}
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
	{
		Audio->PlayCue(EFoolAudioCue::UIButtonClick);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::StartNewMatchFromUI(bool bUseCustomSeed, int64 CustomSeed)
{
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub)
	{
		return;
	}

	int64 Seed = CustomSeed;
	if (!bUseCustomSeed)
	{
		const FString Trimmed = CustomSeedText.TrimStartAndEnd();
		if (!Trimmed.IsEmpty() && Trimmed.IsNumeric())
		{
			Seed = FCString::Atoi64(*Trimmed);
		}
		else
		{
			Seed = static_cast<int64>(FDateTime::UtcNow().GetTicks());
		}
	}

	const bool bTimerOn = GetSettingsSub() ? GetSettingsSub()->GetSettings().bEnableTurnTimer60s : false;
	const EFoolAIDifficulty SelectedDifficulty = GetSettingsSub() ? GetSettingsSub()->GetSettings().AIDifficulty : EFoolAIDifficulty::Standard;
	MatchSessionCounter++;
	LastMatchNewUnlocks.Empty();
	LastCopiedSeed = MIN_int64;
	LastSeenTurnNumber = -1;
	TurnBannerTimer = 0.0f;
	TurnBannerHeadline.Empty();
	bShouldPulseEndTurn = false;
	bDraggingShowroomCard = false;
	SelectedHandCardId = -1;
	ActiveModal = EFoolUIModal::None;
	PendingConfirm = EFoolUIConfirmKind::None;
	ActiveScreen = EFoolUIScreen::Battle;
	LastDisplayedTimerSecond = -1;
	for (int32 i = 0; i < 3; ++i)
	{
		DisplayedPlayerScoreFloat[i] = TargetPlayerScoreFloat[i] = 0.f;
		DisplayedAIScoreFloat[i] = TargetAIScoreFloat[i] = 0.f;
		PlayerDeltaTimer[i] = AIDeltaTimer[i] = 0.f;
		PlayerDeltaAmount[i] = AIDeltaAmount[i] = 0;
		ArenaTargetLegalFlags[i] = false;
	}
	if (TabletopStage.IsValid())
	{
		TabletopStage->SetStageMode(EFoolStageVisualMode::Battle);
	}

	MatchSub->StartNewMatch(Seed, bTimerOn, SelectedDifficulty);
	ShowToast(FString::Printf(TEXT("对局开始 · 第 1 回合（左场效果已揭晓） | %s | Seed: %lld"),
		*UFoolCardsCardDataAsset::GetAIOpponentTitle(SelectedDifficulty).ToString(), Seed), kColCyan);
	RebuildUI();
}

TArray<int32> UFoolCardsRootWidget::GetFilteredShowroomCardIds() const
{
	TArray<int32> Ids;
	if (ShowroomFilterIndex == 0)
	{
		// All 55: Grand Joker, Minor Joker, Universal Card Back, then Swords(0..12), Cups(13..25), Wands(26..38), Stars(39..51)
		Ids.Reserve(55);
		Ids.Add(53);
		Ids.Add(52);
		Ids.Add(-1);
		for (int32 i = 0; i < 52; ++i) { Ids.Add(i); }
	}
	else if (ShowroomFilterIndex >= 1 && ShowroomFilterIndex <= 4)
	{
		const int32 Base = (ShowroomFilterIndex - 1) * 13;
		Ids.Reserve(13);
		for (int32 i = 0; i < 13; ++i) { Ids.Add(Base + i); }
	}
	else
	{
		Ids.Add(53);
		Ids.Add(52);
		Ids.Add(-1);
	}
	return Ids;
}

void UFoolCardsRootWidget::OpenCardShowroom(int32 InitialCardId)
{
	ActiveScreen = EFoolUIScreen::CardShowroom;
	ActiveModal = EFoolUIModal::None;
	PendingConfirm = EFoolUIConfirmKind::None;
	SelectedHandCardId = -1;
	ShowroomFilterIndex = 0;
	ShowroomSelectedCardId = FMath::Clamp(InitialCardId, -1, 53);
	bShowroomFlipped = false;

	if (TabletopStage.IsValid())
	{
		TabletopStage->SetStageMode(EFoolStageVisualMode::CardShowroom);
		TabletopStage->SetShowroomInspectCard(ShowroomSelectedCardId, false);
	}
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
	{
		Audio->PlayCue(EFoolAudioCue::UIButtonClick);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::SelectShowroomCard(int32 CardId)
{
	ShowroomSelectedCardId = FMath::Clamp(CardId, -1, 53);
	bShowroomFlipped = false;
	if (TabletopStage.IsValid())
	{
		TabletopStage->SetShowroomInspectCard(ShowroomSelectedCardId, false);
	}
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
	{
		Audio->PlayCue(EFoolAudioCue::CardSelect);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::ToggleShowroomFlip()
{
	bShowroomFlipped = !bShowroomFlipped;
	if (TabletopStage.IsValid())
	{
		TabletopStage->SetShowroomInspectCard(ShowroomSelectedCardId, bShowroomFlipped);
	}
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
	{
		Audio->PlayCue(EFoolAudioCue::CardSwap);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::StepShowroomCard(int32 Delta)
{
	const TArray<int32> Ids = GetFilteredShowroomCardIds();
	if (Ids.Num() == 0)
	{
		return;
	}
	int32 CurIdx = Ids.IndexOfByKey(ShowroomSelectedCardId);
	if (CurIdx == INDEX_NONE)
	{
		CurIdx = 0;
	}
	const int32 NextIdx = (CurIdx + Delta + Ids.Num()) % Ids.Num();
	SelectShowroomCard(Ids[NextIdx]);
}

void UFoolCardsRootWidget::OpenCareerVault(int32 TabIndex)
{
	CareerTabIndex = FMath::Clamp(TabIndex, 0, 2);
	LastCopiedSeed = MIN_int64;
	HandleOpenModal(EFoolUIModal::CareerVault);
}

void UFoolCardsRootWidget::ReplayMatchFromHistory(const FFoolMatchHistoryRecord& Record)
{
	if (UFoolCardsSettingsSubsystem* SettingsSub = GetSettingsSub())
	{
		FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
		Next.AIDifficulty = Record.AIDifficulty;
		SettingsSub->ApplyAndSaveSettings(Next, false);
	}
	StartNewMatchFromUI(true, Record.MatchSeed);
	ShowToast(FString::Printf(TEXT("✦ 历史复盘载入：同发牌与同场地序列 | %s | Seed: %lld"),
		*UFoolCardsCardDataAsset::GetAIOpponentTitle(Record.AIDifficulty).ToString(), Record.MatchSeed), kColGold);
	RebuildUI();
}

void UFoolCardsRootWidget::OnMatchViewUpdatedCallback(const FFoolPlayerVisibleViewUE& NewView)
{
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
	{
		Audio->HandleMatchViewTransition(NewView);
	}

	if (ActiveScreen == EFoolUIScreen::Battle && NewView.Phase == EFoolMatchPhase::MatchEnded)
	{
		if (UFoolCardsCareerSubsystem* CareerSub = GetCareerSub())
		{
			CareerSub->RecordCompletedMatch(NewView, MatchSessionCounter, LastMatchNewUnlocks, true);
		}
		ActiveScreen = EFoolUIScreen::MatchResult;
		ActiveModal = EFoolUIModal::None;
		PendingConfirm = EFoolUIConfirmKind::None;
		SelectedHandCardId = -1;
		ToastText.Empty();
		ToastSecondsRemaining = 0.0f;
		if (TabletopStage.IsValid())
		{
			TabletopStage->SetStageMode(EFoolStageVisualMode::MatchResult);
		}
	}

	// Update score animation targets + floating delta popouts + turn-start ceremonial banner
	const bool bReducedMotion = GetSettingsSub() ? GetSettingsSub()->GetSettings().bReducedMotion : false;
	if (ActiveScreen == EFoolUIScreen::Battle && NewView.Phase == EFoolMatchPhase::PlayerAction && NewView.TurnNumber != LastSeenTurnNumber)
	{
		LastSeenTurnNumber = NewView.TurnNumber;
		if (NewView.TurnNumber >= 1 && NewView.TurnNumber <= 3 && NewView.Arenas.IsValidIndex(NewView.TurnNumber - 1) && NewView.Arenas[NewView.TurnNumber - 1].bEffectRevealed)
		{
			TurnBannerHeadline = FString::Printf(TEXT("✦ 第 %d / %d 回合  ·  %s揭晓【%s】 ✦"),
				NewView.TurnNumber, NewView.TotalTurns,
				GetArenaName(NewView.TurnNumber - 1),
				*UFoolCardsCardDataAsset::GetEffectDisplayName(NewView.Arenas[NewView.TurnNumber - 1].RevealedEffectId).ToString());
		}
		else
		{
			TurnBannerHeadline = FString::Printf(TEXT("✦ 第 %d / %d 回合  ·  决胜摊牌阶段 ✦"), NewView.TurnNumber, NewView.TotalTurns);
		}
		TurnBannerTimer = bReducedMotion ? 0.0f : 1.75f;
	}

	bShouldPulseEndTurn = (ActiveScreen == EFoolUIScreen::Battle
		&& NewView.Phase == EFoolMatchPhase::PlayerAction
		&& !NewView.bPaused
		&& NewView.PlayerRemainingPlays <= 0);

	for (int32 i = 0; i < 3 && i < NewView.Arenas.Num(); ++i)
	{
		int32 StagedCount = 0;
		for (const FFoolStagedPlacementUE& S : NewView.PlayerStagedPlays)
		{
			if (S.ArenaIndex == i) StagedCount++;
		}
		const FFoolScoreBreakdownUE PScore = (StagedCount > 0 && GetMatchSub())
			? GetMatchSub()->GetPlayerArenaScoreWithStaged(i)
			: NewView.Arenas[i].PlayerScore;

		const int32 PrevP = FMath::RoundToInt32(TargetPlayerScoreFloat[i]);
		const int32 PrevA = FMath::RoundToInt32(TargetAIScoreFloat[i]);
		const int32 NewP = PScore.TotalScore;
		const int32 NewA = NewView.Arenas[i].AIScore.TotalScore;

		if (!bReducedMotion && NewP != PrevP && (NewP > PrevP || PrevP > 0))
		{
			PlayerDeltaAmount[i] = NewP - PrevP;
			PlayerDeltaTimer[i] = 1.25f;
		}
		if (!bReducedMotion && NewA != PrevA && NewA > PrevA)
		{
			AIDeltaAmount[i] = NewA - PrevA;
			AIDeltaTimer[i] = 1.25f;
		}

		TargetPlayerScoreFloat[i] = static_cast<float>(NewP);
		TargetAIScoreFloat[i] = static_cast<float>(NewA);
		if (bReducedMotion)
		{
			DisplayedPlayerScoreFloat[i] = TargetPlayerScoreFloat[i];
			DisplayedAIScoreFloat[i] = TargetAIScoreFloat[i];
		}
	}

	if (TabletopStage.IsValid() && ActiveScreen != EFoolUIScreen::MainMenu && ActiveScreen != EFoolUIScreen::CardShowroom)
	{
		TabletopStage->SyncWithMatchView(NewView);
	}

	RebuildUI();
}

void UFoolCardsRootWidget::OnSettingsChangedCallback(const FFoolCardsUserSettingsData& NewSettings)
{
	if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
	{
		MatchSub->SetTurnTimerEnabled(NewSettings.bEnableTurnTimer60s);
	}
	if (TabletopStage.IsValid())
	{
		TabletopStage->SetReducedMotion(NewSettings.bReducedMotion);
	}
	if (NewSettings.bReducedMotion)
	{
		SkipAnimations();
	}
	RebuildUI();
}

void UFoolCardsRootWidget::RefreshTimerBannerIfNeeded(float DeltaSeconds)
{
	UiAmbientTime += DeltaSeconds;
	const bool bReduced = GetSettingsSub() ? GetSettingsSub()->GetSettings().bReducedMotion : false;

	// 1. Non-blocking Screen & Modal Entrance Fade-Slide (zero RebuildUI, snaps cleanly on ReducedMotion)
	if (ScreenEntranceAlpha < 1.0f)
	{
		ScreenEntranceAlpha = bReduced ? 1.0f : FMath::Min(1.0f, ScreenEntranceAlpha + DeltaSeconds / 0.18f);
		if (ActiveScreenWrapper.IsValid())
		{
			const float Eased = 1.0f - FMath::Pow(1.0f - ScreenEntranceAlpha, 3.0f);
			ActiveScreenWrapper->SetRenderOpacity(Eased);
			if (ScreenEntranceAlpha >= 1.0f)
			{
				ActiveScreenWrapper->SetRenderTransform(TOptional<FSlateRenderTransform>());
			}
			else
			{
				ActiveScreenWrapper->SetRenderTransform(FSlateRenderTransform(FVector2D(0.0f, (1.0f - Eased) * 10.0f)));
			}
		}
	}
	if (ModalEntranceAlpha < 1.0f)
	{
		ModalEntranceAlpha = bReduced ? 1.0f : FMath::Min(1.0f, ModalEntranceAlpha + DeltaSeconds / 0.16f);
		if (ActiveModalWrapper.IsValid())
		{
			const float Eased = 1.0f - FMath::Pow(1.0f - ModalEntranceAlpha, 3.0f);
			ActiveModalWrapper->SetRenderOpacity(Eased);
			if (ModalEntranceAlpha >= 1.0f)
			{
				ActiveModalWrapper->SetRenderTransform(TOptional<FSlateRenderTransform>());
			}
			else
			{
				const float S = 0.96f + 0.04f * Eased;
				ActiveModalWrapper->SetRenderTransform(FSlateRenderTransform(FScale2D(S, S), FVector2D(0.0f, (1.0f - Eased) * 8.0f)));
			}
		}
	}

	// 2. MainMenu Brand Emblem subtle celestial gold-cyan breathing halo
	if (ActiveScreen == EFoolUIScreen::MainMenu && MainMenuEmblemGlowBorder.IsValid() && !bReduced)
	{
		const float Wave = 0.5f + 0.5f * FMath::Sin(UiAmbientTime * 1.9f);
		const FLinearColor HaloCol = FLinearColor::LerpUsingHSV(
			FLinearColor(0.32f, 0.85f, 0.80f, 0.45f),
			FLinearColor(0.96f, 0.84f, 0.54f, 0.88f),
			Wave);
		MainMenuEmblemGlowBorder->SetBorderBackgroundColor(HaloCol);
	}

	// 3. Smooth Toast Fade-Out before clearing
	if (ToastSecondsRemaining > 0.0f)
	{
		ToastSecondsRemaining -= DeltaSeconds;
		if (ToastSecondsRemaining <= 0.0f)
		{
			ToastSecondsRemaining = 0.0f;
			ToastText.Empty();
			RebuildUI();
			return;
		}
		if (ToastStripBorder.IsValid())
		{
			const float FadeAlpha = (ToastSecondsRemaining < 0.40f) ? FMath::Clamp(ToastSecondsRemaining / 0.40f, 0.25f, 1.0f) : 1.0f;
			ToastStripBorder->SetRenderOpacity(FadeAlpha);
		}
	}

	// 4. Battle Interactive Micro-Motion: Natural Arched Tarot Hand Fan + Breathing Target Borders + End-Turn CTA + Turn Banner + Score Delta Pops
	if (ActiveScreen == EFoolUIScreen::Battle)
	{
		// Non-blocking Turn-Start Ceremonial Ribbon smooth fade-glide
		if (TurnBannerBorder.IsValid())
		{
			if (TurnBannerTimer > 0.0f && !bReduced)
			{
				TurnBannerTimer = FMath::Max(0.0f, TurnBannerTimer - DeltaSeconds);
				const float InAlpha = FMath::Clamp((1.75f - TurnBannerTimer) / 0.22f, 0.0f, 1.0f);
				const float OutAlpha = FMath::Clamp(TurnBannerTimer / 0.36f, 0.0f, 1.0f);
				const float Alpha = FMath::Min(InAlpha, OutAlpha);
				TurnBannerBorder->SetVisibility(Alpha > 0.02f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
				TurnBannerBorder->SetRenderOpacity(Alpha);
				const float SlideY = (1.0f - InAlpha) * -10.0f + (1.0f - OutAlpha) * -8.0f;
				TurnBannerBorder->SetRenderTransform(FSlateRenderTransform(FVector2D(0.0f, SlideY)));
			}
			else
			{
				TurnBannerTimer = 0.0f;
				TurnBannerBorder->SetVisibility(EVisibility::Collapsed);
			}
		}

		// Breathing champagne-gold End-Turn CTA when player has finished all plays this turn
		if (EndTurnPulseBorder.IsValid())
		{
			if (bShouldPulseEndTurn && !bReduced)
			{
				const float Pulse = 0.5f + 0.5f * FMath::Sin(UiAmbientTime * 4.2f);
				EndTurnPulseBorder->SetBorderBackgroundColor(FLinearColor::LerpUsingHSV(
					FLinearColor(0.32f, 0.88f, 0.84f, 0.50f),
					FLinearColor(0.98f, 0.88f, 0.54f, 0.98f),
					Pulse));
			}
			else
			{
				EndTurnPulseBorder->SetBorderBackgroundColor(FLinearColor::Transparent);
			}
		}

		// Breathing cyan-gold outer aura on legal target arena columns (zero full-column cyan wash!)
		for (int32 i = 0; i < 3; ++i)
		{
			if (!ArenaPulseBorders[i].IsValid()) continue;
			if (ArenaTargetLegalFlags[i])
			{
				const float Pulse = bReduced ? 0.85f : (0.55f + 0.45f * FMath::Sin(UiAmbientTime * 3.6f + i * 0.6f));
				ArenaPulseBorders[i]->SetBorderBackgroundColor(FLinearColor::LerpUsingHSV(
					FLinearColor(0.28f, 0.82f, 0.80f, 0.68f),
					FLinearColor(0.96f, 0.86f, 0.56f, 0.96f),
					Pulse));
			}
			else
			{
				ArenaPulseBorders[i]->SetBorderBackgroundColor(FLinearColor(0.24f, 0.46f, 0.52f, 0.36f));
			}
		}

		// Natural Arched Tarot Hand Fan + smooth hover upright un-tilt & lift (zero RebuildUI!)
		const int32 HandCount = FMath::Min(HandCardButtons.Num(), HandCardWrappers.Num());
		for (int32 i = 0; i < HandCount; ++i)
		{
			if (!HandCardButtons[i].IsValid() || !HandCardWrappers[i].IsValid()) continue;
			const bool bHovered = HandCardButtons[i]->IsHovered();
			const bool bSelected = HandCardSelectedFlags.IsValidIndex(i) && HandCardSelectedFlags[i];
			const float TargetHover = bHovered ? 1.0f : 0.0f;
			HandCardHoverAnim[i] = bReduced
				? TargetHover
				: FMath::FInterpTo(HandCardHoverAnim[i], TargetHover, DeltaSeconds, 16.0f);

			const float H = HandCardHoverAnim[i];
			const float BaseAngle = (!bReduced && HandCardBaseAngleDeg.IsValidIndex(i)) ? HandCardBaseAngleDeg[i] : 0.0f;
			const float BaseArcY = (!bReduced && HandCardBaseArcY.IsValidIndex(i)) ? HandCardBaseArcY[i] : 0.0f;
			const float AngleDeg = bSelected ? 0.0f : FMath::Lerp(BaseAngle, 0.0f, H);
			const float SelectedBreathY = (bSelected && !bReduced) ? (FMath::Sin(UiAmbientTime * 3.2f) * 2.4f - 4.0f) : 0.0f;
			const float LiftY = (bSelected ? (-10.0f * H + SelectedBreathY) : FMath::Lerp(BaseArcY, -18.0f, H));
			const float Scale = bSelected ? (1.03f + 0.04f * H) : (1.0f + 0.08f * H);

			if (FMath::Abs(LiftY) > 0.05f || FMath::Abs(Scale - 1.0f) > 0.001f || FMath::Abs(AngleDeg) > 0.05f)
			{
				const FMatrix2x2 RotScale = Concatenate(FScale2D(Scale, Scale), FQuat2D(FMath::DegreesToRadians(AngleDeg)));
				HandCardWrappers[i]->SetRenderTransform(FSlateRenderTransform(RotScale, FVector2D(0.0f, LiftY)));
			}
			else
			{
				HandCardWrappers[i]->SetRenderTransform(TOptional<FSlateRenderTransform>());
			}
		}

		// Sync hovered battle arena column to live 3D TabletopStage plaque glow & warm spotlight!
		if (TabletopStage.IsValid())
		{
			int32 HoveredArena = -1;
			for (int32 i = 0; i < 3; ++i)
			{
				if (ArenaColumnWidgets[i].IsValid() && ArenaColumnWidgets[i]->IsHovered())
				{
					HoveredArena = i;
					break;
				}
			}
			TabletopStage->SetInteractiveArenaFocus(HoveredArena, SelectedHandCardId >= 0);
		}

		// Non-blocking HUD score counter roll-up + tactile pop scale + floating delta callouts!
		const float InterpSpeed = bReduced ? 100.0f : 14.0f;
		for (int32 i = 0; i < 3; ++i)
		{
			if (!FMath::IsNearlyEqual(DisplayedPlayerScoreFloat[i], TargetPlayerScoreFloat[i], 0.05f))
			{
				DisplayedPlayerScoreFloat[i] = FMath::FInterpTo(
					DisplayedPlayerScoreFloat[i], TargetPlayerScoreFloat[i], DeltaSeconds, InterpSpeed);
				if (FMath::Abs(DisplayedPlayerScoreFloat[i] - TargetPlayerScoreFloat[i]) < 0.4f)
				{
					DisplayedPlayerScoreFloat[i] = TargetPlayerScoreFloat[i];
				}
				PlayerScorePopAnim[i] = 1.0f;
				if (PlayerScoreTextBlocks[i].IsValid())
				{
					PlayerScoreTextBlocks[i]->SetText(FText::AsNumber(FMath::RoundToInt32(DisplayedPlayerScoreFloat[i])));
				}
			}
			if (PlayerScorePopAnim[i] > 0.0f)
			{
				PlayerScorePopAnim[i] = bReduced ? 0.0f : FMath::Max(0.0f, PlayerScorePopAnim[i] - DeltaSeconds * 4.2f);
				if (PlayerScoreTextBlocks[i].IsValid())
				{
					const float S = 1.0f + 0.14f * FMath::Sin(PlayerScorePopAnim[i] * PI);
					PlayerScoreTextBlocks[i]->SetRenderTransform(
						PlayerScorePopAnim[i] > 0.01f ? FSlateRenderTransform(FScale2D(S, S)) : TOptional<FSlateRenderTransform>());
				}
			}
			if (PlayerDeltaTextBlocks[i].IsValid())
			{
				if (PlayerDeltaTimer[i] > 0.0f && !bReduced && PlayerDeltaAmount[i] != 0)
				{
					PlayerDeltaTimer[i] = FMath::Max(0.0f, PlayerDeltaTimer[i] - DeltaSeconds);
					const float Progress = 1.0f - (PlayerDeltaTimer[i] / 1.25f);
					const float Alpha = FMath::Clamp(PlayerDeltaTimer[i] / 0.45f, 0.0f, 1.0f);
					PlayerDeltaTextBlocks[i]->SetText(FText::FromString(FString::Printf(TEXT("%+d"), PlayerDeltaAmount[i])));
					PlayerDeltaTextBlocks[i]->SetColorAndOpacity(PlayerDeltaAmount[i] > 0 ? kColGold : kColWarning);
					PlayerDeltaTextBlocks[i]->SetRenderOpacity(Alpha);
					PlayerDeltaTextBlocks[i]->SetRenderTransform(FSlateRenderTransform(FVector2D(0.0f, -Progress * 10.0f)));
				}
				else
				{
					PlayerDeltaTimer[i] = 0.0f;
					PlayerDeltaTextBlocks[i]->SetRenderOpacity(0.0f);
				}
			}

			if (!FMath::IsNearlyEqual(DisplayedAIScoreFloat[i], TargetAIScoreFloat[i], 0.05f))
			{
				DisplayedAIScoreFloat[i] = FMath::FInterpTo(
					DisplayedAIScoreFloat[i], TargetAIScoreFloat[i], DeltaSeconds, InterpSpeed);
				if (FMath::Abs(DisplayedAIScoreFloat[i] - TargetAIScoreFloat[i]) < 0.4f)
				{
					DisplayedAIScoreFloat[i] = TargetAIScoreFloat[i];
				}
				AIScorePopAnim[i] = 1.0f;
				if (AIScoreTextBlocks[i].IsValid())
				{
					AIScoreTextBlocks[i]->SetText(FText::AsNumber(FMath::RoundToInt32(DisplayedAIScoreFloat[i])));
				}
			}
			if (AIScorePopAnim[i] > 0.0f)
			{
				AIScorePopAnim[i] = bReduced ? 0.0f : FMath::Max(0.0f, AIScorePopAnim[i] - DeltaSeconds * 4.2f);
				if (AIScoreTextBlocks[i].IsValid())
				{
					const float S = 1.0f + 0.14f * FMath::Sin(AIScorePopAnim[i] * PI);
					AIScoreTextBlocks[i]->SetRenderTransform(
						AIScorePopAnim[i] > 0.01f ? FSlateRenderTransform(FScale2D(S, S)) : TOptional<FSlateRenderTransform>());
				}
			}
			if (AIDeltaTextBlocks[i].IsValid())
			{
				if (AIDeltaTimer[i] > 0.0f && !bReduced && AIDeltaAmount[i] > 0)
				{
					AIDeltaTimer[i] = FMath::Max(0.0f, AIDeltaTimer[i] - DeltaSeconds);
					const float Progress = 1.0f - (AIDeltaTimer[i] / 1.25f);
					const float Alpha = FMath::Clamp(AIDeltaTimer[i] / 0.45f, 0.0f, 1.0f);
					AIDeltaTextBlocks[i]->SetText(FText::FromString(FString::Printf(TEXT("+%d"), AIDeltaAmount[i])));
					AIDeltaTextBlocks[i]->SetColorAndOpacity(kColWarning);
					AIDeltaTextBlocks[i]->SetRenderOpacity(Alpha);
					AIDeltaTextBlocks[i]->SetRenderTransform(FSlateRenderTransform(FVector2D(0.0f, -Progress * 10.0f)));
				}
				else
				{
					AIDeltaTimer[i] = 0.0f;
					AIDeltaTextBlocks[i]->SetRenderOpacity(0.0f);
				}
			}
		}
	}

	if (ActiveScreen != EFoolUIScreen::Battle || !TimerBannerText.IsValid())
	{
		return;
	}

	if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
	{
		const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
		if (View.bTurnTimerEnabled)
		{
			const int32 Secs = FMath::CeilToInt(View.TurnTimeRemainingSeconds);
			if (Secs != LastDisplayedTimerSecond)
			{
				LastDisplayedTimerSecond = Secs;
				const FString Label = View.bLowTimeWarning
					? FString::Printf(TEXT("[最后警报] 剩余 %d 秒（即将自动提交）"), Secs)
					: FString::Printf(TEXT("[计时] %d 秒"), Secs);
				TimerBannerText->SetText(FText::FromString(Label));
				TimerBannerText->SetColorAndOpacity(View.bLowTimeWarning ? kColWarning : kColGold);
				if (TimerBannerBorder.IsValid())
				{
					TimerBannerBorder->SetBorderBackgroundColor(
						View.bLowTimeWarning ? FLinearColor(0.45f, 0.14f, 0.14f, 0.92f) : kColGlassDark);
				}
			}
		}
	}
}

void UFoolCardsRootWidget::ShowToast(const FString& Message, const FLinearColor& Color)
{
	ToastText = Message;
	ToastColor = Color;
	ToastSecondsRemaining = 3.5f;
}

FString UFoolCardsRootWidget::TranslateActionError(EFoolActionError Error) const
{
	switch (Error)
	{
	case EFoolActionError::MatchPaused: return TEXT("对局已暂停，请先继续对局");
	case EFoolActionError::TurnAlreadyLocked: return TEXT("回合已锁定结算中，请勿重复操作");
	case EFoolActionError::InvalidArenaIndex: return TEXT("无效的目标场地");
	case EFoolActionError::CardNotInHand: return TEXT("该卡牌不在当前可用手牌中");
	case EFoolActionError::PlayLimitReached: return TEXT("本回合出牌次数已用完（可点击已摆牌或按 Z 撤回）");
	case EFoolActionError::ArenaCapacityReached: return TEXT("该场地我方已达 4 张上限，请选择其他场地");
	case EFoolActionError::NoStagedCardToUndo: return TEXT("本回合暂无可撤回的待提交卡牌（换牌不可撤回）");
	case EFoolActionError::NoSwapsRemaining: return TEXT("本局换牌次数已用尽");
	case EFoolActionError::DeckEmpty: return TEXT("牌库已空，无法继续换牌");
	case EFoolActionError::EmptyPassConfirmationRequired: return TEXT("本回合尚未出牌，请确认是否空过");
	default: return TEXT("当前操作不可执行");
	}
}

void UFoolCardsRootWidget::HandleSelectHandCard(int32 CardId)
{
	SkipAnimations();
	SelectedHandCardId = (SelectedHandCardId == CardId) ? -1 : CardId;
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
	{
		Audio->PlayCue(EFoolAudioCue::CardSelect);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::HandlePlaceSelectedCardInArena(int32 ArenaIndex)
{
	SkipAnimations();
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub)
	{
		return;
	}
	if (SelectedHandCardId < 0)
	{
		ShowToast(TEXT("请先点击或按数字键 1–7 选中一张手牌，再选择目标场地"), kColGold);
		RebuildUI();
		return;
	}

	const FFoolActionResultUE Res = MatchSub->StagePlayerCard(SelectedHandCardId, ArenaIndex);
	if (Res.bSuccess)
	{
		SelectedHandCardId = -1;
		if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
		{
			Audio->PlayCue(EFoolAudioCue::CardPlace);
		}
		if (TabletopStage.IsValid())
		{
			TabletopStage->TriggerArenaBurst(ArenaIndex, false);
		}
		const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
		if (View.bHasExtraPlayBonusActive)
		{
			ShowToast(TEXT("✦ 疾速落子触发：本回合出牌上限 +1（共可出 3 张）！"), kColGold);
		}
		else
		{
			ShowToast(FString::Printf(TEXT("已放置至 %s（提交前可随时撤回）"), GetArenaName(ArenaIndex)), kColCyan);
		}
	}
	else
	{
		ShowToast(TranslateActionError(Res.Error), kColWarning);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::HandleUndoSpecificCard(int32 CardId)
{
	SkipAnimations();
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub) return;

	const FFoolActionResultUE Res = MatchSub->UndoStagedCard(CardId);
	if (Res.bSuccess)
	{
		if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
		{
			Audio->PlayCue(EFoolAudioCue::CardUndo);
		}
		ShowToast(TEXT("已撤回本回合待提交卡牌，手牌与出牌次数已恢复"), kColCyan);
	}
	else
	{
		ShowToast(TranslateActionError(Res.Error), kColWarning);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::HandleUndoLastCard()
{
	SkipAnimations();
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub) return;

	const FFoolActionResultUE Res = MatchSub->UndoLastStagedCard();
	if (Res.bSuccess)
	{
		if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
		{
			Audio->PlayCue(EFoolAudioCue::CardUndo);
		}
		ShowToast(TEXT("已撤回最近放置的卡牌，手牌与出牌次数已恢复"), kColCyan);
	}
	else
	{
		ShowToast(TranslateActionError(Res.Error), kColWarning);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::HandleSwapSelectedCard()
{
	SkipAnimations();
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub) return;

	if (SelectedHandCardId < 0)
	{
		ShowToast(TEXT("请先选中 1 张手牌，再点击「换牌」或按 R 替换（换牌不可撤回）"), kColGold);
		RebuildUI();
		return;
	}

	const FFoolActionResultUE Res = MatchSub->SwapPlayerCard(SelectedHandCardId);
	if (Res.bSuccess)
	{
		SelectedHandCardId = -1;
		if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
		{
			Audio->PlayCue(EFoolAudioCue::CardSwap);
		}
		ShowToast(TEXT("换牌成功：旧牌已入公开弃牌堆并抽取新牌（不可撤回）"), kColCyan);
	}
	else
	{
		ShowToast(TranslateActionError(Res.Error), kColWarning);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::HandleEndTurnPressed(bool bConfirmedEmptyPass)
{
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub) return;

	const FFoolActionResultUE Res = MatchSub->SubmitPlayerTurn(bConfirmedEmptyPass);
	if (Res.bSuccess)
	{
		SelectedHandCardId = -1;
		PendingConfirm = EFoolUIConfirmKind::None;
		const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
		if (View.Phase == EFoolMatchPhase::MatchEnded)
		{
			ActiveScreen = EFoolUIScreen::MatchResult;
			ActiveModal = EFoolUIModal::None;
			ToastText.Empty();
			ToastSecondsRemaining = 0.0f;
			if (TabletopStage.IsValid())
			{
				TabletopStage->TriggerArenaBurst(-1, View.FinalResult.Outcome == EFoolMatchOutcome::PlayerWin);
			}
		}
		else
		{
			if (TabletopStage.IsValid())
			{
				TabletopStage->TriggerArenaBurst(-1, false);
			}
			ShowToast(FString::Printf(TEXT("回合结算完成，已进入第 %d / %d 回合"), View.TurnNumber, View.TotalTurns), kColGold);
		}
	}
	else if (Res.Error == EFoolActionError::EmptyPassConfirmationRequired)
	{
		PendingConfirm = EFoolUIConfirmKind::EmptyPass;
	}
	else
	{
		ShowToast(TranslateActionError(Res.Error), kColWarning);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::HandleOpenModal(EFoolUIModal Modal)
{
	ActiveModal = Modal;
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
	{
		Audio->PlayCue(EFoolAudioCue::UIButtonClick);
	}
	if (ActiveScreen == EFoolUIScreen::Battle && Modal == EFoolUIModal::PauseAndSettings)
	{
		if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
		{
			MatchSub->SetPaused(true);
		}
	}
	RebuildUI();
}

void UFoolCardsRootWidget::HandleCloseModal()
{
	const bool bWasPausedModal = (ActiveModal == EFoolUIModal::PauseAndSettings);
	ActiveModal = EFoolUIModal::None;
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
	{
		Audio->PlayCue(EFoolAudioCue::UIButtonClick);
	}
	if (bWasPausedModal && ActiveScreen == EFoolUIScreen::Battle)
	{
		if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
		{
			MatchSub->SetPaused(false);
		}
	}
	RebuildUI();
}

void UFoolCardsRootWidget::HandleRequestConfirm(EFoolUIConfirmKind Kind)
{
	PendingConfirm = Kind;
	RebuildUI();
}

void UFoolCardsRootWidget::HandleConfirmAccepted()
{
	const EFoolUIConfirmKind Kind = PendingConfirm;
	PendingConfirm = EFoolUIConfirmKind::None;

	if (Kind == EFoolUIConfirmKind::EmptyPass)
	{
		HandleEndTurnPressed(true);
	}
	else if (Kind == EFoolUIConfirmKind::RestartMatch)
	{
		StartNewMatchFromUI(false, 0);
	}
	else if (Kind == EFoolUIConfirmKind::ReturnToMainMenu)
	{
		OpenMainMenu();
	}
	else if (Kind == EFoolUIConfirmKind::ResetCareer)
	{
		if (UFoolCardsCareerSubsystem* CareerSub = GetCareerSub())
		{
			CareerSub->ResetCareerData(true);
		}
		LastMatchNewUnlocks.Empty();
		LastCopiedSeed = MIN_int64;
		RebuildUI();
	}
}

void UFoolCardsRootWidget::HandleConfirmCancelled()
{
	PendingConfirm = EFoolUIConfirmKind::None;
	RebuildUI();
}

// P1 Minimum Keyboard Main Flow (G0-11 / FR-026 / AT-10)
FReply UFoolCardsRootWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();

	// 1. Secondary Confirm Dialog priority
	if (PendingConfirm != EFoolUIConfirmKind::None)
	{
		if (Key == EKeys::Escape)
		{
			HandleConfirmCancelled();
			return FReply::Handled();
		}
		if (Key == EKeys::Enter || Key == EKeys::SpaceBar)
		{
			HandleConfirmAccepted();
			return FReply::Handled();
		}
		return FReply::Handled();
	}

	// 2. Active Modal priority
	if (ActiveModal != EFoolUIModal::None)
	{
		if (Key == EKeys::Escape)
		{
			HandleCloseModal();
			return FReply::Handled();
		}
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	// 3. Main Menu keyboard shortcuts
	if (ActiveScreen == EFoolUIScreen::MainMenu)
	{
		if (Key == EKeys::Enter)
		{
			StartNewMatchFromUI(false, 0);
			return FReply::Handled();
		}
		if (Key == EKeys::C)
		{
			OpenCardShowroom(ShowroomSelectedCardId);
			return FReply::Handled();
		}
		if (Key == EKeys::V)
		{
			OpenCareerVault(0);
			return FReply::Handled();
		}
		if (Key == EKeys::H)
		{
			HandleOpenModal(EFoolUIModal::HandGuide);
			return FReply::Handled();
		}
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	// 3B. 55-Card Showroom keyboard shortcuts
	if (ActiveScreen == EFoolUIScreen::CardShowroom)
	{
		if (Key == EKeys::Escape)
		{
			OpenMainMenu();
			return FReply::Handled();
		}
		if (Key == EKeys::F || Key == EKeys::SpaceBar)
		{
			ToggleShowroomFlip();
			return FReply::Handled();
		}
		if (Key == EKeys::Left)
		{
			StepShowroomCard(-1);
			return FReply::Handled();
		}
		if (Key == EKeys::Right)
		{
			StepShowroomCard(1);
			return FReply::Handled();
		}
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	// 4. Match Result keyboard shortcuts
	if (ActiveScreen == EFoolUIScreen::MatchResult)
	{
		if (Key == EKeys::Enter || Key == EKeys::SpaceBar)
		{
			StartNewMatchFromUI(false, 0);
			return FReply::Handled();
		}
		if (Key == EKeys::V)
		{
			OpenCareerVault(0);
			return FReply::Handled();
		}
		if (Key == EKeys::Escape)
		{
			OpenMainMenu();
			return FReply::Handled();
		}
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	// 5. Battle Tabletop P1 Keyboard Main Flow:
	//    Esc (cancel selection / pause), 1-7 (select hand), Q/W/E (place arena 0/1/2),
	//    Z (undo), R (swap), Space (end turn), D (deck tracker), H (hand guide)
	if (ActiveScreen == EFoolUIScreen::Battle)
	{
		if (Key == EKeys::Escape)
		{
			if (SelectedHandCardId >= 0)
			{
				SelectedHandCardId = -1;
				RebuildUI();
			}
			else
			{
				HandleOpenModal(EFoolUIModal::PauseAndSettings);
			}
			return FReply::Handled();
		}

		static const FKey NumberKeys[7] = {
			EKeys::One, EKeys::Two, EKeys::Three, EKeys::Four, EKeys::Five, EKeys::Six, EKeys::Seven
		};
		for (int32 Idx = 0; Idx < 7; ++Idx)
		{
			if (Key == NumberKeys[Idx])
			{
				if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
				{
					const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
					if (Idx < View.PlayerHand.Num())
					{
						HandleSelectHandCard(View.PlayerHand[Idx].CardId);
					}
				}
				return FReply::Handled();
			}
		}

		if (Key == EKeys::Q) { HandlePlaceSelectedCardInArena(0); return FReply::Handled(); }
		if (Key == EKeys::W) { HandlePlaceSelectedCardInArena(1); return FReply::Handled(); }
		if (Key == EKeys::E) { HandlePlaceSelectedCardInArena(2); return FReply::Handled(); }
		if (Key == EKeys::Z) { HandleUndoLastCard(); return FReply::Handled(); }
		if (Key == EKeys::R) { HandleSwapSelectedCard(); return FReply::Handled(); }
		if (Key == EKeys::SpaceBar) { HandleEndTurnPressed(false); return FReply::Handled(); }
		if (Key == EKeys::D) { HandleOpenModal(EFoolUIModal::DeckTracker); return FReply::Handled(); }
		if (Key == EKeys::H) { HandleOpenModal(EFoolUIModal::HandGuide); return FReply::Handled(); }
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UFoolCardsRootWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (ActiveScreen == EFoolUIScreen::CardShowroom && ActiveModal == EFoolUIModal::None
		&& PendingConfirm == EFoolUIConfirmKind::None && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const FVector2D LocalPos = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		const FVector2D Size = InGeometry.GetLocalSize();
		if (Size.X > 10.0f && LocalPos.X > Size.X * 0.56f)
		{
			bDraggingShowroomCard = true;
			LastShowroomDragPos = InMouseEvent.GetScreenSpacePosition();
			return FReply::Handled().CaptureMouse(TakeWidget());
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply UFoolCardsRootWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggingShowroomCard && ActiveScreen == EFoolUIScreen::CardShowroom && TabletopStage.IsValid())
	{
		const FVector2D CurPos = InMouseEvent.GetScreenSpacePosition();
		const FVector2D Delta = CurPos - LastShowroomDragPos;
		LastShowroomDragPos = CurPos;
		TabletopStage->AddShowroomDragRotation(Delta.X * 0.52f, -Delta.Y * 0.28f);
		return FReply::Handled();
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply UFoolCardsRootWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (bDraggingShowroomCard && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		bDraggingShowroomCard = false;
		return FReply::Handled().ReleaseMouseCapture();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

FReply UFoolCardsRootWidget::NativeOnMouseButtonDoubleClick(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (ActiveScreen == EFoolUIScreen::CardShowroom && ActiveModal == EFoolUIModal::None
		&& PendingConfirm == EFoolUIConfirmKind::None && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const FVector2D LocalPos = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		const FVector2D Size = InGeometry.GetLocalSize();
		if (Size.X > 10.0f && LocalPos.X > Size.X * 0.56f)
		{
			ToggleShowroomFlip();
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDoubleClick(InGeometry, InMouseEvent);
}

FReply UFoolCardsRootWidget::NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (ActiveScreen == EFoolUIScreen::CardShowroom && ActiveModal == EFoolUIModal::None
		&& PendingConfirm == EFoolUIConfirmKind::None && TabletopStage.IsValid())
	{
		const FVector2D LocalPos = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		const FVector2D Size = InGeometry.GetLocalSize();
		if (Size.X > 10.0f && LocalPos.X > Size.X * 0.56f)
		{
			TabletopStage->AddShowroomZoomDelta(InMouseEvent.GetWheelDelta());
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseWheel(InGeometry, InMouseEvent);
}

void UFoolCardsRootWidget::RebuildUI()
{
	if (!RootOverlay.IsValid())
	{
		return;
	}

	const bool bReduced = GetSettingsSub() ? GetSettingsSub()->GetSettings().bReducedMotion : false;
	const bool bScreenChanged = (LastBuiltScreen != ActiveScreen);
	const bool bModalOpened = (LastBuiltModal != ActiveModal && ActiveModal != EFoolUIModal::None);
	LastBuiltScreen = ActiveScreen;
	LastBuiltModal = ActiveModal;

	RootOverlay->ClearChildren();
	ActiveScreenWrapper.Reset();
	ActiveModalWrapper.Reset();
	MainMenuEmblemGlowBorder.Reset();
	ToastStripBorder.Reset();
	TurnBannerBorder.Reset();
	TurnBannerText.Reset();
	EndTurnPulseBorder.Reset();
	TimerBannerText.Reset();
	TimerBannerBorder.Reset();
	HandCardButtons.Empty();
	HandCardWrappers.Empty();
	HandCardHoverAnim.Empty();
	HandCardBaseAngleDeg.Empty();
	HandCardBaseArcY.Empty();
	HandCardSelectedFlags.Empty();
	for (int32 i = 0; i < 3; ++i)
	{
		PlayerScoreTextBlocks[i].Reset();
		AIScoreTextBlocks[i].Reset();
		PlayerDeltaTextBlocks[i].Reset();
		AIDeltaTextBlocks[i].Reset();
		ArenaPulseBorders[i].Reset();
		ArenaColumnWidgets[i].Reset();
		ArenaTargetLegalFlags[i] = false;
	}

	TSharedRef<SWidget> MainContent = BuildMainMenuScreen();
	if (ActiveScreen == EFoolUIScreen::Battle)
	{
		MainContent = BuildBattleScreen();
	}
	else if (ActiveScreen == EFoolUIScreen::MatchResult)
	{
		MainContent = BuildMatchResultScreen();
	}
	else if (ActiveScreen == EFoolUIScreen::CardShowroom)
	{
		MainContent = BuildCardShowroomScreen();
	}

	ScreenEntranceAlpha = (bScreenChanged && !bReduced) ? 0.05f : 1.0f;
	SAssignNew(ActiveScreenWrapper, SBorder)
		.BorderImage(WhiteBrush())
		.BorderBackgroundColor(FLinearColor::Transparent)
		.Padding(FMargin(0))
		.RenderTransformPivot(FVector2D(0.5f, 0.5f))
		[
			MainContent
		];
	ActiveScreenWrapper->SetRenderOpacity(ScreenEntranceAlpha);
	RootOverlay->AddSlot().ZOrder(0)[ActiveScreenWrapper.ToSharedRef()];

	// Active Modal Overlay (explicit ZOrder above any nested screen borders!)
	if (ActiveModal != EFoolUIModal::None)
	{
		ModalEntranceAlpha = (bModalOpened && !bReduced) ? 0.05f : 1.0f;
		SAssignNew(ActiveModalWrapper, SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(FLinearColor::Transparent)
			.Padding(FMargin(0))
			.RenderTransformPivot(FVector2D(0.5f, 0.5f))
			[
				BuildActiveModalOverlay()
			];
		ActiveModalWrapper->SetRenderOpacity(ModalEntranceAlpha);
		RootOverlay->AddSlot().ZOrder(20)[ActiveModalWrapper.ToSharedRef()];
	}

	// Secondary Confirmation Overlay (highest z-order)
	if (PendingConfirm != EFoolUIConfirmKind::None)
	{
		RootOverlay->AddSlot().ZOrder(40)[BuildConfirmDialogOverlay()];
	}
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildCardVisualTile(
	int32 CardId,
	FVector2D CardSize,
	bool bHighlightCyan,
	bool bHighlightGold,
	bool bDimmed,
	bool bShowAccessibilityTag,
	const FString& TopBadge,
	const FString& BottomBadge)
{
	FLinearColor BorderCol = FLinearColor(0.18f, 0.34f, 0.40f, 0.85f);
	float BorderThick = 1.5f;
	if (bHighlightGold)
	{
		BorderCol = kColGold;
		BorderThick = 3.0f;
	}
	else if (bHighlightCyan)
	{
		BorderCol = kColCyan;
		BorderThick = 2.5f;
	}

	FString SuitRankShort;
	FLinearColor SuitColor = kColTextMain;
	if (CardId >= 0 && GetAssetSub() && GetAssetSub()->GetCardCatalog())
	{
		FFoolCardVisualEntry Entry;
		if (GetAssetSub()->GetCardCatalog()->FindCardEntry(CardId, Entry))
		{
			SuitColor = UFoolCardsCardDataAsset::GetSuitAccentColor(Entry.Suit);
			SuitRankShort = FString::Printf(TEXT("%s%s"),
				*UFoolCardsCardDataAsset::GetSuitSymbolText(Entry.Suit).ToString(),
				*UFoolCardsCardDataAsset::GetRankShortText(Entry.Rank).ToString());
		}
	}

	TSharedRef<SOverlay> CardStack = SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SImage)
			.Image(GetCardBrush(CardId, CardSize))
		];

	if (bDimmed)
	{
		CardStack->AddSlot()
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(kColDimOverlay)
		];
	}

	if (!TopBadge.IsEmpty())
	{
		CardStack->AddSlot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0, 2, 2, 0))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(FLinearColor(0.018f, 0.068f, 0.110f, 0.92f), 4.0f, FLinearColor(0.84f, 0.70f, 0.40f, 0.45f), 0.8f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(5, 1))
			[
				SNew(STextBlock)
				.Text(FText::FromString(TopBadge))
				.Font(FontBold(9))
				.ColorAndOpacity(kColGold)
			]
		];
	}

	const FString FooterText = !BottomBadge.IsEmpty()
		? BottomBadge
		: (bShowAccessibilityTag ? SuitRankShort : FString());

	if (!FooterText.IsEmpty())
	{
		CardStack->AddSlot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(2))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(FLinearColor(0.018f, 0.068f, 0.110f, 0.92f), 4.0f, FLinearColor(0.24f, 0.48f, 0.56f, 0.45f), 0.8f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(6, 1))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FooterText))
				.Font(FontBold(10))
				.ColorAndOpacity(BottomBadge.IsEmpty() ? SuitColor : kColCyan)
			]
		];
	}

	return SNew(SBorder)
		.BorderImage(GetRoundedBrush(FLinearColor(0.012f, 0.042f, 0.068f, 0.96f), 6.0f, BorderCol, BorderThick))
		.BorderBackgroundColor(FLinearColor::White)
		.Padding(FMargin(BorderThick))
		[
			SNew(SBox)
			.WidthOverride(CardSize.X)
			.HeightOverride(CardSize.Y)
			[
				CardStack
			]
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildMainMenuScreen()
{
	const bool bUseLive3D = IsLive3DStageReady();
	const EFoolAIDifficulty MenuDiff = GetSettingsSub() ? GetSettingsSub()->GetSettings().AIDifficulty : EFoolAIDifficulty::Standard;
	auto SetMenuDifficulty = [this](EFoolAIDifficulty NewDiff)
	{
		if (UFoolCardsSettingsSubsystem* Sub = GetSettingsSub())
		{
			FFoolCardsUserSettingsData Next = Sub->GetSettings();
			Next.AIDifficulty = NewDiff;
			Sub->ApplyAndSaveSettings(Next, false);
		}
		if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
		{
			Audio->PlayCue(EFoolAudioCue::UIButtonClick);
		}
	};

	// Fallback 2D hero fan only if 3D Blender stage is unavailable (e.g. headless test)
	TSharedRef<SHorizontalBox> HeroRow = SNew(SHorizontalBox);
	if (!bUseLive3D)
	{
		const int32 HeroCardIds[5] = {-1, 11, 53, 23, 39};
		for (int32 i = 0; i < 5; ++i)
		{
			const bool bCenter = (i == 2);
			HeroRow->AddSlot()
			.AutoWidth()
			.VAlign(VAlign_Center)
			.Padding(FMargin(bCenter ? 6.f : 3.f, bCenter ? 0.f : 18.f))
			[
				BuildCardVisualTile(
					HeroCardIds[i],
					bCenter ? FVector2D(152.f, 220.f) : FVector2D(118.f, 170.f),
					false, bCenter, false, true, TEXT(""), TEXT(""))
			];
		}
	}

	// Strictly MVP Main Menu per S-04: NO "牌组与天赋" and NO "全套卡牌陈列室"
	TSharedRef<SOverlay> MenuOverlay = SNew(SOverlay);
	if (!bUseLive3D)
	{
		MenuOverlay->AddSlot()
		[
			SNew(SImage)
			.Image(GetArtBrush(TEXT("ui/prototype/art_v5/bg_menu.jpg"), FVector2D(1920, 1080)))
		];
		MenuOverlay->AddSlot()
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(FLinearColor(0.02f, 0.06f, 0.10f, 0.52f))
		];
	}
	else
	{
		// Subtle cool theater vignette letting the lit 3D Blender Tabletop + 5 Floating 3D Tarot Cards shine!
		MenuOverlay->AddSlot()
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(FLinearColor(0.015f, 0.045f, 0.075f, 0.24f))
		];
	}

	const UFoolCardsCareerSubsystem* CareerSub = GetCareerSub();
	const FFoolCardsCareerData CareerSnapshot = CareerSub ? CareerSub->GetCareerData() : FFoolCardsCareerData{};
	const int32 UnlockedHandsCount = CareerSub ? CareerSub->GetUnlockedHandRankCount() : 0;
	const int32 UnlockedAchCount = CareerSub ? CareerSub->GetUnlockedAchievementCount() : 0;
	const FString CareerSummaryLine = (CareerSnapshot.TotalMatches > 0)
		? FString::Printf(TEXT("生涯战绩：%d 胜 / %d 局（%.0f%%） · 牌型图鉴 %d/10 · 成就 %d/8"),
			CareerSnapshot.TotalWins, CareerSnapshot.TotalMatches,
			100.0f * static_cast<float>(CareerSnapshot.TotalWins) / static_cast<float>(CareerSnapshot.TotalMatches),
			UnlockedHandsCount, UnlockedAchCount)
		: TEXT("v1.1 收藏与生涯：55 张 3D 塔罗陈列室 · 10 牌型图鉴 · 20 局种子复盘库");

	MenuOverlay->AddSlot()
		.Padding(FMargin(56, 30))
		[
			SNew(SHorizontalBox)
			// Left Title + Primary Navigation (Art-Deco Elevated Rounded Glass Card + Live 3D Emblem Crest)
			+ SHorizontalBox::Slot()
			.FillWidth(0.42f)
			.VAlign(VAlign_Center)
			[
				SNew(SBorder)
				.BorderImage(bUseLive3D ? GetRoundedBrush(kColShadowAura, 18.0f) : WhiteBrush())
				.BorderBackgroundColor(bUseLive3D ? FLinearColor::White : FLinearColor::Transparent)
				.Padding(bUseLive3D ? FMargin(6.f, 6.f, 6.f, 10.f) : FMargin(0))
				[
					SNew(SBorder)
					.BorderImage(bUseLive3D ? GetRoundedBrush(FLinearColor(0.018f, 0.066f, 0.104f, 0.88f), 14.0f, kColGoldBorder, 1.5f) : WhiteBrush())
					.BorderBackgroundColor(bUseLive3D ? FLinearColor::White : FLinearColor::Transparent)
					.Padding(bUseLive3D ? FMargin(26, 20) : FMargin(0))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
						[
							SNew(SHorizontalBox)
							// Brand Application Emblem Crest with breathing rounded gold-cyan celestial halo
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 14, 0))
							[
								SAssignNew(MainMenuEmblemGlowBorder, SBorder)
								.BorderImage(GetWhiteRoundedBrush(12.0f))
								.BorderBackgroundColor(kColGoldBorderBright)
								.Padding(FMargin(2.0f))
								[
									SNew(SBorder)
									.BorderImage(GetRoundedBrush(FLinearColor(0.014f, 0.050f, 0.082f, 0.96f), 10.0f))
									.BorderBackgroundColor(FLinearColor::White)
									.Padding(FMargin(3.0f))
									[
										SNew(SBox).WidthOverride(64.f).HeightOverride(64.f)
										[
											SNew(SImage)
											.Image(GetArtBrush(TEXT("Art/UI/app_icon_emblem.png"), FVector2D(64.f, 64.f)))
										]
									]
								]
							]
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(STextBlock)
									.Text(FText::FromString(bUseLive3D
										? TEXT("命运剧场 · 2.5D 实景牌桌（v1.1 · G0 v1.0 经典规则）")
										: TEXT("命运剧场 · 策略卡牌（v1.1 · G0 v1.0 经典规则）")))
									.Font(FontBold(12))
									.ColorAndOpacity(kColCyan)
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 0))
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("FOOLCARDS")))
									.Font(FontBold(42))
									.ColorAndOpacity(kColGold)
								]
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 4))
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("愚者牌 · N EDITION（4 回合三场地策略对战）")))
							.Font(FontBold(17))
							.ColorAndOpacity(kColTextMain)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 4))
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("单一共享 54 张原创塔罗牌库 · 三场地多数胜 · 合法视野 AI · 全流程可复核计分")))
							.Font(FontRegular(12))
							.ColorAndOpacity(kColTextMuted)
							.AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeArtDecoDivider(5.0f)
						]
					// M5 3-Tier AI Difficulty Selector (persisted locally)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
					[
						SNew(SBox).WidthOverride(350)
						[
							SNew(SBorder)
							.BorderImage(GetRoundedBrush(kColGlassDark, 8.0f, kColBorderSubtle, 1.0f))
							.BorderBackgroundColor(FLinearColor::White)
							.Padding(FMargin(10, 7))
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("对手难度:")))
									.Font(FontBold(12))
									.ColorAndOpacity(kColTextMuted)
								]
								+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(2, 0))
								[
									MakeStyledButton(TEXT("休闲 AI"),
										MenuDiff == EFoolAIDifficulty::Casual ? kColPillLead : kColPillDark,
										MenuDiff == EFoolAIDifficulty::Casual ? kColGold : kColTextMain,
										12, FMargin(6, 5), true,
										FOnClicked::CreateLambda([SetMenuDifficulty]() { SetMenuDifficulty(EFoolAIDifficulty::Casual); return FReply::Handled(); }))
								]
								+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(2, 0))
								[
									MakeStyledButton(TEXT("标准 AI"),
										MenuDiff == EFoolAIDifficulty::Standard ? kColPillLead : kColPillDark,
										MenuDiff == EFoolAIDifficulty::Standard ? kColGold : kColTextMain,
										12, FMargin(6, 5), true,
										FOnClicked::CreateLambda([SetMenuDifficulty]() { SetMenuDifficulty(EFoolAIDifficulty::Standard); return FReply::Handled(); }))
								]
								+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(2, 0))
								[
									MakeStyledButton(TEXT("专家 AI"),
										MenuDiff == EFoolAIDifficulty::Master ? kColPillLead : kColPillDark,
										MenuDiff == EFoolAIDifficulty::Master ? kColGold : kColTextMain,
										12, FMargin(6, 5), true,
										FOnClicked::CreateLambda([SetMenuDifficulty]() { SetMenuDifficulty(EFoolAIDifficulty::Master); return FReply::Handled(); }))
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 9))
					[
						SNew(SBox).WidthOverride(350)
						[
							MakeStyledButton(
								TEXT("开始单人对局   [Enter]"),
								kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f),
								18, FMargin(18, 12), true,
								FOnClicked::CreateLambda([this]() { StartNewMatchFromUI(false, 0); return FReply::Handled(); }))
						]
					]
					// v1.1 Collection & Career Pack dual-entry bar (S-04 Card Showroom + Career Vault)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SNew(SBox).WidthOverride(350)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 5, 0))
							[
								MakeStyledButton(
									TEXT("✦ 卡牌陈列室 [C]"),
									FLinearColor(0.08f, 0.24f, 0.31f, 0.94f), kColGold,
									13, FMargin(10, 10), true,
									FOnClicked::CreateLambda([this]() { OpenCardShowroom(ShowroomSelectedCardId); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(5, 0, 0, 0))
							[
								MakeStyledButton(
									TEXT("★ 生涯与战绩 [V]"),
									FLinearColor(0.08f, 0.24f, 0.31f, 0.94f), kColCyan,
									13, FMargin(10, 10), true,
									FOnClicked::CreateLambda([this]() { OpenCareerVault(0); return FReply::Handled(); }))
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SNew(SBox).WidthOverride(350)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 5, 0))
							[
								MakeStyledButton(
									TEXT("牌型规则图鉴 [H]"),
									kColGlassDark, kColTextMain,
									13, FMargin(10, 9), true,
									FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::HandGuide); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(5, 0, 0, 0))
							[
								MakeStyledButton(
									TEXT("系统与画面设置"),
									kColGlassDark, kColTextMain,
									13, FMargin(10, 9), true,
									FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::PauseAndSettings); return FReply::Handled(); }))
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
					[
						SNew(SBox).WidthOverride(350)
						[
							MakeStyledButton(
								TEXT("退出游戏"),
								kColDanger, kColTextMain,
								13, FMargin(16, 9), true,
								FOnClicked::CreateLambda([this]()
								{
									UKismetSystemLibrary::QuitGame(GetWorld(), GetOwningPlayer(), EQuitPreference::Quit, false);
									return FReply::Handled();
								}))
						]
					]
					// Optional deterministic QA seed box (FR-013)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SNew(SBox).WidthOverride(350)
						[
							SNew(SBorder)
							.BorderImage(GetRoundedBrush(kColGlassDark, 8.0f, kColBorderSubtle, 1.0f))
							.BorderBackgroundColor(FLinearColor::White)
							.Padding(FMargin(10, 7))
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
								[
									SNew(STextBlock)
									.Text(FText::FromString(TEXT("测试种子（留空随机）:")))
									.Font(FontRegular(12))
									.ColorAndOpacity(kColTextMuted)
								]
								+ SHorizontalBox::Slot().FillWidth(1.0f)
								[
									SNew(SEditableTextBox)
									.Text(FText::FromString(CustomSeedText))
									.HintText(FText::FromString(TEXT("例如 20261229")))
									.Font(FontRegular(12))
									.BackgroundColor(FLinearColor(0.08f, 0.20f, 0.28f, 1.0f))
									.ForegroundColor(kColTextMain)
									.OnTextChanged_Lambda([this](const FText& NewText) { CustomSeedText = NewText.ToString(); })
								]
							]
						]
					]
					// Compact live Career Summary Ribbon
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).WidthOverride(350)
						[
							SNew(SBorder)
							.BorderImage(GetRoundedBrush(FLinearColor(0.025f, 0.095f, 0.140f, 0.85f), 8.0f, FLinearColor(0.84f, 0.70f, 0.40f, 0.32f), 1.0f))
							.BorderBackgroundColor(FLinearColor::White)
							.Padding(FMargin(10, 6))
							[
								SNew(STextBlock)
								.Text(FText::FromString(CareerSummaryLine))
								.Font(FontRegular(11))
								.ColorAndOpacity(kColGold)
								.AutoWrapText(true)
							]
						]
					]
				]
				]
			]
			// Right 3D Card Showcase Area + Bottom Suit Legend
			+ SHorizontalBox::Slot()
			.FillWidth(0.58f)
			.VAlign(bUseLive3D ? VAlign_Bottom : VAlign_Center)
			.HAlign(HAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, 22))
				[
					bUseLive3D ? SNullWidget::NullWidget : HeroRow
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, bUseLive3D ? 18.f : 0.f))
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(kColGlassDark, 10.0f, kColGoldBorder, 1.2f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(22, 10))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(12, 0))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("◆ 宝剑 Swords · 13张"))).Font(FontBold(13))
							.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Swords))
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(12, 0))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("♥ 奖杯 Cups · 13张"))).Font(FontBold(13))
							.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Cups))
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(12, 0))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("♣ 权杖 Wands · 13张"))).Font(FontBold(13))
							.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Wands))
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(12, 0))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("★ 星星 Stars · 13张"))).Font(FontBold(13))
							.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Stars))
						]
					]
				]
			]
		];

	return MenuOverlay;
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildScorePill(
	const FFoolScoreBreakdownUE& Score,
	int32 DisplayedScoreValue,
	bool bIsLeading,
	bool bIsPlayerSide,
	bool bShowPendingTag,
	const FString& SidePrefix,
	TSharedPtr<STextBlock>* OutScoreTextPtr,
	TSharedPtr<STextBlock>* OutDeltaTextPtr)
{
	const FString HandName = UFoolCardsCardDataAsset::GetHandRankDisplayName(Score.BestHandRank).ToString();
	const FString LeadTag = bIsLeading
		? (bIsPlayerSide ? TEXT("★ 领先") : TEXT("▲ 领先"))
		: (Score.bActivated ? TEXT("进行中") : TEXT("未投牌"));
	const FString PendingSuffix = bShowPendingTag ? TEXT(" (含待提交)") : TEXT("");

	// Clear tri-state Fate Theater visual distinction: Player Lead (Celestial Teal+Gold), AI Lead (Velvet Crimson+Coral), Idle (Obsidian Slate)
	const FLinearColor PillFill = bIsLeading
		? (bIsPlayerSide ? kColPillLead : kColPillAILead)
		: kColPillDark;
	const FLinearColor PillRim = bIsLeading
		? (bIsPlayerSide ? kColGoldBorderBright : FLinearColor(0.95f, 0.48f, 0.42f, 0.85f))
		: FLinearColor(0.22f, 0.42f, 0.48f, 0.42f);
	const FLinearColor BadgeFill = bIsLeading
		? (bIsPlayerSide ? FLinearColor(0.14f, 0.48f, 0.56f, 1.0f) : FLinearColor(0.48f, 0.16f, 0.20f, 1.0f))
		: FLinearColor(0.05f, 0.12f, 0.18f, 1.0f);
	const FLinearColor HeaderCol = bIsLeading
		? (bIsPlayerSide ? kColGold : kColWarning)
		: kColTextMuted;

	TSharedPtr<STextBlock> ScoreTextWidget;
	SAssignNew(ScoreTextWidget, STextBlock)
		.Text(FText::FromString(FString::Printf(TEXT("%d"), DisplayedScoreValue)))
		.Font(FontBold(22))
		.ColorAndOpacity(bIsLeading ? FLinearColor::White : kColTextMuted)
		.RenderTransformPivot(FVector2D(0.5f, 0.5f));

	TSharedPtr<STextBlock> DeltaTextWidget;
	SAssignNew(DeltaTextWidget, STextBlock)
		.Text(FText::GetEmpty())
		.Font(FontBold(13))
		.ColorAndOpacity(kColGold)
		.RenderOpacity(0.0f);

	if (OutScoreTextPtr)
	{
		*OutScoreTextPtr = ScoreTextWidget;
	}
	if (OutDeltaTextPtr)
	{
		*OutDeltaTextPtr = DeltaTextWidget;
	}

	return SNew(SBorder)
		.BorderImage(GetRoundedBrush(PillFill, 8.0f, PillRim, bIsLeading ? 1.5f : 1.0f))
		.BorderBackgroundColor(FLinearColor::White)
		.Padding(FMargin(10, 6))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(BadgeFill, 6.0f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(11, 3))
				[
					ScoreTextWidget.ToSharedRef()
				]
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("%s · %s%s"), *SidePrefix, *LeadTag, *PendingSuffix)))
					.Font(FontBold(11))
					.ColorAndOpacity(HeaderCol)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("%s %d  +  点数 %d  +  特殊 %d"),
						*HandName, Score.HandBonus, Score.BaseCardPoints, Score.EffectBonus)))
					.Font(FontRegular(12))
					.ColorAndOpacity(kColTextMain)
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(6, 0, 2, 0))
			[
				DeltaTextWidget.ToSharedRef()
			]
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildArenaColumn(
	const FFoolPlayerVisibleViewUE& View,
	int32 ArenaIndex,
	const FFoolCardsUserSettingsData& Settings)
{
	const FFoolArenaViewUE& Arena = View.Arenas[ArenaIndex];
	const bool bHasSelected = (SelectedHandCardId >= 0);

	// Pure read-only speculative placement preview from UFoolCardsMatchSubsystem (FR-032 / AT-13)
	FFoolPlacementPreviewUE Preview;
	if (bHasSelected && GetMatchSub())
	{
		Preview = GetMatchSub()->SimulatePlacementPreview(SelectedHandCardId, ArenaIndex);
	}

	// Build AI committed cards row
	TSharedRef<SHorizontalBox> AICardsRow = SNew(SHorizontalBox);
	for (const FFoolCardInstanceUE& C : Arena.AICommitted)
	{
		const bool bContrib = Arena.AIScore.ContributingCardIds.Contains(C.CardId);
		AICardsRow->AddSlot().AutoWidth().Padding(FMargin(3, 0))
		[
			BuildCardVisualTile(C.CardId, FVector2D(66.f, 96.f), bContrib, false, false, Settings.bShowSuitTextAndShapeHints, TEXT(""), TEXT(""))
		];
	}
	if (Arena.AICommitted.Num() == 0)
	{
		AICardsRow->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("对手尚未明牌投入（0/4）")))
			.Font(FontRegular(12))
			.ColorAndOpacity(kColTextMuted)
		];
	}

	// Build Public cards row
	TSharedRef<SHorizontalBox> PubCardsRow = SNew(SHorizontalBox);
	for (const FFoolCardInstanceUE& C : Arena.PublicCards)
	{
		const bool bPlayerContrib = Arena.PlayerScore.ContributingCardIds.Contains(C.CardId);
		PubCardsRow->AddSlot().AutoWidth().Padding(FMargin(6, 0))
		[
			BuildCardVisualTile(C.CardId, FVector2D(78.f, 112.f), bPlayerContrib, false, false, Settings.bShowSuitTextAndShapeHints, TEXT("公牌"), TEXT(""))
		];
	}

	// Build Player committed + this-turn staged cards row (staged cards clickable to undo!)
	TSharedRef<SHorizontalBox> PlayerCardsRow = SNew(SHorizontalBox);
	int32 StagedInThisArena = 0;
	for (const FFoolCardInstanceUE& C : Arena.PlayerCommitted)
	{
		const bool bContrib = Arena.PlayerScore.ContributingCardIds.Contains(C.CardId);
		PlayerCardsRow->AddSlot().AutoWidth().Padding(FMargin(3, 0))
		[
			BuildCardVisualTile(C.CardId, FVector2D(72.f, 104.f), bContrib, false, false, Settings.bShowSuitTextAndShapeHints, TEXT("已锁"), TEXT(""))
		];
	}
	for (const FFoolStagedPlacementUE& Staged : View.PlayerStagedPlays)
	{
		if (Staged.ArenaIndex != ArenaIndex) continue;
		StagedInThisArena++;
		const int32 StagedId = Staged.CardId;
		PlayerCardsRow->AddSlot().AutoWidth().Padding(FMargin(3, 0))
		[
			SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(FMargin(0))
			.OnClicked_Lambda([this, StagedId]() { HandleUndoSpecificCard(StagedId); return FReply::Handled(); })
			[
				BuildCardVisualTile(StagedId, FVector2D(72.f, 104.f), false, true, false,
					Settings.bShowSuitTextAndShapeHints, TEXT("待提交"), TEXT("点击撤回"))
			]
		];
	}

	const bool bPlayerArenaFull = (Arena.PlayerCommitted.Num() + StagedInThisArena) >= 4;

	// Drop slot / Preview feedback when a card is selected (avoid cramming a 5th disabled box when arena is already 4/4 full)
	if (bHasSelected && (Preview.bLegal || !bPlayerArenaFull))
	{
		const FString DropLabel = Preview.bLegal
			? FString::Printf(TEXT("[%s] 投入此区\n预计 %+d 分 → %d"),
				GetArenaHotkey(ArenaIndex), Preview.ScoreDelta, Preview.AfterScore.TotalScore)
			: FString::Printf(TEXT("不可投入\n%s"), *TranslateActionError(Preview.Error));

		PlayerCardsRow->AddSlot().AutoWidth().Padding(FMargin(4, 0))
		[
			SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.IsEnabled(Preview.bLegal)
			.ContentPadding(FMargin(0))
			.OnClicked_Lambda([this, ArenaIndex]() { HandlePlaceSelectedCardInArena(ArenaIndex); return FReply::Handled(); })
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(
					Preview.bLegal ? kColArenaTarget : FLinearColor(0.28f, 0.10f, 0.12f, 0.88f),
					8.0f,
					Preview.bLegal ? kColGoldBorderBright : FLinearColor(0.85f, 0.35f, 0.35f, 0.70f),
					1.5f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(8, 10))
				[
					SNew(SBox).WidthOverride(92.f).HeightOverride(84.f).VAlign(VAlign_Center).HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(DropLabel))
						.Font(FontBold(11))
						.ColorAndOpacity(Preview.bLegal ? kColGold : kColWarning)
						.Justification(ETextJustify::Center)
						.AutoWrapText(true)
					]
				]
			]
		];
	}
	else if (Arena.PlayerCommitted.Num() == 0 && StagedInThisArena == 0)
	{
		PlayerCardsRow->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(FString::Printf(TEXT("选牌后点击此区或按 [%s] 投牌（0/4）"), GetArenaHotkey(ArenaIndex))))
			.Font(FontRegular(12))
			.ColorAndOpacity(kColTextMuted)
		];
	}

	// Effect banner text with clear active/pending status ornament
	const FString EffectHeadline = Arena.bEffectRevealed
		? FString::Printf(TEXT("✦ %s：%s"),
			*UFoolCardsCardDataAsset::GetEffectDisplayName(Arena.RevealedEffectId).ToString(),
			*UFoolCardsCardDataAsset::GetEffectDescription(Arena.RevealedEffectId).ToString())
		: FString::Printf(TEXT("○ 效果未揭晓（将于第 %d 回合开始揭晓，当前可投牌）"), ArenaIndex + 1);

	// Always query the single authoritative C++ scorer for live staged score breakdown (zero UI math duplication)
	const FFoolScoreBreakdownUE DisplayedPlayerScore = (StagedInThisArena > 0 && GetMatchSub())
		? GetMatchSub()->GetPlayerArenaScoreWithStaged(ArenaIndex)
		: Arena.PlayerScore;

	const bool bTargetHighlight = bHasSelected && Preview.bLegal;
	ArenaTargetLegalFlags[ArenaIndex] = bTargetHighlight;

	// High-contrast Midnight Velvet Column with breathing SDF outer glow border (eliminates washed-out full-column cyan veil!)
	return SAssignNew(ArenaPulseBorders[ArenaIndex], SBorder)
		.BorderImage(GetWhiteRoundedBrush(12.0f))
		.BorderBackgroundColor(bTargetHighlight ? kColGoldBorderBright : FLinearColor(0.24f, 0.46f, 0.52f, 0.36f))
		.Padding(FMargin(bTargetHighlight ? 2.0f : 1.0f))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(kColGlassPanel, 10.5f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(9, 7))
			[
				SNew(SVerticalBox)
				// Arena Title + Slot Count
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(2, 0, 2, 4))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(GetArenaName(ArenaIndex)))
						.Font(FontBold(13))
						.ColorAndOpacity(kColGold)
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("我方 %d/4%s · 对手 %d/4"),
							Arena.PlayerCommitted.Num() + StagedInThisArena,
							bPlayerArenaFull ? TEXT(" (已满)") : TEXT(""),
							Arena.AICommitted.Num())))
						.Font(FontRegular(11))
						.ColorAndOpacity(bPlayerArenaFull ? kColWarning : kColTextMuted)
					]
				]
				// AI Cards
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 2, 0, 4))
				[
					SNew(SBox).MinDesiredHeight(98.f).VAlign(VAlign_Center)[AICardsRow]
				]
				// AI Score Pill
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 6))
				[
					BuildScorePill(Arena.AIScore, FMath::RoundToInt32(DisplayedAIScoreFloat[ArenaIndex]), Arena.Leader == EFoolArenaWinner::AI, false, false, TEXT("对手"), &AIScoreTextBlocks[ArenaIndex], &AIDeltaTextBlocks[ArenaIndex])
				]
				// Clickable Center Public Arena Cartouche (clicking directly places selected card!)
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 6))
				[
					SNew(SButton)
					.ButtonStyle(FCoreStyle::Get(), "NoBorder")
					.ContentPadding(FMargin(0))
					.OnClicked_Lambda([this, ArenaIndex]()
					{
						if (SelectedHandCardId >= 0)
						{
							HandlePlaceSelectedCardInArena(ArenaIndex);
						}
						return FReply::Handled();
					})
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(
							bTargetHighlight ? FLinearColor(0.055f, 0.215f, 0.275f, 0.92f) : kColArenaPlate,
							9.0f,
							bTargetHighlight ? kColGoldBorderBright : (Arena.bEffectRevealed ? kColGoldBorder : kColBorderSubtle),
							bTargetHighlight ? 1.5f : 1.0f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(10, 8))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, 6))
							[
								SNew(STextBlock)
								.Text(FText::FromString(EffectHeadline))
								.Font(FontBold(12))
								.ColorAndOpacity(Arena.bEffectRevealed ? kColGold : kColTextMuted)
								.Justification(ETextJustify::Center)
								.AutoWrapText(true)
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								PubCardsRow
							]
						]
					]
				]
				// Player Score Pill
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 6))
				[
					BuildScorePill(DisplayedPlayerScore, FMath::RoundToInt32(DisplayedPlayerScoreFloat[ArenaIndex]), Arena.Leader == EFoolArenaWinner::Player, true, StagedInThisArena > 0, TEXT("我方"), &PlayerScoreTextBlocks[ArenaIndex], &PlayerDeltaTextBlocks[ArenaIndex])
				]
				// Player Committed & Staged Cards
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 2, 0, 0))
				[
					SNew(SBox).MinDesiredHeight(106.f).VAlign(VAlign_Center)[PlayerCardsRow]
				]
			]
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildBattleScreen()
{
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub)
	{
		return BuildMainMenuScreen();
	}

	const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
	const FFoolDeckTrackerViewUE Tracker = MatchSub->GetDeckTrackerView();
	const FFoolCardsUserSettingsData Settings = GetSettingsSub() ? GetSettingsSub()->GetSettings() : FFoolCardsUserSettingsData{};

	int32 PlayerLeadCount = 0;
	int32 AILeadCount = 0;
	for (const FFoolArenaViewUE& A : View.Arenas)
	{
		if (A.Leader == EFoolArenaWinner::Player) PlayerLeadCount++;
		else if (A.Leader == EFoolArenaWinner::AI) AILeadCount++;
	}

	// Build Player Hand Row with natural Arched Tarot Fan angles + hover spring un-tilt & lift!
	TSharedRef<SHorizontalBox> HandRow = SNew(SHorizontalBox);
	const int32 HandNum = View.PlayerHand.Num();
	const float HandMid = static_cast<float>(HandNum - 1) * 0.5f;
	for (int32 i = 0; i < HandNum; ++i)
	{
		const int32 CardId = View.PlayerHand[i].CardId;
		const bool bSelected = (CardId == SelectedHandCardId);
		const FString HotkeyTag = FString::Printf(TEXT("[%d]"), i + 1);
		const float Offset = static_cast<float>(i) - HandMid;
		const float BaseAngleDeg = (HandNum >= 3) ? FMath::Clamp(Offset * 2.6f, -7.8f, 7.8f) : 0.0f;
		const float BaseArcY = (HandNum >= 3) ? FMath::Min(14.0f, Offset * Offset * 1.65f) : 0.0f;

		TSharedPtr<SButton> CardBtn;
		TSharedPtr<SBorder> CardWrap;
		SAssignNew(CardWrap, SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(FLinearColor::Transparent)
			.Padding(FMargin(0))
			.RenderTransformPivot(FVector2D(0.5f, 1.0f))
			[
				SAssignNew(CardBtn, SButton)
				.ButtonStyle(FCoreStyle::Get(), "NoBorder")
				.ContentPadding(FMargin(0))
				.OnClicked_Lambda([this, CardId]() { HandleSelectHandCard(CardId); return FReply::Handled(); })
				[
					BuildCardVisualTile(
						CardId,
						bSelected ? FVector2D(102.f, 148.f) : FVector2D(92.f, 134.f),
						false, bSelected, false, Settings.bShowSuitTextAndShapeHints,
						HotkeyTag, bSelected ? TEXT("已选中") : TEXT(""))
				]
			];

		// Apply initial resting fan curve immediately so frame 0 renders arched even before first tick!
		if (!Settings.bReducedMotion && !bSelected && (FMath::Abs(BaseAngleDeg) > 0.05f || BaseArcY > 0.05f))
		{
			CardWrap->SetRenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(BaseAngleDeg)), FVector2D(0.0f, BaseArcY)));
		}

		HandCardButtons.Add(CardBtn);
		HandCardWrappers.Add(CardWrap);
		HandCardHoverAnim.Add(0.0f);
		HandCardBaseAngleDeg.Add(BaseAngleDeg);
		HandCardBaseArcY.Add(BaseArcY);
		HandCardSelectedFlags.Add(bSelected);

		HandRow->AddSlot()
		.AutoWidth()
		.VAlign(VAlign_Bottom)
		.Padding(FMargin(5.f, bSelected ? 0.f : 14.f, 5.f, bSelected ? 14.f : 2.f))
		[
			CardWrap.ToSharedRef()
		];
	}
	if (View.PlayerHand.Num() == 0)
	{
		HandRow->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("当前手牌已全部打出，请点击「结束回合」")))
			.Font(FontBold(14))
			.ColorAndOpacity(kColGold)
		];
	}

	const bool bCanSwap = (View.PlayerSwapsRemaining > 0 && View.DeckRemainingCount > 0 && SelectedHandCardId >= 0);
	const bool bCanUndo = (View.PlayerStagedPlays.Num() > 0);
	const FString SwapSubLabel = (View.DeckRemainingCount <= 0)
		? TEXT("换牌 [R]\n牌库已空")
		: FString::Printf(TEXT("换牌 [R]\n剩余 %d / 7"), View.PlayerSwapsRemaining);
	const FString UndoSubLabel = FString::Printf(TEXT("撤回 [Z]\n待提交 %d"), View.PlayerStagedPlays.Num());
	const FString PlayLimitText = View.bHasExtraPlayBonusActive
		? FString::Printf(TEXT("剩余出牌 %d / %d (含额外 +1)"), View.PlayerRemainingPlays, View.PlayerCurrentTurnPlayLimit)
		: FString::Printf(TEXT("剩余出牌 %d / %d"), View.PlayerRemainingPlays, View.PlayerCurrentTurnPlayLimit);

	// Optional 60s Timer Banner (G0-10 / AT-09)
	TSharedRef<SWidget> TimerWidget = SNullWidget::NullWidget;
	if (View.bTurnTimerEnabled)
	{
		const int32 Secs = FMath::CeilToInt(View.TurnTimeRemainingSeconds);
		LastDisplayedTimerSecond = Secs;
		const FString TimerLabel = View.bLowTimeWarning
			? FString::Printf(TEXT("[最后警报] 剩余 %d 秒（即将自动提交）"), Secs)
			: FString::Printf(TEXT("[计时] %d 秒"), Secs);

		TimerWidget = SAssignNew(TimerBannerBorder, SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(View.bLowTimeWarning ? FLinearColor(0.45f, 0.14f, 0.14f, 0.92f) : kColGlassDark)
			.Padding(FMargin(12, 4))
			[
				SAssignNew(TimerBannerText, STextBlock)
				.Text(FText::FromString(TimerLabel))
				.Font(FontBold(14))
				.ColorAndOpacity(View.bLowTimeWarning ? kColWarning : kColGold)
			];
	}

	const bool bUseLive3D = IsLive3DStageReady();
	const EFoolAIDifficulty MenuDiff = GetSettingsSub() ? GetSettingsSub()->GetSettings().AIDifficulty : EFoolAIDifficulty::Standard;
	auto SetMenuDifficulty = [this](EFoolAIDifficulty NewDiff)
	{
		if (UFoolCardsSettingsSubsystem* Sub = GetSettingsSub())
		{
			FFoolCardsUserSettingsData Next = Sub->GetSettings();
			Next.AIDifficulty = NewDiff;
			Sub->ApplyAndSaveSettings(Next, false);
		}
		if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
		{
			Audio->PlayCue(EFoolAudioCue::UIButtonClick);
		}
	};
	TSharedRef<SOverlay> BattleOverlay = SNew(SOverlay);
	if (!bUseLive3D)
	{
		// Fallback 2.5D Hand-Painted Tabletop when 3D meshes are not loaded
		BattleOverlay->AddSlot()
		[
			SNew(SImage)
			.Image(GetArtBrush(TEXT("ui/prototype/art_v5/bg_table.jpg"), FVector2D(1920, 1080)))
		];
		BattleOverlay->AddSlot()
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(FLinearColor(0.015f, 0.055f, 0.085f, 0.42f))
		];
	}
	else
	{
		// Subtle dark-teal atmospheric scrim so the live 3D Blender Tabletop, brass dividers,
		// deck shoe, discard tray & glowing arena plaques stay clearly visible under the crisp HUD
		BattleOverlay->AddSlot()
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(FLinearColor(0.010f, 0.038f, 0.062f, 0.28f))
		];
	}

	BattleOverlay->AddSlot()
		.Padding(FMargin(14, 10))
		[
			SNew(SVerticalBox)
			// ==================== TOP RIBBON ====================
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(kColGlassDark, 10.0f, kColGoldBorder, 1.2f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(14, 7))
				[
					SNew(SHorizontalBox)
					// Top-Left Actions
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
					[
						MakeStyledButton(TEXT("← 返回 [Esc]"), kColPillDark, kColTextMain, 12, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { HandleRequestConfirm(EFoolUIConfirmKind::ReturnToMainMenu); return FReply::Handled(); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
					[
						MakeStyledButton(TEXT("牌型说明 [H]"), kColPillDark, kColCyan, 12, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::HandGuide); return FReply::Handled(); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
					[
						MakeStyledButton(TEXT("关卡环境"), kColPillDark, kColGold, 12, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::StageEnvironment); return FReply::Handled(); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						MakeStyledButton(TEXT("战局记录"), kColPillDark, kColTextMain, 12, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::BattleLog); return FReply::Handled(); }))
					]
					// Top-Center Round + Arena Lead + Optional Timer
					+ SHorizontalBox::Slot().FillWidth(1.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10, 0))
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("回合 : %d / %d"), View.TurnNumber, View.TotalTurns)))
							.Font(FontBold(20))
							.ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10, 0))
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("场地领先  %d : %d"), PlayerLeadCount, AILeadCount)))
							.Font(FontBold(16))
							.ColorAndOpacity(kColCyan)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10, 0))
						[
							TimerWidget
						]
					]
					// Top-Right Pause + Opponent Avatar (NO Lv.5 per S-04!)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
					[
						MakeStyledButton(TEXT("暂停 / 设置"), kColPillDark, kColTextMain, 12, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::PauseAndSettings); return FReply::Handled(); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(UFoolCardsCardDataAsset::GetAIOpponentTitle(View.AIDifficulty))
								.Font(FontBold(13))
								.ColorAndOpacity(kColTextMain)
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("对手手牌: %d 张（暗置）"), View.OpponentHandCount)))
								.Font(FontRegular(11))
								.ColorAndOpacity(kColTextMuted)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SBox).WidthOverride(42).HeightOverride(42)
							[
								SNew(SImage).Image(GetArtBrush(TEXT("ui/prototype/art_v5/avatar_opponent_cel.jpg"), FVector2D(42, 42)))
							]
						]
					]
				]
			]
			// ==================== DEDICATED NON-OVERLAPPING STATUS / TOAST LANE ====================
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
			[
				SNew(SBox).HeightOverride(28.f)
				[
					SAssignNew(ToastStripBorder, SBorder)
					.BorderImage(GetRoundedBrush(
						(!ToastText.IsEmpty() && ToastSecondsRemaining > 0.0f)
							? FLinearColor(0.030f, 0.125f, 0.185f, 0.94f)
							: FLinearColor(0.016f, 0.064f, 0.098f, 0.68f),
						8.0f,
						(!ToastText.IsEmpty() && ToastSecondsRemaining > 0.0f) ? kColGoldBorder : FLinearColor(0.20f, 0.42f, 0.48f, 0.30f),
						1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(14, 4))
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString((!ToastText.IsEmpty() && ToastSecondsRemaining > 0.0f)
							? ToastText
							: TEXT("快捷键提示：数字 [1–7] 选牌  ·  [Q / W / E] 投入左/中/右场  ·  [Z] 撤回  ·  [R] 换牌  ·  [D] 牌组  ·  [Space] 结束回合")))
						.Font((!ToastText.IsEmpty() && ToastSecondsRemaining > 0.0f) ? FontBold(13) : FontRegular(12))
						.ColorAndOpacity((!ToastText.IsEmpty() && ToastSecondsRemaining > 0.0f) ? ToastColor : kColTextMuted)
					]
				]
			]
			// ==================== MIDDLE 3-LANE BATTLE TABLE ====================
			+ SVerticalBox::Slot().FillHeight(1.0f).Padding(FMargin(0, 2, 0, 8))
			[
				SNew(SHorizontalBox)
				// Left Suit Legend Rail (Dual Shape + Text Accessibility)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(kColGlassDark, 10.0f, kColBorderSubtle, 1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(10, 14))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 6))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("◆ 宝剑"))).Font(FontBold(12))
							.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Swords))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 6))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("♥ 奖杯"))).Font(FontBold(12))
							.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Cups))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 6))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("♣ 权杖"))).Font(FontBold(12))
							.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Wands))
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 6))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("★ 星星"))).Font(FontBold(12))
							.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Stars))
						]
					]
				]
				// 3 Lanes (tracked for live 3D TabletopStage spotlight hover sync!)
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(4, 0))
				[
					(ArenaColumnWidgets[0] = BuildArenaColumn(View, 0, Settings)).ToSharedRef()
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(4, 0))
				[
					(ArenaColumnWidgets[1] = BuildArenaColumn(View, 1, Settings)).ToSharedRef()
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(4, 0))
				[
					(ArenaColumnWidgets[2] = BuildArenaColumn(View, 2, Settings)).ToSharedRef()
				]
				// Mid-Right Prominent End Turn Dock (pulses warm champagne-gold when player has used all plays!)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8, 0, 0, 0))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SAssignNew(EndTurnPulseBorder, SBorder)
						.BorderImage(GetWhiteRoundedBrush(9.5f))
						.BorderBackgroundColor(bShouldPulseEndTurn ? kColGoldBorderBright : FLinearColor::Transparent)
						.Padding(FMargin(2.5f))
						[
							MakeStyledButton(
								TEXT("结束回合\n[Space]"),
								bShouldPulseEndTurn ? kColGoldBtn : FLinearColor(0.14f, 0.50f, 0.58f, 0.96f),
								bShouldPulseEndTurn ? FLinearColor(0.08f, 0.05f, 0.02f, 1.0f) : FLinearColor::White,
								16, FMargin(20, 14), View.Phase == EFoolMatchPhase::PlayerAction && !View.bPaused,
								FOnClicked::CreateLambda([this]() { HandleEndTurnPressed(false); return FReply::Handled(); }))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(kColGlassDark, 8.0f, kColBorderSubtle, 1.0f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(10, 6))
						[
							SNew(STextBlock)
							.Text(FText::FromString(PlayLimitText))
							.Font(FontBold(12))
							.ColorAndOpacity(View.bHasExtraPlayBonusActive ? kColGold : kColCyan)
							.Justification(ETextJustify::Center)
						]
					]
				]
			]
			// ==================== BOTTOM PLAYER HAND & ACTION DOCK ====================
			// Strictly obeys S-01 (NO "愚者巧手") and S-04 (NO "Lv.5")
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(kColGlassDark, 12.0f, kColGoldBorder, 1.2f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(12, 8))
				[
					SNew(SHorizontalBox)
					// Bottom-Left Player Avatar + Privacy-Safe Deck Tracker Button
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 14, 0))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								SNew(SBox).WidthOverride(56).HeightOverride(56)
								[
									SNew(SImage).Image(GetArtBrush(TEXT("ui/prototype/art_v5/avatar_player_cel.jpg"), FVector2D(56, 56)))
								]
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 4, 0, 0))
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("愚者旅人")))
								.Font(FontBold(13))
								.ColorAndOpacity(kColTextMain)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							MakeStyledButton(
								FString::Printf(TEXT("查看牌组 [D]\n未知池 %d/54\n牌库剩 %d"), Tracker.UnknownPoolCount, View.DeckRemainingCount),
								kColPillDark, kColGold, 12, FMargin(12, 10), true,
								FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::DeckTracker); return FReply::Handled(); }))
						]
					]
					// Bottom-Center Player Hand
					+ SHorizontalBox::Slot().FillWidth(1.0f).HAlign(HAlign_Center).VAlign(VAlign_Bottom)
					[
						HandRow
					]
					// Bottom-Right Swap + Undo Actions (NO Fool Skill per S-01!)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(14, 0, 0, 0))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
						[
							MakeStyledButton(
								SwapSubLabel,
								FLinearColor(0.14f, 0.30f, 0.42f, 0.96f), kColCyan, 13, FMargin(16, 12), bCanSwap,
								FOnClicked::CreateLambda([this]() { HandleSwapSelectedCard(); return FReply::Handled(); }))
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeStyledButton(
								UndoSubLabel,
								FLinearColor(0.32f, 0.25f, 0.14f, 0.96f), kColGold, 13, FMargin(16, 12), bCanUndo,
								FOnClicked::CreateLambda([this]() { HandleUndoLastCard(); return FReply::Handled(); }))
						]
					]
				]
			]
		];

	// Non-blocking Turn-Start Ceremonial Ribbon Overlay (explicit ZOrder=50 guarantees clean render ABOVE all 3 arenas!)
	BattleOverlay->AddSlot()
		.ZOrder(50)
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 108.f, 0.f, 0.f))
		[
			SAssignNew(TurnBannerBorder, SBorder)
			.Visibility((TurnBannerTimer > 0.0f && !Settings.bReducedMotion) ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
			.BorderImage(GetRoundedBrush(FLinearColor(0.018f, 0.072f, 0.112f, 0.96f), 14.0f, kColGoldBorderBright, 1.6f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(28.f, 9.f))
			[
				SAssignNew(TurnBannerText, STextBlock)
				.Text(FText::FromString(TurnBannerHeadline))
				.Font(FontBold(14))
				.ColorAndOpacity(kColGold)
				.Justification(ETextJustify::Center)
			]
		];

	return BattleOverlay;
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildMatchResultScreen()
{
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub) return BuildMainMenuScreen();

	const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
	const FFoolMatchResultUE& Res = View.FinalResult;

	FString Headline = TEXT("对局平局");
	FLinearColor HeadCol = kColCyan;
	if (Res.Outcome == EFoolMatchOutcome::PlayerWin)
	{
		Headline = TEXT("对局胜利 · VICTORY");
		HeadCol = kColGold;
	}
	else if (Res.Outcome == EFoolMatchOutcome::AIWin)
	{
		Headline = TEXT("对局惜败 · DEFEAT");
		HeadCol = kColWarning;
	}

	FString TiebreakNote;
	if (Res.PlayerArenaWins != Res.AIArenaWins)
	{
		TiebreakNote = FString::Printf(TEXT("按场地多数制判定（赢场 %d : %d，平场 %d）"), Res.PlayerArenaWins, Res.AIArenaWins, Res.TiedArenas);
	}
	else if (Res.PlayerTotalScore != Res.AITotalScore)
	{
		TiebreakNote = FString::Printf(TEXT("场地胜数相等（%d : %d），按全场三地总分决胜（%d : %d）"),
			Res.PlayerArenaWins, Res.AIArenaWins, Res.PlayerTotalScore, Res.AITotalScore);
	}
	else
	{
		TiebreakNote = FString::Printf(TEXT("场地胜数（%d : %d）与全场总分（%d : %d）均相等，判为平局"),
			Res.PlayerArenaWins, Res.AIArenaWins, Res.PlayerTotalScore, Res.AITotalScore);
	}

	TSharedRef<SHorizontalBox> ArenaCardsBox = SNew(SHorizontalBox);
	for (int32 i = 0; i < View.Arenas.Num(); ++i)
	{
		const FFoolArenaViewUE& A = View.Arenas[i];
		const FString WinnerTag = (A.Leader == EFoolArenaWinner::Player)
			? TEXT("我方胜出")
			: (A.Leader == EFoolArenaWinner::AI ? TEXT("对手胜出") : TEXT("本场平局"));
		const FLinearColor WinnerCol = (A.Leader == EFoolArenaWinner::Player) ? kColCyan : (A.Leader == EFoolArenaWinner::AI ? kColWarning : kColGold);

		TSharedRef<SHorizontalBox> CardStrip = SNew(SHorizontalBox);
		for (const FFoolCardInstanceUE& C : A.PublicCards)
		{
			CardStrip->AddSlot().AutoWidth().Padding(FMargin(2))
			[
				BuildCardVisualTile(C.CardId, FVector2D(52, 76), false, false, false, true, TEXT("公"), TEXT(""))
			];
		}
		for (const FFoolCardInstanceUE& C : A.PlayerCommitted)
		{
			CardStrip->AddSlot().AutoWidth().Padding(FMargin(2))
			[
				BuildCardVisualTile(C.CardId, FVector2D(52, 76), A.PlayerScore.ContributingCardIds.Contains(C.CardId), false, false, true, TEXT("我"), TEXT(""))
			];
		}

		TSharedRef<SHorizontalBox> OpponentCardStrip = SNew(SHorizontalBox);
		for (const FFoolCardInstanceUE& C : A.AICommitted)
		{
			OpponentCardStrip->AddSlot().AutoWidth().Padding(FMargin(2))
			[
				BuildCardVisualTile(C.CardId, FVector2D(52, 76), A.AIScore.ContributingCardIds.Contains(C.CardId), false, false, true, TEXT("敌"), TEXT(""))
			];
		}
		if (A.AICommitted.Num() == 0)
		{
			OpponentCardStrip->AddSlot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("对手本场未投牌")))
				.Font(FontRegular(11))
				.ColorAndOpacity(kColTextMuted)
			];
		}

		// Format wildcard assignments if any (both Player & AI)
		FString PlayerWildcardNote;
		for (const FFoolWildcardAssignmentUE& W : A.PlayerScore.WildcardAssignments)
		{
			const FString JokerName = (W.OriginalCardId == 53) ? TEXT("大王") : TEXT("小王");
			PlayerWildcardNote += FString::Printf(TEXT(" [%s→%s%s]"),
				*JokerName,
				*UFoolCardsCardDataAsset::GetSuitDisplayName(W.AssignedSuit).ToString(),
				*UFoolCardsCardDataAsset::GetRankShortText(W.AssignedRank).ToString());
		}
		FString AIWildcardNote;
		for (const FFoolWildcardAssignmentUE& W : A.AIScore.WildcardAssignments)
		{
			const FString JokerName = (W.OriginalCardId == 53) ? TEXT("大王") : TEXT("小王");
			AIWildcardNote += FString::Printf(TEXT(" [%s→%s%s]"),
				*JokerName,
				*UFoolCardsCardDataAsset::GetSuitDisplayName(W.AssignedSuit).ToString(),
				*UFoolCardsCardDataAsset::GetRankShortText(W.AssignedRank).ToString());
		}

		const FLinearColor CardRimCol = (A.Leader == EFoolArenaWinner::Player)
			? kColGoldBorderBright
			: (A.Leader == EFoolArenaWinner::AI ? FLinearColor(0.88f, 0.44f, 0.38f, 0.72f) : kColBorderSubtle);

		ArenaCardsBox->AddSlot().FillWidth(1.0f).Padding(FMargin(8, 0))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(kColShadowAura, 16.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(4.f, 4.f, 4.f, 8.f))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(FLinearColor(0.022f, 0.078f, 0.120f, 0.90f), 12.0f, CardRimCol, 1.5f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(16, 13))
				[
					SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(STextBlock).Text(FText::FromString(GetArenaName(i))).Font(FontBold(16)).ColorAndOpacity(kColGold)
					]
					+ SHorizontalBox::Slot().AutoWidth()
					[
						SNew(STextBlock).Text(FText::FromString(WinnerTag)).Font(FontBold(14)).ColorAndOpacity(WinnerCol)
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 4))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("我方 %d   VS   对手 %d"), A.PlayerScore.TotalScore, A.AIScore.TotalScore)))
					.Font(FontBold(24))
					.ColorAndOpacity(kColTextMain)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 6))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("效果：%s"),
						*UFoolCardsCardDataAsset::GetEffectDisplayName(A.RevealedEffectId).ToString())))
					.Font(FontRegular(12))
					.ColorAndOpacity(kColTextMuted)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 2))
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("公共牌 + 我方投入"))).Font(FontBold(11)).ColorAndOpacity(kColCyan)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 2, 0, 6))
				[
					CardStrip
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 2))
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("对手明牌投入"))).Font(FontBold(11)).ColorAndOpacity(kColWarning)
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 2, 0, 8))
				[
					SNew(SBox).MinDesiredHeight(78.f).VAlign(VAlign_Center)[OpponentCardStrip]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 3))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("我方：%s(%d) + 点数 %d + 特殊 %d = %d%s"),
						*UFoolCardsCardDataAsset::GetHandRankDisplayName(A.PlayerScore.BestHandRank).ToString(),
						A.PlayerScore.HandBonus, A.PlayerScore.BaseCardPoints, A.PlayerScore.EffectBonus, A.PlayerScore.TotalScore,
						*PlayerWildcardNote)))
					.Font(FontBold(12))
					.ColorAndOpacity(kColCyan)
					.AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 3))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("对手：%s(%d) + 点数 %d + 特殊 %d = %d%s"),
						*UFoolCardsCardDataAsset::GetHandRankDisplayName(A.AIScore.BestHandRank).ToString(),
						A.AIScore.HandBonus, A.AIScore.BaseCardPoints, A.AIScore.EffectBonus, A.AIScore.TotalScore,
						*AIWildcardNote)))
					.Font(FontRegular(12))
					.ColorAndOpacity(kColTextMuted)
					.AutoWrapText(true)
				]
			]
			]
		];
	}

	// Build compact champagne-gold unlock callout if player unlocked new hand ranks or achievements this match
	TSharedRef<SWidget> UnlockBannerWidget = SNullWidget::NullWidget;
	if (LastMatchNewUnlocks.Num() > 0)
	{
		FString JoinedUnlocks;
		const int32 ShowCount = FMath::Min(3, LastMatchNewUnlocks.Num());
		for (int32 u = 0; u < ShowCount; ++u)
		{
			if (u > 0) JoinedUnlocks += TEXT("   ·   ");
			JoinedUnlocks += LastMatchNewUnlocks[u];
		}
		if (LastMatchNewUnlocks.Num() > ShowCount)
		{
			JoinedUnlocks += FString::Printf(TEXT("   （共解锁 %d 项，详情见生涯档案）"), LastMatchNewUnlocks.Num());
		}
		UnlockBannerWidget = SNew(SBorder)
			.BorderImage(GetRoundedBrush(FLinearColor(0.14f, 0.11f, 0.04f, 0.94f), 10.0f, kColGoldBorderBright, 1.5f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(18, 7))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("✦ 本局新达成：%s"), *JoinedUnlocks)))
				.Font(FontBold(13))
				.ColorAndOpacity(kColGold)
				.Justification(ETextJustify::Center)
			];
	}

	// Live 3D tabletop + golden victory stardust shines cleanly behind translucent midnight-velvet cards!
	const bool bUseLive3D = IsLive3DStageReady();
	TSharedRef<SOverlay> ResultOverlay = SNew(SOverlay);
	if (!bUseLive3D)
	{
		ResultOverlay->AddSlot()
		[
			SNew(SImage).Image(GetArtBrush(TEXT("ui/prototype/art_v5/bg_table.jpg"), FVector2D(1920, 1080)))
		];
		ResultOverlay->AddSlot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(kColBackdropDim)
		];
	}
	else
	{
		ResultOverlay->AddSlot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(0.010f, 0.036f, 0.058f, 0.56f))
		];
	}

	ResultOverlay->AddSlot()
		.Padding(FMargin(42, 24))
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Headline)).Font(FontBold(38)).ColorAndOpacity(HeadCol)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 6, 0, 10))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(FLinearColor(0.018f, 0.064f, 0.100f, 0.84f), 10.0f, kColGoldBorder, 1.0f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(18, 6))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("%s  |  全场总分 %d : %d  |  %s  |  Seed: %lld"),
						*TiebreakNote, Res.PlayerTotalScore, Res.AITotalScore,
						*UFoolCardsCardDataAsset::GetAIOpponentTitle(View.AIDifficulty).ToString(), View.MatchSeed)))
					.Font(FontBold(14))
					.ColorAndOpacity(kColTextMain)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, LastMatchNewUnlocks.Num() > 0 ? 12.f : 6.f))
			[
				UnlockBannerWidget
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 18))
			[
				ArenaCardsBox
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(10, 0))
				[
					MakeStyledButton(TEXT("再来一局 [Enter]"), kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f),
						16, FMargin(28, 12), true,
						FOnClicked::CreateLambda([this]() { StartNewMatchFromUI(false, 0); return FReply::Handled(); }))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(10, 0))
				[
					MakeStyledButton(TEXT("★ 生涯与复盘 [V]"), FLinearColor(0.08f, 0.24f, 0.31f, 0.94f), kColCyan,
						15, FMargin(24, 12), true,
						FOnClicked::CreateLambda([this]() { OpenCareerVault(0); return FReply::Handled(); }))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(10, 0))
				[
					MakeStyledButton(TEXT("返回主菜单 [Esc]"), kColGlassDark, kColTextMain,
						15, FMargin(28, 12), true,
						FOnClicked::CreateLambda([this]() { OpenMainMenu(); return FReply::Handled(); }))
				]
			]
		];

	return ResultOverlay;
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildCardShowroomScreen()
{
	const bool bUseLive3D = IsLive3DStageReady();
	const UFoolCardsCardDataAsset* Catalog = GetAssetSub() ? GetAssetSub()->GetCardCatalog() : nullptr;
	const UFoolCardsCareerSubsystem* CareerSub = GetCareerSub();
	const TArray<int32> FilteredIds = GetFilteredShowroomCardIds();

	// Resolve selected card metadata cleanly for all 55 cards (0..53 + -1 Universal Card Back)
	FString CardTitle = TEXT("鎏金命运卡背 · Fate Compass");
	FString CardSubtitle = TEXT("愚者牌通用双面鎏金塔罗卡背");
	FString PointsBadge = TEXT("全牌库通用卡背（非局内点数牌）");
	FLinearColor AccentCol = kColGold;
	EFoolCardSuit SelectedSuit = EFoolCardSuit::Joker;
	EFoolCardRank SelectedRank = EFoolCardRank::None;

	if (Catalog)
	{
		FFoolCardVisualEntry Entry;
		if (ShowroomSelectedCardId < 0)
		{
			Entry = Catalog->CardBackEntry;
			CardTitle = TEXT("✦ 命运指南针 · 通用卡背");
			CardSubtitle = TEXT("FoolCards-n 全 54 张共享牌库统一背纹（18k 鎏金八芒星）");
			PointsBadge = TEXT("卡背资产 · 180° 3D 物理翻转鉴赏");
			AccentCol = kColGold;
		}
		else if (Catalog->FindCardEntry(ShowroomSelectedCardId, Entry))
		{
			SelectedSuit = Entry.Suit;
			SelectedRank = Entry.Rank;
			AccentCol = UFoolCardsCardDataAsset::GetSuitAccentColor(Entry.Suit);
			CardTitle = FString::Printf(TEXT("%s %s"),
				*UFoolCardsCardDataAsset::GetSuitSymbolText(Entry.Suit).ToString(),
				*Entry.DisplayName.ToString());
			CardSubtitle = Entry.TitleSubtitle.ToString();
			if (Entry.Suit == EFoolCardSuit::Joker)
			{
				PointsBadge = TEXT("基础点数：0 分 · 万能牌型通配（G0-06 严禁复制同子集实体牌）");
			}
			else
			{
				const int32 BasePts = static_cast<int32>(Entry.Rank);
				const bool bIsCourt = (Entry.Rank == EFoolCardRank::Jack || Entry.Rank == EFoolCardRank::Queen || Entry.Rank == EFoolCardRank::King);
				PointsBadge = FString::Printf(TEXT("基础点数：%d 分 · %s%s"),
					BasePts,
					*UFoolCardsCardDataAsset::GetSuitDisplayName(Entry.Suit).ToString(),
					bIsCourt ? TEXT("宫廷牌（受「宫廷加冕」+15 增益）") : TEXT("常规花色牌"));
			}
		}
	}

	const int32 LifetimePlayed = (ShowroomSelectedCardId >= 0 && CareerSub) ? CareerSub->GetCardPlayCount(ShowroomSelectedCardId) : 0;
	const FString LoreText = UFoolCardsCareerSubsystem::GetCardShowroomLore(ShowroomSelectedCardId, SelectedSuit, SelectedRank).ToString();

	// Filter Tabs Row
	static const TCHAR* kFilterLabels[6] = {
		TEXT("全部 (55)"),
		TEXT("◆ 宝剑 (13)"),
		TEXT("♥ 奖杯 (13)"),
		TEXT("♣ 权杖 (13)"),
		TEXT("★ 星星 (13)"),
		TEXT("✦ 愚者与卡背 (3)")
	};
	TSharedRef<SHorizontalBox> FilterBar = SNew(SHorizontalBox);
	for (int32 f = 0; f < 6; ++f)
	{
		const bool bActive = (ShowroomFilterIndex == f);
		FilterBar->AddSlot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
		[
			MakeStyledButton(
				kFilterLabels[f],
				bActive ? kColPillLead : kColPillDark,
				bActive ? kColGold : kColTextMain,
				11, FMargin(9, 5), true,
				FOnClicked::CreateLambda([this, f]()
				{
					ShowroomFilterIndex = f;
					const TArray<int32> NextIds = GetFilteredShowroomCardIds();
					if (NextIds.Num() > 0 && !NextIds.Contains(ShowroomSelectedCardId))
					{
						SelectShowroomCard(NextIds[0]);
					}
					else
					{
						if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
						RebuildUI();
					}
					return FReply::Handled();
				}))
		];
	}

	// Responsive Wrap Grid of Filtered Cards with subtle boutique hover micro-pop (zero RebuildUI!)
	TSharedRef<SWrapBox> CardGrid = SNew(SWrapBox)
		.UseAllottedSize(true)
		.InnerSlotPadding(FVector2D(8.0f, 8.0f));

	for (int32 CardId : FilteredIds)
	{
		const bool bSelected = (CardId == ShowroomSelectedCardId);
		const int32 PlayedCount = (CardId >= 0 && CareerSub) ? CareerSub->GetCardPlayCount(CardId) : 0;
		const FString TopCountBadge = (PlayedCount > 0) ? FString::Printf(TEXT("×%d"), PlayedCount) : TEXT("");
		const FString BottomTag = (CardId < 0) ? TEXT("卡背") : TEXT("");

		TSharedPtr<SButton> GridBtn;
		SAssignNew(GridBtn, SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(FMargin(0))
			.OnClicked_Lambda([this, CardId]() { SelectShowroomCard(CardId); return FReply::Handled(); });

		TWeakPtr<SButton> WeakGridBtn(GridBtn);
		GridBtn->SetContent(
			SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(FLinearColor::Transparent)
			.Padding(FMargin(0))
			.RenderTransformPivot(FVector2D(0.5f, 0.5f))
			.RenderTransform_Lambda([WeakGridBtn]() -> TOptional<FSlateRenderTransform>
			{
				const TSharedPtr<SButton> Pinned = WeakGridBtn.Pin();
				if (Pinned.IsValid() && Pinned->IsHovered())
				{
					return FSlateRenderTransform(FScale2D(1.06f, 1.06f), FVector2D(0.0f, -3.0f));
				}
				return TOptional<FSlateRenderTransform>();
			})
			[
				BuildCardVisualTile(
					CardId,
					FVector2D(72.f, 104.f),
					false, bSelected, false, true,
					TopCountBadge, BottomTag)
			]
		);

		CardGrid->AddSlot()[GridBtn.ToSharedRef()];
	}

	// Right 44% Live 3D Stage Overlay (transparent so Blender SM_FoolCard + orbiting golden constellation ring shine!)
	TSharedRef<SWidget> RightStagePanel = SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.0f).VAlign(VAlign_Center).HAlign(HAlign_Center)
		[
			bUseLive3D
				? SNullWidget::NullWidget
				: BuildCardVisualTile(bShowroomFlipped ? -1 : ShowroomSelectedCardId, FVector2D(240.f, 348.f), false, true, false, true, TEXT("鉴赏"), TEXT(""))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, 10))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(kColShadowAura, 14.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(4.f, 4.f, 4.f, 7.f))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(FLinearColor(0.020f, 0.072f, 0.112f, 0.90f), 11.0f, kColGoldBorder, 1.4f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(16, 10))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 14, 0))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text(FText::FromString(bShowroomFlipped ? TEXT("当前视角：鎏金命运卡背（背面）") : FString::Printf(TEXT("当前鉴赏：%s"), *CardTitle)))
							.Font(FontBold(13))
							.ColorAndOpacity(bShowroomFlipped ? kColGold : AccentCol)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 0))
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("左键拖拽 360° 赏析 · 滚轮缩放 · 双击/[F] 翻转 · [←/→] 切牌")))
							.Font(FontRegular(11))
							.ColorAndOpacity(kColTextMuted)
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 6, 0))
					[
						MakeStyledButton(
							TEXT("重置视角"),
							kColPillDark, kColTextMain,
							11, FMargin(10, 7), true,
							FOnClicked::CreateLambda([this]()
							{
								if (TabletopStage.IsValid()) TabletopStage->ResetShowroomInspectPose();
								if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
								return FReply::Handled();
							}))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						MakeStyledButton(
							bShowroomFlipped ? TEXT("翻回正面 [F]") : TEXT("翻转卡背 [F]"),
							kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f),
							12, FMargin(13, 7), true,
							FOnClicked::CreateLambda([this]() { ToggleShowroomFlip(); return FReply::Handled(); }))
					]
				]
			]
		];

	TSharedRef<SOverlay> ShowroomOverlay = SNew(SOverlay);
	if (!bUseLive3D)
	{
		ShowroomOverlay->AddSlot()
		[
			SNew(SImage).Image(GetArtBrush(TEXT("ui/prototype/art_v5/bg_menu.jpg"), FVector2D(1920, 1080)))
		];
		ShowroomOverlay->AddSlot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(kColBackdropDim)
		];
	}
	else
	{
		ShowroomOverlay->AddSlot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(0.010f, 0.036f, 0.060f, 0.22f))
		];
	}

	ShowroomOverlay->AddSlot()
		.Padding(FMargin(28, 20))
		[
			SNew(SHorizontalBox)
			// Left 56% — Art-Deco Elevated Rounded 55-Card Browser & Dossier Drawer
			+ SHorizontalBox::Slot().FillWidth(0.56f).Padding(FMargin(0, 0, 16, 0))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(kColShadowAura, 16.0f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(5.f, 5.f, 5.f, 9.f))
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(FLinearColor(0.018f, 0.066f, 0.104f, 0.92f), 13.0f, kColGoldBorder, 1.5f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(18, 14))
					[
						SNew(SVerticalBox)
						// Header
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 12, 0))
							[
								MakeStyledButton(TEXT("← 返回主菜单 [Esc]"), kColPillDark, kColTextMain, 12, FMargin(12, 6), true,
									FOnClicked::CreateLambda([this]() { OpenMainMenu(); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(FText::FromString(TEXT("全套卡牌陈列室 · 55 张原创塔罗典藏")))
								.Font(FontBold(18))
								.ColorAndOpacity(kColGold)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("共 %d 张"), FilteredIds.Num())))
								.Font(FontBold(12))
								.ColorAndOpacity(kColCyan)
							]
						]
						// Suit Filter Pills
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 9))
						[
							FilterBar
						]
						// Scrollable 55-Card Grid
						+ SVerticalBox::Slot().FillHeight(1.0f).Padding(FMargin(0, 0, 0, 9))
						[
							SNew(SBorder)
							.BorderImage(GetRoundedBrush(FLinearColor(0.012f, 0.044f, 0.072f, 0.78f), 10.0f, kColBorderSubtle, 1.0f))
							.BorderBackgroundColor(FLinearColor::White)
							.Padding(FMargin(10, 8))
							[
								SNew(SScrollBox)
								+ SScrollBox::Slot()[CardGrid]
							]
						]
						// Selected Card Dossier & Navigation Dock
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SBorder)
							.BorderImage(GetRoundedBrush(kColPillDark, 10.0f, kColGoldBorder, 1.0f))
							.BorderBackgroundColor(FLinearColor::White)
							.Padding(FMargin(14, 10))
							[
								SNew(SVerticalBox)
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 4))
								[
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
									[
										SNew(STextBlock)
										.Text(FText::FromString(CardTitle))
										.Font(FontBold(16))
										.ColorAndOpacity(AccentCol)
									]
									+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
									[
										SNew(STextBlock)
										.Text(FText::FromString((ShowroomSelectedCardId >= 0)
											? FString::Printf(TEXT("生涯累计投入：%d 次"), LifetimePlayed)
											: TEXT("3D 牌背资产")))
										.Font(FontBold(12))
										.ColorAndOpacity(kColCyan)
									]
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 4))
								[
									SNew(STextBlock)
									.Text(FText::FromString(PointsBadge))
									.Font(FontBold(12))
									.ColorAndOpacity(kColGold)
								]
								+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
								[
									SNew(STextBlock)
									.Text(FText::FromString(LoreText))
									.Font(FontRegular(12))
									.ColorAndOpacity(kColTextMain)
									.AutoWrapText(true)
								]
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
									[
										MakeStyledButton(TEXT("← 上一张 [←]"), kColGlassDark, kColTextMain, 12, FMargin(12, 6), true,
											FOnClicked::CreateLambda([this]() { StepShowroomCard(-1); return FReply::Handled(); }))
									]
									+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
									[
										MakeStyledButton(TEXT("下一张 → [→]"), kColGlassDark, kColTextMain, 12, FMargin(12, 6), true,
											FOnClicked::CreateLambda([this]() { StepShowroomCard(1); return FReply::Handled(); }))
									]
									+ SHorizontalBox::Slot().FillWidth(1.0f)
									[
										SNew(SSpacer)
									]
									+ SHorizontalBox::Slot().AutoWidth()
									[
										MakeStyledButton(TEXT("★ 查看生涯战绩"), FLinearColor(0.08f, 0.24f, 0.31f, 0.94f), kColCyan, 12, FMargin(12, 6), true,
											FOnClicked::CreateLambda([this]() { OpenCareerVault(0); return FReply::Handled(); }))
									]
								]
							]
						]
					]
				]
			]
			// Right 44% — Live 3D Blender Tarot Showcase
			+ SHorizontalBox::Slot().FillWidth(0.44f)
			[
				RightStagePanel
			]
		];

	return ShowroomOverlay;
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildActiveModalOverlay()
{
	TSharedRef<SWidget> ModalBody = SNullWidget::NullWidget;
	switch (ActiveModal)
	{
	case EFoolUIModal::HandGuide:        ModalBody = BuildHandGuideModal(); break;
	case EFoolUIModal::DeckTracker:      ModalBody = BuildDeckTrackerModal(); break;
	case EFoolUIModal::StageEnvironment: ModalBody = BuildStageEnvironmentModal(); break;
	case EFoolUIModal::BattleLog:        ModalBody = BuildBattleLogModal(); break;
	case EFoolUIModal::PauseAndSettings: ModalBody = BuildPauseAndSettingsModal(); break;
	case EFoolUIModal::CareerVault:      ModalBody = BuildCareerVaultModal(); break;
	default: break;
	}

	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(kColBackdropDim)
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Center)
		.Padding(FMargin(40, 28))
		[
			ModalBody
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildHandGuideModal()
{
	struct FHandGuideRow
	{
		const TCHAR* Name;
		const TCHAR* Desc;
		int32 Score;
		TArray<int32> ExampleCardIds; // Canonical IDs (0..53), corrected with NO duplicate 10-J-Q-K-A on SameSuitStraight!
	};

	const TArray<FHandGuideRow> Rows = {
		{ TEXT("1. 完美同色序列"), TEXT("同花色 10-J-Q-K-A（固定 5 张）"), 150, {9, 10, 11, 12, 0} },
		{ TEXT("2. 完美序列"),     TEXT("任意花色 10-J-Q-K-A（固定 5 张）"), 135, {9, 23, 37, 51, 0} },
		{ TEXT("3. 同色序列"),     TEXT("同花色 5 张连续点数（含 A-2-3-4-5；4张效果含 J-Q-K-A）"), 120, {17, 18, 19, 20, 21} },
		{ TEXT("4. 四骑士"),       TEXT("4 张相同点数（短牌型 4 张起判）"), 80, {12, 25, 38, 51} },
		{ TEXT("5. 同色"),         TEXT("5 张相同花色（4张同色效果下为 4 张）"), 60, {26, 29, 32, 35, 38} },
		{ TEXT("6. 序列"),         TEXT("5 张连续点数（允许 A-2-3-4-5，禁跨 A 回绕）"), 60, {1, 15, 29, 43, 5} },
		{ TEXT("7. 满座"),         TEXT("三贤者 + 偶星（3+2，固定 5 张）"), 55, {11, 24, 37, 2, 15} },
		{ TEXT("8. 三贤者"),       TEXT("3 张相同点数（短牌型 3 张起判）"), 30, {6, 19, 32} },
		{ TEXT("9. 双偶星"),       TEXT("两对不同点数（短牌型 4 张起判）"), 30, {10, 23, 3, 16} },
		{ TEXT("10. 偶星"),        TEXT("2 张相同点数（短牌型 2 张起判）"), 15, {0, 13} },
	};

	TSharedRef<SVerticalBox> ListBox = SNew(SVerticalBox);
	for (const FHandGuideRow& Row : Rows)
	{
		TSharedRef<SHorizontalBox> CardPreview = SNew(SHorizontalBox);
		for (int32 CId : Row.ExampleCardIds)
		{
			CardPreview->AddSlot().AutoWidth().Padding(FMargin(2, 0))
			[
				BuildCardVisualTile(CId, FVector2D(40, 58), false, false, false, false, TEXT(""), TEXT(""))
			];
		}

		ListBox->AddSlot().AutoHeight().Padding(FMargin(0, 3))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(kColPillDark, 8.0f, kColBorderSubtle, 0.9f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(12, 6))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 12, 0))
				[
					SNew(SBox).WidthOverride(168.f)
					[
						SNew(STextBlock).Text(FText::FromString(Row.Name)).Font(FontBold(14)).ColorAndOpacity(kColGold)
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
				[
					SNew(STextBlock).Text(FText::FromString(Row.Desc)).Font(FontRegular(12)).ColorAndOpacity(kColTextMain).AutoWrapText(true)
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8, 0))
				[
					// Fixed-width right-aligned card strip ensures 2/3/4/5-card rows align on one crisp vertical grid!
					SNew(SBox).WidthOverride(228.f).HAlign(HAlign_Right)
					[
						CardPreview
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10, 0, 0, 0))
				[
					SNew(SBox).WidthOverride(76.f).HAlign(HAlign_Right)
					[
						SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("+%d 分"), Row.Score))).Font(FontBold(16)).ColorAndOpacity(kColCyan)
					]
				]
			]
		];
	}

	return SNew(SBox).WidthOverride(1080).MaxDesiredHeight(660)
		[
			WrapLuxuryModalFrame(
				SNew(SBorder)
				.BorderImage(WhiteBrush())
				.BorderBackgroundColor(FLinearColor::Transparent)
				.Padding(FMargin(20, 16))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("牌型与规则图鉴（G0 v1.0 · 共 10 种冻结牌型，滚轮浏览全部）"))).Font(FontBold(19)).ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeStyledButton(TEXT("关闭 [Esc]"), kColDanger, kColTextMain, 12, FMargin(14, 6), true,
								FOnClicked::CreateLambda([this]() { HandleCloseModal(); return FReply::Handled(); }))
						]
					]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						SNew(SScrollBox)
						+ SScrollBox::Slot()[ListBox]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 10, 0, 0))
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(kColGlassDark, 8.0f, kColGoldBorder, 1.0f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(12, 8))
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT(
								"计分公式（G0-03）：单场地投牌 ≥1 激活，场地分 = (公共牌+己方投入牌)全部实体点数 + 最高单一适用牌型分 + 场地效果加成（未投牌得 0 分）。\n"
								"A 与王牌（G0-05/06）：A=1、J=11、Q=12、K=13；大小王基点 0、万能牌型通配但禁复制子集实体牌且不触发普通花色/点数效果。")))
							.Font(FontRegular(12))
							.ColorAndOpacity(kColTextMuted)
							.AutoWrapText(true)
						]
					]
				]
			)
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildDeckTrackerModal()
{
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub) return SNullWidget::NullWidget;

	const FFoolDeckTrackerViewUE Tracker = MatchSub->GetDeckTrackerView();
	const FFoolPlayerVisibleViewUE MatchView = MatchSub->GetPlayerVisibleView();

	auto StatusToLabel = [](EFoolCardTrackerStatus St) -> FString
	{
		switch (St)
		{
		case EFoolCardTrackerStatus::UnknownPool:  return TEXT("");
		case EFoolCardTrackerStatus::PlayerHand:   return TEXT("手牌");
		case EFoolCardTrackerStatus::PlayerStaged: return TEXT("暂存");
		case EFoolCardTrackerStatus::PublicCard:   return TEXT("公牌");
		case EFoolCardTrackerStatus::PlayerArena:  return TEXT("我方");
		case EFoolCardTrackerStatus::AIArena:      return TEXT("对手");
		case EFoolCardTrackerStatus::DiscardPile:  return TEXT("弃牌");
		default: return TEXT("");
		}
	};

	// Aggregate strictly legal UnknownPool breakdown by suit & court/joker (never exposes opponent hand!)
	int32 UnknownBySuit[4] = { 0, 0, 0, 0 };
	int32 UnknownJokers = 0;
	int32 UnknownCourts = 0;

	TSharedRef<SVerticalBox> SuitRows = SNew(SVerticalBox);
	for (int32 SuitIdx = 0; SuitIdx < 4; ++SuitIdx)
	{
		const EFoolCardSuit Suit = static_cast<EFoolCardSuit>(SuitIdx);
		TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
		Row->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 6, 0))
		[
			SNew(SBox).WidthOverride(56)
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("%s %s"),
					*UFoolCardsCardDataAsset::GetSuitSymbolText(Suit).ToString(),
					*UFoolCardsCardDataAsset::GetSuitDisplayName(Suit).ToString())))
				.Font(FontBold(12))
				.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(Suit))
			]
		];

		for (int32 r = 0; r < 13; ++r)
		{
			const int32 CardId = SuitIdx * 13 + r;
			const FFoolDeckTrackerEntryUE& E = Tracker.Cards[CardId];
			const bool bUnknown = (E.Status == EFoolCardTrackerStatus::UnknownPool);
			if (bUnknown)
			{
				UnknownBySuit[SuitIdx]++;
				if (r >= 10) UnknownCourts++; // J=10, Q=11, K=12 in 0-based index
			}
			Row->AddSlot().AutoWidth().Padding(FMargin(1.5f, 0))
			[
				BuildCardVisualTile(CardId, FVector2D(48, 70), bUnknown, false, !bUnknown, false, TEXT(""), StatusToLabel(E.Status))
			];
		}
		SuitRows->AddSlot().AutoHeight().Padding(FMargin(0, 3))[Row];
	}

	// Jokers row (IDs 52 & 53)
	TSharedRef<SHorizontalBox> JokerRow = SNew(SHorizontalBox);
	JokerRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 6, 0))
	[
		SNew(SBox).WidthOverride(56)
		[
			SNew(STextBlock).Text(FText::FromString(TEXT("✦ 愚者"))).Font(FontBold(12)).ColorAndOpacity(kColGold)
		]
	];
	for (int32 CardId = 52; CardId <= 53; ++CardId)
	{
		const FFoolDeckTrackerEntryUE& E = Tracker.Cards[CardId];
		const bool bUnknown = (E.Status == EFoolCardTrackerStatus::UnknownPool);
		if (bUnknown) UnknownJokers++;
		JokerRow->AddSlot().AutoWidth().Padding(FMargin(1.5f, 0))
		[
			BuildCardVisualTile(CardId, FVector2D(48, 70), bUnknown, false, !bUnknown, false, TEXT(""), StatusToLabel(E.Status))
		];
	}
	SuitRows->AddSlot().AutoHeight().Padding(FMargin(0, 3))[JokerRow];

	// Right-side Tactical Remaining Suit Breakdown Rail (eliminates right-hand whitespace & boosts readability!)
	auto MakeSuitStatBar = [this](const FString& Label, int32 Remaining, int32 Total, const FLinearColor& BarCol) -> TSharedRef<SWidget>
	{
		const float Ratio = (Total > 0) ? FMath::Clamp(static_cast<float>(Remaining) / static_cast<float>(Total), 0.0f, 1.0f) : 0.0f;
		return SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 4))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				[
					SNew(STextBlock).Text(FText::FromString(Label)).Font(FontBold(12)).ColorAndOpacity(BarCol)
				]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%d / %d"), Remaining, Total))).Font(FontBold(12)).ColorAndOpacity(kColTextMain)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 9))
			[
				SNew(SBox).HeightOverride(7.f)
				[
					SNew(SBorder).BorderImage(GetRoundedBrush(FLinearColor(0.05f, 0.12f, 0.18f, 1.0f), 3.5f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(0))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, Ratio))
						[
							SNew(SBorder).BorderImage(GetRoundedBrush(Remaining > 0 ? BarCol : FLinearColor::Transparent, 3.5f)).BorderBackgroundColor(FLinearColor::White)
						]
						+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, 1.0f - Ratio))
						[
							SNew(SSpacer)
						]
					]
				]
			];
	};

	TSharedRef<SWidget> SuitStatsRail = SNew(SBox).WidthOverride(214.f)
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(kColPillDark, 10.0f, kColGoldBorder, 1.1f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(14, 12))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
				[
					SNew(STextBlock).Text(FText::FromString(TEXT("✦ 未知池花色余量"))).Font(FontBold(14)).ColorAndOpacity(kColGold)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeSuitStatBar(TEXT("◆ 宝剑 Swords"), UnknownBySuit[0], 13, UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Swords))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeSuitStatBar(TEXT("♥ 奖杯 Cups"), UnknownBySuit[1], 13, UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Cups))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeSuitStatBar(TEXT("♣ 权杖 Wands"), UnknownBySuit[2], 13, UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Wands))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeSuitStatBar(TEXT("★ 星星 Stars"), UnknownBySuit[3], 13, UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Stars))
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeSuitStatBar(TEXT("✦ 愚者王牌 Joker"), UnknownJokers, 2, kColGold)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					MakeArtDecoDivider(4.0f)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4, 0, 4))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("宫廷 J/Q/K 未知：%d / 12"), UnknownCourts)))
					.Font(FontBold(11)).ColorAndOpacity(kColCyan).AutoWrapText(true)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 4))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("共享牌库剩余：%d 张"), MatchView.DeckRemainingCount)))
					.Font(FontRegular(11)).ColorAndOpacity(kColTextMain)
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 6))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("对手暗置手牌：%d 张"), MatchView.OpponentHandCount)))
					.Font(FontRegular(11)).ColorAndOpacity(kColTextMuted)
				]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("注：未知池 = 牌库剩余 + 对手未揭示手牌，严守 AT-11 隐藏信息隔离。")))
					.Font(FontRegular(10)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)
				]
			]
		];

	return SNew(SBox).WidthOverride(1160).MaxDesiredHeight(640)
		[
			WrapLuxuryModalFrame(
				SNew(SBorder)
				.BorderImage(WhiteBrush())
				.BorderBackgroundColor(FLinearColor::Transparent)
				.Padding(FMargin(20, 16))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("查看牌组 · 单一共享 54 张牌库（未知牌池 %d 张 / 合法已知 %d 张）"),
								Tracker.UnknownPoolCount, Tracker.KnownVisibleCount)))
							.Font(FontBold(18))
							.ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeStyledButton(TEXT("关闭 [Esc]"), kColDanger, kColTextMain, 12, FMargin(14, 6), true,
								FOnClicked::CreateLambda([this]() { HandleCloseModal(); return FReply::Handled(); }))
						]
					]
					// Strict S-02 / AT-11 Privacy Clarification Subtitle
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("亮起卡牌表示「未知牌池」（含牌库剩余牌与对手未揭示手牌，严禁暴露对手底牌）；暗色卡牌为己方及桌面已公开牌。")))
						.Font(FontRegular(12))
						.ColorAndOpacity(kColCyan)
					]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 14, 0))
						[
							SNew(SScrollBox) + SScrollBox::Slot()[SuitRows]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top)
						[
							SuitStatsRail
						]
					]
				]
			)
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildStageEnvironmentModal()
{
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub) return SNullWidget::NullWidget;
	const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();

	TSharedRef<SVerticalBox> Rows = SNew(SVerticalBox);
	for (int32 i = 0; i < View.Arenas.Num(); ++i)
	{
		const FFoolArenaViewUE& A = View.Arenas[i];
		const FString Text = A.bEffectRevealed
			? FString::Printf(TEXT("✦ %s — 【%s】%s"),
				GetArenaName(i),
				*UFoolCardsCardDataAsset::GetEffectDisplayName(A.RevealedEffectId).ToString(),
				*UFoolCardsCardDataAsset::GetEffectDescription(A.RevealedEffectId).ToString())
			: FString::Printf(TEXT("○ %s — 【未揭晓】将于第 %d 回合开始时揭晓（当前已可投牌）"), GetArenaName(i), i + 1);

		Rows->AddSlot().AutoHeight().Padding(FMargin(0, 4))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(kColPillDark, 8.0f, A.bEffectRevealed ? kColGoldBorder : kColBorderSubtle, 1.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(14, 10))
			[
				SNew(STextBlock).Text(FText::FromString(Text)).Font(FontBold(13))
				.ColorAndOpacity(A.bEffectRevealed ? kColGold : kColTextMuted).AutoWrapText(true)
			]
		];
	}

	return SNew(SBox).WidthOverride(780)
		[
			WrapLuxuryModalFrame(
				SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor::Transparent).Padding(FMargin(22, 18))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 12))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("关卡环境与本局场地规则"))).Font(FontBold(18)).ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeStyledButton(TEXT("关闭 [Esc]"), kColDanger, kColTextMain, 12, FMargin(14, 6), true,
								FOnClicked::CreateLambda([this]() { HandleCloseModal(); return FReply::Handled(); }))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("当前回合：%d / %d  |  本局种子：%lld  |  三场地从冻结 8 效果池无放回抽取"),
							View.TurnNumber, View.TotalTurns, View.MatchSeed)))
						.Font(FontRegular(12)).ColorAndOpacity(kColCyan)
					]
					+ SVerticalBox::Slot().AutoHeight()[Rows]
				]
			)
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildBattleLogModal()
{
	UFoolCardsMatchSubsystem* MatchSub = GetMatchSub();
	if (!MatchSub) return SNullWidget::NullWidget;
	const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();

	const UFoolCardsCardDataAsset* Catalog = GetAssetSub() ? GetAssetSub()->GetCardCatalog() : nullptr;
	TSharedRef<SVerticalBox> LogList = SNew(SVerticalBox);
	for (int32 i = View.PublicLog.Num() - 1; i >= 0; --i)
	{
		const FFoolMatchEventUE& Ev = View.PublicLog[i];
		const FString Localized = LocalizeMatchEvent(Ev, Catalog);
		LogList->AddSlot().AutoHeight().Padding(FMargin(0, 3))
		[
			SNew(SBorder).BorderImage(GetRoundedBrush(kColPillDark, 7.0f, kColBorderSubtle, 0.8f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(10, 6))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("[回合 %d] %s"), Ev.TurnNumber, *Localized)))
				.Font(FontRegular(12)).ColorAndOpacity(kColTextMain).AutoWrapText(true)
			]
		];
	}

	return SNew(SBox).WidthOverride(760).MaxDesiredHeight(560)
		[
			WrapLuxuryModalFrame(
				SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor::Transparent).Padding(FMargin(20, 16))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("战局公开记录（仅展示合法公开事件）"))).Font(FontBold(18)).ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeStyledButton(TEXT("关闭 [Esc]"), kColDanger, kColTextMain, 12, FMargin(14, 6), true,
								FOnClicked::CreateLambda([this]() { HandleCloseModal(); return FReply::Handled(); }))
						]
					]
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						SNew(SScrollBox) + SScrollBox::Slot()[LogList]
					]
				]
			)
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildPauseAndSettingsModal()
{
	const bool bInBattle = (ActiveScreen == EFoolUIScreen::Battle);
	const FFoolCardsUserSettingsData Settings = GetSettingsSub() ? GetSettingsSub()->GetSettings() : FFoolCardsUserSettingsData{};
	const FFoolPlayerVisibleViewUE View = (bInBattle && GetMatchSub()) ? GetMatchSub()->GetPlayerVisibleView() : FFoolPlayerVisibleViewUE{};

	auto SaveMutated = [this](TFunctionRef<void(FFoolCardsUserSettingsData&)> Mutator, bool bApplyVideo)
	{
		if (UFoolCardsSettingsSubsystem* Sub = GetSettingsSub())
		{
			FFoolCardsUserSettingsData Next = Sub->GetSettings();
			Mutator(Next);
			Sub->ApplyAndSaveSettings(Next, bApplyVideo);
		}
	};

	TSharedRef<SVerticalBox> LeftColumn = SNew(SVerticalBox);
	LeftColumn->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
	[
		MakeStyledButton(bInBattle ? TEXT("继续对局 [Esc]") : TEXT("返回主菜单 [Esc]"),
			kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f), 15, FMargin(18, 11), true,
			FOnClicked::CreateLambda([this]() { HandleCloseModal(); return FReply::Handled(); }))
	];

	if (bInBattle)
	{
		LeftColumn->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
		[
			MakeStyledButton(TEXT("查看牌型与规则"), kColPillDark, kColCyan, 13, FMargin(16, 10), true,
				FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::HandGuide); return FReply::Handled(); }))
		];
		LeftColumn->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
		[
			MakeStyledButton(TEXT("重新开始本局"), kColPillDark, kColGold, 13, FMargin(16, 10), true,
				FOnClicked::CreateLambda([this]() { HandleRequestConfirm(EFoolUIConfirmKind::RestartMatch); return FReply::Handled(); }))
		];
		LeftColumn->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 14))
		[
			MakeStyledButton(TEXT("返回主菜单"), kColDanger, kColTextMain, 13, FMargin(16, 10), true,
				FOnClicked::CreateLambda([this]() { HandleRequestConfirm(EFoolUIConfirmKind::ReturnToMainMenu); return FReply::Handled(); }))
		];
		// Match Info Box (strictly NO fake mid-match save/resume prompt per G0-11 / AT-16!)
		LeftColumn->AddSlot().AutoHeight()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(kColGlassDark).Padding(FMargin(12, 10))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(
					TEXT("当前对局信息\n回合进度：第 %d / %d 回合\n对手难度：%s\nSeed: %lld\n（单局离线模式，不支持断点续玩）"),
					View.TurnNumber, View.TotalTurns,
					*UFoolCardsCardDataAsset::GetAIOpponentTitle(View.AIDifficulty).ToString(),
					View.MatchSeed)))
				.Font(FontRegular(11)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)
			]
		];
	}

	return SNew(SBox).WidthOverride(860)
		[
			WrapLuxuryModalFrame(
				SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor::Transparent).Padding(FMargin(24, 20))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 14))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 12, 0))
						[
							SNew(SBox).WidthOverride(38.f).HeightOverride(38.f)
							[
								SNew(SImage)
								.Image(GetArtBrush(TEXT("Art/UI/app_icon_emblem.png"), FVector2D(38.f, 38.f)))
							]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(bInBattle ? TEXT("对局暂停 · 系统设置（计时与桌面输入已冻结）") : TEXT("系统设置 · FoolCards-n v1.1.0-rc1（本地自动保存）")))
							.Font(FontBold(20)).ColorAndOpacity(kColGold)
						]
					]
				+ SVerticalBox::Slot().AutoHeight()
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(0.38f).Padding(FMargin(0, 0, 20, 0))
					[
						LeftColumn
					]
					+ SHorizontalBox::Slot().FillWidth(0.62f)
					[
						SNew(SVerticalBox)
						// Volume sliders
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
						[
							SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("总音量：%d%%"), FMath::RoundToInt(Settings.MasterVolume * 100.f))))
							.Font(FontBold(13)).ColorAndOpacity(kColTextMain)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
						[
							SNew(SSlider).Value(Settings.MasterVolume)
							.OnValueChanged_Lambda([SaveMutated](float V) { SaveMutated([V](FFoolCardsUserSettingsData& D) { D.MasterVolume = V; }, false); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
						[
							SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("背景音乐：%d%%"), FMath::RoundToInt(Settings.MusicVolume * 100.f))))
							.Font(FontBold(13)).ColorAndOpacity(kColTextMain)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
						[
							SNew(SSlider).Value(Settings.MusicVolume)
							.OnValueChanged_Lambda([SaveMutated](float V) { SaveMutated([V](FFoolCardsUserSettingsData& D) { D.MusicVolume = V; }, false); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
						[
							SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("卡牌与结算音效：%d%%"), FMath::RoundToInt(Settings.SfxVolume * 100.f))))
							.Font(FontBold(13)).ColorAndOpacity(kColTextMain)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 12))
						[
							SNew(SSlider).Value(Settings.SfxVolume)
							.OnValueChanged_Lambda([SaveMutated](float V) { SaveMutated([V](FFoolCardsUserSettingsData& D) { D.SfxVolume = V; }, false); })
						]
						// AI Difficulty Tier selector (applies to next match, persisted locally)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 12, 0))
							[
								SNew(STextBlock).Text(FText::FromString(bInBattle ? TEXT("AI 难度（下局生效）：") : TEXT("AI 难度："))).Font(FontBold(13)).ColorAndOpacity(kColTextMain)
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("休闲 AI"), Settings.AIDifficulty == EFoolAIDifficulty::Casual ? kColPillLead : kColPillDark,
									Settings.AIDifficulty == EFoolAIDifficulty::Casual ? kColGold : kColTextMain, 12, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.AIDifficulty = EFoolAIDifficulty::Casual; }, false); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("标准 AI"), Settings.AIDifficulty == EFoolAIDifficulty::Standard ? kColPillLead : kColPillDark,
									Settings.AIDifficulty == EFoolAIDifficulty::Standard ? kColGold : kColTextMain, 12, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.AIDifficulty = EFoolAIDifficulty::Standard; }, false); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeStyledButton(TEXT("专家 AI"), Settings.AIDifficulty == EFoolAIDifficulty::Master ? kColPillLead : kColPillDark,
									Settings.AIDifficulty == EFoolAIDifficulty::Master ? kColGold : kColTextMain, 12, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.AIDifficulty = EFoolAIDifficulty::Master; }, false); return FReply::Handled(); }))
							]
						]
						// Resolution toggle
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 12, 0))
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("分辨率："))).Font(FontBold(13)).ColorAndOpacity(kColTextMain)
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
							[
								MakeStyledButton(TEXT("1920 × 1080"), Settings.ResolutionIndex == 0 ? kColPillLead : kColPillDark, kColTextMain, 12, FMargin(12, 6), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.ResolutionIndex = 0; }, true); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeStyledButton(TEXT("1280 × 720"), Settings.ResolutionIndex == 1 ? kColPillLead : kColPillDark, kColTextMain, 12, FMargin(12, 6), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.ResolutionIndex = 1; }, true); return FReply::Handled(); }))
							]
						]
						// Toggles (with live timer sync & crisp on/off pill labels)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4))
						[
							SNew(SCheckBox)
							.IsChecked((bInBattle ? View.bTurnTimerEnabled : Settings.bEnableTurnTimer60s) ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
							.OnCheckStateChanged_Lambda([SaveMutated](ECheckBoxState State)
							{
								const bool bOn = (State == ECheckBoxState::Checked);
								SaveMutated([bOn](FFoolCardsUserSettingsData& D) { D.bEnableTurnTimer60s = bOn; }, false);
							})
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT(" [%s] 开启 60 秒挑战计时（默认关闭，最后 10 秒双提醒）"),
									(bInBattle ? View.bTurnTimerEnabled : Settings.bEnableTurnTimer60s) ? TEXT("已开启") : TEXT("已关闭"))))
								.Font(FontRegular(13))
								.ColorAndOpacity((bInBattle ? View.bTurnTimerEnabled : Settings.bEnableTurnTimer60s) ? kColCyan : kColTextMain)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4))
						[
							SNew(SCheckBox)
							.IsChecked(Settings.bReducedMotion ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
							.OnCheckStateChanged_Lambda([SaveMutated](ECheckBoxState State)
							{
								const bool bOn = (State == ECheckBoxState::Checked);
								SaveMutated([bOn](FFoolCardsUserSettingsData& D) { D.bReducedMotion = bOn; }, false);
							})
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT(" [%s] 减少动态效果（缩短翻牌与高亮动画）"),
									Settings.bReducedMotion ? TEXT("已开启") : TEXT("已关闭"))))
								.Font(FontRegular(13))
								.ColorAndOpacity(Settings.bReducedMotion ? kColCyan : kColTextMain)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4))
						[
							SNew(SCheckBox)
							.IsChecked(Settings.bShowSuitTextAndShapeHints ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
							.OnCheckStateChanged_Lambda([SaveMutated](ECheckBoxState State)
							{
								const bool bOn = (State == ECheckBoxState::Checked);
								SaveMutated([bOn](FFoolCardsUserSettingsData& D) { D.bShowSuitTextAndShapeHints = bOn; }, false);
							})
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT(" [%s] 花色形状与文字双提示（无障碍辅助）"),
									Settings.bShowSuitTextAndShapeHints ? TEXT("已开启") : TEXT("已关闭"))))
								.Font(FontRegular(13))
								.ColorAndOpacity(Settings.bShowSuitTextAndShapeHints ? kColCyan : kColTextMain)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4))
						[
							SNew(SCheckBox)
							.IsEnabled(GetSettingsSub() ? GetSettingsSub()->IsHDRDisplaySupported() : false)
							.IsChecked(Settings.bEnableHDRDisplay ? ECheckBoxState::Checked : ECheckBoxState::Unchecked)
							.OnCheckStateChanged_Lambda([SaveMutated](ECheckBoxState State)
							{
								const bool bOn = (State == ECheckBoxState::Checked);
								SaveMutated([bOn](FFoolCardsUserSettingsData& D) { D.bEnableHDRDisplay = bOn; }, true);
							})
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT(" [%s] 原生 HDR 高动态范围输出（%s）"),
									Settings.bEnableHDRDisplay ? TEXT("已开启") : TEXT("已关闭"),
									(GetSettingsSub() && GetSettingsSub()->IsHDRDisplaySupported())
										? TEXT("当前显示器支持 1000 nit HDR")
										: TEXT("当前为 SDR 显示模式"))))
								.Font(FontRegular(13))
								.ColorAndOpacity(Settings.bEnableHDRDisplay ? kColGold : kColTextMuted)
							]
						]
					]
				]
			]
			)
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildCareerVaultModal()
{
	UFoolCardsCareerSubsystem* CareerSub = GetCareerSub();
	FFoolCardsCareerData Data = CareerSub ? CareerSub->GetCareerData() : FFoolCardsCareerData{};
	Data.EnsureNormalized();

	const int32 UnlockedHands = CareerSub ? CareerSub->GetUnlockedHandRankCount() : 0;
	const int32 UnlockedAchs = CareerSub ? CareerSub->GetUnlockedAchievementCount() : 0;
	const FString WinRateStr = (Data.TotalMatches > 0)
		? FString::Printf(TEXT("%.1f%%"), 100.0f * static_cast<float>(Data.TotalWins) / static_cast<float>(Data.TotalMatches))
		: TEXT("--");

	auto MakeTabBtn = [this](const FString& Label, int32 TabIdx) -> TSharedRef<SWidget>
	{
		const bool bSelected = (CareerTabIndex == TabIdx);
		return MakeStyledButton(
			Label,
			bSelected ? kColPillLead : kColPillDark,
			bSelected ? kColGold : kColTextMain,
			13, FMargin(14, 7), true,
			FOnClicked::CreateLambda([this, TabIdx]()
			{
				CareerTabIndex = TabIdx;
				if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
				RebuildUI();
				return FReply::Handled();
			}));
	};

	TSharedRef<SWidget> TabBody = SNullWidget::NullWidget;

	if (CareerTabIndex == 0)
	{
		// ==================== TAB 0: OVERVIEW + DIFFICULTY BREAKDOWN + 8 ACHIEVEMENTS ====================
		auto MakeKpiCard = [this](const FString& Title, const FString& BigVal, const FString& SubText, const FLinearColor& ValCol) -> TSharedRef<SWidget>
		{
			return SNew(SBorder)
				.BorderImage(GetRoundedBrush(kColPillDark, 9.0f, kColGoldBorder, 1.0f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(14, 10))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(Title)).Font(FontBold(11)).ColorAndOpacity(kColTextMuted)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 3, 0, 2))
					[
						SNew(STextBlock).Text(FText::FromString(BigVal)).Font(FontBold(22)).ColorAndOpacity(ValCol)
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(STextBlock).Text(FText::FromString(SubText)).Font(FontRegular(11)).ColorAndOpacity(kColTextMuted)
					]
				];
		};

		TSharedRef<SHorizontalBox> DiffRow = SNew(SHorizontalBox);
		const TCHAR* DiffNames[3] = { TEXT("休闲 AI"), TEXT("标准 AI"), TEXT("专家 AI") };
		for (int32 d = 0; d < 3; ++d)
		{
			const FFoolDifficultyCareerStats& DS = Data.DifficultyStats[d];
			const FString Rate = (DS.Matches > 0)
				? FString::Printf(TEXT("%.0f%%"), 100.0f * static_cast<float>(DS.Wins) / static_cast<float>(DS.Matches))
				: TEXT("--");
			DiffRow->AddSlot().FillWidth(1.0f).Padding(FMargin(d == 0 ? 0.f : 6.f, 0.f, 0.f, 0.f))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(kColGlassDark, 8.0f, kColBorderSubtle, 1.0f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(12, 7))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
					[
						SNew(STextBlock).Text(FText::FromString(DiffNames[d])).Font(FontBold(12)).ColorAndOpacity(kColGold)
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("%d 局（%d胜 %d负 %d平）"), DS.Matches, DS.Wins, DS.Losses, DS.Draws)))
						.Font(FontRegular(11)).ColorAndOpacity(kColTextMain)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(Rate)).Font(FontBold(13)).ColorAndOpacity(kColCyan)
					]
				]
			];
		}

		// 2-column 8 Achievements list
		TSharedRef<SVerticalBox> AchList = SNew(SVerticalBox);
		constexpr int32 kAchTotal = static_cast<int32>(EFoolCareerAchievementId::Count);
		for (int32 row = 0; row < kAchTotal; row += 2)
		{
			TSharedRef<SHorizontalBox> PairRow = SNew(SHorizontalBox);
			for (int32 col = 0; col < 2; ++col)
			{
				const int32 Idx = row + col;
				if (Idx >= kAchTotal) break;
				const EFoolCareerAchievementId AchId = static_cast<EFoolCareerAchievementId>(Idx);
				const bool bUnlocked = Data.UnlockedAchievements.IsValidIndex(Idx) && Data.UnlockedAchievements[Idx];

				PairRow->AddSlot().FillWidth(1.0f).Padding(FMargin(col == 0 ? 0.f : 8.f, 0.f, 0.f, 0.f))
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(
						bUnlocked ? FLinearColor(0.065f, 0.185f, 0.225f, 0.94f) : kColPillDark,
						8.5f,
						bUnlocked ? kColGoldBorderBright : FLinearColor(0.20f, 0.36f, 0.42f, 0.45f),
						bUnlocked ? 1.4f : 1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(12, 8))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 3))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[
								SNew(STextBlock)
								.Text(UFoolCardsCareerSubsystem::GetAchievementTitle(AchId))
								.Font(FontBold(13))
								.ColorAndOpacity(bUnlocked ? kColGold : kColTextMuted)
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								SNew(STextBlock)
								.Text(FText::FromString(bUnlocked ? TEXT("✦ 已达成") : TEXT("○ 未解锁")))
								.Font(FontBold(11))
								.ColorAndOpacity(bUnlocked ? kColCyan : kColTextMuted)
							]
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(STextBlock)
							.Text(UFoolCardsCareerSubsystem::GetAchievementDescription(AchId))
							.Font(FontRegular(11))
							.ColorAndOpacity(bUnlocked ? kColTextMain : kColTextMuted)
							.AutoWrapText(true)
						]
					]
				];
			}
			AchList->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 7))[PairRow];
		}

		TabBody = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 8, 0))
				[
					MakeKpiCard(TEXT("总对局数"), FString::Printf(TEXT("%d 局"), Data.TotalMatches),
						FString::Printf(TEXT("%d 胜 · %d 负 · %d 平"), Data.TotalWins, Data.TotalLosses, Data.TotalDraws), kColGold)
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 8, 0))
				[
					MakeKpiCard(TEXT("生涯胜率"), WinRateStr,
						FString::Printf(TEXT("牌型点亮 %d / 10"), UnlockedHands), kColCyan)
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 8, 0))
				[
					MakeKpiCard(TEXT("最佳连胜"), FString::Printf(TEXT("%d 连胜"), Data.BestWinStreak),
						FString::Printf(TEXT("当前连胜：%d 场"), Data.CurrentWinStreak), kColGold)
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				[
					MakeKpiCard(TEXT("最高总分 / 单场"), FString::Printf(TEXT("%d / %d"), Data.HighestMatchScore, Data.HighestSingleArenaScore),
						FString::Printf(TEXT("命运成就：%d / 8"), UnlockedAchs), kColTextMain)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
			[
				DiffRow
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[AchList]
			];
	}
	else if (CareerTabIndex == 1)
	{
		// ==================== TAB 1: 10 FROZEN HAND RANK MASTERY CODEX ====================
		struct FCodexHandEntry
		{
			EFoolHandRank Rank;
			int32 Bonus;
			const TCHAR* Hint;
		};
		const FCodexHandEntry Entries[10] = {
			{ EFoolHandRank::PerfectSameSuitStraight, 150, TEXT("同花色 10-J-Q-K-A（固定 5 张）") },
			{ EFoolHandRank::PerfectStraight,         135, TEXT("任意花色 10-J-Q-K-A（固定 5 张）") },
			{ EFoolHandRank::SameSuitStraight,        120, TEXT("同花色 5 张连续点数（4张效果含 J-Q-K-A）") },
			{ EFoolHandRank::FourOfAKind,              80, TEXT("4 张相同点数（短牌型 4 张起判）") },
			{ EFoolHandRank::Flush,                    60, TEXT("5 张相同花色（聚色星阵下 4 张起判）") },
			{ EFoolHandRank::Straight,                 60, TEXT("5 张连续点数（允许 A-2-3-4-5，禁回绕）") },
			{ EFoolHandRank::FullHouse,                55, TEXT("三贤者 + 偶星（3+2，固定 5 张）") },
			{ EFoolHandRank::ThreeOfAKind,             30, TEXT("3 张相同点数（短牌型 3 张起判）") },
			{ EFoolHandRank::TwoPair,                  30, TEXT("两对不同点数（短牌型 4 张起判）") },
			{ EFoolHandRank::OnePair,                  15, TEXT("2 张相同点数（短牌型 2 张起判）") }
		};

		TSharedRef<SVerticalBox> CodexList = SNew(SVerticalBox);
		for (int32 r = 0; r < 10; r += 2)
		{
			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
			for (int32 c = 0; c < 2; ++c)
			{
				const FCodexHandEntry& E = Entries[r + c];
				const int32 HandIdx = static_cast<int32>(E.Rank);
				const int32 Count = Data.HandRankCounts.IsValidIndex(HandIdx) ? Data.HandRankCounts[HandIdx] : 0;
				const bool bUnlocked = Count > 0;

				Row->AddSlot().FillWidth(1.0f).Padding(FMargin(c == 0 ? 0.f : 8.f, 0.f, 0.f, 0.f))
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(
						bUnlocked ? FLinearColor(0.055f, 0.175f, 0.220f, 0.94f) : kColPillDark,
						8.5f,
						bUnlocked ? kColGoldBorder : FLinearColor(0.20f, 0.36f, 0.42f, 0.45f),
						bUnlocked ? 1.3f : 1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(14, 10))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("%s  (+%d 分)"),
									*UFoolCardsCardDataAsset::GetHandRankDisplayName(E.Rank).ToString(), E.Bonus)))
								.Font(FontBold(14))
								.ColorAndOpacity(bUnlocked ? kColGold : kColTextMuted)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 0))
							[
								SNew(STextBlock)
								.Text(FText::FromString(E.Hint))
								.Font(FontRegular(11))
								.ColorAndOpacity(bUnlocked ? kColTextMain : kColTextMuted)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10, 0, 0, 0))
						[
							SNew(STextBlock)
							.Text(FText::FromString(bUnlocked
								? FString::Printf(TEXT("✦ 已达成 %d 次"), Count)
								: TEXT("未点亮")))
							.Font(FontBold(12))
							.ColorAndOpacity(bUnlocked ? kColCyan : kColTextMuted)
						]
					]
				];
			}
			CodexList->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 8))[Row];
		}

		const float ProgressRatio = FMath::Clamp(static_cast<float>(UnlockedHands) / 10.0f, 0.0f, 1.0f);
		TabBody = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
			[
				SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(kColGlassDark).Padding(FMargin(14, 10))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("G0 v1.0 冻结十大牌型成就图鉴（仅统计我方最终结算达成的牌型）")))
							.Font(FontBold(13)).ColorAndOpacity(kColTextMain)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("已点亮 %d / 10"), UnlockedHands)))
							.Font(FontBold(14)).ColorAndOpacity(kColGold)
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SBox).HeightOverride(8.f)
						[
							SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(0.06f, 0.14f, 0.20f, 1.0f)).Padding(FMargin(0))
							[
								SNew(SHorizontalBox)
								+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, ProgressRatio))
								[
									SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(UnlockedHands > 0 ? kColCyan : FLinearColor::Transparent)
								]
								+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, 1.0f - ProgressRatio))
								[
									SNew(SSpacer)
								]
							]
						]
					]
				]
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[CodexList]
			];
	}
	else
	{
		// ==================== TAB 2: RECENT 20 MATCHES & ONE-CLICK DETERMINISTIC SEED REPLAY ====================
		TSharedRef<SVerticalBox> HistoryList = SNew(SVerticalBox);
		if (Data.RecentMatches.Num() == 0)
		{
			HistoryList->AddSlot().AutoHeight().Padding(FMargin(0, 32))
			[
				SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(kColPillDark).Padding(FMargin(28, 28))
				[
					SNew(STextBlock)
					.Text(FText::FromString(TEXT("尚无已完成的对局记录。\n完成任意一局 4 回合单人对战后，系统会自动记录本局比分、场地效果与随机种子，支持随时一键同种子复盘！")))
					.Font(FontBold(14))
					.ColorAndOpacity(kColTextMuted)
					.Justification(ETextJustify::Center)
					.AutoWrapText(true)
				]
			];
		}
		else
		{
			for (int32 i = 0; i < Data.RecentMatches.Num(); ++i)
			{
				const FFoolMatchHistoryRecord Rec = Data.RecentMatches[i];
				FString OutcomeBadge = TEXT("平局");
				FLinearColor OutcomeCol = kColCyan;
				if (Rec.Outcome == EFoolMatchOutcome::PlayerWin)
				{
					OutcomeBadge = TEXT("胜利");
					OutcomeCol = kColGold;
				}
				else if (Rec.Outcome == EFoolMatchOutcome::AIWin)
				{
					OutcomeBadge = TEXT("惜败");
					OutcomeCol = kColWarning;
				}

				FString EffectsJoined;
				for (int32 e = 0; e < Rec.ArenaEffects.Num(); ++e)
				{
					if (e > 0) EffectsJoined += TEXT(" · ");
					EffectsJoined += UFoolCardsCardDataAsset::GetEffectDisplayName(Rec.ArenaEffects[e]).ToString();
				}
				const FString BestHandStr = (Rec.BestHandRank != EFoolHandRank::None)
					? UFoolCardsCardDataAsset::GetHandRankDisplayName(Rec.BestHandRank).ToString()
					: TEXT("无牌型");
				const bool bJustCopied = (LastCopiedSeed == Rec.MatchSeed);

				HistoryList->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 7))
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(kColPillDark, 8.5f, kColBorderSubtle, 1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(12, 9))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 12, 0))
						[
							SNew(SBorder)
							.BorderImage(GetRoundedBrush(
								FLinearColor(OutcomeCol.R * 0.22f, OutcomeCol.G * 0.22f, OutcomeCol.B * 0.22f, 0.96f),
								6.0f, OutcomeCol, 1.0f))
							.BorderBackgroundColor(FLinearColor::White)
							.Padding(FMargin(10, 5))
							[
								SNew(STextBlock).Text(FText::FromString(OutcomeBadge)).Font(FontBold(13)).ColorAndOpacity(OutcomeCol)
							]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight()
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(
									TEXT("%s  ·  %s  ·  赢场 %d:%d（总分 %d:%d）  ·  最佳牌型：%s"),
									*Rec.TimestampText,
									*UFoolCardsCardDataAsset::GetAIDifficultyShortName(Rec.AIDifficulty).ToString(),
									Rec.PlayerArenaWins, Rec.AIArenaWins,
									Rec.PlayerTotalScore, Rec.AITotalScore,
									*BestHandStr)))
								.Font(FontBold(12)).ColorAndOpacity(kColTextMain)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 0))
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("Seed: %lld  |  场地：%s"), Rec.MatchSeed, *EffectsJoined)))
								.Font(FontRegular(11)).ColorAndOpacity(kColTextMuted)
							]
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10, 0, 6, 0))
						[
							MakeStyledButton(
								bJustCopied ? TEXT("✓ 已复制") : TEXT("复制种子"),
								kColGlassDark, bJustCopied ? kColCyan : kColTextMain, 11, FMargin(10, 6), true,
								FOnClicked::CreateLambda([this, Rec]()
								{
									FPlatformApplicationMisc::ClipboardCopy(*FString::Printf(TEXT("%lld"), Rec.MatchSeed));
									LastCopiedSeed = Rec.MatchSeed;
									if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
									RebuildUI();
									return FReply::Handled();
								}))
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							MakeStyledButton(
								TEXT("复盘此局"),
								kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f), 12, FMargin(12, 6), true,
								FOnClicked::CreateLambda([this, Rec]()
								{
									ReplayMatchFromHistory(Rec);
									return FReply::Handled();
								}))
						]
					]
				];
			}
		}

		TabBody = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(
					TEXT("历史战局库（已收录 %d / %d 局）— 点击「复盘此局」将按原对手难度与确定性随机种子重开一模一样的发牌与三场地序列。"),
					Data.RecentMatches.Num(), UFoolCardsCareerSubsystem::kMaxHistoryRecords)))
				.Font(FontRegular(12)).ColorAndOpacity(kColCyan)
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[HistoryList]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 8, 0, 0))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(kColGlassDark, 8.0f, kColGoldBorder, 1.0f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(14, 8))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("✦ 快捷固定种子挑战：复制任意对局 Seed 发给好友，或在下方直接以经典基准种子（20261229）快速开局检验策略！")))
						.Font(FontRegular(11)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(12, 0, 0, 0))
					[
						MakeStyledButton(TEXT("挑战经典种子 20261229"), kColPillLead, kColGold, 11, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { StartNewMatchFromUI(true, 20261229LL); return FReply::Handled(); }))
					]
				]
			];
	}

	return SNew(SBox).WidthOverride(1080).HeightOverride(636)
		[
			WrapLuxuryModalFrame(
				SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor::Transparent).Padding(FMargin(22, 16))
				[
					SNew(SVerticalBox)
					// Header
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 12))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
						[
							SNew(SBox).WidthOverride(34.f).HeightOverride(34.f)
							[
								SNew(SImage).Image(GetArtBrush(TEXT("Art/UI/app_icon_emblem.png"), FVector2D(34.f, 34.f)))
							]
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("愚者生涯档案 · 战绩 / 牌型图鉴 / 种子复盘库")))
							.Font(FontBold(19)).ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							MakeStyledButton(TEXT("关闭 [Esc]"), kColDanger, kColTextMain, 12, FMargin(14, 6), true,
								FOnClicked::CreateLambda([this]() { HandleCloseModal(); return FReply::Handled(); }))
						]
					]
					// Tab Bar
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 12))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
						[
							MakeTabBtn(FString::Printf(TEXT("生涯总览与成就 (%d/8)"), UnlockedAchs), 0)
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
						[
							MakeTabBtn(FString::Printf(TEXT("10 大牌型图鉴 (%d/10)"), UnlockedHands), 1)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeTabBtn(FString::Printf(TEXT("历史战局与复盘 (%d/20)"), Data.RecentMatches.Num()), 2)
						]
					]
					// Tab Content
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						TabBody
					]
					// Footer Bar
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 10, 0, 0))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("所有生涯统计与历史种子均保存在本地存档（FoolCardsN_CareerStats.sav），严守 G0 v1.0 冻结对战规则。")))
							.Font(FontRegular(11)).ColorAndOpacity(kColTextMuted)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							MakeStyledButton(TEXT("重置生涯记录"), kColDanger, kColTextMain, 11, FMargin(12, 5), Data.TotalMatches > 0,
								FOnClicked::CreateLambda([this]() { HandleRequestConfirm(EFoolUIConfirmKind::ResetCareer); return FReply::Handled(); }))
						]
					]
				]
			)
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildConfirmDialogOverlay()
{
	FString Title = TEXT("确认操作");
	FString Body;
	FString ConfirmBtnLabel = TEXT("确认 [Enter]");

	if (PendingConfirm == EFoolUIConfirmKind::EmptyPass)
	{
		Title = TEXT("确认空过本回合？");
		Body = TEXT("你本回合尚未打出任何手牌，且仍有剩余出牌次数。确定直接结束回合吗？");
		ConfirmBtnLabel = TEXT("确认空过 [Enter]");
	}
	else if (PendingConfirm == EFoolUIConfirmKind::RestartMatch)
	{
		Title = TEXT("确认重新开始本局？");
		Body = TEXT("当前对局进度将被清空并立即开始一局新对局（不支持断点续玩）。");
		ConfirmBtnLabel = TEXT("确认重开 [Enter]");
	}
	else if (PendingConfirm == EFoolUIConfirmKind::ReturnToMainMenu)
	{
		Title = TEXT("确认放弃当前对局并返回主菜单？");
		Body = TEXT("返回主菜单将清理当前对局状态（单局离线模式不支持断点保存）。");
		ConfirmBtnLabel = TEXT("确认返回 [Enter]");
	}
	else if (PendingConfirm == EFoolUIConfirmKind::ResetCareer)
	{
		Title = TEXT("确认清空全部生涯档案？");
		Body = TEXT("将永久清空胜负战绩、10 大牌型点亮记录、8 项命运成就与 20 局历史种子复盘库，且无法恢复。");
		ConfirmBtnLabel = TEXT("确认清空 [Enter]");
	}

	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor(0.01f, 0.03f, 0.05f, 0.82f))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(480)
			[
				WrapLuxuryModalFrame(
					SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor::Transparent).Padding(FMargin(24, 20))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
						[
							SNew(STextBlock).Text(FText::FromString(Title)).Font(FontBold(18)).ColorAndOpacity(kColGold)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 18))
						[
							SNew(STextBlock).Text(FText::FromString(Body)).Font(FontRegular(13)).ColorAndOpacity(kColTextMain).AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 10, 0))
							[
								MakeStyledButton(TEXT("取消 [Esc]"), kColGlassDark, kColTextMain, 13, FMargin(16, 8), true,
									FOnClicked::CreateLambda([this]() { HandleConfirmCancelled(); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeStyledButton(ConfirmBtnLabel, kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f), 13, FMargin(16, 8), true,
									FOnClicked::CreateLambda([this]() { HandleConfirmAccepted(); return FReply::Handled(); }))
							]
						]
					]
				)
			]
		];
}
