#include "Settings/FoolCardsCareerSubsystem.h"

#include "Data/FoolCardsCardDataAsset.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/DateTime.h"

void FFoolCardsCareerData::EnsureNormalized()
{
	if (DifficultyStats.Num() < 3)
	{
		DifficultyStats.SetNum(3);
	}
	if (HandRankCounts.Num() < 11)
	{
		HandRankCounts.SetNumZeroed(11);
	}
	if (CardPlayCounts.Num() < 54)
	{
		CardPlayCounts.SetNumZeroed(54);
	}
	constexpr int32 kAchCount = static_cast<int32>(EFoolCareerAchievementId::Count);
	if (UnlockedAchievements.Num() < kAchCount)
	{
		UnlockedAchievements.SetNumZeroed(kAchCount);
	}
	if (RecentMatches.Num() > UFoolCardsCareerSubsystem::kMaxHistoryRecords)
	{
		RecentMatches.SetNum(UFoolCardsCareerSubsystem::kMaxHistoryRecords);
	}
	if (TrialBestStars.Num() < UFoolCardsCareerSubsystem::kFateTrialCount)
	{
		TrialBestStars.SetNumZeroed(UFoolCardsCareerSubsystem::kFateTrialCount);
	}
	for (int32& Stars : TrialBestStars)
	{
		Stars = FMath::Clamp(Stars, 0, 3);
	}
}

void UFoolCardsCareerSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	ActiveSaveSlotName = kDefaultSaveSlotName;
	CareerData.EnsureNormalized();
	LoadCareerFromDisk();
}

void UFoolCardsCareerSubsystem::LoadCareerFromDisk()
{
	const FString SlotName = GetActiveSaveSlotName();
	if (UGameplayStatics::DoesSaveGameExist(SlotName, kUserIndex))
	{
		if (USaveGame* Loaded = UGameplayStatics::LoadGameFromSlot(SlotName, kUserIndex))
		{
			if (UFoolCardsCareerSaveGame* Typed = Cast<UFoolCardsCareerSaveGame>(Loaded))
			{
				CareerData = Typed->CareerData;
				CareerData.EnsureNormalized();
				return;
			}
		}
	}
	CareerData = FFoolCardsCareerData{};
	CareerData.EnsureNormalized();
}

bool UFoolCardsCareerSubsystem::SaveCareerToDisk() const
{
	UFoolCardsCareerSaveGame* SaveObj = Cast<UFoolCardsCareerSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UFoolCardsCareerSaveGame::StaticClass()));
	if (!SaveObj)
	{
		return false;
	}
	SaveObj->CareerData = CareerData;
	return UGameplayStatics::SaveGameToSlot(SaveObj, GetActiveSaveSlotName(), kUserIndex);
}

void UFoolCardsCareerSubsystem::ResetCareerData(bool bSaveToDisk)
{
	CareerData = FFoolCardsCareerData{};
	CareerData.EnsureNormalized();
	LastRecordedSessionId = -1;
	if (bSaveToDisk)
	{
		SaveCareerToDisk();
	}
	OnCareerUpdated.Broadcast(CareerData);
}

