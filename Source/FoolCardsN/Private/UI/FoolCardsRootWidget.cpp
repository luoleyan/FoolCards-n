#include "UI/FoolCardsRootWidget.h"

#include "Audio/FoolCardsAudioSubsystem.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Data/FoolCardsAssetService.h"
#include "Data/FoolCardsCardDataAsset.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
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
#include "Widgets/Input/SEditableText.h"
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
	const FLinearColor GoldBright = GetThemeGoldBorder(true);
	const FLinearColor GoldSubtle = GetThemeGoldBorder(false);
	const FLinearColor InnerLine(GoldSubtle.R, GoldSubtle.G, GoldSubtle.B, 0.26f);

	return SNew(SBorder)
		.BorderImage(GetRoundedBrush(kColShadowAura, Radius + 6.f))
		.BorderBackgroundColor(FLinearColor::White)
		.Padding(FMargin(8.f, 8.f, 8.f, 12.f))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(GetThemeModalBg(), Radius, GoldBright, 1.5f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(4.f))
			[
				SNew(SOverlay)
				// Double-line Art-Deco museum inner hairline frame
				+ SOverlay::Slot()
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(FLinearColor::Transparent, FMath::Max(4.f, Radius - 3.f), InnerLine, 1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(0))
					[
						InnerContent
					]
				]
				// Top gilded champagne crown bar
				+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0.f, -1.f, 0.f, 0.f))
				[
					SNew(SBox).WidthOverride(168.f).HeightOverride(2.5f)
					[
						SNew(SBorder)
						.Visibility(EVisibility::HitTestInvisible)
						.BorderImage(GetRoundedBrush(FLinearColor(GoldBright.R, GoldBright.G, GoldBright.B, 0.85f), 1.2f))
						.BorderBackgroundColor(FLinearColor::White)
					]
				]
				// Subtle Art-Deco corner star flourishes (HitTestInvisible, 0 textures)
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(FMargin(5.f, 2.f, 0.f, 0.f))
				[
					SNew(STextBlock).Visibility(EVisibility::HitTestInvisible).Text(FText::FromString(TEXT("✦"))).Font(FontRegular(8)).ColorAndOpacity(FLinearColor(GoldBright.R, GoldBright.G, GoldBright.B, 0.45f))
				]
				+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Top).Padding(FMargin(0.f, 2.f, 5.f, 0.f))
				[
					SNew(STextBlock).Visibility(EVisibility::HitTestInvisible).Text(FText::FromString(TEXT("✦"))).Font(FontRegular(8)).ColorAndOpacity(FLinearColor(GoldBright.R, GoldBright.G, GoldBright.B, 0.45f))
				]
			]
		];
}

int32 UFoolCardsRootWidget::GetActiveThemeIndex() const
{
	return GetSettingsSub() ? FMath::Clamp(GetSettingsSub()->GetSettings().TabletopThemeIndex, 0, 2) : 0;
}

FLinearColor UFoolCardsRootWidget::GetThemePanelBg(float Alpha) const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.095f, 0.020f, 0.036f, Alpha); // Crimson Opera velvet
	case 2:  return FLinearColor(0.016f, 0.074f, 0.056f, Alpha); // Emerald Sanctum jade
	default: return FLinearColor(0.016f, 0.062f, 0.100f, Alpha); // Midnight Teal
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeGlassDark(float Alpha) const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.110f, 0.024f, 0.042f, Alpha);
	case 2:  return FLinearColor(0.018f, 0.088f, 0.066f, Alpha);
	default: return FLinearColor(0.020f, 0.076f, 0.118f, Alpha);
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeModalBg() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.118f, 0.028f, 0.048f, 0.96f);
	case 2:  return FLinearColor(0.022f, 0.100f, 0.076f, 0.96f);
	default: return FLinearColor(0.024f, 0.088f, 0.136f, 0.96f);
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeArenaPlate() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.165f, 0.042f, 0.062f, 0.78f);
	case 2:  return FLinearColor(0.030f, 0.150f, 0.110f, 0.78f);
	default: return FLinearColor(0.032f, 0.125f, 0.178f, 0.76f);
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeArenaTarget() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.340f, 0.092f, 0.112f, 0.92f);
	case 2:  return FLinearColor(0.056f, 0.285f, 0.205f, 0.92f);
	default: return FLinearColor(0.065f, 0.265f, 0.335f, 0.92f);
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeAccent() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.980f, 0.565f, 0.585f, 1.0f); // Opera Rose
	case 2:  return FLinearColor(0.450f, 0.960f, 0.720f, 1.0f); // Jade Mint
	default: return kColCyan;                                    // Celestial Cyan
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeBorderSubtle() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.680f, 0.290f, 0.340f, 0.50f);
	case 2:  return FLinearColor(0.240f, 0.620f, 0.450f, 0.50f);
	default: return kColBorderSubtle;
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeGoldBorder(bool bBright) const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return bBright ? FLinearColor(0.98f, 0.78f, 0.56f, 0.92f) : FLinearColor(0.88f, 0.58f, 0.40f, 0.52f);
	case 2:  return bBright ? FLinearColor(0.84f, 0.96f, 0.68f, 0.92f) : FLinearColor(0.64f, 0.80f, 0.48f, 0.50f);
	default: return bBright ? kColGoldBorderBright : kColGoldBorder;
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeScrim(float Alpha) const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.165f, 0.015f, 0.036f, FMath::Clamp(Alpha * 1.50f, 0.0f, 0.68f));
	case 2:  return FLinearColor(0.010f, 0.115f, 0.070f, FMath::Clamp(Alpha * 1.38f, 0.0f, 0.66f));
	default: return FLinearColor(0.010f, 0.040f, 0.068f, Alpha);
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeBackdropDim(float Alpha) const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.058f, 0.010f, 0.018f, Alpha); // Deep crimson-obsidian veil
	case 2:  return FLinearColor(0.008f, 0.042f, 0.028f, Alpha); // Deep emerald-obsidian veil
	default: return FLinearColor(0.010f, 0.034f, 0.056f, Alpha); // Midnight navy veil
	}
}

FLinearColor UFoolCardsRootWidget::GetThemePillLead() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.380f, 0.105f, 0.125f, 0.96f);
	case 2:  return FLinearColor(0.062f, 0.305f, 0.220f, 0.96f);
	default: return kColPillLead;
	}
}

FLinearColor UFoolCardsRootWidget::GetThemePillDark() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.108f, 0.028f, 0.044f, 0.90f);
	case 2:  return FLinearColor(0.020f, 0.084f, 0.062f, 0.90f);
	default: return kColPillDark;
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeEndTurnIdleBg() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.46f, 0.12f, 0.19f, 0.96f); // Crimson Opera burgundy-rose
	case 2:  return FLinearColor(0.08f, 0.42f, 0.30f, 0.96f); // Emerald Sanctum jade
	default: return FLinearColor(0.14f, 0.50f, 0.58f, 0.96f); // Midnight Teal cerulean
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeInputBg() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.060f, 0.014f, 0.025f, 0.96f);
	case 2:  return FLinearColor(0.010f, 0.048f, 0.036f, 0.96f);
	default: return FLinearColor(0.010f, 0.036f, 0.058f, 0.96f);
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeSwapBg() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.28f, 0.08f, 0.14f, 0.96f);
	case 2:  return FLinearColor(0.06f, 0.28f, 0.22f, 0.96f);
	default: return FLinearColor(0.14f, 0.30f, 0.42f, 0.96f);
	}
}

FLinearColor UFoolCardsRootWidget::GetThemeUndoBg() const
{
	switch (GetActiveThemeIndex())
	{
	case 1:  return FLinearColor(0.32f, 0.18f, 0.12f, 0.96f);
	case 2:  return FLinearColor(0.24f, 0.26f, 0.12f, 0.96f);
	default: return FLinearColor(0.32f, 0.25f, 0.14f, 0.96f);
	}
}

TSharedRef<SWidget> UFoolCardsRootWidget::MakeGildedAvatarFrame(const FString& TexturePath, float Size, const FLinearColor& RimCol)
{
	return SNew(SBorder)
		.BorderImage(GetRoundedBrush(FLinearColor(RimCol.R * 0.22f, RimCol.G * 0.22f, RimCol.B * 0.22f, 0.92f), 10.0f, RimCol, 1.8f))
		.BorderBackgroundColor(FLinearColor::White)
		.Padding(FMargin(2.5f))
		[
			SNew(SBorder)
			.Clipping(EWidgetClipping::ClipToBounds)
			.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.98f), 8.0f, GetThemeGoldBorder(false), 0.9f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(1.0f))
			[
				SNew(SBox).WidthOverride(Size).HeightOverride(Size)
				[
					SNew(SImage).Image(GetArtBrush(TexturePath, FVector2D(Size, Size)))
				]
			]
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::MakeLuxuryToggleRow(
	const FString& Label,
	bool bIsOn,
	bool bEnabled,
	const FLinearColor& OnAccentCol,
	TFunction<void(bool)> OnToggle)
{
	const FLinearColor TrackFill = (!bEnabled)
		? FLinearColor(0.12f, 0.14f, 0.16f, 0.45f)
		: (bIsOn ? FLinearColor(OnAccentCol.R * 0.34f, OnAccentCol.G * 0.34f, OnAccentCol.B * 0.34f, 0.96f)
				 : FLinearColor(0.05f, 0.09f, 0.12f, 0.85f));
	const FLinearColor TrackRim = (!bEnabled)
		? FLinearColor(0.30f, 0.34f, 0.38f, 0.30f)
		: (bIsOn ? OnAccentCol : GetThemeBorderSubtle());
	const FLinearColor ThumbFill = (!bEnabled)
		? FLinearColor(0.45f, 0.48f, 0.50f, 0.65f)
		: (bIsOn ? kColGold : FLinearColor(0.68f, 0.74f, 0.78f, 0.92f));

	return SNew(SButton)
		.ButtonStyle(FCoreStyle::Get(), "NoBorder")
		.IsEnabled(bEnabled)
		.ContentPadding(FMargin(0))
		.OnClicked_Lambda([bIsOn, OnToggle]()
		{
			OnToggle(!bIsOn);
			return FReply::Handled();
		})
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.62f), 8.0f, bIsOn ? FLinearColor(OnAccentCol.R, OnAccentCol.G, OnAccentCol.B, 0.34f) : FLinearColor(1.f, 1.f, 1.f, 0.06f), 1.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(10, 6))
			[
				SNew(SHorizontalBox)
				// Sliding SDF Gilded Pill Switch
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
				[
					SNew(SBox).WidthOverride(42.f).HeightOverride(22.f)
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(TrackFill, 11.0f, TrackRim, 1.2f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(3.f))
						.HAlign(bIsOn ? HAlign_Right : HAlign_Left)
						.VAlign(VAlign_Center)
						[
							SNew(SBox).WidthOverride(16.f).HeightOverride(16.f)
							[
								SNew(SBorder)
								.BorderImage(GetRoundedBrush(ThumbFill, 8.0f))
								.BorderBackgroundColor(FLinearColor::White)
							]
						]
					]
				]
				// Text label
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(FText::FromString(Label))
					.Font(FontRegular(12))
					.ColorAndOpacity(bEnabled ? (bIsOn ? OnAccentCol : kColTextMain) : kColTextMuted)
					.AutoWrapText(true)
				]
				// State badge
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8, 0, 0, 0))
				[
					SNew(STextBlock)
					.Text(FText::FromString(bIsOn ? TEXT("开") : TEXT("关")))
					.Font(FontBold(11))
					.ColorAndOpacity(bEnabled ? (bIsOn ? kColGold : kColTextMuted) : kColTextMuted)
				]
			]
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::MakeLuxurySliderRow(
	const FString& Label,
	float Value,
	TFunction<void(float)> OnChanged)
{
	const float ClampedVal = FMath::Clamp(Value, 0.0f, 1.0f);
	const FLinearColor Accent = GetThemeAccent();

	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 4))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Label)).Font(FontBold(12)).ColorAndOpacity(kColTextMain)
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(GetThemePillDark(), 6.0f, GetThemeGoldBorder(false), 1.0f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(8, 2))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("%d%%"), FMath::RoundToInt(ClampedVal * 100.f))))
					.Font(FontBold(11)).ColorAndOpacity(kColGold)
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
		[
			SNew(SOverlay)
			// Background chamfered rounded track
			+ SOverlay::Slot().VAlign(VAlign_Center)
			[
				SNew(SBox).HeightOverride(8.0f)
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(FLinearColor(0.03f, 0.05f, 0.08f, 0.90f), 4.0f, GetThemeBorderSubtle(), 1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(0))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, ClampedVal))
						[
							SNew(SBorder)
							.BorderImage(GetRoundedBrush(FLinearColor::LerpUsingHSV(Accent, kColGold, 0.45f), 4.0f))
							.BorderBackgroundColor(FLinearColor::White)
						]
						+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, 1.0f - ClampedVal))
						[
							SNew(SSpacer)
						]
					]
				]
			]
			// Interactive invisible-bar slider overlay capturing crisp dragging
			+ SOverlay::Slot().VAlign(VAlign_Center)
			[
				SNew(SSlider)
				.Value(ClampedVal)
				.SliderBarColor(FLinearColor(0.f, 0.f, 0.f, 0.f))
				.SliderHandleColor(kColGold)
				.OnValueChanged_Lambda([OnChanged](float V) { OnChanged(V); })
			]
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::MakePrimarySheenButton(
	const FString& Label,
	int32 FontSize,
	FMargin BtnPadding,
	FOnClicked OnClicked)
{
	return SNew(SOverlay)
		.Clipping(EWidgetClipping::ClipToBounds)
		+ SOverlay::Slot()
		[
			MakeStyledButton(Label, kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f), FontSize, BtnPadding, true, OnClicked)
		]
		+ SOverlay::Slot()
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Fill)
		[
			SAssignNew(PrimarySheenStrip, SBorder)
			.Visibility(EVisibility::HitTestInvisible)
			.BorderImage(GetRoundedBrush(FLinearColor(1.0f, 0.96f, 0.80f, 0.28f), 2.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.RenderTransform(FSlateRenderTransform(FShear2D(-0.32f, 0.0f), FVector2D(-90.0f, 0.0f)))
			[
				SNew(SBox).WidthOverride(42.f)
			]
		];
}

void UFoolCardsRootWidget::UpdateDragTetherDots(const FGeometry& RootGeo)
{
	if (!bDraggingHandCard)
	{
		for (int32 i = 0; i < 8; ++i)
		{
			if (DragTetherDots[i].IsValid())
			{
				DragTetherDots[i]->SetVisibility(EVisibility::Collapsed);
			}
		}
		return;
	}

	const FVector2D StartLocal = RootGeo.AbsoluteToLocal(DragStartScreenPos);
	const FVector2D EndLocal = RootGeo.AbsoluteToLocal(DragCurrentScreenPos);
	const FVector2D MidCtrl = (StartLocal + EndLocal) * 0.5f + FVector2D(0.0f, -FMath::Clamp(FMath::Abs(EndLocal.X - StartLocal.X) * 0.22f + 42.0f, 40.0f, 120.0f));
	const FLinearColor DotCol = (DragHoverArenaIndex >= 0) ? kColGold : GetThemeAccent();

	for (int32 i = 0; i < 8; ++i)
	{
		if (!DragTetherDots[i].IsValid()) continue;
		const float T = static_cast<float>(i + 1) / 9.0f;
		const float OneMinusT = 1.0f - T;
		const FVector2D Pt = StartLocal * (OneMinusT * OneMinusT) + MidCtrl * (2.0f * OneMinusT * T) + EndLocal * (T * T);
		const float DotAlpha = 0.28f + 0.68f * FMath::Sin(T * PI);
		DragTetherDots[i]->SetVisibility(EVisibility::HitTestInvisible);
		DragTetherDots[i]->SetBorderBackgroundColor(FLinearColor(DotCol.R, DotCol.G, DotCol.B, DotAlpha));
		DragTetherDots[i]->SetRenderTransform(FSlateRenderTransform(Pt - FVector2D(4.0f, 4.0f)));
	}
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
	ActiveTrialIndex = -1;
	LastMatchEarnedTrialStars = 0;
	bOnboardingCoachActive = false;
	OnboardingStepIndex = 0;
	BattleLogTurnFilter = 0;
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

void UFoolCardsRootWidget::StartNewMatchFromUI(bool bUseCustomSeed, int64 CustomSeed, bool bAsDailyChallenge)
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

	bCurrentMatchIsDaily = bAsDailyChallenge;
	CurrentDailyDateKey = bAsDailyChallenge ? UFoolCardsCareerSubsystem::GetTodayDailyChallengeDateKey() : 0;
	bCopiedReportFeedback = false;
	const bool bTimerOn = GetSettingsSub() ? GetSettingsSub()->GetSettings().bEnableTurnTimer60s : false;
	// Daily Fate Seed Challenge locks opponent to Standard AI so scores/streaks are comparable across days
	const EFoolAIDifficulty SelectedDifficulty = bAsDailyChallenge
		? EFoolAIDifficulty::Standard
		: (GetSettingsSub() ? GetSettingsSub()->GetSettings().AIDifficulty : EFoolAIDifficulty::Standard);
	MatchSessionCounter++;
	LastMatchNewUnlocks.Empty();
	LastCopiedSeed = MIN_int64;
	LastSeenTurnNumber = -1;
	TurnBannerTimer = 0.0f;
	TurnBannerHeadline.Empty();
	bShouldPulseEndTurn = false;
	bDraggingShowroomCard = false;
	bDraggingHandCard = false;
	PendingDragHandCardId = -1;
	DragHoverArenaIndex = -1;
	FocusedArenaIndex = 0;
	SelectedHandCardId = -1;
	ActiveModal = EFoolUIModal::None;
	ModalBeforeInspect = EFoolUIModal::None;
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
		ArenaImpactTimers[i] = 0.f;
		ArenaLeadSheenTimers[i] = 0.f;
		LastKnownArenaLeaders[i] = EFoolArenaWinner::Draw;
	}
	if (TabletopStage.IsValid())
	{
		TabletopStage->SetStageMode(EFoolStageVisualMode::Battle);
	}

	MatchSub->StartNewMatch(Seed, bTimerOn, SelectedDifficulty);
	if (ActiveTrialIndex >= 0)
	{
		const FFoolFateTrialDefinition Def = UFoolCardsCareerSubsystem::GetFateTrialDefinition(ActiveTrialIndex);
		ShowToast(FString::Printf(TEXT("✦ %s · %s | 2★≥%d分 · 3★%s"),
			*Def.Title,
			*UFoolCardsCardDataAsset::GetAIDifficultyShortName(Def.Difficulty).ToString(),
			Def.TwoStarTargetScore, *Def.ThreeStarDescription), kColGold);
	}
	else if (bAsDailyChallenge)
	{
		ShowToast(FString::Printf(TEXT("✦ 今日命运挑战 %04d-%02d-%02d | 标准 AI · Seed: %lld（离线确定性种子）"),
			CurrentDailyDateKey / 10000, (CurrentDailyDateKey / 100) % 100, CurrentDailyDateKey % 100, Seed), kColGold);
	}
	else
	{
		ShowToast(FString::Printf(TEXT("对局开始 · 第 1 回合（左场效果已揭晓） | %s | Seed: %lld"),
			*UFoolCardsCardDataAsset::GetAIOpponentTitle(SelectedDifficulty).ToString(), Seed), kColCyan);
	}
	RebuildUI();
}

void UFoolCardsRootWidget::StartDailyChallengeFromUI()
{
	ActiveTrialIndex = -1;
	LastMatchEarnedTrialStars = 0;
	bOnboardingCoachActive = false;
	const int32 DateKey = UFoolCardsCareerSubsystem::GetTodayDailyChallengeDateKey();
	const int64 DailySeed = UFoolCardsCareerSubsystem::GetDailyChallengeSeedForDateKey(DateKey);
	StartNewMatchFromUI(true, DailySeed, true);
}

void UFoolCardsRootWidget::StartFateTrialFromUI(int32 TrialIndex)
{
	const int32 ClampedIdx = FMath::Clamp(TrialIndex, 0, UFoolCardsCareerSubsystem::GetFateTrialCount() - 1);
	const FFoolFateTrialDefinition Def = UFoolCardsCareerSubsystem::GetFateTrialDefinition(ClampedIdx);
	if (UFoolCardsSettingsSubsystem* SettingsSub = GetSettingsSub())
	{
		FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
		Next.AIDifficulty = Def.Difficulty;
		SettingsSub->ApplyAndSaveSettings(Next, false);
	}
	ActiveTrialIndex = ClampedIdx;
	LastMatchEarnedTrialStars = 0;
	bOnboardingCoachActive = false;
	StartNewMatchFromUI(true, Def.Seed, false);
}

void UFoolCardsRootWidget::StartGuidedTutorialMatchFromUI()
{
	if (UFoolCardsSettingsSubsystem* SettingsSub = GetSettingsSub())
	{
		FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
		Next.AIDifficulty = EFoolAIDifficulty::Casual;
		SettingsSub->ApplyAndSaveSettings(Next, false);
	}
	ActiveTrialIndex = -1;
	LastMatchEarnedTrialStars = 0;
	bOnboardingCoachActive = true;
	OnboardingStepIndex = 0;
	StartNewMatchFromUI(true, 20261229LL, false);
	ShowToast(TEXT("✦ 已开启 4 步实战导览（休闲 AI · 经典种子 20261229），按底部提示体验核心循环！"), kColGold);
	RebuildUI();
}

void UFoolCardsRootWidget::ToggleOnboardingCoach()
{
	bOnboardingCoachActive = !bOnboardingCoachActive;
	if (bOnboardingCoachActive)
	{
		OnboardingStepIndex = 0;
		if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
		{
			UpdateOnboardingCoachProgress(MatchSub->GetPlayerVisibleView());
		}
		ShowToast(TEXT("✦ 已开启实战导览条（按 [G] 可随时收起）"), kColGold);
	}
	else
	{
		ShowToast(TEXT("已关闭实战导览条（按 [G] 可重新开启）"), kColTextMuted);
	}
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
	RebuildUI();
}

void UFoolCardsRootWidget::CycleHandSortMode()
{
	int32 NextMode = (GetActiveHandSortMode() + 1) % 3;
	if (UFoolCardsSettingsSubsystem* SettingsSub = GetSettingsSub())
	{
		FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
		Next.HandSortMode = NextMode;
		SettingsSub->ApplyAndSaveSettings(Next, false);
	}
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::CardSelect);
	ShowToast(FString::Printf(TEXT("手牌排序切换为：【%s】（仅调整显示顺序，不改变规则与牌库）"), *GetHandSortModeLabel(NextMode)), kColCyan);
	RebuildUI();
}

void UFoolCardsRootWidget::ToggleShowroomAutoTurntable()
{
	if (TabletopStage.IsValid())
	{
		const bool bNext = !TabletopStage->IsShowroomAutoTurntableEnabled();
		TabletopStage->SetShowroomAutoTurntable(bNext);
	}
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
	RebuildUI();
}

int32 UFoolCardsRootWidget::GetActiveKeybindPreset() const
{
	return GetSettingsSub() ? FMath::Clamp(GetSettingsSub()->GetSettings().KeybindPresetIndex, 0, 2) : 0;
}

int32 UFoolCardsRootWidget::GetActiveHandSortMode() const
{
	return GetSettingsSub() ? FMath::Clamp(GetSettingsSub()->GetSettings().HandSortMode, 0, 2) : 0;
}

