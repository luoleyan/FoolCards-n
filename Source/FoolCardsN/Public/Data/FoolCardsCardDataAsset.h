#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Rules/FoolCardsUETypes.h"
#include "FoolCardsCardDataAsset.generated.h"

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolCardVisualEntry
{
	GENERATED_BODY()

	// Canonical ID: 0..53 for 54 match cards, -1 (or 54) for universal CardBack
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Card")
	int32 CardId = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Card")
	FString AssetKey; // e.g. "swords_A", "joker_big", "card_back"

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Card")
	EFoolCardSuit Suit = EFoolCardSuit::Swords;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Card")
	EFoolCardRank Rank = EFoolCardRank::None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Card")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Card")
	FText TitleSubtitle;

	// Cooked UE texture (used in M4+ when imported into /Game/Cards)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Card")
	TSoftObjectPtr<UTexture2D> CardTexture;

	// Project-relative PNG fallback (ui/prototype/cards/<AssetKey>.png) for M3 vertical slice
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Card")
	FString FallbackRelativePngPath;
};

/**
 * Primary Data Asset catalog for all 55 original Tarot-styled cards (52 suit cards + 2 jokers + 1 card back).
 * Aligns with S-04 / FR-033: single generic card mesh + DataAsset texture binding.
 */
UCLASS(BlueprintType)
class FOOLCARDSN_API UFoolCardsCardDataAsset : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Catalog")
	TArray<FFoolCardVisualEntry> Cards;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FoolCards|Catalog")
	FFoolCardVisualEntry CardBackEntry;

	// Populates all 55 canonical entries using the G0 S-04 frozen Tarot terminology and v0.7 prototype filenames.
	UFUNCTION(BlueprintCallable, Category = "FoolCards|Catalog")
	void PopulateCanonical55Entries();

	UFUNCTION(BlueprintPure, Category = "FoolCards|Catalog")
	bool FindCardEntry(int32 CardId, FFoolCardVisualEntry& OutEntry) const;

	static FText GetSuitDisplayName(EFoolCardSuit Suit);
	static FText GetSuitSymbolText(EFoolCardSuit Suit);
	static FLinearColor GetSuitAccentColor(EFoolCardSuit Suit);
	static FText GetRankShortText(EFoolCardRank Rank);
	static FText GetHandRankDisplayName(EFoolHandRank HandRank);
	static FText GetEffectDisplayName(EFoolArenaEffectId EffectId);
	static FText GetEffectDescription(EFoolArenaEffectId EffectId);
	static FText GetAIDifficultyShortName(EFoolAIDifficulty Difficulty);
	static FText GetAIOpponentTitle(EFoolAIDifficulty Difficulty);
};