bool UFoolCardsCareerSubsystem::RecordCompletedMatch(
	const FFoolPlayerVisibleViewUE& FinalView,
	int32 MatchSessionId,
	TArray<FString>& OutNewlyUnlockedNotes,
	bool bPersistToDisk,
	bool bIsDailyChallenge,
	int32 DailyDateKeyOverride,
	int32 TrialIndex)
{
	OutNewlyUnlockedNotes.Empty();

	if (bRecordingSuppressed || FinalView.Phase != EFoolMatchPhase::MatchEnded)
	{
		return false;
	}
	if (MatchSessionId >= 0 && MatchSessionId == LastRecordedSessionId)
	{
		return false;
	}
	LastRecordedSessionId = MatchSessionId;
	CareerData.EnsureNormalized();

	const FFoolMatchResultUE& Res = FinalView.FinalResult;
	const int32 DiffIdx = FMath::Clamp(static_cast<int32>(FinalView.AIDifficulty), 0, 2);
	FFoolDifficultyCareerStats& DiffStat = CareerData.DifficultyStats[DiffIdx];

	CareerData.TotalMatches++;
	DiffStat.Matches++;

	if (Res.Outcome == EFoolMatchOutcome::PlayerWin)
	{
		CareerData.TotalWins++;
		DiffStat.Wins++;
		CareerData.CurrentWinStreak++;
		CareerData.BestWinStreak = FMath::Max(CareerData.BestWinStreak, CareerData.CurrentWinStreak);
	}
	else if (Res.Outcome == EFoolMatchOutcome::AIWin)
	{
		CareerData.TotalLosses++;
		DiffStat.Losses++;
		CareerData.CurrentWinStreak = 0;
	}
	else
	{
		CareerData.TotalDraws++;
		DiffStat.Draws++;
		CareerData.CurrentWinStreak = 0;
	}

	CareerData.HighestMatchScore = FMath::Max(CareerData.HighestMatchScore, Res.PlayerTotalScore);

	EFoolHandRank BestMatchHand = EFoolHandRank::None;
	TArray<EFoolArenaEffectId> ArenaEffects;
	ArenaEffects.Reserve(3);

	for (int32 i = 0; i < FinalView.Arenas.Num() && i < 3; ++i)
	{
		const FFoolArenaViewUE& Arena = FinalView.Arenas[i];
		ArenaEffects.Add(Arena.RevealedEffectId);

		CareerData.HighestSingleArenaScore = FMath::Max(CareerData.HighestSingleArenaScore, Arena.PlayerScore.TotalScore);

		// Track lifetime committed card counts for Showroom display
		for (const FFoolCardInstanceUE& C : Arena.PlayerCommitted)
		{
			if (C.CardId >= 0 && C.CardId < 54)
			{
				CareerData.CardPlayCounts[C.CardId]++;
			}
		}

		// Track 10 frozen hand ranks (1..10)
		const uint8 HandIdx = static_cast<uint8>(Arena.PlayerScore.BestHandRank);
		if (HandIdx >= 1 && HandIdx <= 10)
		{
			if (CareerData.HandRankCounts[HandIdx] == 0)
			{
				OutNewlyUnlockedNotes.Add(FString::Printf(TEXT("解锁新牌型图鉴：【%s】"),
					*UFoolCardsCardDataAsset::GetHandRankDisplayName(Arena.PlayerScore.BestHandRank).ToString()));
			}
			CareerData.HandRankCounts[HandIdx]++;
			if (HandIdx > static_cast<uint8>(BestMatchHand))
			{
				BestMatchHand = Arena.PlayerScore.BestHandRank;
			}
		}
	}

	// Prepend compact match history record (newest first, capped to 20 entries)
	FFoolMatchHistoryRecord Entry;
	Entry.TimestampText = FDateTime::Now().ToString(TEXT("%Y-%m-%d %H:%M"));
	Entry.MatchSeed = FinalView.MatchSeed;
	Entry.AIDifficulty = FinalView.AIDifficulty;
	Entry.Outcome = Res.Outcome;
	Entry.PlayerArenaWins = Res.PlayerArenaWins;
	Entry.AIArenaWins = Res.AIArenaWins;
	Entry.TiedArenas = Res.TiedArenas;
	Entry.PlayerTotalScore = Res.PlayerTotalScore;
	Entry.AITotalScore = Res.AITotalScore;
	Entry.BestHandRank = BestMatchHand;
	Entry.ArenaEffects = ArenaEffects;
	Entry.bIsDailyChallenge = bIsDailyChallenge;
	Entry.TrialIndex = (TrialIndex >= 0 && TrialIndex < kFateTrialCount) ? TrialIndex : -1;

	CareerData.RecentMatches.Insert(Entry, 0);
	if (CareerData.RecentMatches.Num() > kMaxHistoryRecords)
	{
		CareerData.RecentMatches.SetNum(kMaxHistoryRecords);
	}

	// Track offline Daily Fate Seed Challenge progress (zero G0 rule change!)
	if (bIsDailyChallenge)
	{
		const int32 DateKey = (DailyDateKeyOverride > 0) ? DailyDateKeyOverride : GetTodayDailyChallengeDateKey();
		const bool bFirstCompletionToday = (CareerData.LastDailyCompletedDateKey != DateKey);
		const bool bFirstWinToday = (Res.Outcome == EFoolMatchOutcome::PlayerWin && CareerData.LastDailyWonDateKey != DateKey);

		if (bFirstCompletionToday)
		{
			CareerData.TotalDailyCompleted++;
			CareerData.LastDailyCompletedDateKey = DateKey;
			OutNewlyUnlockedNotes.Add(FString::Printf(TEXT("完成今日命运挑战（%04d-%02d-%02d）"),
				DateKey / 10000, (DateKey / 100) % 100, DateKey % 100));
		}
		if (Res.PlayerTotalScore > CareerData.BestDailyScore)
		{
			CareerData.BestDailyScore = Res.PlayerTotalScore;
		}
		if (bFirstWinToday)
		{
			// Check if previous won date was literally yesterday in local calendar
			const int32 PrevY = CareerData.LastDailyWonDateKey / 10000;
			const int32 PrevM = (CareerData.LastDailyWonDateKey / 100) % 100;
			const int32 PrevD = CareerData.LastDailyWonDateKey % 100;
			const int32 CurY = DateKey / 10000;
			const int32 CurM = (DateKey / 100) % 100;
			const int32 CurD = DateKey % 100;
			bool bConsecutiveDay = false;
			if (PrevY >= 2020 && PrevM >= 1 && PrevM <= 12 && PrevD >= 1 && PrevD <= 31
				&& CurY >= 2020 && CurM >= 1 && CurM <= 12 && CurD >= 1 && CurD <= 31)
			{
				const FDateTime PrevDate(PrevY, PrevM, PrevD);
				const FDateTime CurDate(CurY, CurM, CurD);
				bConsecutiveDay = ((CurDate - PrevDate).GetDays() == 1);
			}
			CareerData.CurrentDailyStreak = bConsecutiveDay ? (CareerData.CurrentDailyStreak + 1) : 1;
			CareerData.TotalDailyWins++;
			CareerData.LastDailyWonDateKey = DateKey;
		}
	}

	// Evaluate 8 Career Milestones
	auto TryUnlock = [&](EFoolCareerAchievementId AchId, bool bCondition)
	{
		const int32 Idx = static_cast<int32>(AchId);
		if (bCondition && CareerData.UnlockedAchievements.IsValidIndex(Idx) && !CareerData.UnlockedAchievements[Idx])
		{
			CareerData.UnlockedAchievements[Idx] = true;
			OutNewlyUnlockedNotes.Add(FString::Printf(TEXT("达成命运成就：【%s】"), *GetAchievementTitle(AchId).ToString()));
		}
	};

	TryUnlock(EFoolCareerAchievementId::FirstVictory, CareerData.TotalWins >= 1);
	TryUnlock(EFoolCareerAchievementId::WinStreak3, CareerData.BestWinStreak >= 3);
	TryUnlock(EFoolCareerAchievementId::Sweep3To0, Res.Outcome == EFoolMatchOutcome::PlayerWin && Res.PlayerArenaWins == 3);
	TryUnlock(EFoolCareerAchievementId::BeatMasterAI, Res.Outcome == EFoolMatchOutcome::PlayerWin && FinalView.AIDifficulty == EFoolAIDifficulty::Master);
	TryUnlock(EFoolCareerAchievementId::HighScore280, Res.PlayerTotalScore >= 280);
	TryUnlock(EFoolCareerAchievementId::HighHandAchieved, static_cast<uint8>(BestMatchHand) >= static_cast<uint8>(EFoolHandRank::FullHouse));
	TryUnlock(EFoolCareerAchievementId::HandMastery6, GetUnlockedHandRankCount() >= 6);
	TryUnlock(EFoolCareerAchievementId::Veteran10, CareerData.TotalMatches >= 10);

	// Evaluate v1.4 Curated Fate Trial star mastery (0..3 stars, strictly read-only from FinalView)
	if (TrialIndex >= 0 && TrialIndex < kFateTrialCount)
	{
		const int32 EarnedStars = EvaluateTrialStars(TrialIndex, FinalView);
		const int32 PrevStars = CareerData.TrialBestStars[TrialIndex];
		if (EarnedStars > PrevStars)
		{
			CareerData.TrialBestStars[TrialIndex] = EarnedStars;
			const FFoolFateTrialDefinition Def = GetFateTrialDefinition(TrialIndex);
			const FString StarGlyph = (EarnedStars >= 3) ? TEXT("★★★") : (EarnedStars == 2 ? TEXT("★★☆") : TEXT("★☆☆"));
			OutNewlyUnlockedNotes.Add(FString::Printf(TEXT("试炼突破：【%s】达成 %s"), *Def.Title, *StarGlyph));
		}
	}

	if (bPersistToDisk)
	{
		SaveCareerToDisk();
	}

	OnCareerUpdated.Broadcast(CareerData);
	return true;
}