TArray<FFoolCardInstanceUE> UFoolCardsRootWidget::SortPlayerHandForDisplay(const TArray<FFoolCardInstanceUE>& InHand, int32 SortMode)
{
	TArray<FFoolCardInstanceUE> Result = InHand;
	const int32 Mode = FMath::Clamp(SortMode, 0, 2);
	if (Mode == 0 || Result.Num() <= 1)
	{
		return Result;
	}
	if (Mode == 1)
	{
		// Rank Descending (JokerBig=15 > JokerSmall=14 > K=13 .. A=1), tiebreak by Suit order Swords<Cups<Wands<Stars
		Result.Sort([](const FFoolCardInstanceUE& A, const FFoolCardInstanceUE& B)
		{
			const int32 RankA = static_cast<int32>(A.Rank);
			const int32 RankB = static_cast<int32>(B.Rank);
			if (RankA != RankB) return RankA > RankB;
			if (A.Suit != B.Suit) return static_cast<uint8>(A.Suit) < static_cast<uint8>(B.Suit);
			return A.CardId < B.CardId;
		});
	}
	else
	{
		// Suit Grouped (Swords -> Cups -> Wands -> Stars -> Joker), Rank descending within each suit
		Result.Sort([](const FFoolCardInstanceUE& A, const FFoolCardInstanceUE& B)
		{
			if (A.Suit != B.Suit) return static_cast<uint8>(A.Suit) < static_cast<uint8>(B.Suit);
			const int32 RankA = static_cast<int32>(A.Rank);
			const int32 RankB = static_cast<int32>(B.Rank);
			if (RankA != RankB) return RankA > RankB;
			return A.CardId < B.CardId;
		});
	}
	return Result;
}

FString UFoolCardsRootWidget::GetHandSortModeLabel(int32 SortMode)
{
	switch (FMath::Clamp(SortMode, 0, 2))
	{
	case 1:  return TEXT("点数降序");
	case 2:  return TEXT("花色分组");
	default: return TEXT("抽牌原序");
	}
}

FString UFoolCardsRootWidget::GetKeybindPresetLabel(int32 PresetIndex)
{
	switch (FMath::Clamp(PresetIndex, 0, 2))
	{
	case 1:  return TEXT("紧凑 ASD");
	case 2:  return TEXT("高位 UIO");
	default: return TEXT("经典 QWE");
	}
}

FString UFoolCardsRootWidget::GetGraphicsQualityPresetLabel(int32 PresetIndex)
{
	switch (FMath::Clamp(PresetIndex, 0, 2))
	{
	case 0:  return TEXT("极速核显");
	case 1:  return TEXT("剧场均衡");
	default: return TEXT("旗舰光影");
	}
}

void UFoolCardsRootWidget::TriggerGamepadRumble(float Intensity, float Duration, bool bLeftLarge, bool bRightSmall)
{
	if (!bUsingGamepadInput)
	{
		return;
	}
	const FFoolCardsUserSettingsData Settings = GetSettingsSub() ? GetSettingsSub()->GetSettings() : FFoolCardsUserSettingsData{};
	if (!Settings.bEnableGamepadRumble || Settings.bReducedMotion)
	{
		return;
	}
	RumbleTriggerCount++;
	if (APlayerController* PC = GetOwningPlayer())
	{
		PC->PlayDynamicForceFeedback(
			FMath::Clamp(Intensity, 0.0f, 1.0f),
			FMath::Clamp(Duration, 0.02f, 0.50f),
			bLeftLarge, false, bRightSmall, false,
			EDynamicForceFeedbackAction::Start);
	}
}

FString UFoolCardsRootWidget::GetArenaKeyLabelForPreset(int32 PresetIndex, int32 ArenaIndex)
{
	const int32 P = FMath::Clamp(PresetIndex, 0, 2);
	static const TCHAR* kLabels[3][3] = {
		{ TEXT("Q"), TEXT("W"), TEXT("E") },
		{ TEXT("A"), TEXT("S"), TEXT("D") },
		{ TEXT("U"), TEXT("I"), TEXT("O") }
	};
	return (ArenaIndex >= 0 && ArenaIndex < 3) ? FString(kLabels[P][ArenaIndex]) : FString();
}

FString UFoolCardsRootWidget::GetUndoKeyLabelForPreset(int32 PresetIndex)
{
	const int32 P = FMath::Clamp(PresetIndex, 0, 2);
	return (P == 1) ? TEXT("X") : (P == 2 ? TEXT("J") : TEXT("Z"));
}

FString UFoolCardsRootWidget::GetSwapKeyLabelForPreset(int32 PresetIndex)
{
	const int32 P = FMath::Clamp(PresetIndex, 0, 2);
	return (P == 1) ? TEXT("F") : (P == 2 ? TEXT("K") : TEXT("R"));
}

FString UFoolCardsRootWidget::GetSortKeyLabelForPreset(int32 PresetIndex)
{
	const int32 P = FMath::Clamp(PresetIndex, 0, 2);
	return (P == 1) ? TEXT("C") : (P == 2 ? TEXT("Y") : TEXT("S"));
}

FString UFoolCardsRootWidget::GetDeckKeyLabelForPreset(int32 PresetIndex)
{
	const int32 P = FMath::Clamp(PresetIndex, 0, 2);
	return (P == 1) ? TEXT("V") : TEXT("D");
}

FString UFoolCardsRootWidget::GetLogKeyLabelForPreset(int32 PresetIndex)
{
	const int32 P = FMath::Clamp(PresetIndex, 0, 2);
	return (P == 2) ? TEXT("B") : TEXT("L");
}

FString UFoolCardsRootWidget::FormatWildcardTileBadge(int32 CardId, const FFoolScoreBreakdownUE& Score) const
{
	if (CardId != 52 && CardId != 53)
	{
		return FString();
	}
	for (const FFoolWildcardAssignmentUE& W : Score.WildcardAssignments)
	{
		if (W.OriginalCardId == CardId)
		{
			return FString::Printf(TEXT("→%s%s"),
				*UFoolCardsCardDataAsset::GetSuitSymbolText(W.AssignedSuit).ToString(),
				*UFoolCardsCardDataAsset::GetRankShortText(W.AssignedRank).ToString());
		}
	}
	return FString();
}

void UFoolCardsRootWidget::UpdateOnboardingCoachProgress(const FFoolPlayerVisibleViewUE& View)
{
	if (!bOnboardingCoachActive || ActiveScreen != EFoolUIScreen::Battle)
	{
		return;
	}
	if (View.TurnNumber >= 2)
	{
		bOnboardingCoachActive = false;
		OnboardingStepIndex = 4;
		if (UFoolCardsSettingsSubsystem* SettingsSub = GetSettingsSub())
		{
			FFoolCardsUserSettingsData Next = SettingsSub->GetSettings();
			if (!Next.bHasCompletedOnboarding)
			{
				Next.bHasCompletedOnboarding = true;
				SettingsSub->ApplyAndSaveSettings(Next, false);
			}
		}
		ShowToast(TEXT("✦ 实战导览已完成！后续回合可随时按 [G] 重新开启或右键详览任意卡牌"), kColGold);
		return;
	}

	if (OnboardingStepIndex == 0 && (SelectedHandCardId >= 0 || View.PlayerStagedPlays.Num() > 0))
	{
		OnboardingStepIndex = 1;
	}
	if (OnboardingStepIndex == 1 && View.PlayerStagedPlays.Num() > 0)
	{
		OnboardingStepIndex = 2;
	}
	if (OnboardingStepIndex == 2 && (View.PlayerRemainingPlays <= 0 || View.PublicDiscardPile.Num() > 0))
	{
		OnboardingStepIndex = 3;
	}
}

void UFoolCardsRootWidget::OpenCardInspectLoupe(int32 CardId)
{
	if (CardId < 0)
	{
		return;
	}
	if (ActiveModal != EFoolUIModal::CardInspect)
	{
		ModalBeforeInspect = ActiveModal;
	}
	InspectCardId = CardId;
	ActiveModal = EFoolUIModal::CardInspect;
	if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
	{
		Audio->PlayCue(EFoolAudioCue::CardSelect);
	}
	RebuildUI();
}

