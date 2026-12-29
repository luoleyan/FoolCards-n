#include "Data/FoolCardsCardDataAsset.h"

namespace
{
	const TCHAR* GetSuitKey(EFoolCardSuit Suit)
	{
		switch (Suit)
		{
		case EFoolCardSuit::Swords: return TEXT("swords");
		case EFoolCardSuit::Cups:   return TEXT("cups");
		case EFoolCardSuit::Wands:  return TEXT("wands");
		case EFoolCardSuit::Stars:  return TEXT("stars");
		default:                    return TEXT("joker");
		}
	}

	const TCHAR* GetRankKey(EFoolCardRank Rank)
	{
		switch (Rank)
		{
		case EFoolCardRank::Ace:   return TEXT("A");
		case EFoolCardRank::Two:   return TEXT("2");
		case EFoolCardRank::Three: return TEXT("3");
		case EFoolCardRank::Four:  return TEXT("4");
		case EFoolCardRank::Five:  return TEXT("5");
		case EFoolCardRank::Six:   return TEXT("6");
		case EFoolCardRank::Seven: return TEXT("7");
		case EFoolCardRank::Eight: return TEXT("8");
		case EFoolCardRank::Nine:  return TEXT("9");
		case EFoolCardRank::Ten:   return TEXT("10");
		case EFoolCardRank::Jack:  return TEXT("J");
		case EFoolCardRank::Queen: return TEXT("Q");
		case EFoolCardRank::King:  return TEXT("K");
		default:                   return TEXT("");
		}
	}

	FString GetCardSubtitle(EFoolCardSuit Suit, EFoolCardRank Rank)
	{
		if (Suit == EFoolCardSuit::Swords)
		{
			if (Rank == EFoolCardRank::Ace)   return TEXT("苍穹断刃");
			if (Rank == EFoolCardRank::Jack)  return TEXT("霜刃游侠");
			if (Rank == EFoolCardRank::Queen) return TEXT("镜湖裁决者");
			if (Rank == EFoolCardRank::King)  return TEXT("苍穹铁卫");
		}
		else if (Suit == EFoolCardSuit::Cups)
		{
			if (Rank == EFoolCardRank::Ace)   return TEXT("绯红圣盏");
			if (Rank == EFoolCardRank::Jack)  return TEXT("绯面伶人");
			if (Rank == EFoolCardRank::Queen) return TEXT("琉璃占梦师");
			if (Rank == EFoolCardRank::King)  return TEXT("红月假面君");
		}
		else if (Suit == EFoolCardSuit::Wands)
		{
			if (Rank == EFoolCardRank::Ace)   return TEXT("翡翠星枝");
			if (Rank == EFoolCardRank::Jack)  return TEXT("青羽信使");
			if (Rank == EFoolCardRank::Queen) return TEXT("森灵织梦者");
			if (Rank == EFoolCardRank::King)  return TEXT("古树守望者");
		}
		else if (Suit == EFoolCardSuit::Stars)
		{
			if (Rank == EFoolCardRank::Ace)   return TEXT("曜金星盘");
			if (Rank == EFoolCardRank::Jack)  return TEXT("逐光见习生");
			if (Rank == EFoolCardRank::Queen) return TEXT("星轨司仪");
			if (Rank == EFoolCardRank::King)  return TEXT("日曜星主");
		}
		return TEXT("星象点数牌");
	}
}