int32 UFoolCardsCareerSubsystem::GetUnlockedHandRankCount() const
{
	int32 Count = 0;
	for (int32 i = 1; i <= 10 && i < CareerData.HandRankCounts.Num(); ++i)
	{
		if (CareerData.HandRankCounts[i] > 0)
		{
			Count++;
		}
	}
	return Count;
}

int32 UFoolCardsCareerSubsystem::GetUnlockedAchievementCount() const
{
	int32 Count = 0;
	for (bool bUnlocked : CareerData.UnlockedAchievements)
	{
		if (bUnlocked)
		{
			Count++;
		}
	}
	return Count;
}

int32 UFoolCardsCareerSubsystem::GetCardPlayCount(int32 CardId) const
{
	if (CardId >= 0 && CardId < CareerData.CardPlayCounts.Num())
	{
		return CareerData.CardPlayCounts[CardId];
	}
	return 0;
}

int32 UFoolCardsCareerSubsystem::GetCollectedCardCount() const
{
	int32 Count = 0;
	for (int32 i = 0; i < 54 && i < CareerData.CardPlayCounts.Num(); ++i)
	{
		if (CareerData.CardPlayCounts[i] > 0)
		{
			Count++;
		}
	}
	return Count;
}

FFoolFateTrialDefinition UFoolCardsCareerSubsystem::GetFateTrialDefinition(int32 TrialIndex)
{
	FFoolFateTrialDefinition Def;
	const int32 Idx = FMath::Clamp(TrialIndex, 0, kFateTrialCount - 1);
	Def.TrialIndex = Idx;

	switch (Idx)
	{
	case 0:
		Def.Seed = 20261229LL;
		Def.Difficulty = EFoolAIDifficulty::Casual;
		Def.TwoStarTargetScore = 220;
		Def.ThreeStarRule = EFoolTrialMasteryRule::Sweep3To0;
		Def.Title = TEXT("试炼 I · 命运序幕");
		Def.Subtitle = TEXT("经典基准牌局，检验三路节奏与换牌基本功");
		Def.ThreeStarDescription = TEXT("以 3 : 0 完胜全部三座场地");
		break;
	case 1:
		Def.Seed = 20261238LL;
		Def.Difficulty = EFoolAIDifficulty::Casual;
		Def.TwoStarTargetScore = 235;
		Def.ThreeStarRule = EFoolTrialMasteryRule::HighHandFullHousePlus;
		Def.Title = TEXT("试炼 II · 愚者戏法");
		Def.Subtitle = TEXT("围绕关键公牌与换牌窗口构筑高阶牌型爆发");
		Def.ThreeStarDescription = TEXT("单场达成「满座」或更高阶牌型");
		break;
	case 2:
		Def.Seed = 20270101LL;
		Def.Difficulty = EFoolAIDifficulty::Standard;
		Def.TwoStarTargetScore = 245;
		Def.ThreeStarRule = EFoolTrialMasteryRule::ScoreMargin35Plus;
		Def.Title = TEXT("试炼 III · 星轨交锋");
		Def.Subtitle = TEXT("标准 AI 对抗，考验中后回合场地让舍与反超");
		Def.ThreeStarDescription = TEXT("获胜且全场总分净胜对手 ≥ 35 分");
		break;
	case 3:
		Def.Seed = 20270108LL;
		Def.Difficulty = EFoolAIDifficulty::Standard;
		Def.TwoStarTargetScore = 255;
		Def.ThreeStarRule = EFoolTrialMasteryRule::Sweep3To0;
		Def.Title = TEXT("试炼 IV · 潮汐博弈");
		Def.Subtitle = TEXT("精准计算未知余量池，在四回合内锁死三路优势");
		Def.ThreeStarDescription = TEXT("在标准 AI 压迫下以 3 : 0 完胜");
		break;
	case 4:
		Def.Seed = 20270115LL;
		Def.Difficulty = EFoolAIDifficulty::Master;
		Def.TwoStarTargetScore = 255;
		Def.ThreeStarRule = EFoolTrialMasteryRule::HighHandFullHousePlus;
		Def.Title = TEXT("试炼 V · 宗师帷幕");
		Def.Subtitle = TEXT("迎战专家 AI，在盲提交博弈中夺取高阶牌型胜势");
		Def.ThreeStarDescription = TEXT("击败专家 AI 且单场达成「满座+」");
		break;
	default:
		Def.Seed = 20270122LL;
		Def.Difficulty = EFoolAIDifficulty::Master;
		Def.TwoStarTargetScore = 265;
		Def.ThreeStarRule = EFoolTrialMasteryRule::HighScore270Plus;
		Def.Title = TEXT("试炼 VI · 终极愚者");
		Def.Subtitle = TEXT("巅峰专家级残局演算，追求极致三路总分爆发");
		Def.ThreeStarDescription = TEXT("击败专家 AI 且全场总分 ≥ 270 分");
		break;
	}
	return Def;
}