FString UFoolCardsRootWidget::BuildShareableMatchReport(const FFoolPlayerVisibleViewUE& FinalView) const
{
	const UFoolCardsCardDataAsset* Catalog = GetAssetSub() ? GetAssetSub()->GetCardCatalog() : nullptr;
	auto FormatCards = [&](const TArray<FFoolCardInstanceUE>& Cards) -> FString
	{
		FString Out;
		for (int32 i = 0; i < Cards.Num(); ++i)
		{
			if (i > 0) Out += TEXT(", ");
			Out += FormatCardNameForLog(Cards[i].CardId, Catalog);
		}
		return Out.IsEmpty() ? TEXT("（无）") : Out;
	};
	auto FormatWildcards = [&](const FFoolScoreBreakdownUE& Score) -> FString
	{
		FString Out;
		for (const FFoolWildcardAssignmentUE& W : Score.WildcardAssignments)
		{
			Out += FString::Printf(TEXT(" [%s→%s%s]"),
				*FormatCardNameForLog(W.OriginalCardId, Catalog),
				*UFoolCardsCardDataAsset::GetSuitDisplayName(W.AssignedSuit).ToString(),
				*UFoolCardsCardDataAsset::GetRankShortText(W.AssignedRank).ToString());
		}
		return Out;
	};

	const FFoolMatchResultUE& Res = FinalView.FinalResult;
	const FString OutcomeLabel = (Res.Outcome == EFoolMatchOutcome::PlayerWin)
		? TEXT("胜利 (VICTORY)")
		: (Res.Outcome == EFoolMatchOutcome::AIWin ? TEXT("惜败 (DEFEAT)") : TEXT("平局 (DRAW)"));
	const FString DailyLine = bCurrentMatchIsDaily
		? FString::Printf(TEXT(" · 今日命运挑战 %04d-%02d-%02d"),
			CurrentDailyDateKey / 10000, (CurrentDailyDateKey / 100) % 100, CurrentDailyDateKey % 100)
		: (ActiveTrialIndex >= 0
			? FString::Printf(TEXT(" · %s (%d/3★)"),
				*UFoolCardsCareerSubsystem::GetFateTrialDefinition(ActiveTrialIndex).Title,
				UFoolCardsCareerSubsystem::EvaluateTrialStars(ActiveTrialIndex, FinalView))
			: FString());

	FString Report;
	Report += FString::Printf(TEXT("# FoolCards-n 愚者牌战报（v1.4.0-rc1%s）\n"), *DailyLine);
	Report += FString::Printf(TEXT("- **结果**：%s（赢场 %d : %d，平场 %d | 全场总分 %d : %d）\n"),
		*OutcomeLabel, Res.PlayerArenaWins, Res.AIArenaWins, Res.TiedArenas, Res.PlayerTotalScore, Res.AITotalScore);
	Report += FString::Printf(TEXT("- **对手与种子**：%s | Seed: `%lld`\n\n"),
		*UFoolCardsCardDataAsset::GetAIOpponentTitle(FinalView.AIDifficulty).ToString(), FinalView.MatchSeed);

	for (int32 i = 0; i < FinalView.Arenas.Num() && i < 3; ++i)
	{
		const FFoolArenaViewUE& A = FinalView.Arenas[i];
		const FString ArenaWinner = (A.Leader == EFoolArenaWinner::Player) ? TEXT("我方胜")
			: (A.Leader == EFoolArenaWinner::AI ? TEXT("对手胜") : TEXT("平局"));
		Report += FString::Printf(TEXT("## %s — %s（%d : %d）\n"),
			GetArenaName(i), *ArenaWinner, A.PlayerScore.TotalScore, A.AIScore.TotalScore);
		Report += FString::Printf(TEXT("- 效果：【%s】\n"),
			*UFoolCardsCardDataAsset::GetEffectDisplayName(A.RevealedEffectId).ToString());
		Report += FString::Printf(TEXT("- 公共牌：%s\n"), *FormatCards(A.PublicCards));
		Report += FString::Printf(TEXT("- 我方投入：%s → %s(%d) + 点数 %d + 特殊 %d = **%d**%s\n"),
			*FormatCards(A.PlayerCommitted),
			*UFoolCardsCardDataAsset::GetHandRankDisplayName(A.PlayerScore.BestHandRank).ToString(),
			A.PlayerScore.HandBonus, A.PlayerScore.BaseCardPoints, A.PlayerScore.EffectBonus, A.PlayerScore.TotalScore,
			*FormatWildcards(A.PlayerScore));
		Report += FString::Printf(TEXT("- 对手投入：%s → %s(%d) + 点数 %d + 特殊 %d = **%d**%s\n\n"),
			*FormatCards(A.AICommitted),
			*UFoolCardsCardDataAsset::GetHandRankDisplayName(A.AIScore.BestHandRank).ToString(),
			A.AIScore.HandBonus, A.AIScore.BaseCardPoints, A.AIScore.EffectBonus, A.AIScore.TotalScore,
			*FormatWildcards(A.AIScore));
	}
	Report += TEXT("> 可在主菜单输入相同 Seed 完整复现本局（G0 v1.0 冻结确定性规则）。\n");
	return Report;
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
	else if (ShowroomFilterIndex == 5)
	{
		Ids.Add(53);
		Ids.Add(52);
		Ids.Add(-1);
	}
	else
	{
		// Filter 6: Only cards the player has committed in lifetime career (ordered Joker -> Swords..Stars)
		const UFoolCardsCareerSubsystem* CareerSub = GetCareerSub();
		if (CareerSub)
		{
			if (CareerSub->GetCardPlayCount(53) > 0) Ids.Add(53);
			if (CareerSub->GetCardPlayCount(52) > 0) Ids.Add(52);
			for (int32 i = 0; i < 52; ++i)
			{
				if (CareerSub->GetCardPlayCount(i) > 0) Ids.Add(i);
			}
		}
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
	CareerTabIndex = FMath::Clamp(TabIndex, 0, 3);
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
	ActiveTrialIndex = Record.TrialIndex;
	LastMatchEarnedTrialStars = 0;
	bOnboardingCoachActive = false;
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
		LastMatchEarnedTrialStars = (ActiveTrialIndex >= 0)
			? UFoolCardsCareerSubsystem::EvaluateTrialStars(ActiveTrialIndex, NewView)
			: 0;
		if (UFoolCardsCareerSubsystem* CareerSub = GetCareerSub())
		{
			CareerSub->RecordCompletedMatch(NewView, MatchSessionCounter, LastMatchNewUnlocks, true, bCurrentMatchIsDaily, CurrentDailyDateKey, ActiveTrialIndex);
		}
		bOnboardingCoachActive = false;
		ActiveScreen = EFoolUIScreen::MatchResult;
		ActiveModal = EFoolUIModal::None;
		ModalBeforeInspect = EFoolUIModal::None;
		PendingConfirm = EFoolUIConfirmKind::None;
		SelectedHandCardId = -1;
		bDraggingHandCard = false;
		PendingDragHandCardId = -1;
		ToastText.Empty();
		ToastSecondsRemaining = 0.0f;
		if (TabletopStage.IsValid())
		{
			TabletopStage->SetStageMode(EFoolStageVisualMode::MatchResult);
			TabletopStage->SetMatchResultAtmosphere(NewView.FinalResult.Outcome);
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
			if (NewP > PrevP)
			{
				ArenaImpactTimers[i] = 0.38f;
			}
		}
		if (!bReducedMotion && NewA != PrevA && NewA > PrevA)
		{
			AIDeltaAmount[i] = NewA - PrevA;
			AIDeltaTimer[i] = 1.25f;
		}
		if (!bReducedMotion && NewView.Arenas[i].Leader != LastKnownArenaLeaders[i])
		{
			if (LastKnownArenaLeaders[i] != EFoolArenaWinner::Draw || NewView.Arenas[i].Leader != EFoolArenaWinner::Draw)
			{
				ArenaLeadSheenTimers[i] = 0.46f;
			}
			LastKnownArenaLeaders[i] = NewView.Arenas[i].Leader;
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

	UpdateOnboardingCoachProgress(NewView);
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
		TabletopStage->SetVisualTheme(NewSettings.TabletopThemeIndex);
		TabletopStage->SetGraphicsQualityPreset(NewSettings.GraphicsQualityPreset);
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
	if (AnalogStickRepeatCooldown > 0.0f)
	{
		AnalogStickRepeatCooldown = FMath::Max(0.0f, AnalogStickRepeatCooldown - DeltaSeconds);
	}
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

	// 2. MainMenu Brand Emblem breathing halo + counter-rotating celestial astrolabe rings
	if (ActiveScreen == EFoolUIScreen::MainMenu && !bReduced)
	{
		if (MainMenuEmblemGlowBorder.IsValid())
		{
			const float Wave = 0.5f + 0.5f * FMath::Sin(UiAmbientTime * 1.9f);
			const FLinearColor HaloCol = FLinearColor::LerpUsingHSV(
				FLinearColor(GetThemeAccent().R, GetThemeAccent().G, GetThemeAccent().B, 0.45f),
				FLinearColor(0.96f, 0.84f, 0.54f, 0.88f),
				Wave);
			MainMenuEmblemGlowBorder->SetBorderBackgroundColor(HaloCol);
		}
		if (MainMenuAstrolabeOuter.IsValid())
		{
			const float AngleRad = UiAmbientTime * 0.09f;
			MainMenuAstrolabeOuter->SetRenderTransform(FSlateRenderTransform(FQuat2D(AngleRad)));
		}
		if (MainMenuAstrolabeInner.IsValid())
		{
			const float AngleRad = -UiAmbientTime * 0.14f;
			const float Breath = 0.985f + 0.025f * FMath::Sin(UiAmbientTime * 1.1f);
			MainMenuAstrolabeInner->SetRenderTransform(FSlateRenderTransform(Concatenate(FScale2D(Breath, Breath), FQuat2D(AngleRad))));
		}
	}

	// 2b. Primary CTA periodic champagne-gold diagonal sheen sweep (0 shaders, clipped SBorder)
	if (PrimarySheenStrip.IsValid())
	{
		if (bReduced)
		{
			PrimarySheenStrip->SetVisibility(EVisibility::Collapsed);
		}
		else
		{
			const float Cycle = FMath::Fmod(UiAmbientTime, 4.4f);
			if (Cycle < 0.82f)
			{
				const float T = Cycle / 0.82f;
				const float Eased = T * T * (3.0f - 2.0f * T);
				PrimarySheenStrip->SetVisibility(EVisibility::HitTestInvisible);
				PrimarySheenStrip->SetRenderTransform(FSlateRenderTransform(FShear2D(-0.32f, 0.0f), FVector2D(-90.0f + Eased * 520.0f, 0.0f)));
			}
			else
			{
				PrimarySheenStrip->SetVisibility(EVisibility::Collapsed);
			}
		}
	}

	// 2c. Showroom glowing pedestal ring gentle breath + MatchResult counter-rotating dual laurel rings
	if (ActiveScreen == EFoolUIScreen::CardShowroom && ShowroomHaloRing.IsValid() && !bReduced)
	{
		const float Pulse = 0.5f + 0.5f * FMath::Sin(UiAmbientTime * 2.1f);
		const float S = 0.97f + 0.05f * Pulse;
		ShowroomHaloRing->SetRenderTransform(FSlateRenderTransform(FScale2D(S, S)));
		ShowroomHaloRing->SetRenderOpacity(0.45f + 0.35f * Pulse);
	}
	if (ActiveScreen == EFoolUIScreen::MatchResult && !bReduced)
	{
		if (ResultLaurelOuter.IsValid())
		{
			ResultLaurelOuter->SetRenderTransform(FSlateRenderTransform(FQuat2D(UiAmbientTime * 0.12f)));
		}
		if (ResultLaurelInner.IsValid())
		{
			const float Breath = 0.98f + 0.03f * FMath::Sin(UiAmbientTime * 1.4f);
			ResultLaurelInner->SetRenderTransform(FSlateRenderTransform(Concatenate(FScale2D(Breath, Breath), FQuat2D(-UiAmbientTime * 0.18f))));
		}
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
				const float InAlpha = FMath::Clamp((1.75f - TurnBannerTimer) / 0.14f, 0.0f, 1.0f);
				const float OutAlpha = FMath::Clamp(TurnBannerTimer / 0.34f, 0.0f, 1.0f);
				const float Alpha = FMath::Min(InAlpha, OutAlpha);
				TurnBannerBorder->SetVisibility(Alpha > 0.02f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
				TurnBannerBorder->SetRenderOpacity(Alpha);
				const float SlideY = (1.0f - InAlpha) * -6.0f + (1.0f - OutAlpha) * -4.0f;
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
					FLinearColor(GetThemeAccent().R, GetThemeAccent().G, GetThemeAccent().B, 0.52f),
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
					FLinearColor(GetThemeAccent().R, GetThemeAccent().G, GetThemeAccent().B, 0.72f),
					FLinearColor(0.96f, 0.86f, 0.56f, 0.96f),
					Pulse));
			}
			else
			{
				const FLinearColor IdleRim = GetThemeBorderSubtle();
				ArenaPulseBorders[i]->SetBorderBackgroundColor(FLinearColor(IdleRim.R, IdleRim.G, IdleRim.B, 0.44f));
			}
		}

		// v1.4 Pooled SDF Placement Impact Ripples + Lead-Change Score Sheen Sweeps (0 RebuildUI, 0 PSOs)
		for (int32 i = 0; i < 3; ++i)
		{
			if (ArenaImpactRings[i].IsValid())
			{
				if (ArenaImpactTimers[i] > 0.0f && !bReduced)
				{
					ArenaImpactTimers[i] = FMath::Max(0.0f, ArenaImpactTimers[i] - DeltaSeconds);
					const float T = 1.0f - (ArenaImpactTimers[i] / 0.38f);
					const float Eased = 1.0f - FMath::Pow(1.0f - T, 2.6f);
					const float S = 1.00f + Eased * 0.035f;
					const float Alpha = (1.0f - Eased) * 0.90f;
					ArenaImpactRings[i]->SetVisibility(Alpha > 0.02f ? EVisibility::HitTestInvisible : EVisibility::Collapsed);
					ArenaImpactRings[i]->SetRenderOpacity(Alpha);
					ArenaImpactRings[i]->SetRenderTransform(FSlateRenderTransform(FScale2D(S, S)));
				}
				else
				{
					ArenaImpactTimers[i] = 0.0f;
					ArenaImpactRings[i]->SetVisibility(EVisibility::Collapsed);
				}
			}
			if (ArenaLeadSheens[i].IsValid())
			{
				if (ArenaLeadSheenTimers[i] > 0.0f && !bReduced)
				{
					ArenaLeadSheenTimers[i] = FMath::Max(0.0f, ArenaLeadSheenTimers[i] - DeltaSeconds);
					const float T = 1.0f - (ArenaLeadSheenTimers[i] / 0.46f);
					const float Eased = T * T * (3.0f - 2.0f * T);
					ArenaLeadSheens[i]->SetVisibility(EVisibility::HitTestInvisible);
					ArenaLeadSheens[i]->SetRenderOpacity(FMath::Sin(T * PI) * 0.85f);
					ArenaLeadSheens[i]->SetRenderTransform(FSlateRenderTransform(FShear2D(-0.30f, 0.0f), FVector2D(-70.0f + Eased * 440.0f, 0.0f)));
				}
				else
				{
					ArenaLeadSheenTimers[i] = 0.0f;
					ArenaLeadSheens[i]->SetVisibility(EVisibility::Collapsed);
				}
			}
		}

		// Natural Arched Tarot Hand Fan + smooth hover upright un-tilt, magnetic lift & neighbor Fan Parting (zero RebuildUI!)
		const int32 HandCount = FMath::Min(HandCardButtons.Num(), HandCardWrappers.Num());
		int32 ActiveFanIdx = -1;
		float ActiveFanWeight = 0.0f;
		for (int32 i = 0; i < HandCount; ++i)
		{
			if (!HandCardButtons[i].IsValid() || !HandCardWrappers[i].IsValid()) continue;
			const bool bHovered = HandCardButtons[i]->IsHovered();
			const bool bSelected = HandCardSelectedFlags.IsValidIndex(i) && HandCardSelectedFlags[i];
			const float TargetHover = bHovered ? 1.0f : 0.0f;
			HandCardHoverAnim[i] = bReduced
				? TargetHover
				: FMath::FInterpTo(HandCardHoverAnim[i], TargetHover, DeltaSeconds, 16.0f);
			if (HandCardHoverAnim[i] > ActiveFanWeight)
			{
				ActiveFanWeight = HandCardHoverAnim[i];
				ActiveFanIdx = i;
			}
			else if (bSelected && ActiveFanWeight < 0.65f)
			{
				ActiveFanWeight = 0.65f;
				ActiveFanIdx = i;
			}
		}
		for (int32 i = 0; i < HandCount; ++i)
		{
			if (!HandCardButtons[i].IsValid() || !HandCardWrappers[i].IsValid()) continue;
			const bool bSelected = HandCardSelectedFlags.IsValidIndex(i) && HandCardSelectedFlags[i];
			const float H = HandCardHoverAnim[i];
			const float BaseAngle = (!bReduced && HandCardBaseAngleDeg.IsValidIndex(i)) ? HandCardBaseAngleDeg[i] : 0.0f;
			const float BaseArcY = (!bReduced && HandCardBaseArcY.IsValidIndex(i)) ? HandCardBaseArcY[i] : 0.0f;
			const float AngleDeg = bSelected ? 0.0f : FMath::Lerp(BaseAngle, 0.0f, H);
			const float SelectedBreathY = (bSelected && !bReduced) ? (FMath::Sin(UiAmbientTime * 3.2f) * 2.4f - 4.0f) : 0.0f;
			const float LiftY = (bSelected ? (-10.0f * H + SelectedBreathY) : FMath::Lerp(BaseArcY, -20.0f, H));
			const float Scale = bSelected ? (1.035f + 0.045f * H) : (1.0f + 0.085f * H);
			float PartX = 0.0f;
			if (!bReduced && ActiveFanIdx >= 0 && i != ActiveFanIdx && ActiveFanWeight > 0.05f)
			{
				const float DistDecay = 1.0f / static_cast<float>(FMath::Max(1, FMath::Abs(i - ActiveFanIdx)));
				PartX = (i < ActiveFanIdx ? -8.5f : 8.5f) * ActiveFanWeight * DistDecay;
			}

			if (FMath::Abs(PartX) > 0.05f || FMath::Abs(LiftY) > 0.05f || FMath::Abs(Scale - 1.0f) > 0.001f || FMath::Abs(AngleDeg) > 0.05f)
			{
				const FMatrix2x2 RotScale = Concatenate(FScale2D(Scale, Scale), FQuat2D(FMath::DegreesToRadians(AngleDeg)));
				HandCardWrappers[i]->SetRenderTransform(FSlateRenderTransform(RotScale, FVector2D(PartX, LiftY)));
			}
			else
			{
				HandCardWrappers[i]->SetRenderTransform(TOptional<FSlateRenderTransform>());
			}
		}

		// Sync hovered OR keyboard/gamepad-focused battle arena column to live 3D TabletopStage plaque glow, warm spotlight & subtle camera focus!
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
			const int32 EffectiveFocus = (HoveredArena >= 0) ? HoveredArena : ((SelectedHandCardId >= 0 || bUsingGamepadInput) ? FocusedArenaIndex : -1);
			TabletopStage->SetInteractiveArenaFocus(EffectiveFocus, SelectedHandCardId >= 0);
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
						View.bLowTimeWarning ? FLinearColor(0.45f, 0.14f, 0.14f, 0.92f) : GetThemeGlassDark(0.92f));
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
	TriggerGamepadRumble(0.16f, 0.06f, false, true);
	if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
	{
		UpdateOnboardingCoachProgress(MatchSub->GetPlayerVisibleView());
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
		TriggerGamepadRumble(0.38f, 0.11f, true, true);
		if (ArenaIndex >= 0 && ArenaIndex < 3)
		{
			ArenaImpactTimers[ArenaIndex] = 0.38f;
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
		TriggerGamepadRumble(0.28f, 0.09f, true, false);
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
		ShowToast(FString::Printf(TEXT("请先选中 1 张手牌，再点击「换牌」或按 %s 替换（换牌不可撤回）"),
			*GetSwapKeyLabelForPreset(GetActiveKeybindPreset())), kColGold);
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
		TriggerGamepadRumble(0.24f, 0.08f, false, true);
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
			TriggerGamepadRumble(View.FinalResult.Outcome == EFoolMatchOutcome::PlayerWin ? 0.72f : 0.40f, 0.28f, true, true);
		}
		else
		{
			if (TabletopStage.IsValid())
			{
				TabletopStage->TriggerArenaBurst(-1, false);
			}
			TriggerGamepadRumble(0.50f, 0.16f, true, true);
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
	if (Modal == EFoolUIModal::BattleLog)
	{
		BattleLogTurnFilter = 0;
	}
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
	if (ActiveModal == EFoolUIModal::CardInspect)
	{
		ActiveModal = ModalBeforeInspect;
		ModalBeforeInspect = EFoolUIModal::None;
		InspectCardId = -1;
		if (UFoolCardsAudioSubsystem* Audio = GetAudioSub())
		{
			Audio->PlayCue(EFoolAudioCue::UIButtonClick);
		}
		RebuildUI();
		return;
	}
	const bool bWasPausedModal = (ActiveModal == EFoolUIModal::PauseAndSettings);
	ActiveModal = EFoolUIModal::None;
	ModalBeforeInspect = EFoolUIModal::None;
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
		if (ActiveTrialIndex >= 0)
		{
			StartFateTrialFromUI(ActiveTrialIndex);
		}
		else if (bCurrentMatchIsDaily)
		{
			StartDailyChallengeFromUI();
		}
		else
		{
			StartNewMatchFromUI(false, 0);
		}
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

// P1 Minimum Keyboard Main Flow + FR-021 Keyboard Enhanced & XInput Gamepad Full Navigation
FReply UFoolCardsRootWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	const FKey Key = InKeyEvent.GetKey();
	const bool bGamepadKey = Key.IsGamepadKey();
	if (bGamepadKey != bUsingGamepadInput && (bGamepadKey || Key == EKeys::Escape || Key == EKeys::Enter || Key == EKeys::SpaceBar || Key == EKeys::Q || Key == EKeys::W || Key == EKeys::E))
	{
		bUsingGamepadInput = bGamepadKey;
	}

	const bool bBack = (Key == EKeys::Escape || Key == EKeys::Gamepad_FaceButton_Right);
	const bool bAccept = (Key == EKeys::Enter || Key == EKeys::Gamepad_FaceButton_Bottom);
	const bool bLeft = (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left || Key == EKeys::Gamepad_LeftShoulder);
	const bool bRight = (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right || Key == EKeys::Gamepad_RightShoulder);
	const bool bUp = (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up);
	const bool bDown = (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down);

	// 1. Secondary Confirm Dialog priority
	if (PendingConfirm != EFoolUIConfirmKind::None)
	{
		if (bBack)
		{
			HandleConfirmCancelled();
			return FReply::Handled();
		}
		if (bAccept || Key == EKeys::SpaceBar)
		{
			HandleConfirmAccepted();
			return FReply::Handled();
		}
		return FReply::Handled();
	}

	// 2. Active Modal priority (including LB/RB tab/filter cycling for mouse-free navigation!)
	if (ActiveModal != EFoolUIModal::None)
	{
		if (bBack)
		{
			HandleCloseModal();
			return FReply::Handled();
		}
		if (ActiveModal == EFoolUIModal::CareerVault && (bLeft || bRight))
		{
			const int32 Delta = bRight ? 1 : -1;
			CareerTabIndex = (CareerTabIndex + Delta + 4) % 4;
			if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
			RebuildUI();
			return FReply::Handled();
		}
		if (ActiveModal == EFoolUIModal::BattleLog && (bLeft || bRight))
		{
			const int32 Delta = bRight ? 1 : -1;
			BattleLogTurnFilter = (BattleLogTurnFilter + Delta + 5) % 5;
			if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
			RebuildUI();
			return FReply::Handled();
		}
		if (ActiveModal == EFoolUIModal::DeckTracker && (bLeft || bRight))
		{
			const int32 Delta = bRight ? 1 : -1;
			DeckTrackerFilterIndex = (DeckTrackerFilterIndex + Delta + 4) % 4;
			if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
			RebuildUI();
			return FReply::Handled();
		}
		if (ActiveModal == EFoolUIModal::CardInspect && (Key == EKeys::C || Key == EKeys::Gamepad_FaceButton_Top))
		{
			if (ActiveScreen != EFoolUIScreen::Battle)
			{
				OpenCardShowroom(InspectCardId);
			}
			return FReply::Handled();
		}
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	// 3. Main Menu keyboard & gamepad shortcuts
	if (ActiveScreen == EFoolUIScreen::MainMenu)
	{
		if (bUp || bDown || Key == EKeys::Tab)
		{
			const int32 Delta = (bUp || (Key == EKeys::Tab && InKeyEvent.IsShiftDown())) ? -1 : 1;
			MenuFocusIndex = (MenuFocusIndex + Delta + 8) % 8;
			if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::CardSelect);
			RebuildUI();
			return FReply::Handled();
		}
		if (bAccept)
		{
			switch (MenuFocusIndex)
			{
			case 1: StartDailyChallengeFromUI(); break;
			case 2: OpenFateTrials(); break;
			case 3: StartGuidedTutorialMatchFromUI(); break;
			case 4: OpenCardShowroom(ShowroomSelectedCardId); break;
			case 5: OpenCareerVault(0); break;
			case 6: HandleOpenModal(EFoolUIModal::HandGuide); break;
			case 7: HandleOpenModal(EFoolUIModal::PauseAndSettings); break;
			default: ActiveTrialIndex = -1; bOnboardingCoachActive = false; StartNewMatchFromUI(false, 0); break;
			}
			return FReply::Handled();
		}
		if (Key == EKeys::T) { StartDailyChallengeFromUI(); return FReply::Handled(); }
		if (Key == EKeys::P) { OpenFateTrials(); return FReply::Handled(); }
		if (Key == EKeys::G) { StartGuidedTutorialMatchFromUI(); return FReply::Handled(); }
		if (Key == EKeys::C || Key == EKeys::Gamepad_FaceButton_Left) { OpenCardShowroom(ShowroomSelectedCardId); return FReply::Handled(); }
		if (Key == EKeys::V || Key == EKeys::Gamepad_FaceButton_Top) { OpenCareerVault(0); return FReply::Handled(); }
		if (Key == EKeys::H) { HandleOpenModal(EFoolUIModal::HandGuide); return FReply::Handled(); }
		if (Key == EKeys::Gamepad_Special_Right) { HandleOpenModal(EFoolUIModal::PauseAndSettings); return FReply::Handled(); }
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	// 3B. 55-Card Showroom keyboard & gamepad shortcuts
	if (ActiveScreen == EFoolUIScreen::CardShowroom)
	{
		if (bBack)
		{
			OpenMainMenu();
			return FReply::Handled();
		}
		if (Key == EKeys::F || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Top)
		{
			ToggleShowroomFlip();
			return FReply::Handled();
		}
		if (Key == EKeys::A || Key == EKeys::Gamepad_FaceButton_Left)
		{
			ToggleShowroomAutoTurntable();
			return FReply::Handled();
		}
		if (Key == EKeys::Gamepad_LeftShoulder || Key == EKeys::Gamepad_RightShoulder)
		{
			const int32 Delta = (Key == EKeys::Gamepad_RightShoulder) ? 1 : -1;
			ShowroomFilterIndex = (ShowroomFilterIndex + Delta + 7) % 7;
			const TArray<int32> NextIds = GetFilteredShowroomCardIds();
			if (NextIds.Num() > 0) { SelectShowroomCard(NextIds[0]); }
			else { RebuildUI(); }
			return FReply::Handled();
		}
		if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left) { StepShowroomCard(-1); return FReply::Handled(); }
		if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right) { StepShowroomCard(1); return FReply::Handled(); }
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	// 4. Match Result keyboard & gamepad shortcuts
	if (ActiveScreen == EFoolUIScreen::MatchResult)
	{
		if (bAccept || Key == EKeys::SpaceBar)
		{
			if (ActiveTrialIndex >= 0) StartFateTrialFromUI(ActiveTrialIndex);
			else if (bCurrentMatchIsDaily) StartDailyChallengeFromUI();
			else { ActiveTrialIndex = -1; bOnboardingCoachActive = false; StartNewMatchFromUI(false, 0); }
			return FReply::Handled();
		}
		if (Key == EKeys::L || Key == EKeys::Gamepad_FaceButton_Left)
		{
			HandleOpenModal(EFoolUIModal::BattleLog);
			return FReply::Handled();
		}
		if (Key == EKeys::V || Key == EKeys::Gamepad_FaceButton_Top)
		{
			OpenCareerVault(ActiveTrialIndex >= 0 ? 3 : 0);
			return FReply::Handled();
		}
		if (bBack)
		{
			OpenMainMenu();
			return FReply::Handled();
		}
		return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	}

	// 5. Battle Tabletop P1 Keyboard Main Flow + FR-021 Arrow/Tab/Gamepad/Keybind-Preset Navigation
	if (ActiveScreen == EFoolUIScreen::Battle)
	{
		if (bBack)
		{
			if (bDraggingHandCard)
			{
				bDraggingHandCard = false;
				PendingDragHandCardId = -1;
				DragHoverArenaIndex = -1;
				RebuildUI();
			}
			else if (SelectedHandCardId >= 0)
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

		// Left/Right/LB/RB cycles sorted display hand selection cleanly without requiring number keys
		if (bLeft || bRight)
		{
			if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
			{
				const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
				const TArray<FFoolCardInstanceUE> DisplayHand = SortPlayerHandForDisplay(View.PlayerHand, GetActiveHandSortMode());
				const int32 N = DisplayHand.Num();
				if (N > 0)
				{
					int32 CurIdx = -1;
					for (int32 i = 0; i < N; ++i)
					{
						if (DisplayHand[i].CardId == SelectedHandCardId) { CurIdx = i; break; }
					}
					const int32 NextIdx = (CurIdx < 0)
						? (bRight ? 0 : N - 1)
						: ((CurIdx + (bRight ? 1 : -1) + N) % N);
					HandleSelectHandCard(DisplayHand[NextIdx].CardId);
				}
			}
			return FReply::Handled();
		}

		// Up/Down/Tab/LT/RT shifts focused target arena (0/1/2)
		if (bUp || bDown || Key == EKeys::Tab || Key == EKeys::Gamepad_LeftTrigger || Key == EKeys::Gamepad_RightTrigger)
		{
			const int32 Delta = (bUp || Key == EKeys::Gamepad_LeftTrigger || (Key == EKeys::Tab && InKeyEvent.IsShiftDown())) ? -1 : 1;
			FocusedArenaIndex = (FocusedArenaIndex + Delta + 3) % 3;
			if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::CardSelect);
			TriggerGamepadRumble(0.12f, 0.04f, false, true);
			RebuildUI();
			return FReply::Handled();
		}

		// Enter / Gamepad A places selected card directly into FocusedArenaIndex
		if (bAccept && SelectedHandCardId >= 0)
		{
			HandlePlaceSelectedCardInArena(FocusedArenaIndex);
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
					const TArray<FFoolCardInstanceUE> DisplayHand = SortPlayerHandForDisplay(View.PlayerHand, GetActiveHandSortMode());
					if (Idx < DisplayHand.Num())
					{
						HandleSelectHandCard(DisplayHand[Idx].CardId);
					}
				}
				return FReply::Handled();
			}
		}

		const int32 Preset = GetActiveKeybindPreset();
		const FKey Arena0Key = (Preset == 1) ? EKeys::A : (Preset == 2 ? EKeys::U : EKeys::Q);
		const FKey Arena1Key = (Preset == 1) ? EKeys::S : (Preset == 2 ? EKeys::I : EKeys::W);
		const FKey Arena2Key = (Preset == 1) ? EKeys::D : (Preset == 2 ? EKeys::O : EKeys::E);
		const FKey UndoKey   = (Preset == 1) ? EKeys::X : (Preset == 2 ? EKeys::J : EKeys::Z);
		const FKey SwapKey   = (Preset == 1) ? EKeys::F : (Preset == 2 ? EKeys::K : EKeys::R);
		const FKey SortKey   = (Preset == 1) ? EKeys::C : (Preset == 2 ? EKeys::Y : EKeys::S);
		const FKey DeckKey   = (Preset == 1) ? EKeys::V : EKeys::D;
		const FKey LogKey    = (Preset == 2) ? EKeys::B : EKeys::L;

		if (Key == Arena0Key) { FocusedArenaIndex = 0; HandlePlaceSelectedCardInArena(0); return FReply::Handled(); }
		if (Key == Arena1Key) { FocusedArenaIndex = 1; HandlePlaceSelectedCardInArena(1); return FReply::Handled(); }
		if (Key == Arena2Key) { FocusedArenaIndex = 2; HandlePlaceSelectedCardInArena(2); return FReply::Handled(); }
		if (Key == UndoKey || Key == EKeys::Gamepad_FaceButton_Left) { HandleUndoLastCard(); return FReply::Handled(); }
		if (Key == SwapKey || Key == EKeys::Gamepad_RightThumbstick) { HandleSwapSelectedCard(); return FReply::Handled(); }
		if (Key == SortKey || Key == EKeys::Gamepad_LeftThumbstick) { CycleHandSortMode(); return FReply::Handled(); }
		if (Key == EKeys::G) { ToggleOnboardingCoach(); return FReply::Handled(); }
		if (Key == EKeys::SpaceBar || Key == EKeys::Gamepad_Special_Right) { HandleEndTurnPressed(false); return FReply::Handled(); }
		if (Key == DeckKey || Key == EKeys::Gamepad_Special_Left) { HandleOpenModal(EFoolUIModal::DeckTracker); return FReply::Handled(); }
		if (Key == LogKey) { HandleOpenModal(EFoolUIModal::BattleLog); return FReply::Handled(); }
		if (Key == EKeys::H || Key == EKeys::Gamepad_FaceButton_Top) { HandleOpenModal(EFoolUIModal::HandGuide); return FReply::Handled(); }
		if (Key == EKeys::I && Preset != 2 && SelectedHandCardId >= 0) { OpenCardInspectLoupe(SelectedHandCardId); return FReply::Handled(); }
	}

	return Super::NativeOnKeyDown(InGeometry, InKeyEvent);
}

FReply UFoolCardsRootWidget::NativeOnAnalogValueChanged(const FGeometry& InGeometry, const FAnalogInputEvent& InAnalogEvent)
{
	const FKey Key = InAnalogEvent.GetKey();
	const float Val = InAnalogEvent.GetAnalogValue();
	constexpr float kDeadzone = 0.52f;

	if (FMath::Abs(Val) < kDeadzone)
	{
		return Super::NativeOnAnalogValueChanged(InGeometry, InAnalogEvent);
	}
	if (AnalogStickRepeatCooldown > 0.0f)
	{
		return FReply::Handled();
	}

	FKey SyntheticDirKey;
	if (Key == EKeys::Gamepad_LeftX)
	{
		SyntheticDirKey = (Val > 0.0f) ? EKeys::Gamepad_DPad_Right : EKeys::Gamepad_DPad_Left;
	}
	else if (Key == EKeys::Gamepad_LeftY)
	{
		SyntheticDirKey = (Val > 0.0f) ? EKeys::Gamepad_DPad_Up : EKeys::Gamepad_DPad_Down;
	}
	else
	{
		return Super::NativeOnAnalogValueChanged(InGeometry, InAnalogEvent);
	}

	bUsingGamepadInput = true;
	AnalogStickRepeatCooldown = 0.22f;
	const FKeyEvent SyntheticEvent(SyntheticDirKey, FModifierKeysState(), InAnalogEvent.GetUserIndex(), false, 0, 0);
	return NativeOnKeyDown(InGeometry, SyntheticEvent);
}

