#include "Data/FoolCardsAssetService.h"

#include "Engine/Texture2D.h"
#include "ImageUtils.h"
#include "Misc/Paths.h"

void UFoolCardsAssetService::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	CardCatalog = NewObject<UFoolCardsCardDataAsset>(this);
	CardCatalog->PopulateCanonical55Entries();
}

void UFoolCardsAssetService::Deinitialize()
{
	CardTextures.Empty();
	NamedTextures.Empty();
	CardBackTexture = nullptr;
	CardCatalog = nullptr;
	Super::Deinitialize();
}

UTexture2D* UFoolCardsAssetService::GetCardTexture(int32 CardId)
{
	if (CardId < 0)
	{
		return GetCardBackTexture();
	}

	if (TObjectPtr<UTexture2D>* Found = CardTextures.Find(CardId))
	{
		return Found->Get();
	}

	if (!CardCatalog)
	{
		return nullptr;
	}

	FFoolCardVisualEntry Entry;
	if (!CardCatalog->FindCardEntry(CardId, Entry))
	{
		return nullptr;
	}

	UTexture2D* Loaded = nullptr;
	if (!Entry.CardTexture.IsNull())
	{
		Loaded = Entry.CardTexture.LoadSynchronous();
	}
	if (!Loaded && !Entry.FallbackRelativePngPath.IsEmpty())
	{
		Loaded = LoadTextureFromProjectFile(Entry.FallbackRelativePngPath);
	}

	if (Loaded)
	{
		CardTextures.Add(CardId, Loaded);
	}
	return Loaded;
}

UTexture2D* UFoolCardsAssetService::GetCardBackTexture()
{
	if (CardBackTexture)
	{
		return CardBackTexture.Get();
	}
	if (!CardCatalog)
	{
		return nullptr;
	}

	UTexture2D* Loaded = nullptr;
	if (!CardCatalog->CardBackEntry.CardTexture.IsNull())
	{
		Loaded = CardCatalog->CardBackEntry.CardTexture.LoadSynchronous();
	}
	if (!Loaded && !CardCatalog->CardBackEntry.FallbackRelativePngPath.IsEmpty())
	{
		Loaded = LoadTextureFromProjectFile(CardCatalog->CardBackEntry.FallbackRelativePngPath);
	}

	CardBackTexture = Loaded;
	return Loaded;
}

UTexture2D* UFoolCardsAssetService::GetNamedArtTexture(const FString& RelativePath)
{
	if (TObjectPtr<UTexture2D>* Found = NamedTextures.Find(RelativePath))
	{
		return Found->Get();
	}

	// Prefer cooked /Game/UI/Textures/ uasset first (M4 cooked asset pipeline), falling back to project file
	const FString BaseName = FPaths::GetBaseFilename(RelativePath);
	const FString CookedPath = FString::Printf(TEXT("/Game/UI/Textures/%s.%s"), *BaseName, *BaseName);
	UTexture2D* Loaded = LoadObject<UTexture2D>(nullptr, *CookedPath);
	if (!Loaded)
	{
		Loaded = LoadTextureFromProjectFile(RelativePath);
	}
	if (Loaded)
	{
		NamedTextures.Add(RelativePath, Loaded);
	}
	return Loaded;
}

void UFoolCardsAssetService::PreloadAllCoreTextures()
{
	if (!CardCatalog)
	{
		CardCatalog = NewObject<UFoolCardsCardDataAsset>(this);
		CardCatalog->PopulateCanonical55Entries();
	}
	GetCardBackTexture();
	for (int32 Id = 0; Id < 54; ++Id)
	{
		GetCardTexture(Id);
	}
	GetNamedArtTexture(TEXT("ui/prototype/art_v5/bg_menu.jpg"));
	GetNamedArtTexture(TEXT("ui/prototype/art_v5/bg_table.jpg"));
	GetNamedArtTexture(TEXT("ui/prototype/art_v5/avatar_player_cel.jpg"));
	GetNamedArtTexture(TEXT("ui/prototype/art_v5/avatar_opponent_cel.jpg"));
	GetNamedArtTexture(TEXT("Art/UI/app_icon_emblem.png"));
}

UTexture2D* UFoolCardsAssetService::LoadTextureFromProjectFile(const FString& RelativePath)
{
	const FString FullPath = FPaths::ConvertRelativePathToFull(FPaths::Combine(FPaths::ProjectDir(), RelativePath));
	if (!FPaths::FileExists(FullPath))
	{
		return nullptr;
	}

	UTexture2D* Tex = FImageUtils::ImportFileAsTexture2D(FullPath);
	if (Tex)
	{
		Tex->SRGB = true;
		Tex->Filter = TF_Bilinear;
		Tex->LODGroup = TEXTUREGROUP_UI;
		Tex->UpdateResource();
	}
	return Tex;
}