int32 UFoolCardsCareerSubsystem::EvaluateTrialStars(int32 TrialIndex, const FFoolPlayerVisibleViewUE& FinalView)
{
	if (TrialIndex < 0 || TrialIndex >= kFateTrialCount || FinalView.Phase != EFoolMatchPhase::MatchEnded)
	{
		return 0;
	}
	const FFoolMatchResultUE& Res = FinalView.FinalResult;
	if (Res.Outcome != EFoolMatchOutcome::PlayerWin)
	{
		return 0;
	}

	const FFoolFateTrialDefinition Def = GetFateTrialDefinition(TrialIndex);
	int32 Stars = 1; // 1 Star: win the trial
	if (Res.PlayerTotalScore < Def.TwoStarTargetScore)
	{
		return Stars;
	}
	Stars = 2; // 2 Stars: win + hit 2-star score threshold

	bool bThreeStarMet = false;
	switch (Def.ThreeStarRule)
	{
	case EFoolTrialMasteryRule::Sweep3To0:
		bThreeStarMet = (Res.PlayerArenaWins == 3);
		break;
	case EFoolTrialMasteryRule::HighHandFullHousePlus:
		for (const FFoolArenaViewUE& A : FinalView.Arenas)
		{
			if (static_cast<uint8>(A.PlayerScore.BestHandRank) >= static_cast<uint8>(EFoolHandRank::FullHouse))
			{
				bThreeStarMet = true;
				break;
			}
		}
		break;
	case EFoolTrialMasteryRule::ScoreMargin35Plus:
		bThreeStarMet = ((Res.PlayerTotalScore - Res.AITotalScore) >= 35);
		break;
	case EFoolTrialMasteryRule::HighScore270Plus:
		bThreeStarMet = (Res.PlayerTotalScore >= 270);
		break;
	default:
		break;
	}

	if (bThreeStarMet)
	{
		Stars = 3;
	}
	return Stars;
}

