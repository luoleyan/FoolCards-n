#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "Rules/FoolCardsUETypes.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "FoolCardsSettingsSubsystem.generated.h"

USTRUCT(BlueprintType)
struct FOOLCARDSN_API FFoolCardsUserSettingsData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	float MasterVolume = 0.85f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	float MusicVolume = 0.70f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Audio")
	float SfxVolume = 0.90f;

	// 0 = 1920x1080, 1 = 1280x720 (G0-11)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Display")
	int32 ResolutionIndex = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Display")
	bool bBorderlessFullscreen = false;

	// Native HDR10 / scRGB display output (when supported by Windows + monitor)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Display")
	bool bEnableHDRDisplay = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Display")
	int32 HDRDisplayNits = 1000;

	// FR-022 Reduced Motion
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility")
	bool bReducedMotion = false;

	// FR-027 Dual suit shape + text hint toggle
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Accessibility")
	bool bShowSuitTextAndShapeHints = true;

	// G0-10 / FR-025 Optional 60s challenge timer (default OFF!)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gameplay")
	bool bEnableTurnTimer60s = false;

	// M5 AI Difficulty Tier (default Standard)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Gameplay")
	EFoolAIDifficulty AIDifficulty = EFoolAIDifficulty::Standard;

	// v1.2 Tabletop Velvet Theater Lighting Theme (0 = Midnight Teal, 1 = Crimson Opera, 2 = Emerald Sanctum; 0 new PSOs)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Display")
	int32 TabletopThemeIndex = 0;
};

UCLASS()
class FOOLCARDSN_API UFoolCardsSettingsSaveGame : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	FFoolCardsUserSettingsData Settings;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFoolCardsSettingsChanged, const FFoolCardsUserSettingsData&, NewSettings);

/**
 * Local settings persistence subsystem (G0-11 / FR-027 / AT-16).
 * Strictly persists user preferences ONLY — never saves/resumes mid-match state.
 */
UCLASS()
class FOOLCARDSN_API UFoolCardsSettingsSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static constexpr const TCHAR* kSaveSlotName = TEXT("FoolCardsN_LocalSettings");
	static constexpr int32 kUserIndex = 0;

	UPROPERTY(BlueprintAssignable, Category = "FoolCards|Settings")
	FOnFoolCardsSettingsChanged OnSettingsChanged;

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	UFUNCTION(BlueprintPure, Category = "FoolCards|Settings")
	const FFoolCardsUserSettingsData& GetSettings() const { return CurrentSettings; }

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Settings")
	bool ApplyAndSaveSettings(const FFoolCardsUserSettingsData& InSettings, bool bApplyDisplayMode = true);

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Settings")
	void LoadSettingsFromDisk();

	UFUNCTION(BlueprintCallable, Category = "FoolCards|Settings")
	void ResetToDefaults(bool bSaveToDisk = true);

	UFUNCTION(BlueprintPure, Category = "FoolCards|Settings")
	bool IsHDRDisplaySupported() const;

private:
	void ApplyVideoSettings() const;

	FFoolCardsUserSettingsData CurrentSettings;
};