FReply UFoolCardsRootWidget::NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// Track potential left-button drag from any Battle hand card without swallowing normal clicks!
	if (ActiveScreen == EFoolUIScreen::Battle && ActiveModal == EFoolUIModal::None
		&& PendingConfirm == EFoolUIConfirmKind::None && InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		if (UFoolCardsMatchSubsystem* MatchSub = GetMatchSub())
		{
			const FFoolPlayerVisibleViewUE View = MatchSub->GetPlayerVisibleView();
			if (View.Phase == EFoolMatchPhase::PlayerAction && !View.bPaused)
			{
				const TArray<FFoolCardInstanceUE> DisplayHand = SortPlayerHandForDisplay(View.PlayerHand, GetActiveHandSortMode());
				const FVector2D ScreenPos = InMouseEvent.GetScreenSpacePosition();
				for (int32 i = 0; i < HandCardWrappers.Num() && i < DisplayHand.Num(); ++i)
				{
					if (HandCardWrappers[i].IsValid() && HandCardWrappers[i]->GetCachedGeometry().IsUnderLocation(ScreenPos))
					{
						PendingDragHandCardId = DisplayHand[i].CardId;
						DragStartScreenPos = ScreenPos;
						DragCurrentScreenPos = ScreenPos;
						break;
					}
				}
			}
		}
	}
	return FReply::Unhandled();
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
	// v1.3 Subtle cursor-driven tilt & sweeping specular sheen inside CardInspect Loupe
	if (ActiveModal == EFoolUIModal::CardInspect && InspectCardFrame.IsValid())
	{
		const FVector2D LocalPos = InGeometry.AbsoluteToLocal(InMouseEvent.GetScreenSpacePosition());
		const FVector2D Size = InGeometry.GetLocalSize();
		if (Size.X > 10.0f && Size.Y > 10.0f)
		{
			const bool bReduced = GetSettingsSub() ? GetSettingsSub()->GetSettings().bReducedMotion : false;
			if (!bReduced)
			{
				InspectCursorNorm = FVector2D(
					FMath::Clamp((LocalPos.X / Size.X) * 2.0f - 1.0f, -1.0f, 1.0f),
					FMath::Clamp((LocalPos.Y / Size.Y) * 2.0f - 1.0f, -1.0f, 1.0f));
				const float TiltDeg = InspectCursorNorm.X * 2.6f;
				const float ShiftX = InspectCursorNorm.X * 4.0f;
				const float ShiftY = InspectCursorNorm.Y * 3.0f;
				InspectCardFrame->SetRenderTransform(FSlateRenderTransform(FQuat2D(FMath::DegreesToRadians(TiltDeg)), FVector2D(ShiftX, ShiftY)));
				if (InspectSheenStrip.IsValid())
				{
					InspectSheenStrip->SetVisibility(EVisibility::HitTestInvisible);
					InspectSheenStrip->SetRenderTransform(FSlateRenderTransform(FShear2D(-0.28f, 0.0f), FVector2D(90.0f + InspectCursorNorm.X * 135.0f, 0.0f)));
				}
			}
		}
	}

	if (bDraggingShowroomCard && ActiveScreen == EFoolUIScreen::CardShowroom && TabletopStage.IsValid())
	{
		const FVector2D CurPos = InMouseEvent.GetScreenSpacePosition();
		const FVector2D Delta = CurPos - LastShowroomDragPos;
		LastShowroomDragPos = CurPos;
		TabletopStage->AddShowroomDragRotation(Delta.X * 0.52f, -Delta.Y * 0.28f);
		return FReply::Handled();
	}

	// Battle Drag-and-Drop Card Play (PRD §2.1 enhancement)
	if (ActiveScreen == EFoolUIScreen::Battle && PendingDragHandCardId >= 0)
	{
		const FVector2D CurPos = InMouseEvent.GetScreenSpacePosition();
		if (!bDraggingHandCard && InMouseEvent.IsMouseButtonDown(EKeys::LeftMouseButton))
		{
			if (FVector2D::Distance(CurPos, DragStartScreenPos) > 12.0f)
			{
				bDraggingHandCard = true;
				SelectedHandCardId = PendingDragHandCardId;
				DragCurrentScreenPos = CurPos;
				RebuildUI();
				return FReply::Handled().CaptureMouse(TakeWidget());
			}
		}
		else if (bDraggingHandCard)
		{
			DragCurrentScreenPos = CurPos;
			int32 HitArena = -1;
			for (int32 a = 0; a < 3; ++a)
			{
				if (ArenaColumnWidgets[a].IsValid() && ArenaColumnWidgets[a]->GetCachedGeometry().IsUnderLocation(CurPos))
				{
					HitArena = a;
					break;
				}
			}
			DragHoverArenaIndex = HitArena;
			if (HitArena >= 0) FocusedArenaIndex = HitArena;
			UpdateDragTetherDots(InGeometry);

			if (DragGhostBorder.IsValid())
			{
				const FVector2D LocalPos = InGeometry.AbsoluteToLocal(CurPos);
				DragGhostBorder->SetVisibility(EVisibility::HitTestInvisible);
				DragGhostBorder->SetRenderTransform(FSlateRenderTransform(LocalPos - FVector2D(46.0f, 67.0f)));
				if (DragGhostHintText.IsValid())
				{
					if (HitArena >= 0 && GetMatchSub())
					{
						const FFoolPlacementPreviewUE Pv = GetMatchSub()->SimulatePlacementPreview(SelectedHandCardId, HitArena);
						DragGhostHintText->SetText(FText::FromString(Pv.bLegal
							? FString::Printf(TEXT("松开投入 [%s]  %+d 分"), *GetArenaKeyLabelForPreset(GetActiveKeybindPreset(), HitArena), Pv.ScoreDelta)
							: FString::Printf(TEXT("不可投入：%s"), *TranslateActionError(Pv.Error))));
						DragGhostHintText->SetColorAndOpacity(Pv.bLegal ? kColGold : kColWarning);
					}
					else
					{
						DragGhostHintText->SetText(FText::FromString(TEXT("拖至左/中/右场松开出牌")));
						DragGhostHintText->SetColorAndOpacity(kColCyan);
					}
				}
			}
			return FReply::Handled();
		}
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
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const bool bWasDragging = bDraggingHandCard;
		const int32 DropArena = DragHoverArenaIndex;
		bDraggingHandCard = false;
		PendingDragHandCardId = -1;
		DragHoverArenaIndex = -1;
		for (int32 i = 0; i < 8; ++i)
		{
			if (DragTetherDots[i].IsValid()) DragTetherDots[i]->SetVisibility(EVisibility::Collapsed);
		}
		if (bWasDragging)
		{
			if (DropArena >= 0 && SelectedHandCardId >= 0)
			{
				HandlePlaceSelectedCardInArena(DropArena);
			}
			else
			{
				RebuildUI();
			}
			return FReply::Handled().ReleaseMouseCapture();
		}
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
	MainMenuAstrolabeOuter.Reset();
	MainMenuAstrolabeInner.Reset();
	ResultLaurelOuter.Reset();
	ResultLaurelInner.Reset();
	ShowroomHaloRing.Reset();
	PrimarySheenStrip.Reset();
	InspectSheenStrip.Reset();
	InspectCardFrame.Reset();
	ToastStripBorder.Reset();
	TurnBannerBorder.Reset();
	TurnBannerText.Reset();
	EndTurnPulseBorder.Reset();
	TimerBannerText.Reset();
	TimerBannerBorder.Reset();
	DragGhostBorder.Reset();
	DragGhostHintText.Reset();
	for (int32 d = 0; d < 8; ++d)
	{
		DragTetherDots[d].Reset();
	}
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
		ArenaImpactRings[i].Reset();
		ArenaLeadSheens[i].Reset();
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
		.OnMouseButtonDown_Lambda([this, CardId](const FGeometry&, const FPointerEvent& MouseEvent) -> FReply
		{
			if (CardId >= 0 && MouseEvent.GetEffectingButton() == EKeys::RightMouseButton
				&& ActiveScreen != EFoolUIScreen::CardShowroom && PendingConfirm == EFoolUIConfirmKind::None)
			{
				OpenCardInspectLoupe(CardId);
				return FReply::Handled();
			}
			return FReply::Unhandled();
		})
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
		// Theme-tinted theater atmospheric glaze letting the lit 3D Blender Tabletop + 5 Floating 3D Tarot Cards shine!
		MenuOverlay->AddSlot()
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(GetThemeScrim(0.24f))
		];
		// v1.3 Procedural GPU SDF Celestial Astrolabe Dual Rings (0 textures / 0 PSOs / counter-rotating via NativeTick)
		const FLinearColor AstrolabeGold = GetThemeGoldBorder(true);
		const FLinearColor AstrolabeSub = GetThemeAccent();
		MenuOverlay->AddSlot()
		.HAlign(HAlign_Right)
		.VAlign(VAlign_Center)
		.Padding(FMargin(0.f, 0.f, 195.f, 20.f))
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SAssignNew(MainMenuAstrolabeOuter, SBorder)
				.Visibility(EVisibility::HitTestInvisible)
				.RenderTransformPivot(FVector2D(0.5f, 0.5f))
				.BorderImage(GetRoundedBrush(FLinearColor::Transparent, 285.0f, FLinearColor(AstrolabeGold.R, AstrolabeGold.G, AstrolabeGold.B, 0.24f), 1.4f))
				.BorderBackgroundColor(FLinearColor::White)
				[
					SNew(SBox).WidthOverride(570.f).HeightOverride(570.f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0, -6, 0, 0))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("◆"))).Font(FontRegular(10)).ColorAndOpacity(FLinearColor(AstrolabeGold.R, AstrolabeGold.G, AstrolabeGold.B, 0.65f))
						]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0, 0, 0, -6))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("◆"))).Font(FontRegular(10)).ColorAndOpacity(FLinearColor(AstrolabeGold.R, AstrolabeGold.G, AstrolabeGold.B, 0.65f))
						]
						+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Center).Padding(FMargin(-5, 0, 0, 0))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("✦"))).Font(FontRegular(10)).ColorAndOpacity(FLinearColor(AstrolabeSub.R, AstrolabeSub.G, AstrolabeSub.B, 0.62f))
						]
						+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Center).Padding(FMargin(0, 0, -5, 0))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("✦"))).Font(FontRegular(10)).ColorAndOpacity(FLinearColor(AstrolabeSub.R, AstrolabeSub.G, AstrolabeSub.B, 0.62f))
						]
					]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SAssignNew(MainMenuAstrolabeInner, SBorder)
				.Visibility(EVisibility::HitTestInvisible)
				.RenderTransformPivot(FVector2D(0.5f, 0.5f))
				.BorderImage(GetRoundedBrush(FLinearColor(AstrolabeGold.R, AstrolabeGold.G, AstrolabeGold.B, 0.03f), 210.0f, FLinearColor(AstrolabeSub.R, AstrolabeSub.G, AstrolabeSub.B, 0.28f), 1.0f))
				.BorderBackgroundColor(FLinearColor::White)
				[
					SNew(SBox).WidthOverride(420.f).HeightOverride(420.f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0, -5, 0, 0))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("✦"))).Font(FontRegular(9)).ColorAndOpacity(FLinearColor(AstrolabeGold.R, AstrolabeGold.G, AstrolabeGold.B, 0.58f))
						]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0, 0, 0, -5))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("✦"))).Font(FontRegular(9)).ColorAndOpacity(FLinearColor(AstrolabeGold.R, AstrolabeGold.G, AstrolabeGold.B, 0.58f))
						]
					]
				]
			]
		];
	}

	const UFoolCardsCareerSubsystem* CareerSub = GetCareerSub();
	const FFoolCardsCareerData CareerSnapshot = CareerSub ? CareerSub->GetCareerData() : FFoolCardsCareerData{};
	const int32 UnlockedHandsCount = CareerSub ? CareerSub->GetUnlockedHandRankCount() : 0;
	const int32 UnlockedAchCount = CareerSub ? CareerSub->GetUnlockedAchievementCount() : 0;
	const int32 TotalTrialStars = CareerSub ? CareerSub->GetTotalTrialStars() : 0;
	const int32 MaxTrialStars = UFoolCardsCareerSubsystem::GetMaxTrialStars();
	const int32 TodayDateKey = UFoolCardsCareerSubsystem::GetTodayDailyChallengeDateKey();
	const bool bDailyDone = CareerSub && CareerSub->HasCompletedDailyChallenge(TodayDateKey);
	const bool bDailyWon = CareerSub && CareerSub->HasWonDailyChallenge(TodayDateKey);
	const FString DailyBtnLabel = bDailyWon
		? FString::Printf(TEXT("✓ 今日命运挑战已胜 · %02d/%02d [T]"), (TodayDateKey / 100) % 100, TodayDateKey % 100)
		: (bDailyDone
			? FString::Printf(TEXT("✦ 今日命运挑战再战 · %02d/%02d [T]"), (TodayDateKey / 100) % 100, TodayDateKey % 100)
			: FString::Printf(TEXT("✦ 今日命运挑战 · %02d/%02d（标准 AI）[T]"), (TodayDateKey / 100) % 100, TodayDateKey % 100));
	const FString CareerSummaryLine = (CareerSnapshot.TotalMatches > 0)
		? FString::Printf(TEXT("生涯：%d胜/%d局（%.0f%%）· 图鉴 %d/10 · 成就 %d/8 · 试炼 %d/%d★"),
			CareerSnapshot.TotalWins, CareerSnapshot.TotalMatches,
			100.0f * static_cast<float>(CareerSnapshot.TotalWins) / static_cast<float>(CareerSnapshot.TotalMatches),
			UnlockedHandsCount, UnlockedAchCount, TotalTrialStars, MaxTrialStars)
		: TEXT("v1.4：6 大命运试炼 · 4 步实战导览 · 手牌排序 · 键位预设 · 3 主题联动");

	const int32 CurTheme = GetActiveThemeIndex();
	const FLinearColor ThemeAccent = GetThemeAccent();
	const FLinearColor ThemeGoldRim = GetThemeGoldBorder(false);
	const FLinearColor ThemeGlass = GetThemeGlassDark(0.86f);
	const FLinearColor ThemePillLead = GetThemePillLead();
	const FLinearColor ThemePillDark = GetThemePillDark();
	auto SetQuickTheme = [this](int32 NewTheme)
	{
		if (UFoolCardsSettingsSubsystem* Sub = GetSettingsSub())
		{
			FFoolCardsUserSettingsData Next = Sub->GetSettings();
			Next.TabletopThemeIndex = FMath::Clamp(NewTheme, 0, 2);
			Sub->ApplyAndSaveSettings(Next, false);
		}
		if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
	};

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
					.BorderImage(bUseLive3D ? GetRoundedBrush(ThemeGlass, 14.0f, ThemeGoldRim, 1.5f) : WhiteBrush())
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
								.BorderBackgroundColor(GetThemeGoldBorder(true))
								.Padding(FMargin(2.0f))
								[
									SNew(SBorder)
									.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.96f), 10.0f))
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
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
									[
										SNew(STextBlock)
										.Text(FText::FromString(bUseLive3D
											? TEXT("命运剧场 · 2.5D 实景牌桌（v1.4）")
											: TEXT("命运剧场 · 策略卡牌（v1.4）")))
										.Font(FontBold(12))
										.ColorAndOpacity(ThemeAccent)
									]
									// One-click theme swatch dots right on MainMenu header
									+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(4, 0))
									[
										SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(FMargin(2))
										.OnClicked_Lambda([SetQuickTheme]() { SetQuickTheme(0); return FReply::Handled(); })
										[
											SNew(SBox).WidthOverride(13.f).HeightOverride(13.f)
											[
												SNew(SBorder).BorderImage(GetRoundedBrush(FLinearColor(0.24f, 0.84f, 0.82f, 1.0f), 6.5f, CurTheme == 0 ? kColGold : FLinearColor(1,1,1,0.28f), CurTheme == 0 ? 1.8f : 0.8f)).BorderBackgroundColor(FLinearColor::White)
											]
										]
									]
									+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(2, 0))
									[
										SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(FMargin(2))
										.OnClicked_Lambda([SetQuickTheme]() { SetQuickTheme(1); return FReply::Handled(); })
										[
											SNew(SBox).WidthOverride(13.f).HeightOverride(13.f)
											[
												SNew(SBorder).BorderImage(GetRoundedBrush(FLinearColor(0.92f, 0.30f, 0.42f, 1.0f), 6.5f, CurTheme == 1 ? kColGold : FLinearColor(1,1,1,0.28f), CurTheme == 1 ? 1.8f : 0.8f)).BorderBackgroundColor(FLinearColor::White)
											]
										]
									]
									+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(2, 0))
									[
										SNew(SButton).ButtonStyle(FCoreStyle::Get(), "NoBorder").ContentPadding(FMargin(2))
										.OnClicked_Lambda([SetQuickTheme]() { SetQuickTheme(2); return FReply::Handled(); })
										[
											SNew(SBox).WidthOverride(13.f).HeightOverride(13.f)
											[
												SNew(SBorder).BorderImage(GetRoundedBrush(FLinearColor(0.24f, 0.88f, 0.58f, 1.0f), 6.5f, CurTheme == 2 ? kColGold : FLinearColor(1,1,1,0.28f), CurTheme == 2 ? 1.8f : 0.8f)).BorderBackgroundColor(FLinearColor::White)
											]
										]
									]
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
							.BorderImage(GetRoundedBrush(ThemeGlass, 8.0f, GetThemeBorderSubtle(), 1.0f))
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
										MenuDiff == EFoolAIDifficulty::Casual ? ThemePillLead : ThemePillDark,
										MenuDiff == EFoolAIDifficulty::Casual ? kColGold : kColTextMain,
										12, FMargin(6, 5), true,
										FOnClicked::CreateLambda([SetMenuDifficulty]() { SetMenuDifficulty(EFoolAIDifficulty::Casual); return FReply::Handled(); }))
								]
								+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(2, 0))
								[
									MakeStyledButton(TEXT("标准 AI"),
										MenuDiff == EFoolAIDifficulty::Standard ? ThemePillLead : ThemePillDark,
										MenuDiff == EFoolAIDifficulty::Standard ? kColGold : kColTextMain,
										12, FMargin(6, 5), true,
										FOnClicked::CreateLambda([SetMenuDifficulty]() { SetMenuDifficulty(EFoolAIDifficulty::Standard); return FReply::Handled(); }))
								]
								+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(2, 0))
								[
									MakeStyledButton(TEXT("专家 AI"),
										MenuDiff == EFoolAIDifficulty::Master ? ThemePillLead : ThemePillDark,
										MenuDiff == EFoolAIDifficulty::Master ? kColGold : kColTextMain,
										12, FMargin(6, 5), true,
										FOnClicked::CreateLambda([SetMenuDifficulty]() { SetMenuDifficulty(EFoolAIDifficulty::Master); return FReply::Handled(); }))
								]
							]
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SNew(SBox).WidthOverride(350)
						[
							MakePrimarySheenButton(
								TEXT("开始单人对局   [Enter]"),
								18, FMargin(18, 11),
								FOnClicked::CreateLambda([this]() { ActiveTrialIndex = -1; bOnboardingCoachActive = false; StartNewMatchFromUI(false, 0); return FReply::Handled(); }))
						]
					]
					// v1.2 Offline Daily Fate Seed Challenge (zero network, deterministic YYYYMMDD seed)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 7))
					[
						SNew(SBox).WidthOverride(350)
						[
							MakeStyledButton(
								DailyBtnLabel,
								bDailyWon ? FLinearColor(0.09f, 0.28f, 0.22f, 0.96f) : FLinearColor(0.18f, 0.14f, 0.06f, 0.96f),
								bDailyWon ? ThemeAccent : kColGold,
								12, FMargin(12, 8), true,
								FOnClicked::CreateLambda([this]() { StartDailyChallengeFromUI(); return FReply::Handled(); }))
						]
					]
					// v1.4 Curated Fate Trials (6 deterministic scenarios) + 4-Step Interactive Onboarding Coach
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 7))
					[
						SNew(SBox).WidthOverride(350)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 4, 0))
							[
								MakeStyledButton(
									FString::Printf(TEXT("✦ 命运试炼 %d/%d★ [P]"), TotalTrialStars, MaxTrialStars),
									FLinearColor(0.15f, 0.11f, 0.05f, 0.95f), kColGold,
									12, FMargin(8, 8), true,
									FOnClicked::CreateLambda([this]() { OpenFateTrials(); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(4, 0, 0, 0))
							[
								MakeStyledButton(
									(GetSettingsSub() && GetSettingsSub()->GetSettings().bHasCompletedOnboarding)
										? TEXT("✓ 重温导览 [G]")
										: TEXT("✦ 新手导览 [G]"),
									ThemePillDark, ThemeAccent,
									12, FMargin(8, 8), true,
									FOnClicked::CreateLambda([this]() { StartGuidedTutorialMatchFromUI(); return FReply::Handled(); }))
							]
						]
					]
					// v1.1 Collection & Career Pack dual-entry bar (S-04 Card Showroom + Career Vault)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 7))
					[
						SNew(SBox).WidthOverride(350)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 4, 0))
							[
								MakeStyledButton(
									TEXT("✦ 卡牌陈列室 [C]"),
									ThemePillLead, kColGold,
									12, FMargin(8, 9), true,
									FOnClicked::CreateLambda([this]() { OpenCardShowroom(ShowroomSelectedCardId); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(4, 0, 0, 0))
							[
								MakeStyledButton(
									TEXT("★ 生涯与战绩 [V]"),
									ThemePillLead, ThemeAccent,
									12, FMargin(8, 9), true,
									FOnClicked::CreateLambda([this]() { OpenCareerVault(0); return FReply::Handled(); }))
							]
						]
					]
					// Compact 3-button Utility & Exit bar (keeps total card height crisp on 1280x720!)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SNew(SBox).WidthOverride(350)
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.1f).Padding(FMargin(0, 0, 4, 0))
							[
								MakeStyledButton(
									TEXT("牌型图鉴 [H]"),
									ThemeGlass, kColTextMain,
									12, FMargin(6, 8), true,
									FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::HandGuide); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().FillWidth(0.95f).Padding(FMargin(2, 0))
							[
								MakeStyledButton(
									TEXT("系统设置"),
									ThemeGlass, kColTextMain,
									12, FMargin(6, 8), true,
									FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::PauseAndSettings); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().FillWidth(0.95f).Padding(FMargin(4, 0, 0, 0))
							[
								MakeStyledButton(
									TEXT("退出游戏"),
									kColDanger, kColTextMain,
									12, FMargin(6, 8), true,
									FOnClicked::CreateLambda([this]()
									{
										UKismetSystemLibrary::QuitGame(GetWorld(), GetOwningPlayer(), EQuitPreference::Quit, false);
										return FReply::Handled();
									}))
							]
						]
					]
					// Optional deterministic QA seed box (FR-013)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SNew(SBox).WidthOverride(350)
						[
							SNew(SBorder)
							.BorderImage(GetRoundedBrush(ThemeGlass, 8.0f, GetThemeBorderSubtle(), 1.0f))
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
									SNew(SBorder)
									.BorderImage(GetRoundedBrush(GetThemeInputBg(), 6.0f, GetThemeGoldBorder(false), 1.0f))
									.BorderBackgroundColor(FLinearColor::White)
									.Padding(FMargin(8, 4))
									[
										SNew(SEditableText)
										.Text(FText::FromString(CustomSeedText))
										.HintText(FText::FromString(TEXT("例如 20261229")))
										.Font(FontRegular(12))
										.ColorAndOpacity(kColTextMain)
										.OnTextChanged_Lambda([this](const FText& NewText) { CustomSeedText = NewText.ToString(); })
									]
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
							.BorderImage(GetRoundedBrush(ThemePillDark, 8.0f, ThemeGoldRim, 1.0f))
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
					.BorderImage(GetRoundedBrush(ThemeGlass, 10.0f, ThemeGoldRim, 1.2f))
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
	TSharedPtr<STextBlock>* OutDeltaTextPtr,
	TSharedPtr<SBorder>* OutSheenPtr)
{
	const FString HandName = UFoolCardsCardDataAsset::GetHandRankDisplayName(Score.BestHandRank).ToString();
	const FString LeadTag = bIsLeading
		? (bIsPlayerSide ? TEXT("★ 领先") : TEXT("▲ 领先"))
		: (Score.bActivated ? TEXT("进行中") : TEXT("未投牌"));
	const FString PendingSuffix = bShowPendingTag ? TEXT(" (含待提交)") : TEXT("");

	// Clear tri-state Fate Theater visual distinction: Player Lead (Celestial Teal+Gold), AI Lead (Velvet Crimson+Coral), Idle (Obsidian Slate)
	const FLinearColor PillFill = bIsLeading
		? (bIsPlayerSide ? GetThemePillLead() : kColPillAILead)
		: GetThemePillDark();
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

	TSharedPtr<SBorder> SheenStrip;
	if (OutSheenPtr)
	{
		SAssignNew(SheenStrip, SBorder)
			.Visibility(EVisibility::Collapsed)
			.BorderImage(GetRoundedBrush(FLinearColor(1.0f, 0.94f, 0.72f, 0.34f), 2.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.RenderTransform(FSlateRenderTransform(FShear2D(-0.30f, 0.0f), FVector2D(-70.0f, 0.0f)))
			[
				SNew(SBox).WidthOverride(42.f)
			];
		*OutSheenPtr = SheenStrip;
	}

	return SNew(SOverlay)
		.Clipping(EWidgetClipping::ClipToBounds)
		+ SOverlay::Slot()
		[
			SNew(SBorder)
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
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill)
		[
			SheenStrip.IsValid() ? StaticCastSharedRef<SWidget>(SheenStrip.ToSharedRef()) : StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
		];
}

TSharedRef<SWidget> UFoolCardsRootWidget::BuildArenaColumn(
	const FFoolPlayerVisibleViewUE& View,
	int32 ArenaIndex,
	const FFoolCardsUserSettingsData& Settings)
{
	const FFoolArenaViewUE& Arena = View.Arenas[ArenaIndex];
	const bool bHasSelected = (SelectedHandCardId >= 0);
	const int32 KeyPreset = FMath::Clamp(Settings.KeybindPresetIndex, 0, 2);
	const FString ArenaKeyLabel = GetArenaKeyLabelForPreset(KeyPreset, ArenaIndex);

	// Count player staged cards in this arena first & query the single authoritative C++ scorer for live staged breakdown
	int32 StagedInThisArena = 0;
	for (const FFoolStagedPlacementUE& Staged : View.PlayerStagedPlays)
	{
		if (Staged.ArenaIndex == ArenaIndex) StagedInThisArena++;
	}
	const FFoolScoreBreakdownUE DisplayedPlayerScore = (StagedInThisArena > 0 && GetMatchSub())
		? GetMatchSub()->GetPlayerArenaScoreWithStaged(ArenaIndex)
		: Arena.PlayerScore;
	const bool bPlayerHasHand = (DisplayedPlayerScore.BestHandRank != EFoolHandRank::None);
	const bool bAIHasHand = (Arena.AIScore.BestHandRank != EFoolHandRank::None);

	// Pure read-only speculative placement preview from UFoolCardsMatchSubsystem (FR-032 / AT-13)
	FFoolPlacementPreviewUE Preview;
	if (bHasSelected && GetMatchSub())
	{
		Preview = GetMatchSub()->SimulatePlacementPreview(SelectedHandCardId, ArenaIndex);
	}

	// Build AI committed cards row (with authoritative ContributingCardIds + Joker wildcard badges)
	TSharedRef<SHorizontalBox> AICardsRow = SNew(SHorizontalBox);
	for (const FFoolCardInstanceUE& C : Arena.AICommitted)
	{
		const bool bContrib = bAIHasHand && Arena.AIScore.ContributingCardIds.Contains(C.CardId);
		const FString WildBadge = FormatWildcardTileBadge(C.CardId, Arena.AIScore);
		AICardsRow->AddSlot().AutoWidth().Padding(FMargin(3, 0))
		[
			BuildCardVisualTile(C.CardId, FVector2D(66.f, 96.f), bContrib, false, false, Settings.bShowSuitTextAndShapeHints,
				bContrib ? TEXT("✦成牌") : TEXT(""), WildBadge)
		];
	}
	if (Arena.AICommitted.Num() == 0)
	{
		// v1.3 Subtle gilded empty-slot card silhouettes (0/4) instead of bare blank space
		TSharedRef<SHorizontalBox> SlotGhostRow = SNew(SHorizontalBox);
		for (int32 s = 0; s < 4; ++s)
		{
			SlotGhostRow->AddSlot().AutoWidth().Padding(FMargin(3, 0))
			[
				SNew(SBox).WidthOverride(48.f).HeightOverride(70.f)
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(FLinearColor(0.015f, 0.032f, 0.048f, 0.36f), 6.0f, FLinearColor(GetThemeGoldBorder(false).R, GetThemeGoldBorder(false).G, GetThemeGoldBorder(false).B, 0.24f), 1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("◇"))).Font(FontRegular(10)).ColorAndOpacity(FLinearColor(kColTextMuted.R, kColTextMuted.G, kColTextMuted.B, 0.32f))
					]
				]
			];
		}
		AICardsRow->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[SlotGhostRow]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 3, 0, 0))
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("对手尚未明牌投入（0/4）")))
				.Font(FontRegular(10))
				.ColorAndOpacity(kColTextMuted)
			]
		];
	}

	// Build Public cards row (highlights cards contributing to live player hand rank!)
	TSharedRef<SHorizontalBox> PubCardsRow = SNew(SHorizontalBox);
	for (const FFoolCardInstanceUE& C : Arena.PublicCards)
	{
		const bool bPlayerContrib = bPlayerHasHand && DisplayedPlayerScore.ContributingCardIds.Contains(C.CardId);
		const FString WildBadge = FormatWildcardTileBadge(C.CardId, DisplayedPlayerScore);
		PubCardsRow->AddSlot().AutoWidth().Padding(FMargin(6, 0))
		[
			BuildCardVisualTile(C.CardId, FVector2D(78.f, 112.f), bPlayerContrib, false, false, Settings.bShowSuitTextAndShapeHints,
				bPlayerContrib ? TEXT("公·成牌") : TEXT("公牌"), WildBadge)
		];
	}

	// Build Player committed + this-turn staged cards row (staged cards clickable to undo!)
	TSharedRef<SHorizontalBox> PlayerCardsRow = SNew(SHorizontalBox);
	for (const FFoolCardInstanceUE& C : Arena.PlayerCommitted)
	{
		const bool bContrib = bPlayerHasHand && DisplayedPlayerScore.ContributingCardIds.Contains(C.CardId);
		const FString WildBadge = FormatWildcardTileBadge(C.CardId, DisplayedPlayerScore);
		PlayerCardsRow->AddSlot().AutoWidth().Padding(FMargin(3, 0))
		[
			BuildCardVisualTile(C.CardId, FVector2D(72.f, 104.f), bContrib, false, false, Settings.bShowSuitTextAndShapeHints,
				bContrib ? TEXT("✦成牌") : TEXT("已锁"), WildBadge)
		];
	}
	for (const FFoolStagedPlacementUE& Staged : View.PlayerStagedPlays)
	{
		if (Staged.ArenaIndex != ArenaIndex) continue;
		const int32 StagedId = Staged.CardId;
		const FString WildBadge = FormatWildcardTileBadge(StagedId, DisplayedPlayerScore);
		PlayerCardsRow->AddSlot().AutoWidth().Padding(FMargin(3, 0))
		[
			SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(FMargin(0))
			.OnClicked_Lambda([this, StagedId]() { HandleUndoSpecificCard(StagedId); return FReply::Handled(); })
			[
				BuildCardVisualTile(StagedId, FVector2D(72.f, 104.f), false, true, false,
					Settings.bShowSuitTextAndShapeHints, TEXT("待提交"), WildBadge.IsEmpty() ? TEXT("点击撤回") : WildBadge)
			]
		];
	}

	const bool bPlayerArenaFull = (Arena.PlayerCommitted.Num() + StagedInThisArena) >= 4;

	// Drop slot / Preview feedback when a card is selected (avoid cramming a 5th disabled box when arena is already 4/4 full)
	bool bIsBestPreviewDelta = false;
	if (bHasSelected && Preview.bLegal && GetMatchSub())
	{
		int32 MaxLegalDelta = Preview.ScoreDelta;
		for (int32 k = 0; k < 3; ++k)
		{
			if (k == ArenaIndex) continue;
			const FFoolPlacementPreviewUE OtherPv = GetMatchSub()->SimulatePlacementPreview(SelectedHandCardId, k);
			if (OtherPv.bLegal && OtherPv.ScoreDelta > MaxLegalDelta)
			{
				MaxLegalDelta = OtherPv.ScoreDelta;
			}
		}
		bIsBestPreviewDelta = (Preview.ScoreDelta == MaxLegalDelta && Preview.ScoreDelta > 0);
	}

	if (bHasSelected && (Preview.bLegal || !bPlayerArenaFull))
	{
		const FString DropLabel = Preview.bLegal
			? (bIsBestPreviewDelta
				? FString::Printf(TEXT("★ 最佳增量\n[%s] 投入此区\n预计 %+d 分 → %d"),
					*ArenaKeyLabel, Preview.ScoreDelta, Preview.AfterScore.TotalScore)
				: FString::Printf(TEXT("[%s] 投入此区\n预计 %+d 分 → %d"),
					*ArenaKeyLabel, Preview.ScoreDelta, Preview.AfterScore.TotalScore))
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
					Preview.bLegal ? GetThemeArenaTarget() : FLinearColor(0.28f, 0.10f, 0.12f, 0.88f),
					8.0f,
					Preview.bLegal ? (bIsBestPreviewDelta ? kColGold : GetThemeGoldBorder(true)) : FLinearColor(0.85f, 0.35f, 0.35f, 0.70f),
					bIsBestPreviewDelta ? 2.2f : 1.5f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(8, 8))
				[
					SNew(SBox).WidthOverride(96.f).HeightOverride(88.f).VAlign(VAlign_Center).HAlign(HAlign_Center)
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
		// v1.4 Symmetric 4 clickable Art-Deco empty player slots matching opponent top slots!
		TSharedRef<SHorizontalBox> PlayerGhostRow = SNew(SHorizontalBox);
		const FLinearColor SlotRim = FLinearColor(GetThemeAccent().R, GetThemeAccent().G, GetThemeAccent().B, 0.28f);
		for (int32 s = 0; s < 4; ++s)
		{
			PlayerGhostRow->AddSlot().AutoWidth().Padding(FMargin(3, 0))
			[
				SNew(SBox).WidthOverride(48.f).HeightOverride(70.f)
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(FLinearColor(0.015f, 0.036f, 0.052f, 0.34f), 6.0f, SlotRim, 1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("◇"))).Font(FontRegular(10)).ColorAndOpacity(FLinearColor(GetThemeAccent().R, GetThemeAccent().G, GetThemeAccent().B, 0.36f))
					]
				]
			];
		}
		PlayerCardsRow->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SButton)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.ContentPadding(FMargin(0))
			.OnClicked_Lambda([this, ArenaIndex]()
			{
				if (SelectedHandCardId >= 0) { HandlePlaceSelectedCardInArena(ArenaIndex); }
				return FReply::Handled();
			})
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)[PlayerGhostRow]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 3, 0, 0))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("选牌后点击此区或按 [%s] 投牌（0/4）"), *ArenaKeyLabel)))
					.Font(FontRegular(10))
					.ColorAndOpacity(kColTextMuted)
				]
			]
		];
	}

	// Effect banner text with clear active/pending status ornament
	const FString EffectHeadline = Arena.bEffectRevealed
		? FString::Printf(TEXT("✦ %s：%s"),
			*UFoolCardsCardDataAsset::GetEffectDisplayName(Arena.RevealedEffectId).ToString(),
			*UFoolCardsCardDataAsset::GetEffectDescription(Arena.RevealedEffectId).ToString())
		: FString::Printf(TEXT("○ 效果未揭晓（将于第 %d 回合开始揭晓，当前可投牌）"), ArenaIndex + 1);

	const bool bTargetHighlight = bHasSelected && Preview.bLegal;
	ArenaTargetLegalFlags[ArenaIndex] = bTargetHighlight;

	// High-contrast translucent velvet column + hollow HitTestInvisible SDF glow frame (ZERO interior glow bleed!)
	const FLinearColor ArenaIdleRim = FLinearColor(GetThemeBorderSubtle().R, GetThemeBorderSubtle().G, GetThemeBorderSubtle().B, 0.44f);
	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(GetThemePanelBg(0.74f), 11.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(10, 8))
			[
				SNew(SVerticalBox)
				// Arena Title + Slot Count
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(2, 0, 2, 4))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f)
					[
						SNew(STextBlock)
						.Text(FText::FromString((bHasSelected && FocusedArenaIndex == ArenaIndex)
							? FString::Printf(TEXT("%s  ◆ 目标"), GetArenaName(ArenaIndex))
							: FString(GetArenaName(ArenaIndex))))
						.Font(FontBold(13))
						.ColorAndOpacity((bHasSelected && FocusedArenaIndex == ArenaIndex) ? GetThemeAccent() : kColGold)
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
							bTargetHighlight ? GetThemeArenaTarget() : GetThemeArenaPlate(),
							9.0f,
							bTargetHighlight ? GetThemeGoldBorder(true) : (Arena.bEffectRevealed ? GetThemeGoldBorder(false) : GetThemeBorderSubtle()),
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
				// Player Score Pill (with pooled lead-change gold sheen sweep!)
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 6))
				[
					BuildScorePill(DisplayedPlayerScore, FMath::RoundToInt32(DisplayedPlayerScoreFloat[ArenaIndex]), Arena.Leader == EFoolArenaWinner::Player, true, StagedInThisArena > 0, TEXT("我方"), &PlayerScoreTextBlocks[ArenaIndex], &PlayerDeltaTextBlocks[ArenaIndex], &ArenaLeadSheens[ArenaIndex])
				]
				// Player Committed & Staged Cards
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 2, 0, 0))
				[
					SNew(SBox).MinDesiredHeight(106.f).VAlign(VAlign_Center)[PlayerCardsRow]
				]
			]
		]
		// Hollow SDF glowing outer outline overlay — NEVER tints or fogs the translucent velvet interior!
		+ SOverlay::Slot()
		[
			SAssignNew(ArenaPulseBorders[ArenaIndex], SBorder)
			.Visibility(EVisibility::HitTestInvisible)
			.BorderImage(GetRoundedBrush(FLinearColor::Transparent, 11.0f, FLinearColor::White, bTargetHighlight ? 2.2f : 1.1f))
			.BorderBackgroundColor(bTargetHighlight ? GetThemeGoldBorder(true) : ArenaIdleRim)
		]
		// v1.4 Pooled SDF champagne-gold impact ripple ring on placement / score surge
		+ SOverlay::Slot()
		[
			SAssignNew(ArenaImpactRings[ArenaIndex], SBorder)
			.Visibility(EVisibility::Collapsed)
			.RenderTransformPivot(FVector2D(0.5f, 0.5f))
			.BorderImage(GetRoundedBrush(FLinearColor::Transparent, 12.0f, kColGold, 2.6f))
			.BorderBackgroundColor(FLinearColor::White)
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

	// Build Player Hand Row with presentation-only sorting (v1.4) + Arched Tarot Fan angles + hover spring un-tilt & lift!
	const int32 KeyPreset = FMath::Clamp(Settings.KeybindPresetIndex, 0, 2);
	const int32 SortMode = FMath::Clamp(Settings.HandSortMode, 0, 2);
	const TArray<FFoolCardInstanceUE> DisplayHand = SortPlayerHandForDisplay(View.PlayerHand, SortMode);
	TSharedRef<SHorizontalBox> HandRow = SNew(SHorizontalBox);
	const int32 HandNum = DisplayHand.Num();
	const float HandMid = static_cast<float>(HandNum - 1) * 0.5f;
	for (int32 i = 0; i < HandNum; ++i)
	{
		const int32 CardId = DisplayHand[i].CardId;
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
	if (DisplayHand.Num() == 0)
	{
		HandRow->AddSlot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("当前手牌已全部打出，请点击「结束回合」")))
			.Font(FontBold(14))
			.ColorAndOpacity(kColGold)
		];
	}

	const FString ArenaKeysHint = FString::Printf(TEXT("%s/%s/%s"),
		*GetArenaKeyLabelForPreset(KeyPreset, 0),
		*GetArenaKeyLabelForPreset(KeyPreset, 1),
		*GetArenaKeyLabelForPreset(KeyPreset, 2));
	const FString UndoKeyStr = GetUndoKeyLabelForPreset(KeyPreset);
	const FString SwapKeyStr = GetSwapKeyLabelForPreset(KeyPreset);
	const FString SortKeyStr = GetSortKeyLabelForPreset(KeyPreset);
	const FString DeckKeyStr = GetDeckKeyLabelForPreset(KeyPreset);
	const FString LogKeyStr  = GetLogKeyLabelForPreset(KeyPreset);

	const bool bCanSwap = (View.PlayerSwapsRemaining > 0 && View.DeckRemainingCount > 0 && SelectedHandCardId >= 0);
	const bool bCanUndo = (View.PlayerStagedPlays.Num() > 0);
	const FString SwapSubLabel = (View.DeckRemainingCount <= 0)
		? FString::Printf(TEXT("换牌 [%s]\n牌库已空"), *SwapKeyStr)
		: FString::Printf(TEXT("换牌 [%s]\n剩余 %d / 7"), *SwapKeyStr, View.PlayerSwapsRemaining);
	const FString UndoSubLabel = FString::Printf(TEXT("撤回 [%s]\n待提交 %d"), *UndoKeyStr, View.PlayerStagedPlays.Num());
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
			.BorderBackgroundColor(View.bLowTimeWarning ? FLinearColor(0.45f, 0.14f, 0.14f, 0.92f) : GetThemeGlassDark(0.92f))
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
		// Theme-tinted translucent atmospheric scrim so the live 3D Blender Tabletop, brass dividers,
		// deck shoe, discard tray & glowing arena plaques stay clearly visible under the crisp HUD
		BattleOverlay->AddSlot()
		[
			SNew(SBorder)
			.BorderImage(WhiteBrush())
			.BorderBackgroundColor(GetThemeScrim(0.20f))
		];
	}

	// v1.3 4-Pip Gilded Turn Timeline & AT-11 Safe Unknown-Pool Suit Quick Counters
	TSharedRef<SHorizontalBox> TurnPipsRow = SNew(SHorizontalBox);
	for (int32 tp = 1; tp <= View.TotalTurns; ++tp)
	{
		const bool bReached = (tp <= View.TurnNumber);
		const bool bCurrent = (tp == View.TurnNumber);
		TurnPipsRow->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(3, 0))
		[
			SNew(SBox).WidthOverride(bCurrent ? 12.f : 9.f).HeightOverride(bCurrent ? 12.f : 9.f)
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(
					bCurrent ? kColGold : (bReached ? GetThemeAccent() : FLinearColor(0.20f, 0.30f, 0.36f, 0.55f)),
					bCurrent ? 6.0f : 4.5f,
					bReached ? GetThemeGoldBorder(true) : FLinearColor::Transparent,
					bCurrent ? 1.4f : 0.0f))
				.BorderBackgroundColor(FLinearColor::White)
			]
		];
	}

	int32 UnknownSuitCounts[5] = { 0, 0, 0, 0, 0 }; // Swords, Cups, Wands, Stars, Joker
	for (const FFoolDeckTrackerEntryUE& E : Tracker.Cards)
	{
		if (E.Status != EFoolCardTrackerStatus::UnknownPool) continue;
		if (E.CardId >= 0 && E.CardId < 13) UnknownSuitCounts[0]++;
		else if (E.CardId >= 13 && E.CardId < 26) UnknownSuitCounts[1]++;
		else if (E.CardId >= 26 && E.CardId < 39) UnknownSuitCounts[2]++;
		else if (E.CardId >= 39 && E.CardId < 52) UnknownSuitCounts[3]++;
		else UnknownSuitCounts[4]++;
	}

	BattleOverlay->AddSlot()
		.Padding(FMargin(14, 10))
		[
			SNew(SVerticalBox)
			// ==================== TOP RIBBON ====================
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.84f), 10.0f, GetThemeGoldBorder(false), 1.2f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(14, 7))
				[
					SNew(SHorizontalBox)
					// Top-Left Actions
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
					[
						MakeStyledButton(TEXT("← 返回 [Esc]"), GetThemePillDark(), kColTextMain, 12, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { HandleRequestConfirm(EFoolUIConfirmKind::ReturnToMainMenu); return FReply::Handled(); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
					[
						MakeStyledButton(TEXT("牌型说明 [H]"), GetThemePillDark(), GetThemeAccent(), 12, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::HandGuide); return FReply::Handled(); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
					[
						MakeStyledButton(TEXT("关卡环境"), GetThemePillDark(), kColGold, 12, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::StageEnvironment); return FReply::Handled(); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						MakeStyledButton(FString::Printf(TEXT("战局记录 [%s]"), *LogKeyStr), GetThemePillDark(), kColTextMain, 12, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::BattleLog); return FReply::Handled(); }))
					]
					// Top-Center Round + 4-Pip Progress + Arena Lead + Optional Timer
					+ SHorizontalBox::Slot().FillWidth(1.0f).HAlign(HAlign_Center).VAlign(VAlign_Center)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8, 0, 4, 0))
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("回合 : %d / %d"), View.TurnNumber, View.TotalTurns)))
							.Font(FontBold(19))
							.ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(4, 0, 10, 0))
						[
							TurnPipsRow
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8, 0))
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("场地领先  %d : %d"), PlayerLeadCount, AILeadCount)))
							.Font(FontBold(16))
							.ColorAndOpacity(GetThemeAccent())
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10, 0))
						[
							TimerWidget
						]
					]
					// Top-Right Pause + Opponent Avatar (NO Lv.5 per S-04!)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
					[
						MakeStyledButton(TEXT("暂停 / 设置"), GetThemePillDark(), kColTextMain, 12, FMargin(12, 6), true,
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
							MakeGildedAvatarFrame(TEXT("ui/prototype/art_v5/avatar_opponent_cel.jpg"), 40.f,
								View.AIDifficulty == EFoolAIDifficulty::Master ? kColWarning : GetThemeGoldBorder(true))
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
							? GetThemePillLead()
							: GetThemeGlassDark(0.70f),
						8.0f,
						(!ToastText.IsEmpty() && ToastSecondsRemaining > 0.0f) ? GetThemeGoldBorder(false) : GetThemeBorderSubtle(),
						1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(14, 4))
					.HAlign(HAlign_Center)
					.VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString((!ToastText.IsEmpty() && ToastSecondsRemaining > 0.0f)
							? ToastText
							: (bUsingGamepadInput
								? TEXT("手柄提示：LB/RB 或 ←/→ 选牌  ·  ↑/↓ 切换场地  ·  [A] 投入  ·  [X] 撤回  ·  [R3] 换牌  ·  [Back] 牌组  ·  [Start] 结束回合")
								: FString::Printf(TEXT("操作提示：拖拽或 [%s] 投牌  ·  右键详览  ·  [%s] 排序  ·  [%s] 撤回  ·  [%s] 换牌  ·  [%s] 牌组  ·  [G] 导览  ·  [Space] 结束回合"),
									*ArenaKeysHint, *SortKeyStr, *UndoKeyStr, *SwapKeyStr, *DeckKeyStr))))
						.Font((!ToastText.IsEmpty() && ToastSecondsRemaining > 0.0f) ? FontBold(13) : FontRegular(11))
						.ColorAndOpacity((!ToastText.IsEmpty() && ToastSecondsRemaining > 0.0f) ? ToastColor : kColTextMuted)
					]
				]
			]
			// ==================== MIDDLE 3-LANE BATTLE TABLE ====================
			+ SVerticalBox::Slot().FillHeight(1.0f).Padding(FMargin(0, 2, 0, 8))
			[
				SNew(SHorizontalBox)
				// Left Unknown-Pool Suit Quick-Count Rail (v1.4 clickable shortcut into [D] DeckTracker!)
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
				[
					SNew(SButton)
					.ButtonStyle(FCoreStyle::Get(), "NoBorder")
					.ContentPadding(FMargin(0))
					.OnClicked_Lambda([this]() { HandleOpenModal(EFoolUIModal::DeckTracker); return FReply::Handled(); })
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.82f), 10.0f, GetThemeGoldBorder(false), 1.1f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(10, 11))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, 6))
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("未知余量"))).Font(FontBold(10)).ColorAndOpacity(kColGold)
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4))
							[
								SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("◆ 宝剑 %2d"), UnknownSuitCounts[0]))).Font(FontBold(11))
								.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Swords))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4))
							[
								SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("♥ 奖杯 %2d"), UnknownSuitCounts[1]))).Font(FontBold(11))
								.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Cups))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4))
							[
								SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("♣ 权杖 %2d"), UnknownSuitCounts[2]))).Font(FontBold(11))
								.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Wands))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4))
							[
								SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("★ 星星 %2d"), UnknownSuitCounts[3]))).Font(FontBold(11))
								.ColorAndOpacity(UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit::Stars))
							]
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 4))
							[
								SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("✦ 愚者  %d"), UnknownSuitCounts[4]))).Font(FontBold(11))
								.ColorAndOpacity(kColGold)
							]
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 6, 0, 0))
							[
								SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("查牌组 [%s]"), *DeckKeyStr))).Font(FontRegular(9)).ColorAndOpacity(kColTextMuted)
							]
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
								bShouldPulseEndTurn ? kColGoldBtn : GetThemeEndTurnIdleBg(),
								bShouldPulseEndTurn ? FLinearColor(0.08f, 0.05f, 0.02f, 1.0f) : FLinearColor::White,
								16, FMargin(20, 14), View.Phase == EFoolMatchPhase::PlayerAction && !View.bPaused,
								FOnClicked::CreateLambda([this]() { HandleEndTurnPressed(false); return FReply::Handled(); }))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.84f), 8.0f, GetThemeBorderSubtle(), 1.0f))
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
			// ==================== v1.4 OPTIONAL 4-STEP INTERACTIVE ONBOARDING COACH RIBBON ====================
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, bOnboardingCoachActive ? 5.f : 0.f))
			[
				bOnboardingCoachActive
					? StaticCastSharedRef<SWidget>(
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(FLinearColor(0.14f, 0.11f, 0.04f, 0.94f), 9.0f, kColGoldBorderBright, 1.4f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(14, 5))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
							[
								SNew(SBorder)
								.BorderImage(GetRoundedBrush(kColGoldBtn, 5.0f))
								.BorderBackgroundColor(FLinearColor::White)
								.Padding(FMargin(8, 2))
								[
									SNew(STextBlock)
									.Text(FText::FromString(FString::Printf(TEXT("实战导览 %d / 4"), FMath::Clamp(OnboardingStepIndex + 1, 1, 4))))
									.Font(FontBold(11)).ColorAndOpacity(FLinearColor(0.08f, 0.05f, 0.02f, 1.0f))
								]
							]
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
							[
								SNew(STextBlock)
								.Text(FText::FromString(
									OnboardingStepIndex == 0
										? TEXT("第 1 步：点击或按 [1–7] 选中任意手牌，观察三场地的「★ 最佳增量」只读预演分差。")
										: (OnboardingStepIndex == 1
											? FString::Printf(TEXT("第 2 步：点击高亮场地 / 拖拽落牌 / 按 [%s] 暂存出牌（提交前按 [%s] 可随时无损撤回）。"), *ArenaKeysHint, *UndoKeyStr)
											: (OnboardingStepIndex == 2
												? FString::Printf(TEXT("第 3 步：可继续投第 2 张牌，或按 [%s] 换牌（不可撤回）、按 [%s] 查看未知池、按 [%s] 排序手牌。"), *SwapKeyStr, *DeckKeyStr, *SortKeyStr)
												: TEXT("第 4 步：准备就绪！点击右侧「结束回合」或按 [Space] 同步盲提交并查看双方亮牌结算。")))))
								.Font(FontBold(12)).ColorAndOpacity(kColGold)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(8, 0, 6, 0))
							[
								MakeStyledButton(OnboardingStepIndex < 3 ? TEXT("下一步 →") : TEXT("完成导览"),
									GetThemePillLead(), kColCyan, 11, FMargin(10, 3), true,
									FOnClicked::CreateLambda([this]()
									{
										if (OnboardingStepIndex < 3) { OnboardingStepIndex++; }
										else
										{
											bOnboardingCoachActive = false;
											if (UFoolCardsSettingsSubsystem* Sub = GetSettingsSub())
											{
												FFoolCardsUserSettingsData Next = Sub->GetSettings();
												Next.bHasCompletedOnboarding = true;
												Sub->ApplyAndSaveSettings(Next, false);
											}
										}
										if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
										RebuildUI();
										return FReply::Handled();
									}))
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								MakeStyledButton(TEXT("关闭 [G]"), GetThemePillDark(), kColTextMuted, 11, FMargin(8, 3), true,
									FOnClicked::CreateLambda([this]() { ToggleOnboardingCoach(); return FReply::Handled(); }))
							]
						])
					: StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
			]
			// ==================== BOTTOM PLAYER HAND & ACTION DOCK ====================
			// Strictly obeys S-01 (NO "愚者巧手") and S-04 (NO "Lv.5")
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.84f), 12.0f, GetThemeGoldBorder(false), 1.2f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(12, 8))
				[
					SNew(SHorizontalBox)
					// Bottom-Left Player Avatar + Privacy-Safe Deck Tracker & Hand Sort Dock
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 14, 0))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
						[
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
							[
								MakeGildedAvatarFrame(TEXT("ui/prototype/art_v5/avatar_player_cel.jpg"), 54.f, GetThemeAccent())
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
							SNew(SVerticalBox)
							+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 5))
							[
								MakeStyledButton(
									FString::Printf(TEXT("查看牌组 [%s]\n未知池 %d/54 · 牌库 %d"), *DeckKeyStr, Tracker.UnknownPoolCount, View.DeckRemainingCount),
									GetThemePillDark(), kColGold, 11, FMargin(10, 7), true,
									FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::DeckTracker); return FReply::Handled(); }))
							]
							+ SVerticalBox::Slot().AutoHeight()
							[
								MakeStyledButton(
									FString::Printf(TEXT("排序：%s [%s]"), *GetHandSortModeLabel(SortMode), *SortKeyStr),
									SortMode > 0 ? GetThemePillLead() : GetThemeGlassDark(0.90f),
									SortMode > 0 ? GetThemeAccent() : kColTextMain,
									11, FMargin(10, 4), true,
									FOnClicked::CreateLambda([this]() { CycleHandSortMode(); return FReply::Handled(); }))
							]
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
								GetThemeSwapBg(), GetThemeAccent(), 13, FMargin(16, 12), bCanSwap,
								FOnClicked::CreateLambda([this]() { HandleSwapSelectedCard(); return FReply::Handled(); }))
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeStyledButton(
								UndoSubLabel,
								GetThemeUndoBg(), kColGold, 13, FMargin(16, 12), bCanUndo,
								FOnClicked::CreateLambda([this]() { HandleUndoLastCard(); return FReply::Handled(); }))
						]
					]
				]
			]
		];

	// Non-blocking Turn-Start Ceremonial Ribbon replaces the Status/Toast band 1:1 (zero peeking text, zero arena overlap on 1080p/720p!)
	BattleOverlay->AddSlot()
		.ZOrder(50)
		.HAlign(HAlign_Fill)
		.VAlign(VAlign_Top)
		.Padding(FMargin(14.f, 72.f, 14.f, 0.f))
		[
			SAssignNew(TurnBannerBorder, SBorder)
			.Visibility((TurnBannerTimer > 0.0f && !Settings.bReducedMotion) ? EVisibility::HitTestInvisible : EVisibility::Collapsed)
			.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.99f), 8.0f, GetThemeGoldBorder(true), 1.4f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(14.f, 4.f))
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(SBox).HeightOverride(20.f).VAlign(VAlign_Center)
				[
					SAssignNew(TurnBannerText, STextBlock)
					.Text(FText::FromString(TurnBannerHeadline))
					.Font(FontBold(13))
					.ColorAndOpacity(kColGold)
					.Justification(ETextJustify::Center)
				]
			]
		];

	// v1.3 Pooled Golden Dotted Arc Tether for Drag-and-Drop (zero rebuild, HitTestInvisible)
	for (int32 d = 0; d < 8; ++d)
	{
		BattleOverlay->AddSlot()
			.ZOrder(59)
			.HAlign(HAlign_Left)
			.VAlign(VAlign_Top)
			[
				SAssignNew(DragTetherDots[d], SBorder)
				.Visibility(EVisibility::Collapsed)
				.BorderImage(GetWhiteRoundedBrush(4.0f))
				.BorderBackgroundColor(kColGold)
				[
					SNew(SBox).WidthOverride(8.f).HeightOverride(8.f)
				]
			];
	}

	// v1.2 Floating Drag-and-Drop Card Ghost (HitTestInvisible — zero rebuild while dragging!)
	BattleOverlay->AddSlot()
		.ZOrder(60)
		.HAlign(HAlign_Left)
		.VAlign(VAlign_Top)
		[
			SAssignNew(DragGhostBorder, SBorder)
			.Visibility(EVisibility::Collapsed)
			.BorderImage(GetRoundedBrush(FLinearColor(0.015f, 0.055f, 0.088f, 0.94f), 10.0f, kColGoldBorderBright, 2.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(6.0f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
				[
					SNew(SImage).Image(GetCardBrush(SelectedHandCardId >= 0 ? SelectedHandCardId : -1, FVector2D(82.f, 118.f)))
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 4, 0, 0))
				[
					SAssignNew(DragGhostHintText, STextBlock)
					.Text(FText::FromString(TEXT("拖至左/中/右场松开出牌")))
					.Font(FontBold(11))
					.ColorAndOpacity(kColCyan)
				]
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

	// Identify highest-scoring player arena for "★ 最高单场" MVP badge
	int32 BestPlayerArenaIdx = -1;
	int32 BestPlayerArenaScore = 0;
	for (int32 i = 0; i < View.Arenas.Num(); ++i)
	{
		if (View.Arenas[i].PlayerScore.TotalScore > BestPlayerArenaScore)
		{
			BestPlayerArenaScore = View.Arenas[i].PlayerScore.TotalScore;
			BestPlayerArenaIdx = i;
		}
	}

	TSharedRef<SHorizontalBox> ArenaCardsBox = SNew(SHorizontalBox);
	for (int32 i = 0; i < View.Arenas.Num(); ++i)
	{
		const FFoolArenaViewUE& A = View.Arenas[i];
		const FString WinnerTag = (A.Leader == EFoolArenaWinner::Player)
			? TEXT("我方胜出")
			: (A.Leader == EFoolArenaWinner::AI ? TEXT("对手胜出") : TEXT("本场平局"));
		const FLinearColor WinnerCol = (A.Leader == EFoolArenaWinner::Player) ? kColCyan : (A.Leader == EFoolArenaWinner::AI ? kColWarning : kColGold);
		const bool bIsMvpArena = (i == BestPlayerArenaIdx && BestPlayerArenaScore > 0);
		const bool bPHand = (A.PlayerScore.BestHandRank != EFoolHandRank::None);
		const bool bAHand = (A.AIScore.BestHandRank != EFoolHandRank::None);

		TSharedRef<SHorizontalBox> CardStrip = SNew(SHorizontalBox);
		for (const FFoolCardInstanceUE& C : A.PublicCards)
		{
			const bool bContrib = bPHand && A.PlayerScore.ContributingCardIds.Contains(C.CardId);
			CardStrip->AddSlot().AutoWidth().Padding(FMargin(2))
			[
				BuildCardVisualTile(C.CardId, FVector2D(52, 76), bContrib, false, false, true,
					bContrib ? TEXT("公✦") : TEXT("公"), FormatWildcardTileBadge(C.CardId, A.PlayerScore))
			];
		}
		for (const FFoolCardInstanceUE& C : A.PlayerCommitted)
		{
			const bool bContrib = bPHand && A.PlayerScore.ContributingCardIds.Contains(C.CardId);
			CardStrip->AddSlot().AutoWidth().Padding(FMargin(2))
			[
				BuildCardVisualTile(C.CardId, FVector2D(52, 76), bContrib, false, false, true,
					bContrib ? TEXT("我✦") : TEXT("我"), FormatWildcardTileBadge(C.CardId, A.PlayerScore))
			];
		}

		TSharedRef<SHorizontalBox> OpponentCardStrip = SNew(SHorizontalBox);
		for (const FFoolCardInstanceUE& C : A.AICommitted)
		{
			const bool bContrib = bAHand && A.AIScore.ContributingCardIds.Contains(C.CardId);
			OpponentCardStrip->AddSlot().AutoWidth().Padding(FMargin(2))
			[
				BuildCardVisualTile(C.CardId, FVector2D(52, 76), bContrib, false, false, true,
					bContrib ? TEXT("敌✦") : TEXT("敌"), FormatWildcardTileBadge(C.CardId, A.AIScore))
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
			: (A.Leader == EFoolArenaWinner::AI ? FLinearColor(0.82f, 0.30f, 0.32f, 0.65f) : GetThemeBorderSubtle());
		const FLinearColor CardFillCol = (A.Leader == EFoolArenaWinner::Player)
			? FLinearColor(GetThemeGlassDark(0.88f).R + 0.03f, GetThemeGlassDark(0.88f).G + 0.04f, GetThemeGlassDark(0.88f).B + 0.03f, 0.90f)
			: (A.Leader == EFoolArenaWinner::AI ? FLinearColor(0.065f, 0.025f, 0.035f, 0.84f) : GetThemeGlassDark(0.82f));
		const FLinearColor RibbonFill = (A.Leader == EFoolArenaWinner::Player)
			? FLinearColor(0.24f, 0.20f, 0.07f, 0.96f)
			: (A.Leader == EFoolArenaWinner::AI ? FLinearColor(0.22f, 0.07f, 0.09f, 0.90f) : FLinearColor(0.08f, 0.14f, 0.18f, 0.85f));
		const FString RibbonLabel = (A.Leader == EFoolArenaWinner::Player)
			? TEXT("✦ 我方胜出占领")
			: (A.Leader == EFoolArenaWinner::AI ? TEXT("对手占领") : TEXT("本场平局"));

		ArenaCardsBox->AddSlot().FillWidth(1.0f).Padding(FMargin(8, 0))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(kColShadowAura, 16.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(4.f, 4.f, 4.f, 8.f))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(CardFillCol, 12.0f, CardRimCol, (A.Leader == EFoolArenaWinner::Player) ? 2.2f : 1.3f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(16, 13))
				[
					SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock).Text(FText::FromString(bIsMvpArena
							? FString::Printf(TEXT("%s  ★ 最高单场"), GetArenaName(i))
							: FString(GetArenaName(i)))).Font(FontBold(15)).ColorAndOpacity(kColGold)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(RibbonFill, 6.0f, CardRimCol, 1.0f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(9, 3))
						[
							SNew(STextBlock).Text(FText::FromString(RibbonLabel)).Font(FontBold(12)).ColorAndOpacity(WinnerCol)
						]
					]
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 2, 0, 4))
				[
					SNew(STextBlock)
					.Text(FText::FromString(FString::Printf(TEXT("我方 %d   VS   对手 %d"), A.PlayerScore.TotalScore, A.AIScore.TotalScore)))
					.Font(FontBold(23))
					.ColorAndOpacity(kColTextMain)
				]
				// v1.4 Proportional Duel Comparison Bar (Player Teal/Gold vs AI Crimson)
				+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(2, 0, 2, 6))
				[
					SNew(SBox).HeightOverride(6.f)
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(FLinearColor(0.04f, 0.08f, 0.12f, 0.90f), 3.0f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(0))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.05f, static_cast<float>(FMath::Max(1, A.PlayerScore.TotalScore))))
							[
								SNew(SBorder).BorderImage(GetRoundedBrush(A.Leader == EFoolArenaWinner::Player ? kColGold : GetThemeAccent(), 3.0f)).BorderBackgroundColor(FLinearColor::White)
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								SNew(SBox).WidthOverride(2.f)
							]
							+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.05f, static_cast<float>(FMath::Max(1, A.AIScore.TotalScore))))
							[
								SNew(SBorder).BorderImage(GetRoundedBrush(A.Leader == EFoolArenaWinner::AI ? kColWarning : FLinearColor(0.45f, 0.24f, 0.28f, 0.80f), 3.0f)).BorderBackgroundColor(FLinearColor::White)
							]
						]
					]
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
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(GetThemeBackdropDim(0.76f))
		];
	}
	else
	{
		ResultOverlay->AddSlot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(GetThemeScrim(0.46f))
		];
	}

	// v1.4 Optional Fate Trial Mastery Star Ribbon
	TSharedRef<SWidget> TrialBannerWidget = SNullWidget::NullWidget;
	if (ActiveTrialIndex >= 0 && ActiveTrialIndex < UFoolCardsCareerSubsystem::GetFateTrialCount())
	{
		const FFoolFateTrialDefinition Def = UFoolCardsCareerSubsystem::GetFateTrialDefinition(ActiveTrialIndex);
		const int32 Earned = UFoolCardsCareerSubsystem::EvaluateTrialStars(ActiveTrialIndex, View);
		const FString StarGlyph = (Earned >= 3) ? TEXT("★★★") : (Earned == 2 ? TEXT("★★☆") : (Earned == 1 ? TEXT("★☆☆") : TEXT("☆☆☆")));
		TrialBannerWidget = SNew(SBorder)
			.BorderImage(GetRoundedBrush(FLinearColor(0.15f, 0.11f, 0.04f, 0.94f), 10.0f, kColGoldBorderBright, 1.4f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(18, 6))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("%s  ·  本次评星：%s（%d/3★）  |  2★：总分≥%d  ·  3★：%s"),
					*Def.Title, *StarGlyph, Earned, Def.TwoStarTargetScore, *Def.ThreeStarDescription)))
				.Font(FontBold(12))
				.ColorAndOpacity(Earned >= 2 ? kColGold : kColTextMain)
				.Justification(ETextJustify::Center)
			];
	}

	const bool bHasNextTrial = (ActiveTrialIndex >= 0 && ActiveTrialIndex + 1 < UFoolCardsCareerSubsystem::GetFateTrialCount());

	// v1.4 Subtle counter-rotating SDF Dual Laurel Rings behind MatchResult Victory / Defeat headline
	const FLinearColor LaurelCol = (Res.Outcome == EFoolMatchOutcome::PlayerWin)
		? FLinearColor(0.96f, 0.84f, 0.48f, 0.24f)
		: (Res.Outcome == EFoolMatchOutcome::AIWin ? FLinearColor(0.56f, 0.66f, 0.94f, 0.22f) : FLinearColor(0.45f, 0.92f, 0.84f, 0.22f));
	ResultOverlay->AddSlot()
		.HAlign(HAlign_Center)
		.VAlign(VAlign_Top)
		.Padding(FMargin(0.f, 18.f, 0.f, 0.f))
		[
			SNew(SOverlay)
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SAssignNew(ResultLaurelOuter, SBorder)
				.Visibility(EVisibility::HitTestInvisible)
				.RenderTransformPivot(FVector2D(0.5f, 0.5f))
				.BorderImage(GetRoundedBrush(FLinearColor::Transparent, 78.0f, LaurelCol, 1.4f))
				.BorderBackgroundColor(FLinearColor::White)
				[
					SNew(SBox).WidthOverride(156.f).HeightOverride(156.f)
					[
						SNew(SOverlay)
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(FMargin(0, -6, 0, 0))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("✦"))).Font(FontRegular(10)).ColorAndOpacity(FLinearColor(LaurelCol.R, LaurelCol.G, LaurelCol.B, 0.65f))
						]
						+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Bottom).Padding(FMargin(0, 0, 0, -6))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("✦"))).Font(FontRegular(10)).ColorAndOpacity(FLinearColor(LaurelCol.R, LaurelCol.G, LaurelCol.B, 0.65f))
						]
					]
				]
			]
			+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SAssignNew(ResultLaurelInner, SBorder)
				.Visibility(EVisibility::HitTestInvisible)
				.RenderTransformPivot(FVector2D(0.5f, 0.5f))
				.BorderImage(GetRoundedBrush(FLinearColor(LaurelCol.R, LaurelCol.G, LaurelCol.B, 0.04f), 58.0f, FLinearColor(LaurelCol.R, LaurelCol.G, LaurelCol.B, 0.34f), 1.0f))
				.BorderBackgroundColor(FLinearColor::White)
				[
					SNew(SBox).WidthOverride(116.f).HeightOverride(116.f)
				]
			]
		];

	ResultOverlay->AddSlot()
		.Padding(FMargin(42, 20))
		.VAlign(VAlign_Center)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(STextBlock).Text(FText::FromString(Headline)).Font(FontBold(36)).ColorAndOpacity(HeadCol)
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 6, 0, 8))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.86f), 10.0f, GetThemeGoldBorder(false), 1.0f))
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
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, ActiveTrialIndex >= 0 ? 8.f : 0.f))
			[
				TrialBannerWidget
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, LastMatchNewUnlocks.Num() > 0 ? 10.f : 4.f))
			[
				UnlockBannerWidget
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 14))
			[
				ArenaCardsBox
			]
			+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(6, 0))
				[
					MakePrimarySheenButton(
						ActiveTrialIndex >= 0
							? TEXT("重战本试炼 [Enter]")
							: (bCurrentMatchIsDaily ? TEXT("再战今日挑战 [Enter]") : TEXT("再来一局 [Enter]")),
						14, FMargin(20, 11),
						FOnClicked::CreateLambda([this]()
						{
							if (ActiveTrialIndex >= 0) StartFateTrialFromUI(ActiveTrialIndex);
							else if (bCurrentMatchIsDaily) StartDailyChallengeFromUI();
							else { ActiveTrialIndex = -1; bOnboardingCoachActive = false; StartNewMatchFromUI(false, 0); }
							return FReply::Handled();
						}))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(bHasNextTrial ? 6.f : 0.f, 0.f))
				[
					bHasNextTrial
						? StaticCastSharedRef<SWidget>(
							MakeStyledButton(TEXT("下一试炼 →"), FLinearColor(0.16f, 0.12f, 0.05f, 0.96f), kColGold,
								14, FMargin(16, 11), true,
								FOnClicked::CreateLambda([this]() { StartFateTrialFromUI(ActiveTrialIndex + 1); return FReply::Handled(); })))
						: StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(6, 0))
				[
					MakeStyledButton(TEXT("战局记录 [L]"), GetThemePillDark(), GetThemeAccent(),
						14, FMargin(16, 11), true,
						FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::BattleLog); return FReply::Handled(); }))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(6, 0))
				[
					MakeStyledButton(
						bCopiedReportFeedback ? TEXT("✓ 已复制战报") : TEXT("复制战报"),
						GetThemePillLead(),
						bCopiedReportFeedback ? kColGold : kColTextMain,
						14, FMargin(16, 11), true,
						FOnClicked::CreateLambda([this, View]()
						{
							const FString Report = BuildShareableMatchReport(View);
							FPlatformApplicationMisc::ClipboardCopy(*Report);
							bCopiedReportFeedback = true;
							if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
							RebuildUI();
							return FReply::Handled();
						}))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(6, 0))
				[
					MakeStyledButton(
						ActiveTrialIndex >= 0 ? TEXT("✦ 试炼清单 [V]") : TEXT("★ 生涯与复盘 [V]"),
						GetThemePillLead(), kColCyan,
						14, FMargin(16, 11), true,
						FOnClicked::CreateLambda([this]() { OpenCareerVault(ActiveTrialIndex >= 0 ? 3 : 0); return FReply::Handled(); }))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(6, 0))
				[
					MakeStyledButton(TEXT("返回主菜单 [Esc]"), GetThemeGlassDark(0.90f), kColTextMain,
						14, FMargin(18, 11), true,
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

	const int32 CollectedCardCount = CareerSub ? CareerSub->GetCollectedCardCount() : 0;
	const bool bAutoTurntableOn = TabletopStage.IsValid() && TabletopStage->IsShowroomAutoTurntableEnabled();

	// Filter Tabs Row (7 filters including v1.4 Lifetime Played Collection filter)
	const FString FilterLabels[7] = {
		TEXT("全部 (55)"),
		TEXT("◆ 宝剑"),
		TEXT("♥ 奖杯"),
		TEXT("♣ 权杖"),
		TEXT("★ 星星"),
		TEXT("✦ 愚者 (3)"),
		FString::Printf(TEXT("已上场 (%d)"), CollectedCardCount)
	};
	TSharedRef<SHorizontalBox> FilterBar = SNew(SHorizontalBox);
	for (int32 f = 0; f < 7; ++f)
	{
		const bool bActive = (ShowroomFilterIndex == f);
		FilterBar->AddSlot().AutoWidth().Padding(FMargin(0, 0, 5, 0))
		[
			MakeStyledButton(
				FilterLabels[f],
				bActive ? GetThemePillLead() : GetThemePillDark(),
				bActive ? kColGold : kColTextMain,
				11, FMargin(8, 5), true,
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
	if (FilteredIds.Num() == 0)
	{
		CardGrid->AddSlot()
		[
			SNew(SBorder).BorderImage(GetRoundedBrush(GetThemePillDark(), 8.0f, GetThemeBorderSubtle(), 1.0f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(18, 14))
			[
				SNew(STextBlock)
				.Text(FText::FromString(TEXT("尚无生涯已上场卡牌记录。完成任意单人对局或命运试炼后，所有曾派出的塔罗牌将自动点亮于此！")))
				.Font(FontRegular(12)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)
			]
		];
	}

	// Right 44% Live 3D Stage Overlay (transparent so Blender SM_FoolCard + orbiting constellation shine; pedestal halo sits cleanly BELOW card!)
	const FLinearColor HaloGold = GetThemeGoldBorder(true);
	TSharedRef<SWidget> RightStagePanel = SNew(SVerticalBox)
		+ SVerticalBox::Slot().FillHeight(1.0f).VAlign(VAlign_Center).HAlign(HAlign_Center)
		[
			bUseLive3D
				? StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
				: BuildCardVisualTile(bShowroomFlipped ? -1 : ShowroomSelectedCardId, FVector2D(240.f, 348.f), false, true, false, true, TEXT("鉴赏"), TEXT(""))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, 18))
		[
			bUseLive3D
				? StaticCastSharedRef<SWidget>(
					SAssignNew(ShowroomHaloRing, SBorder)
					.Visibility(EVisibility::HitTestInvisible)
					.RenderTransformPivot(FVector2D(0.5f, 0.5f))
					.BorderImage(GetRoundedBrush(FLinearColor(HaloGold.R, HaloGold.G, HaloGold.B, 0.05f), 20.0f, FLinearColor(HaloGold.R, HaloGold.G, HaloGold.B, 0.45f), 1.3f))
					.BorderBackgroundColor(FLinearColor::White)
					[
						SNew(SBox).WidthOverride(280.f).HeightOverride(38.f)
						.HAlign(HAlign_Center).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("✦  3D 典藏展台  ✦"))).Font(FontBold(11)).ColorAndOpacity(FLinearColor(HaloGold.R, HaloGold.G, HaloGold.B, 0.78f))
						]
					])
				: StaticCastSharedRef<SWidget>(SNullWidget::NullWidget)
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, 10))
		[
			SNew(SBorder)
			.BorderImage(GetRoundedBrush(kColShadowAura, 14.0f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(4.f, 4.f, 4.f, 7.f))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.90f), 11.0f, GetThemeGoldBorder(false), 1.4f))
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
							.Text(FText::FromString(TEXT("左键拖拽 360° · 滚轮缩放 · [A] 自动旋转 · [F] 翻转 · [←/→] 切牌")))
							.Font(FontRegular(10))
							.ColorAndOpacity(kColTextMuted)
						]
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 6, 0))
					[
						MakeStyledButton(
							bAutoTurntableOn ? TEXT("■ 停止旋转 [A]") : TEXT("✦ 自动旋转 [A]"),
							bAutoTurntableOn ? GetThemePillLead() : GetThemePillDark(),
							bAutoTurntableOn ? GetThemeAccent() : kColTextMain,
							11, FMargin(9, 7), true,
							FOnClicked::CreateLambda([this]() { ToggleShowroomAutoTurntable(); return FReply::Handled(); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 6, 0))
					[
						MakeStyledButton(
							TEXT("重置视角"),
							GetThemePillDark(), kColTextMain,
							11, FMargin(9, 7), true,
							FOnClicked::CreateLambda([this]()
							{
								if (TabletopStage.IsValid()) TabletopStage->ResetShowroomInspectPose();
								if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
								RebuildUI();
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
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(GetThemeBackdropDim(0.76f))
		];
	}
	else
	{
		ShowroomOverlay->AddSlot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(GetThemeScrim(0.22f))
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
					.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.90f), 13.0f, GetThemeGoldBorder(false), 1.5f))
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
								MakeStyledButton(TEXT("← 返回主菜单 [Esc]"), GetThemePillDark(), kColTextMain, 12, FMargin(12, 6), true,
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
						// v1.4 Lifetime Collection Progress Strip
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 7))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("生涯已上场图鉴：%d / 54（%.0f%%）"),
									CollectedCardCount, 100.0f * static_cast<float>(CollectedCardCount) / 54.0f)))
								.Font(FontBold(11)).ColorAndOpacity(kColCyan)
							]
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
							[
								SNew(SBox).HeightOverride(6.f)
								[
									SNew(SBorder).BorderImage(GetRoundedBrush(GetThemePillDark(), 3.0f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(0))
									[
										SNew(SHorizontalBox)
										+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, static_cast<float>(CollectedCardCount) / 54.0f))
										[
											SNew(SBorder).BorderImage(GetRoundedBrush(CollectedCardCount > 0 ? kColGold : FLinearColor::Transparent, 3.0f)).BorderBackgroundColor(FLinearColor::White)
										]
										+ SHorizontalBox::Slot().FillWidth(FMath::Max(0.001f, 1.0f - static_cast<float>(CollectedCardCount) / 54.0f))
										[
											SNew(SSpacer)
										]
									]
								]
							]
						]
						// Suit Filter Pills
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
						[
							FilterBar
						]
						// Scrollable 55-Card Grid
						+ SVerticalBox::Slot().FillHeight(1.0f).Padding(FMargin(0, 0, 0, 9))
						[
							SNew(SBorder)
							.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.76f), 10.0f, GetThemeBorderSubtle(), 1.0f))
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
							.BorderImage(GetRoundedBrush(GetThemePillDark(), 10.0f, GetThemeGoldBorder(false), 1.0f))
							.BorderBackgroundColor(FLinearColor::White)
							.Padding(FMargin(12, 8))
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
									.Font(FontRegular(11))
									.ColorAndOpacity(kColTextMain)
									.AutoWrapText(true)
								]
								+ SVerticalBox::Slot().AutoHeight()
								[
									SNew(SHorizontalBox)
									+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
									[
										MakeStyledButton(TEXT("← 上一张 [←]"), GetThemeGlassDark(0.90f), kColTextMain, 12, FMargin(12, 6), true,
											FOnClicked::CreateLambda([this]() { StepShowroomCard(-1); return FReply::Handled(); }))
									]
									+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
									[
										MakeStyledButton(TEXT("下一张 → [→]"), GetThemeGlassDark(0.90f), kColTextMain, 12, FMargin(12, 6), true,
											FOnClicked::CreateLambda([this]() { StepShowroomCard(1); return FReply::Handled(); }))
									]
									+ SHorizontalBox::Slot().FillWidth(1.0f)
									[
										SNew(SSpacer)
									]
									+ SHorizontalBox::Slot().AutoWidth()
									[
										MakeStyledButton(TEXT("★ 查看生涯战绩"), GetThemePillLead(), GetThemeAccent(), 12, FMargin(12, 6), true,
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
	case EFoolUIModal::CardInspect:      ModalBody = BuildCardInspectModal(); break;
	default: break;
	}

	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(GetThemeBackdropDim(0.76f))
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

	// v1.4 Dual-column 5x2 Zero-Scroll Hand Guide — all 10 frozen hand ranks visible in ONE screen on 1080p & 720p!
	auto BuildGuideCell = [this](const FHandGuideRow& Row) -> TSharedRef<SWidget>
	{
		TSharedRef<SHorizontalBox> CardPreview = SNew(SHorizontalBox);
		for (int32 CId : Row.ExampleCardIds)
		{
			CardPreview->AddSlot().AutoWidth().Padding(FMargin(1.5f, 0.f))
			[
				BuildCardVisualTile(CId, FVector2D(34, 48), false, false, false, false, TEXT(""), TEXT(""))
			];
		}

		return SNew(SBorder)
			.BorderImage(GetRoundedBrush(GetThemePillDark(), 8.0f, GetThemeBorderSubtle(), 0.9f))
			.BorderBackgroundColor(FLinearColor::White)
			.Padding(FMargin(10, 6))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(Row.Name)).Font(FontBold(13)).ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("+%d"), Row.Score))).Font(FontBold(14)).ColorAndOpacity(GetThemeAccent())
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2, 0, 0))
					[
						SNew(STextBlock).Text(FText::FromString(Row.Desc)).Font(FontRegular(10)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)
					]
				]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
				[
					SNew(SBox).WidthOverride(186.f).HAlign(HAlign_Right)
					[
						CardPreview
					]
				]
			];
	};

	TSharedRef<SVerticalBox> DualGrid = SNew(SVerticalBox);
	for (int32 r = 0; r < 5; ++r)
	{
		DualGrid->AddSlot().AutoHeight().Padding(FMargin(0, 3))
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 6, 0))
			[
				BuildGuideCell(Rows[r])
			]
			+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(6, 0, 0, 0))
			[
				BuildGuideCell(Rows[r + 5])
			]
		];
	}

	return SNew(SBox).WidthOverride(1120).MaxDesiredHeight(640)
		[
			WrapLuxuryModalFrame(
				SNew(SBorder)
				.BorderImage(WhiteBrush())
				.BorderBackgroundColor(FLinearColor::Transparent)
				.Padding(FMargin(20, 14))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("牌型与规则图鉴（G0 v1.0 · 全 10 种冻结牌型一屏全览）"))).Font(FontBold(18)).ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeStyledButton(TEXT("关闭 [Esc]"), kColDanger, kColTextMain, 12, FMargin(14, 6), true,
								FOnClicked::CreateLambda([this]() { HandleCloseModal(); return FReply::Handled(); }))
						]
					]
					+ SVerticalBox::Slot().AutoHeight()
					[
						DualGrid
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 10, 0, 0))
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.86f), 8.0f, GetThemeGoldBorder(false), 1.0f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(12, 8))
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT(
								"计分公式（G0-03）：单场地投牌 ≥1 激活，场地分 = (公共牌+己方投入牌)全部实体点数 + 最高单一适用牌型分 + 场地效果加成（未投牌得 0 分）。\n"
								"A 与王牌（G0-05/06）：A=1、J=11、Q=12、K=13；大小王基点 0、万能牌型通配但禁复制子集实体牌且不触发普通花色/点数效果。")))
							.Font(FontRegular(11))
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
	auto MatchesTrackerFilter = [this](EFoolCardTrackerStatus St) -> bool
	{
		switch (DeckTrackerFilterIndex)
		{
		case 1: return St == EFoolCardTrackerStatus::UnknownPool;
		case 2: return St != EFoolCardTrackerStatus::UnknownPool;
		case 3: return St == EFoolCardTrackerStatus::DiscardPile;
		default: return true;
		}
	};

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
			const bool bMatchFilter = MatchesTrackerFilter(E.Status);
			if (bUnknown)
			{
				UnknownBySuit[SuitIdx]++;
				if (r >= 10) UnknownCourts++; // J=10, Q=11, K=12 in 0-based index
			}
			Row->AddSlot().AutoWidth().Padding(FMargin(1.5f, 0))
			[
				BuildCardVisualTile(CardId, FVector2D(48, 70),
					bUnknown && bMatchFilter,
					(DeckTrackerFilterIndex == 3 && E.Status == EFoolCardTrackerStatus::DiscardPile),
					!bUnknown || !bMatchFilter,
					false, TEXT(""), StatusToLabel(E.Status))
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
		const bool bMatchFilter = MatchesTrackerFilter(E.Status);
		if (bUnknown) UnknownJokers++;
		JokerRow->AddSlot().AutoWidth().Padding(FMargin(1.5f, 0))
		[
			BuildCardVisualTile(CardId, FVector2D(48, 70),
				bUnknown && bMatchFilter,
				(DeckTrackerFilterIndex == 3 && E.Status == EFoolCardTrackerStatus::DiscardPile),
				!bUnknown || !bMatchFilter,
				false, TEXT(""), StatusToLabel(E.Status))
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
			.BorderImage(GetRoundedBrush(GetThemePillDark(), 10.0f, GetThemeGoldBorder(false), 1.1f))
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
					.Font(FontBold(11)).ColorAndOpacity(GetThemeAccent()).AutoWrapText(true)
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
					// Strict S-02 / AT-11 Privacy Clarification + Interactive Filter Strip
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(FMargin(0, 0, 12, 0))
						[
							SNew(STextBlock)
							.Text(FText::FromString(TEXT("亮卡为「未知池」（牌库剩余 + 对手暗手）；右键任意牌可放大鉴赏，支持 LB/RB 切换筛选。")))
							.Font(FontRegular(11))
							.ColorAndOpacity(kColCyan)
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 4, 0))
						[
							MakeStyledButton(TEXT("全部 (54)"),
								DeckTrackerFilterIndex == 0 ? GetThemePillLead() : GetThemePillDark(),
								DeckTrackerFilterIndex == 0 ? kColGold : kColTextMain, 11, FMargin(9, 4), true,
								FOnClicked::CreateLambda([this]() { DeckTrackerFilterIndex = 0; RebuildUI(); return FReply::Handled(); }))
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 4, 0))
						[
							MakeStyledButton(FString::Printf(TEXT("未知池 (%d)"), Tracker.UnknownPoolCount),
								DeckTrackerFilterIndex == 1 ? GetThemePillLead() : GetThemePillDark(),
								DeckTrackerFilterIndex == 1 ? kColGold : kColTextMain, 11, FMargin(9, 4), true,
								FOnClicked::CreateLambda([this]() { DeckTrackerFilterIndex = 1; RebuildUI(); return FReply::Handled(); }))
						]
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 4, 0))
						[
							MakeStyledButton(FString::Printf(TEXT("合法已知 (%d)"), Tracker.KnownVisibleCount),
								DeckTrackerFilterIndex == 2 ? GetThemePillLead() : GetThemePillDark(),
								DeckTrackerFilterIndex == 2 ? kColGold : kColTextMain, 11, FMargin(9, 4), true,
								FOnClicked::CreateLambda([this]() { DeckTrackerFilterIndex = 2; RebuildUI(); return FReply::Handled(); }))
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeStyledButton(FString::Printf(TEXT("公开弃牌 (%d)"), MatchView.PublicDiscardPile.Num()),
								DeckTrackerFilterIndex == 3 ? GetThemePillLead() : GetThemePillDark(),
								DeckTrackerFilterIndex == 3 ? kColGold : kColTextMain, 11, FMargin(9, 4), true,
								FOnClicked::CreateLambda([this]() { DeckTrackerFilterIndex = 3; RebuildUI(); return FReply::Handled(); }))
						]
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
					// Ordered Public Discard Pile Strip (shows swapped cards clearly without exposing hidden info)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 8, 0, 0))
					[
						SNew(SBorder)
						.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.86f), 7.0f, GetThemeBorderSubtle(), 0.9f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(12, 6))
						[
							SNew(STextBlock)
							.Text(FText::FromString([&]() -> FString
							{
								if (MatchView.PublicDiscardPile.Num() == 0)
								{
									return TEXT("公开弃牌堆：当前暂无换牌弃置记录（0 张）");
								}
								const UFoolCardsCardDataAsset* Cat = GetAssetSub() ? GetAssetSub()->GetCardCatalog() : nullptr;
								FString Seq;
								for (int32 k = 0; k < MatchView.PublicDiscardPile.Num(); ++k)
								{
									if (k > 0) Seq += TEXT(" → ");
									Seq += FormatCardNameForLog(MatchView.PublicDiscardPile[k].CardId, Cat);
								}
								return FString::Printf(TEXT("公开弃牌堆顺序（%d 张）：%s"), MatchView.PublicDiscardPile.Num(), *Seq);
							}()))
							.Font(FontRegular(11))
							.ColorAndOpacity(MatchView.PublicDiscardPile.Num() > 0 ? kColGold : kColTextMuted)
							.AutoWrapText(true)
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
			.BorderImage(GetRoundedBrush(GetThemePillDark(), 8.0f, A.bEffectRevealed ? GetThemeGoldBorder(false) : GetThemeBorderSubtle(), 1.0f))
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
						.Font(FontRegular(12)).ColorAndOpacity(GetThemeAccent())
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

	int32 TurnCounts[5] = { View.PublicLog.Num(), 0, 0, 0, 0 };
	for (const FFoolMatchEventUE& Ev : View.PublicLog)
	{
		if (Ev.TurnNumber >= 1 && Ev.TurnNumber <= 4) TurnCounts[Ev.TurnNumber]++;
	}

	TSharedRef<SHorizontalBox> TurnFilterBar = SNew(SHorizontalBox);
	for (int32 f = 0; f <= 4; ++f)
	{
		const bool bActive = (BattleLogTurnFilter == f);
		const FString PillText = (f == 0)
			? FString::Printf(TEXT("全部 (%d)"), TurnCounts[0])
			: FString::Printf(TEXT("第 %d 回合 (%d)"), f, TurnCounts[f]);
		TurnFilterBar->AddSlot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
		[
			MakeStyledButton(PillText,
				bActive ? GetThemePillLead() : GetThemePillDark(),
				bActive ? kColGold : kColTextMain,
				11, FMargin(10, 5), true,
				FOnClicked::CreateLambda([this, f]()
				{
					BattleLogTurnFilter = f;
					if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::UIButtonClick);
					RebuildUI();
					return FReply::Handled();
				}))
		];
	}

	const UFoolCardsCardDataAsset* Catalog = GetAssetSub() ? GetAssetSub()->GetCardCatalog() : nullptr;
	TSharedRef<SVerticalBox> LogList = SNew(SVerticalBox);
	int32 ShownCount = 0;
	for (int32 i = View.PublicLog.Num() - 1; i >= 0; --i)
	{
		const FFoolMatchEventUE& Ev = View.PublicLog[i];
		if (BattleLogTurnFilter > 0 && Ev.TurnNumber != BattleLogTurnFilter) continue;
		ShownCount++;
		const FString Localized = LocalizeMatchEvent(Ev, Catalog);
		LogList->AddSlot().AutoHeight().Padding(FMargin(0, 3))
		[
			SNew(SBorder).BorderImage(GetRoundedBrush(GetThemePillDark(), 7.0f, GetThemeBorderSubtle(), 0.8f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(10, 6))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(TEXT("[回合 %d] %s"), Ev.TurnNumber, *Localized)))
				.Font(FontRegular(12)).ColorAndOpacity(kColTextMain).AutoWrapText(true)
			]
		];
	}
	if (ShownCount == 0)
	{
		LogList->AddSlot().AutoHeight().Padding(FMargin(0, 14))
		[
			SNew(STextBlock)
			.Text(FText::FromString(TEXT("该回合尚无已公开事件记录。")))
			.Font(FontRegular(12)).ColorAndOpacity(kColTextMuted).Justification(ETextJustify::Center)
		];
	}

	return SNew(SBox).WidthOverride(780).MaxDesiredHeight(580)
		[
			WrapLuxuryModalFrame(
				SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor::Transparent).Padding(FMargin(20, 16))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().FillWidth(1.0f)
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("战局公开记录（支持按回合筛选 · [←/→] 切换）"))).Font(FontBold(17)).ColorAndOpacity(kColGold)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeStyledButton(TEXT("关闭 [Esc]"), kColDanger, kColTextMain, 12, FMargin(14, 6), true,
								FOnClicked::CreateLambda([this]() { HandleCloseModal(); return FReply::Handled(); }))
						]
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
					[
						TurnFilterBar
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
			MakeStyledButton(TEXT("查看牌型与规则"), GetThemePillDark(), GetThemeAccent(), 13, FMargin(16, 10), true,
				FOnClicked::CreateLambda([this]() { HandleOpenModal(EFoolUIModal::HandGuide); return FReply::Handled(); }))
		];
		LeftColumn->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
		[
			MakeStyledButton(bOnboardingCoachActive ? TEXT("关闭实战导览 [G]") : TEXT("开启实战导览 [G]"),
				GetThemePillDark(), kColGold, 13, FMargin(16, 9), true,
				FOnClicked::CreateLambda([this]() { ToggleOnboardingCoach(); return FReply::Handled(); }))
		];
		LeftColumn->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
		[
			MakeStyledButton(TEXT("重新开始本局"), GetThemePillDark(), kColGold, 13, FMargin(16, 10), true,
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
			SNew(SBorder).BorderImage(GetRoundedBrush(GetThemeGlassDark(0.84f), 8.0f, GetThemeBorderSubtle(), 1.0f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(12, 10))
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
				SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor::Transparent).Padding(FMargin(22, 14))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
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
							.Text(FText::FromString(bInBattle ? TEXT("对局暂停 · 系统设置（计时与桌面输入已冻结）") : TEXT("系统设置 · FoolCards-n v1.4.0-rc1（本地自动保存）")))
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
						// v1.3 Art-Deco Chamfered Champagne-Gold Volume Sliders
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeLuxurySliderRow(TEXT("总音量"), Settings.MasterVolume,
								[SaveMutated](float V) { SaveMutated([V](FFoolCardsUserSettingsData& D) { D.MasterVolume = V; }, false); })
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeLuxurySliderRow(TEXT("背景音乐"), Settings.MusicVolume,
								[SaveMutated](float V) { SaveMutated([V](FFoolCardsUserSettingsData& D) { D.MusicVolume = V; }, false); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f)
							[
								MakeLuxurySliderRow(TEXT("卡牌与结算音效"), Settings.SfxVolume,
									[this, SaveMutated](float V)
									{
										SaveMutated([V](FFoolCardsUserSettingsData& D) { D.SfxVolume = V; }, false);
										if (UiAmbientTime - LastSfxPreviewTime >= 0.22f)
										{
											LastSfxPreviewTime = UiAmbientTime;
											if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::CardSelect);
										}
									})
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Bottom).Padding(FMargin(10, 0, 0, 8))
							[
								MakeStyledButton(TEXT("♪ 试听"), GetThemePillLead(), kColGold, 11, FMargin(10, 5), true,
									FOnClicked::CreateLambda([this]()
									{
										if (UFoolCardsAudioSubsystem* Audio = GetAudioSub()) Audio->PlayCue(EFoolAudioCue::CardPlace);
										return FReply::Handled();
									}))
							]
						]
						// AI Difficulty Tier selector (applies to next match, persisted locally)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
							[
								SNew(STextBlock).Text(FText::FromString(bInBattle ? TEXT("AI 难度（下局生效）：") : TEXT("AI 难度："))).Font(FontBold(12)).ColorAndOpacity(kColTextMain)
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("休闲 AI"), Settings.AIDifficulty == EFoolAIDifficulty::Casual ? GetThemePillLead() : GetThemePillDark(),
									Settings.AIDifficulty == EFoolAIDifficulty::Casual ? kColGold : kColTextMain, 12, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.AIDifficulty = EFoolAIDifficulty::Casual; }, false); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("标准 AI"), Settings.AIDifficulty == EFoolAIDifficulty::Standard ? GetThemePillLead() : GetThemePillDark(),
									Settings.AIDifficulty == EFoolAIDifficulty::Standard ? kColGold : kColTextMain, 12, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.AIDifficulty = EFoolAIDifficulty::Standard; }, false); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeStyledButton(TEXT("专家 AI"), Settings.AIDifficulty == EFoolAIDifficulty::Master ? GetThemePillLead() : GetThemePillDark(),
									Settings.AIDifficulty == EFoolAIDifficulty::Master ? kColGold : kColTextMain, 12, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.AIDifficulty = EFoolAIDifficulty::Master; }, false); return FReply::Handled(); }))
							]
						]
						// Resolution toggle
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 7))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("分辨率："))).Font(FontBold(12)).ColorAndOpacity(kColTextMain)
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("1920 × 1080"), Settings.ResolutionIndex == 0 ? GetThemePillLead() : GetThemePillDark(), kColTextMain, 11, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.ResolutionIndex = 0; }, true); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeStyledButton(TEXT("1280 × 720"), Settings.ResolutionIndex == 1 ? GetThemePillLead() : GetThemePillDark(), kColTextMain, 11, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.ResolutionIndex = 1; }, true); return FReply::Handled(); }))
							]
						]
						// v1.4 Low-Spec iGPU / Balanced / Ultra Graphics Quality Preset selector
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 7))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("图形品质："))).Font(FontBold(12)).ColorAndOpacity(kColTextMain)
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("极速核显"), Settings.GraphicsQualityPreset == 0 ? GetThemePillLead() : GetThemePillDark(),
									Settings.GraphicsQualityPreset == 0 ? GetThemeAccent() : kColTextMain, 11, FMargin(9, 4), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.GraphicsQualityPreset = 0; }, true); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("剧场均衡"), Settings.GraphicsQualityPreset == 1 ? GetThemePillLead() : GetThemePillDark(),
									Settings.GraphicsQualityPreset == 1 ? kColGold : kColTextMain, 11, FMargin(9, 4), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.GraphicsQualityPreset = 1; }, true); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeStyledButton(TEXT("旗舰光影"), Settings.GraphicsQualityPreset == 2 ? GetThemePillLead() : GetThemePillDark(),
									Settings.GraphicsQualityPreset == 2 ? kColGold : kColTextMain, 11, FMargin(9, 4), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.GraphicsQualityPreset = 2; }, true); return FReply::Handled(); }))
							]
						]
						// v1.3 Velvet Theater 3D + UI Linked Lighting Theme selector with color swatch dots
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("牌桌光影："))).Font(FontBold(12)).ColorAndOpacity(kColTextMain)
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("● 午夜青金"), Settings.TabletopThemeIndex == 0 ? FLinearColor(0.08f, 0.30f, 0.36f, 0.96f) : GetThemePillDark(),
									Settings.TabletopThemeIndex == 0 ? kColCyan : kColTextMain, 12, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.TabletopThemeIndex = 0; }, false); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("● 绯红歌剧"), Settings.TabletopThemeIndex == 1 ? FLinearColor(0.42f, 0.10f, 0.16f, 0.96f) : GetThemePillDark(),
									Settings.TabletopThemeIndex == 1 ? FLinearColor(0.99f, 0.62f, 0.62f, 1.0f) : kColTextMain, 12, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.TabletopThemeIndex = 1; }, false); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeStyledButton(TEXT("● 翠玉星殿"), Settings.TabletopThemeIndex == 2 ? FLinearColor(0.06f, 0.32f, 0.22f, 0.96f) : GetThemePillDark(),
									Settings.TabletopThemeIndex == 2 ? FLinearColor(0.50f, 0.96f, 0.74f, 1.0f) : kColTextMain, 12, FMargin(10, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.TabletopThemeIndex = 2; }, false); return FReply::Handled(); }))
							]
						]
						// v1.4 FR-021 Keyboard Layout Preset selector (updates all Battle HUD keycaps live!)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 10, 0))
							[
								SNew(STextBlock).Text(FText::FromString(TEXT("键位方案："))).Font(FontBold(12)).ColorAndOpacity(kColTextMain)
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("经典 QWE"), Settings.KeybindPresetIndex == 0 ? GetThemePillLead() : GetThemePillDark(),
									Settings.KeybindPresetIndex == 0 ? kColGold : kColTextMain, 11, FMargin(9, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.KeybindPresetIndex = 0; }, false); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 6, 0))
							[
								MakeStyledButton(TEXT("紧凑 ASD"), Settings.KeybindPresetIndex == 1 ? GetThemePillLead() : GetThemePillDark(),
									Settings.KeybindPresetIndex == 1 ? kColGold : kColTextMain, 11, FMargin(9, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.KeybindPresetIndex = 1; }, false); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeStyledButton(TEXT("高位 UIO"), Settings.KeybindPresetIndex == 2 ? GetThemePillLead() : GetThemePillDark(),
									Settings.KeybindPresetIndex == 2 ? kColGold : kColTextMain, 11, FMargin(9, 5), true,
									FOnClicked::CreateLambda([SaveMutated]() { SaveMutated([](FFoolCardsUserSettingsData& D) { D.KeybindPresetIndex = 2; }, false); return FReply::Handled(); }))
							]
						]
						// v1.3 Custom Art-Deco SDF Sliding Pill Toggle Switches (replacing plain default blue Slate checkboxes!)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 3))
						[
							MakeLuxuryToggleRow(TEXT("开启 60 秒挑战计时（最后 10 秒双提醒）"),
								bInBattle ? View.bTurnTimerEnabled : Settings.bEnableTurnTimer60s, true, GetThemeAccent(),
								[SaveMutated](bool bOn) { SaveMutated([bOn](FFoolCardsUserSettingsData& D) { D.bEnableTurnTimer60s = bOn; }, false); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 3))
						[
							MakeLuxuryToggleRow(TEXT("减少动态效果（缩短翻牌与高亮动画）"),
								Settings.bReducedMotion, true, GetThemeAccent(),
								[SaveMutated](bool bOn) { SaveMutated([bOn](FFoolCardsUserSettingsData& D) { D.bReducedMotion = bOn; }, false); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 3))
						[
							MakeLuxuryToggleRow(TEXT("花色形状与文字双提示（无障碍辅助）"),
								Settings.bShowSuitTextAndShapeHints, true, GetThemeAccent(),
								[SaveMutated](bool bOn) { SaveMutated([bOn](FFoolCardsUserSettingsData& D) { D.bShowSuitTextAndShapeHints = bOn; }, false); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2))
						[
							MakeLuxuryToggleRow(TEXT("手柄震动反馈（XInput 双马达力反馈）"),
								Settings.bEnableGamepadRumble, true, GetThemeAccent(),
								[SaveMutated](bool bOn) { SaveMutated([bOn](FFoolCardsUserSettingsData& D) { D.bEnableGamepadRumble = bOn; }, false); })
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 2))
						[
							MakeLuxuryToggleRow(
								FString::Printf(TEXT("原生 HDR 输出（%s）"),
									(GetSettingsSub() && GetSettingsSub()->IsHDRDisplaySupported())
										? TEXT("支持 1000 nit HDR")
										: TEXT("当前为 SDR 模式")),
								Settings.bEnableHDRDisplay,
								GetSettingsSub() ? GetSettingsSub()->IsHDRDisplaySupported() : false,
								kColGold,
								[SaveMutated](bool bOn) { SaveMutated([bOn](FFoolCardsUserSettingsData& D) { D.bEnableHDRDisplay = bOn; }, true); })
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
			bSelected ? GetThemePillLead() : GetThemePillDark(),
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
				.BorderImage(GetRoundedBrush(GetThemePillDark(), 9.0f, GetThemeGoldBorder(false), 1.0f))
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
				.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.84f), 8.0f, GetThemeBorderSubtle(), 1.0f))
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
						bUnlocked ? GetThemePillLead() : GetThemePillDark(),
						8.5f,
						bUnlocked ? GetThemeGoldBorder(true) : GetThemeBorderSubtle(),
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
					MakeKpiCard(TEXT("最高总分 / 每日"), FString::Printf(TEXT("%d / %d"), Data.HighestMatchScore, Data.BestDailyScore),
						FString::Printf(TEXT("成就 %d/8 · 每日胜 %d 场"), UnlockedAchs, Data.TotalDailyWins), kColTextMain)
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
						bUnlocked ? GetThemePillLead() : GetThemePillDark(),
						8.5f,
						bUnlocked ? GetThemeGoldBorder(false) : GetThemeBorderSubtle(),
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
				SNew(SBorder).BorderImage(GetRoundedBrush(GetThemeGlassDark(0.84f), 8.0f, GetThemeBorderSubtle(), 1.0f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(14, 10))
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
	else if (CareerTabIndex == 2)
	{
		// ==================== TAB 2: RECENT 20 MATCHES & ONE-CLICK DETERMINISTIC SEED REPLAY ====================
		TSharedRef<SVerticalBox> HistoryList = SNew(SVerticalBox);
		if (Data.RecentMatches.Num() == 0)
		{
			HistoryList->AddSlot().AutoHeight().Padding(FMargin(0, 18, 0, 10))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(GetThemePillDark(), 10.0f, GetThemeGoldBorder(false), 1.0f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(28, 22))
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(FMargin(0, 0, 0, 6))
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("✦ 命运档案待启封 ✦"))).Font(FontBold(16)).ColorAndOpacity(kColGold)
					]
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("完成任意一局 4 回合单人对战后，系统会自动记录比分、场地效果与随机种子。\n现在也可以直接点击下方推荐种子开启挑战！")))
						.Font(FontRegular(13)).ColorAndOpacity(kColTextMuted).Justification(ETextJustify::Center).AutoWrapText(true)
					]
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
					.BorderImage(GetRoundedBrush(GetThemePillDark(), 8.5f, GetThemeBorderSubtle(), 1.0f))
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
									TEXT("%s%s%s  ·  %s  ·  赢场 %d:%d（总分 %d:%d）  ·  最佳牌型：%s"),
									Rec.bIsDailyChallenge ? TEXT("✦ [每日] ") : TEXT(""),
									Rec.TrialIndex >= 0 ? *FString::Printf(TEXT("★ [试炼%d] "), Rec.TrialIndex + 1) : TEXT(""),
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
								GetThemeGlassDark(0.90f), bJustCopied ? GetThemeAccent() : kColTextMain, 11, FMargin(10, 6), true,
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

		if (Data.RecentMatches.Num() <= 2)
		{
			HistoryList->AddSlot().AutoHeight().Padding(FMargin(0, 12, 0, 4))
			[
				SNew(STextBlock).Text(FText::FromString(TEXT("✦ 推荐种子快速挑战"))).Font(FontBold(12)).ColorAndOpacity(kColGold)
			];
			HistoryList->AddSlot().AutoHeight().Padding(FMargin(0, 4, 0, 6))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(0, 0, 6, 0))
				[
					SNew(SBorder).BorderImage(GetRoundedBrush(GetThemeGlassDark(0.84f), 9.0f, GetThemeGoldBorder(false), 1.0f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(14, 12))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("每日命运挑战"))).Font(FontBold(13)).ColorAndOpacity(kColGold)]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 3, 0, 8))[SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("离线确定性今日种子（标准 AI）\n当前连胜 %d 天 · 历史最佳 %d 分"), Data.CurrentDailyStreak, Data.BestDailyScore))).Font(FontRegular(11)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)]
						+ SVerticalBox::Slot().AutoHeight()[MakeStyledButton(TEXT("✦ 立即挑战"), kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f), 11, FMargin(10, 5), true,
							FOnClicked::CreateLambda([this]() { StartDailyChallengeFromUI(); return FReply::Handled(); }))]
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(3, 0, 3, 0))
				[
					SNew(SBorder).BorderImage(GetRoundedBrush(GetThemeGlassDark(0.84f), 9.0f, GetThemeBorderSubtle(), 1.0f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(14, 12))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("经典基准 · 20261229"))).Font(FontBold(13)).ColorAndOpacity(GetThemeAccent())]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 3, 0, 8))[SNew(STextBlock).Text(FText::FromString(TEXT("官方回归与走查经典种子\n贤者礼赞 / 宝剑共鸣 / 疾速落子"))).Font(FontRegular(11)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)]
						+ SVerticalBox::Slot().AutoHeight()[MakeStyledButton(TEXT("载入种子"), GetThemePillLead(), kColTextMain, 11, FMargin(10, 5), true,
							FOnClicked::CreateLambda([this]() { StartNewMatchFromUI(true, 20261229LL); return FReply::Handled(); }))]
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(FMargin(6, 0, 0, 0))
				[
					SNew(SBorder).BorderImage(GetRoundedBrush(GetThemeGlassDark(0.84f), 9.0f, GetThemeBorderSubtle(), 1.0f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(14, 12))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight()[SNew(STextBlock).Text(FText::FromString(TEXT("双王演练 · 20261238"))).Font(FontBold(13)).ColorAndOpacity(kColWarning)]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 3, 0, 8))[SNew(STextBlock).Text(FText::FromString(TEXT("适合练手牌型与通配判定\n疾速落子 / 命运再铸 / 贤者礼赞"))).Font(FontRegular(11)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)]
						+ SVerticalBox::Slot().AutoHeight()[MakeStyledButton(TEXT("挑战样本"), GetThemePillLead(), kColTextMain, 11, FMargin(10, 5), true,
							FOnClicked::CreateLambda([this]() { StartNewMatchFromUI(true, 20261238LL); return FReply::Handled(); }))]
					]
				]
			];
		}

		TSharedRef<SVerticalBox> ReplayRoot = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
			[
				SNew(STextBlock)
				.Text(FText::FromString(FString::Printf(
					TEXT("历史战局库（已收录 %d / %d 局）— 点击「复盘此局」将按原对手难度与确定性随机种子重开一模一样的发牌与三场地序列。"),
					Data.RecentMatches.Num(), UFoolCardsCareerSubsystem::kMaxHistoryRecords)))
				.Font(FontRegular(12)).ColorAndOpacity(GetThemeAccent())
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[HistoryList]
			];

		if (Data.RecentMatches.Num() > 2)
		{
			ReplayRoot->AddSlot().AutoHeight().Padding(FMargin(0, 8, 0, 0))
			[
				SNew(SBorder)
				.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.86f), 8.0f, GetThemeGoldBorder(false), 1.0f))
				.BorderBackgroundColor(FLinearColor::White)
				.Padding(FMargin(14, 8))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("✦ 每日命运挑战：当前连胜 %d 天 · 历史最佳 %d 分 · 可直接挑战今日种子或经典种子（20261229）！"),
							Data.CurrentDailyStreak, Data.BestDailyScore)))
						.Font(FontRegular(11)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(10, 0, 6, 0))
					[
						MakeStyledButton(TEXT("✦ 挑战今日种子"), kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f), 11, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { StartDailyChallengeFromUI(); return FReply::Handled(); }))
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						MakeStyledButton(TEXT("经典种子 20261229"), GetThemePillLead(), kColGold, 11, FMargin(12, 6), true,
							FOnClicked::CreateLambda([this]() { StartNewMatchFromUI(true, 20261229LL); return FReply::Handled(); }))
					]
				]
			];
		}

		TabBody = ReplayRoot;
	}
	else
	{
		// ==================== TAB 3: v1.4 CURATED 6 DETERMINISTIC FATE TRIALS (0..18 STARS) ====================
		const int32 TotalStars = CareerSub ? CareerSub->GetTotalTrialStars() : 0;
		const int32 MaxStars = UFoolCardsCareerSubsystem::GetMaxTrialStars();

		TSharedRef<SVerticalBox> TrialGrid = SNew(SVerticalBox);
		const int32 TrialCount = UFoolCardsCareerSubsystem::GetFateTrialCount();
		for (int32 r = 0; r < TrialCount; r += 2)
		{
			TSharedRef<SHorizontalBox> Row = SNew(SHorizontalBox);
			for (int32 c = 0; c < 2 && (r + c) < TrialCount; ++c)
			{
				const int32 TIdx = r + c;
				const FFoolFateTrialDefinition Def = UFoolCardsCareerSubsystem::GetFateTrialDefinition(TIdx);
				const int32 BestStars = CareerSub ? CareerSub->GetTrialBestStars(TIdx) : 0;
				const FString StarGlyph = (BestStars >= 3) ? TEXT("★★★") : (BestStars == 2 ? TEXT("★★☆") : (BestStars == 1 ? TEXT("★☆☆") : TEXT("☆☆☆")));
				const FLinearColor DiffCol = (Def.Difficulty == EFoolAIDifficulty::Master)
					? kColWarning
					: (Def.Difficulty == EFoolAIDifficulty::Standard ? kColGold : kColCyan);

				Row->AddSlot().FillWidth(1.0f).Padding(FMargin(c == 0 ? 0.f : 8.f, 0.f, 0.f, 0.f))
				[
					SNew(SBorder)
					.BorderImage(GetRoundedBrush(
						BestStars >= 3 ? GetThemePillLead() : GetThemePillDark(),
						9.5f,
						BestStars > 0 ? GetThemeGoldBorder(BestStars >= 3) : GetThemeBorderSubtle(),
						BestStars >= 3 ? 1.6f : 1.0f))
					.BorderBackgroundColor(FLinearColor::White)
					.Padding(FMargin(12, 8))
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 3))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
							[
								SNew(STextBlock).Text(FText::FromString(FString::Printf(TEXT("%s  ·  Seed %lld"), *Def.Title, Def.Seed))).Font(FontBold(13)).ColorAndOpacity(kColGold)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(6, 0))
							[
								SNew(SBorder)
								.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.92f), 5.0f, DiffCol, 1.0f))
								.BorderBackgroundColor(FLinearColor::White)
								.Padding(FMargin(6, 2))
								[
									SNew(STextBlock)
									.Text(UFoolCardsCardDataAsset::GetAIDifficultyShortName(Def.Difficulty))
									.Font(FontBold(10)).ColorAndOpacity(DiffCol)
								]
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								SNew(STextBlock).Text(FText::FromString(StarGlyph)).Font(FontBold(14)).ColorAndOpacity(BestStars > 0 ? kColGold : kColTextMuted)
							]
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 3))
						[
							SNew(STextBlock).Text(FText::FromString(Def.Subtitle)).Font(FontRegular(11)).ColorAndOpacity(kColTextMain)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center).Padding(FMargin(0, 0, 8, 0))
							[
								SNew(STextBlock)
								.Text(FText::FromString(FString::Printf(TEXT("1★ 胜 · 2★ ≥%d分 · 3★ %s"),
									Def.TwoStarTargetScore, *Def.ThreeStarDescription)))
								.Font(FontRegular(10)).ColorAndOpacity(kColTextMuted).AutoWrapText(true)
							]
							+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
							[
								MakeStyledButton(
									BestStars >= 3 ? TEXT("✓ 完美复挑战") : TEXT("✦ 挑战此试炼"),
									BestStars >= 3 ? GetThemeGlassDark(0.90f) : kColGoldBtn,
									BestStars >= 3 ? kColCyan : FLinearColor(0.08f, 0.05f, 0.02f, 1.0f),
									11, FMargin(12, 4), true,
									FOnClicked::CreateLambda([this, TIdx]() { StartFateTrialFromUI(TIdx); return FReply::Handled(); }))
							]
						]
					]
				];
			}
			TrialGrid->AddSlot().AutoHeight().Padding(FMargin(0, 0, 0, 6))[Row];
		}

		TabBody = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
			[
				SNew(SBorder).BorderImage(GetRoundedBrush(GetThemeGlassDark(0.86f), 8.0f, GetThemeGoldBorder(false), 1.0f)).BorderBackgroundColor(FLinearColor::White).Padding(FMargin(14, 8))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TEXT("6 大确定性固定种子策略剧本 — 零篡改 G0 v1.0 核心规则，全凭牌技与残局演算冲刺三星满分！")))
						.Font(FontBold(12)).ColorAndOpacity(kColTextMain)
					]
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
					[
						SNew(STextBlock)
						.Text(FText::FromString(FString::Printf(TEXT("试炼总星级：%d / %d ★"), TotalStars, MaxStars)))
						.Font(FontBold(14)).ColorAndOpacity(kColGold)
					]
				]
			]
			+ SVerticalBox::Slot().FillHeight(1.0f)
			[
				SNew(SScrollBox) + SScrollBox::Slot()[TrialGrid]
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
						+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 8, 0))
						[
							MakeTabBtn(FString::Printf(TEXT("历史战局与复盘 (%d/20)"), Data.RecentMatches.Num()), 2)
						]
						+ SHorizontalBox::Slot().AutoWidth()
						[
							MakeTabBtn(FString::Printf(TEXT("✦ 命运试炼 (%d/%d★)"),
								CareerSub ? CareerSub->GetTotalTrialStars() : 0,
								UFoolCardsCareerSubsystem::GetMaxTrialStars()), 3)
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

TSharedRef<SWidget> UFoolCardsRootWidget::BuildCardInspectModal()
{
	const UFoolCardsCardDataAsset* Catalog = GetAssetSub() ? GetAssetSub()->GetCardCatalog() : nullptr;
	const UFoolCardsCareerSubsystem* CareerSub = GetCareerSub();

	FString CardTitle = TEXT("塔罗卡牌详览");
	FString Subtitle = TEXT("命运剧场原创塔罗资产");
	FString PointsLine = TEXT("基础点数：0 分");
	FLinearColor AccentCol = kColGold;
	EFoolCardSuit Suit = EFoolCardSuit::Joker;
	EFoolCardRank Rank = EFoolCardRank::None;

	if (Catalog && InspectCardId >= 0)
	{
		FFoolCardVisualEntry Entry;
		if (Catalog->FindCardEntry(InspectCardId, Entry))
		{
			Suit = Entry.Suit;
			Rank = Entry.Rank;
			AccentCol = UFoolCardsCardDataAsset::GetSuitAccentColor(Suit);
			CardTitle = FString::Printf(TEXT("%s %s"),
				*UFoolCardsCardDataAsset::GetSuitSymbolText(Suit).ToString(),
				*Entry.DisplayName.ToString());
			Subtitle = Entry.TitleSubtitle.ToString();
			PointsLine = (Suit == EFoolCardSuit::Joker)
				? TEXT("基础点数：0 分  ·  万能牌型通配（G0-06 禁复制实体牌，不触发花色/点数效果）")
				: FString::Printf(TEXT("基础点数：%d 分  ·  花色：%s"),
					static_cast<int32>(Rank),
					*UFoolCardsCardDataAsset::GetSuitDisplayName(Suit).ToString());
		}
	}

	const int32 PlayedCount = (CareerSub && InspectCardId >= 0) ? CareerSub->GetCardPlayCount(InspectCardId) : 0;
	const FString LoreText = UFoolCardsCareerSubsystem::GetCardShowroomLore(InspectCardId, Suit, Rank).ToString();

	return SNew(SBox).WidthOverride(680.f)
		[
			WrapLuxuryModalFrame(
				SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(FLinearColor::Transparent).Padding(FMargin(24, 20))
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(0, 0, 22, 0))
					[
						SAssignNew(InspectCardFrame, SBorder)
						.RenderTransformPivot(FVector2D(0.5f, 0.5f))
						.BorderImage(GetRoundedBrush(GetThemeGlassDark(0.96f), 10.0f, GetThemeGoldBorder(true), 2.0f))
						.BorderBackgroundColor(FLinearColor::White)
						.Padding(FMargin(4.f))
						[
							SNew(SOverlay)
							.Clipping(EWidgetClipping::ClipToBounds)
							+ SOverlay::Slot()
							[
								SNew(SImage).Image(GetCardBrush(InspectCardId, FVector2D(200.f, 290.f)))
							]
							+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Fill)
							[
								SAssignNew(InspectSheenStrip, SBorder)
								.Visibility(EVisibility::Collapsed)
								.BorderImage(GetRoundedBrush(FLinearColor(1.0f, 0.96f, 0.84f, 0.22f), 2.0f))
								.BorderBackgroundColor(FLinearColor::White)
								.RenderTransform(FSlateRenderTransform(FShear2D(-0.28f, 0.0f), FVector2D(90.0f, 0.0f)))
								[
									SNew(SBox).WidthOverride(44.f)
								]
							]
						]
					]
					+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 4))
						[
							SNew(STextBlock).Text(FText::FromString(TEXT("卡牌详览放大镜（右键点击任意卡牌开启）"))).Font(FontBold(11)).ColorAndOpacity(kColCyan)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 6))
						[
							SNew(STextBlock).Text(FText::FromString(CardTitle)).Font(FontBold(22)).ColorAndOpacity(AccentCol)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 8))
						[
							SNew(STextBlock).Text(FText::FromString(Subtitle)).Font(FontRegular(13)).ColorAndOpacity(kColTextMuted)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							MakeArtDecoDivider(4.0f)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 8, 0, 6))
						[
							SNew(STextBlock).Text(FText::FromString(PointsLine)).Font(FontBold(12)).ColorAndOpacity(kColGold).AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 10))
						[
							SNew(STextBlock).Text(FText::FromString(LoreText)).Font(FontRegular(12)).ColorAndOpacity(kColTextMain).AutoWrapText(true)
						]
						+ SVerticalBox::Slot().AutoHeight().Padding(FMargin(0, 0, 0, 14))
						[
							SNew(STextBlock)
							.Text(FText::FromString(FString::Printf(TEXT("生涯累计投入：%d 次"), PlayedCount)))
							.Font(FontBold(12)).ColorAndOpacity(kColCyan)
						]
						+ SVerticalBox::Slot().AutoHeight()
						[
							SNew(SHorizontalBox)
							+ SHorizontalBox::Slot().AutoWidth().Padding(FMargin(0, 0, 10, 0))
							[
								MakeStyledButton(
									(ActiveScreen != EFoolUIScreen::Battle) ? TEXT("✦ 前往 3D 陈列室 [C]") : TEXT("对局中不可离场"),
									kColGoldBtn, FLinearColor(0.08f, 0.05f, 0.02f, 1.0f), 12, FMargin(14, 8),
									ActiveScreen != EFoolUIScreen::Battle,
									FOnClicked::CreateLambda([this]() { OpenCardShowroom(InspectCardId); return FReply::Handled(); }))
							]
							+ SHorizontalBox::Slot().AutoWidth()
							[
								MakeStyledButton(TEXT("关闭 [Esc]"), kColDanger, kColTextMain, 12, FMargin(14, 8), true,
									FOnClicked::CreateLambda([this]() { HandleCloseModal(); return FReply::Handled(); }))
							]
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
		Body = TEXT("将永久清空胜负战绩、10 大牌型点亮记录、8 项命运成就、命运试炼星级与 20 局历史种子复盘库，且无法恢复。");
		ConfirmBtnLabel = TEXT("确认清空 [Enter]");
	}

	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBorder).BorderImage(WhiteBrush()).BorderBackgroundColor(GetThemeBackdropDim(0.82f))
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
								MakeStyledButton(TEXT("取消 [Esc]"), GetThemeGlassDark(0.90f), kColTextMain, 13, FMargin(16, 8), true,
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