int32 UFoolCardsCareerSubsystem::GetTrialBestStars(int32 TrialIndex) const
{
	if (TrialIndex >= 0 && TrialIndex < CareerData.TrialBestStars.Num())
	{
		return FMath::Clamp(CareerData.TrialBestStars[TrialIndex], 0, 3);
	}
	return 0;
}

int32 UFoolCardsCareerSubsystem::GetTotalTrialStars() const
{
	int32 Sum = 0;
	for (int32 i = 0; i < kFateTrialCount && i < CareerData.TrialBestStars.Num(); ++i)
	{
		Sum += FMath::Clamp(CareerData.TrialBestStars[i], 0, 3);
	}
	return Sum;
}

int32 UFoolCardsCareerSubsystem::GetTodayDailyChallengeDateKey()
{
	const FDateTime Now = FDateTime::Now();
	return Now.GetYear() * 10000 + Now.GetMonth() * 100 + Now.GetDay();
}

int64 UFoolCardsCareerSubsystem::GetDailyChallengeSeedForDateKey(int32 DateKey)
{
	return static_cast<int64>(FMath::Max(20260101, DateKey));
}

bool UFoolCardsCareerSubsystem::HasCompletedDailyChallenge(int32 DateKey) const
{
	return DateKey > 0 && CareerData.LastDailyCompletedDateKey == DateKey;
}

bool UFoolCardsCareerSubsystem::HasWonDailyChallenge(int32 DateKey) const
{
	return DateKey > 0 && CareerData.LastDailyWonDateKey == DateKey;
}

FText UFoolCardsCareerSubsystem::GetAchievementTitle(EFoolCareerAchievementId Id)
{
	switch (Id)
	{
	case EFoolCareerAchievementId::FirstVictory:     return FText::FromString(TEXT("初临剧场"));
	case EFoolCareerAchievementId::WinStreak3:       return FText::FromString(TEXT("连战连捷"));
	case EFoolCareerAchievementId::Sweep3To0:        return FText::FromString(TEXT("三路完胜"));
	case EFoolCareerAchievementId::BeatMasterAI:     return FText::FromString(TEXT("破局宗师"));
	case EFoolCareerAchievementId::HighScore280:     return FText::FromString(TEXT("星辉满贯"));
	case EFoolCareerAchievementId::HighHandAchieved: return FText::FromString(TEXT("满座之上"));
	case EFoolCareerAchievementId::HandMastery6:     return FText::FromString(TEXT("博识旅人"));
	case EFoolCareerAchievementId::Veteran10:        return FText::FromString(TEXT("剧场常客"));
	default:                                         return FText::FromString(TEXT("未知成就"));
	}
}