void UFoolCardsCardDataAsset::PopulateCanonical55Entries()
{
	Cards.Empty(54);

	for (int32 SuitIdx = 0; SuitIdx < 4; ++SuitIdx)
	{
		const EFoolCardSuit Suit = static_cast<EFoolCardSuit>(SuitIdx);
		const FString SuitCn = GetSuitDisplayName(Suit).ToString();
		const FString SuitKeyStr = GetSuitKey(Suit);

		for (int32 RankVal = 1; RankVal <= 13; ++RankVal)
		{
			const EFoolCardRank Rank = static_cast<EFoolCardRank>(RankVal);
			const int32 CardId = SuitIdx * 13 + (RankVal - 1);
			const FString RankKeyStr = GetRankKey(Rank);
			const FString AssetKey = FString::Printf(TEXT("%s_%s"), *SuitKeyStr, *RankKeyStr);

			FFoolCardVisualEntry Entry;
			Entry.CardId = CardId;
			Entry.AssetKey = AssetKey;
			Entry.Suit = Suit;
			Entry.Rank = Rank;
			Entry.DisplayName = FText::FromString(FString::Printf(TEXT("%s %s"), *SuitCn, *RankKeyStr));
			Entry.TitleSubtitle = FText::FromString(GetCardSubtitle(Suit, Rank));
			Entry.CardTexture = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(
				FString::Printf(TEXT("/Game/Cards/Textures/%s.%s"), *AssetKey, *AssetKey)));
			Entry.FallbackRelativePngPath = FString::Printf(TEXT("ui/prototype/cards/%s.png"), *AssetKey);
			Cards.Add(MoveTemp(Entry));
		}
	}

	// CardId 52: Small Joker
	{
		FFoolCardVisualEntry SmallJ;
		SmallJ.CardId = 52;
		SmallJ.AssetKey = TEXT("joker_small");
		SmallJ.Suit = EFoolCardSuit::Joker;
		SmallJ.Rank = EFoolCardRank::JokerSmall;
		SmallJ.DisplayName = FText::FromString(TEXT("小王 · 银月愚者"));
		SmallJ.TitleSubtitle = FText::FromString(TEXT("万能牌型通配（基点 0）"));
		SmallJ.CardTexture = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/Cards/Textures/joker_small.joker_small")));
		SmallJ.FallbackRelativePngPath = TEXT("ui/prototype/cards/joker_small.png");
		Cards.Add(MoveTemp(SmallJ));
	}

	// CardId 53: Big Joker
	{
		FFoolCardVisualEntry BigJ;
		BigJ.CardId = 53;
		BigJ.AssetKey = TEXT("joker_big");
		BigJ.Suit = EFoolCardSuit::Joker;
		BigJ.Rank = EFoolCardRank::JokerBig;
		BigJ.DisplayName = FText::FromString(TEXT("大王 · 鎏金愚者"));
		BigJ.TitleSubtitle = FText::FromString(TEXT("万能牌型通配（基点 0）"));
		BigJ.CardTexture = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/Cards/Textures/joker_big.joker_big")));
		BigJ.FallbackRelativePngPath = TEXT("ui/prototype/cards/joker_big.png");
		Cards.Add(MoveTemp(BigJ));
	}

	// Card Back (55th visual card)
	CardBackEntry.CardId = -1;
	CardBackEntry.AssetKey = TEXT("card_back");
	CardBackEntry.Suit = EFoolCardSuit::Joker;
	CardBackEntry.Rank = EFoolCardRank::None;
	CardBackEntry.DisplayName = FText::FromString(TEXT("命运星轮 · 卡背"));
	CardBackEntry.TitleSubtitle = FText::FromString(TEXT("通用牌背"));
	CardBackEntry.CardTexture = TSoftObjectPtr<UTexture2D>(FSoftObjectPath(TEXT("/Game/Cards/Textures/card_back.card_back")));
	CardBackEntry.FallbackRelativePngPath = TEXT("ui/prototype/cards/card_back.png");
}

bool UFoolCardsCardDataAsset::FindCardEntry(int32 CardId, FFoolCardVisualEntry& OutEntry) const
{
	if (CardId >= 0 && CardId < Cards.Num() && Cards[CardId].CardId == CardId)
	{
		OutEntry = Cards[CardId];
		return true;
	}
	for (const FFoolCardVisualEntry& Entry : Cards)
	{
		if (Entry.CardId == CardId)
		{
			OutEntry = Entry;
			return true;
		}
	}
	return false;
}

FText UFoolCardsCardDataAsset::GetSuitDisplayName(EFoolCardSuit Suit)
{
	switch (Suit)
	{
	case EFoolCardSuit::Swords: return FText::FromString(TEXT("宝剑"));
	case EFoolCardSuit::Cups:   return FText::FromString(TEXT("奖杯"));
	case EFoolCardSuit::Wands:  return FText::FromString(TEXT("权杖"));
	case EFoolCardSuit::Stars:  return FText::FromString(TEXT("星星"));
	case EFoolCardSuit::Joker:  return FText::FromString(TEXT("愚者"));
	default:                    return FText::FromString(TEXT("未知"));
	}
}

FText UFoolCardsCardDataAsset::GetSuitSymbolText(EFoolCardSuit Suit)
{
	switch (Suit)
	{
	case EFoolCardSuit::Swords: return FText::FromString(TEXT("◆"));
	case EFoolCardSuit::Cups:   return FText::FromString(TEXT("♥"));
	case EFoolCardSuit::Wands:  return FText::FromString(TEXT("♣"));
	case EFoolCardSuit::Stars:  return FText::FromString(TEXT("★"));
	case EFoolCardSuit::Joker:  return FText::FromString(TEXT("✦"));
	default:                    return FText::FromString(TEXT("?"));
	}
}

FLinearColor UFoolCardsCardDataAsset::GetSuitAccentColor(EFoolCardSuit Suit)
{
	switch (Suit)
	{
	case EFoolCardSuit::Swords: return FLinearColor(0.45f, 0.65f, 0.94f, 1.0f); // Azure Swords
	case EFoolCardSuit::Cups:   return FLinearColor(0.93f, 0.51f, 0.48f, 1.0f); // Crimson Cups
	case EFoolCardSuit::Wands:  return FLinearColor(0.42f, 0.84f, 0.67f, 1.0f); // Emerald Wands
	case EFoolCardSuit::Stars:  return FLinearColor(0.95f, 0.76f, 0.46f, 1.0f); // Gold Stars
	case EFoolCardSuit::Joker:  return FLinearColor(0.96f, 0.86f, 0.61f, 1.0f); // Gilded Fool
	default:                    return FLinearColor::White;
	}
}

