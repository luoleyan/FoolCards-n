#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Data/FoolCardsCardDataAsset.h"
#include "FoolCardsAssetService.generated.h"

/**
 * Loads and caches all 55 card textures + scene backdrops/avatars.
 * Uses cooked UTexture2D from UFoolCardsCardDataAsset first (M4+), with seamless
 * runtime fallback to project-local v0.7 prototype PNG/JPG assets for M3 vertical slice playability.
 */
UCLASS()
class FOOLCARDSN_API UFoolCardsAssetService : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Assets")
	const UFoolCardsCardDataAsset* GetCardCatalog() const { return CardCatalog; }

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Assets")
	UTexture2D* GetCardTexture(int32 CardId);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Assets")
	UTexture2D* GetCardBackTexture();

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Assets")
	UTexture2D* GetNamedArtTexture(const FString& RelativePath);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Assets")
	void PreloadAllCoreTextures();

private:
	UTexture2D* LoadTextureFromProjectFile(const FString& RelativePath);

	UPROPERTY(Transient)
	TObjectPtr<UFoolCardsCardDataAsset> CardCatalog;

	UPROPERTY(Transient)
	TMap<int32, TObjectPtr<UTexture2D>> CardTextures;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> CardBackTexture;

	UPROPERTY(Transient)
	TMap<FString, TObjectPtr<UTexture2D>> NamedTextures;
};