FText UFoolCardsCareerSubsystem::GetAchievementDescription(EFoolCareerAchievementId Id)
{
	switch (Id)
	{
	case EFoolCareerAchievementId::FirstVictory:     return FText::FromString(TEXT("赢下首场单人对局"));
	case EFoolCareerAchievementId::WinStreak3:       return FText::FromString(TEXT("达成连续 3 场胜利"));
	case EFoolCareerAchievementId::Sweep3To0:        return FText::FromString(TEXT("以 3 : 0 拿下全部三个场地"));
	case EFoolCareerAchievementId::BeatMasterAI:     return FText::FromString(TEXT("在专家 AI 难度下获得胜利"));
	case EFoolCareerAchievementId::HighScore280:     return FText::FromString(TEXT("单局全场总分达到 280 分及以上"));
	case EFoolCareerAchievementId::HighHandAchieved: return FText::FromString(TEXT("单场达成「满座」或更高阶牌型"));
	case EFoolCareerAchievementId::HandMastery6:     return FText::FromString(TEXT("累计解锁至少 6 种冻结牌型图鉴"));
	case EFoolCareerAchievementId::Veteran10:        return FText::FromString(TEXT("累计完成 10 局完整策略对局"));
	default:                                         return FText::GetEmpty();
	}
}

FText UFoolCardsCareerSubsystem::GetCardShowroomLore(int32 CardId, EFoolCardSuit Suit, EFoolCardRank Rank)
{
	if (CardId < 0)
	{
		return FText::FromString(TEXT("命运剧场统一卡背：八芒星盘与碧蓝棱晶象征共享 54 张实体牌库的公平守恒，所有未揭晓暗牌均以此纹章覆面。"));
	}
	if (Rank == EFoolCardRank::JokerBig)
	{
		return FText::FromString(TEXT("鎏金愚者（大王）：基础点数 0；在牌型判定阶段可无损替代任意标准牌（禁复制同池已有实体牌），不触发普通花色/点数场地加成。"));
	}
	if (Rank == EFoolCardRank::JokerSmall)
	{
		return FText::FromString(TEXT("银月愚者（小王）：基础点数 0；与大王通配语义完全等价，双王同场时自动按确定性全序分选不同替身以最大化牌型收益。"));
	}

	FString SuitLore;
	switch (Suit)
	{
	case EFoolCardSuit::Swords: SuitLore = TEXT("宝剑花色（同分优先序第 1 位），受【宝剑共鸣】场地加成（每张实体 +15 分）。"); break;
	case EFoolCardSuit::Cups:   SuitLore = TEXT("奖杯花色（同分优先序第 2 位），受【奖杯共鸣】场地加成（每张实体 +15 分）。"); break;
	case EFoolCardSuit::Wands:  SuitLore = TEXT("权杖花色（同分优先序第 3 位），适合构建同色星阵与低干扰稳定序列。"); break;
	case EFoolCardSuit::Stars:  SuitLore = TEXT("星星花色（同分优先序第 4 位），高频衔接公共牌构建双偶、满座与同色组合。"); break;
	default: break;
	}

	if (Rank == EFoolCardRank::Jack || Rank == EFoolCardRank::Queen || Rank == EFoolCardRank::King)
	{
		return FText::FromString(FString::Printf(TEXT("宫廷高阶牌（基础 %d 点）：自带高额点数支撑，且在【宫廷加冕】场地可额外获 +15 特殊加成。%s"),
			static_cast<int32>(Rank), *SuitLore));
	}
	if (Rank == EFoolCardRank::Ace)
	{
		return FText::FromString(FString::Printf(TEXT("星环首牌 A（基础 1 点）：同时衔接低位顺子 A-2-3-4-5 与唯一高位顺子 10-J-Q-K-A（完美序列核心组件）。%s"), *SuitLore));
	}
	return FText::FromString(FString::Printf(TEXT("数字序列牌（基础 %d 点）：兼具稳定基础点数与多路顺子/对子/同色构筑弹性。%s"),
		static_cast<int32>(Rank), *SuitLore));
}