FText UFoolCardsCardDataAsset::GetRankShortText(EFoolCardRank Rank)
{
	if (Rank == EFoolCardRank::JokerSmall) return FText::FromString(TEXT("小王"));
	if (Rank == EFoolCardRank::JokerBig)   return FText::FromString(TEXT("大王"));
	return FText::FromString(GetRankKey(Rank));
}

FText UFoolCardsCardDataAsset::GetHandRankDisplayName(EFoolHandRank HandRank)
{
	switch (HandRank)
	{
	case EFoolHandRank::PerfectSameSuitStraight: return FText::FromString(TEXT("完美同色序列"));
	case EFoolHandRank::PerfectStraight:         return FText::FromString(TEXT("完美序列"));
	case EFoolHandRank::SameSuitStraight:        return FText::FromString(TEXT("同色序列"));
	case EFoolHandRank::FourOfAKind:             return FText::FromString(TEXT("四骑士"));
	case EFoolHandRank::Flush:                   return FText::FromString(TEXT("同色"));
	case EFoolHandRank::Straight:                return FText::FromString(TEXT("序列"));
	case EFoolHandRank::FullHouse:               return FText::FromString(TEXT("满座"));
	case EFoolHandRank::ThreeOfAKind:            return FText::FromString(TEXT("三贤者"));
	case EFoolHandRank::TwoPair:                 return FText::FromString(TEXT("双偶星"));
	case EFoolHandRank::OnePair:                 return FText::FromString(TEXT("偶星"));
	default:                                     return FText::FromString(TEXT("无牌型"));
	}
}

FText UFoolCardsCardDataAsset::GetEffectDisplayName(EFoolArenaEffectId EffectId)
{
	switch (EffectId)
	{
	case EFoolArenaEffectId::CourtBonus:      return FText::FromString(TEXT("宫廷加冕"));
	case EFoolArenaEffectId::Straight4:       return FText::FromString(TEXT("简短星轨"));
	case EFoolArenaEffectId::SuitSwords:      return FText::FromString(TEXT("宝剑共鸣"));
	case EFoolArenaEffectId::SuitCups:        return FText::FromString(TEXT("奖杯共鸣"));
	case EFoolArenaEffectId::Flush4:          return FText::FromString(TEXT("聚色星阵"));
	case EFoolArenaEffectId::PairFamilyBonus: return FText::FromString(TEXT("贤者礼赞"));
	case EFoolArenaEffectId::ExtraPlay:       return FText::FromString(TEXT("疾速落子"));
	case EFoolArenaEffectId::ExtraSwap:       return FText::FromString(TEXT("命运再铸"));
	default:                                  return FText::FromString(TEXT("未揭晓"));
	}
}

FText UFoolCardsCardDataAsset::GetEffectDescription(EFoolArenaEffectId EffectId)
{
	switch (EffectId)
	{
	case EFoolArenaEffectId::CourtBonus:      return FText::FromString(TEXT("点数为 J、Q、K 的实体牌每张额外 +15 分"));
	case EFoolArenaEffectId::Straight4:       return FText::FromString(TEXT("序列与同色序列仅需 4 张组成（不含完美序列）"));
	case EFoolArenaEffectId::SuitSwords:      return FText::FromString(TEXT("每有 1 张宝剑实体牌额外 +15 分"));
	case EFoolArenaEffectId::SuitCups:        return FText::FromString(TEXT("每有 1 张奖杯实体牌额外 +15 分"));
	case EFoolArenaEffectId::Flush4:          return FText::FromString(TEXT("同色仅需 4 张组成（不影响同色序列）"));
	case EFoolArenaEffectId::PairFamilyBonus: return FText::FromString(TEXT("最高牌型为偶星/双偶星/三贤者时额外 +20 分"));
	case EFoolArenaEffectId::ExtraPlay:       return FText::FromString(TEXT("揭晓后首次向本场投牌，当回合出牌上限 +1（限 1 次）"));
	case EFoolArenaEffectId::ExtraSwap:       return FText::FromString(TEXT("本场揭晓时双方各获 +2 换牌次数（上限 7）"));
	default:                                  return FText::FromString(TEXT("将于对应回合开始揭晓（当前已可投入卡牌）"));
	}
}

FText UFoolCardsCardDataAsset::GetAIDifficultyShortName(EFoolAIDifficulty Difficulty)
{
	switch (Difficulty)
	{
	case EFoolAIDifficulty::Casual:   return FText::FromString(TEXT("休闲 AI"));
	case EFoolAIDifficulty::Master:   return FText::FromString(TEXT("专家 AI"));
	case EFoolAIDifficulty::Standard:
	default:                          return FText::FromString(TEXT("标准 AI"));
	}
}

FText UFoolCardsCardDataAsset::GetAIOpponentTitle(EFoolAIDifficulty Difficulty)
{
	switch (Difficulty)
	{
	case EFoolAIDifficulty::Casual:   return FText::FromString(TEXT("新星旅者 · 休闲 AI"));
	case EFoolAIDifficulty::Master:   return FText::FromString(TEXT("命运首席 · 专家 AI"));
	case EFoolAIDifficulty::Standard:
	default:                          return FText::FromString(TEXT("银星策士 · 标准 AI"));
	}
}
