#include "Settings/FoolCardsSettingsSubsystem.h"

#include "GameFramework/GameUserSettings.h"
#include "Kismet/GameplayStatics.h"

void UFoolCardsSettingsSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LoadSettingsFromDisk();
}

void UFoolCardsSettingsSubsystem::LoadSettingsFromDisk()
{
	if (UGameplayStatics::DoesSaveGameExist(kSaveSlotName, kUserIndex))
	{
		if (USaveGame* Loaded = UGameplayStatics::LoadGameFromSlot(kSaveSlotName, kUserIndex))
		{
			if (UFoolCardsSettingsSaveGame* Typed = Cast<UFoolCardsSettingsSaveGame>(Loaded))
			{
				CurrentSettings = Typed->Settings;
				CurrentSettings.MasterVolume = FMath::Clamp(CurrentSettings.MasterVolume, 0.0f, 1.0f);
				CurrentSettings.MusicVolume = FMath::Clamp(CurrentSettings.MusicVolume, 0.0f, 1.0f);
				CurrentSettings.SfxVolume = FMath::Clamp(CurrentSettings.SfxVolume, 0.0f, 1.0f);
				CurrentSettings.ResolutionIndex = FMath::Clamp(CurrentSettings.ResolutionIndex, 0, 1);
				CurrentSettings.HDRDisplayNits = FMath::Clamp(CurrentSettings.HDRDisplayNits, 400, 2000);
				CurrentSettings.TabletopThemeIndex = FMath::Clamp(CurrentSettings.TabletopThemeIndex, 0, 2);
				return;
			}
		}
	}
	CurrentSettings = FFoolCardsUserSettingsData{};
}

bool UFoolCardsSettingsSubsystem::ApplyAndSaveSettings(
	const FFoolCardsUserSettingsData& InSettings, bool bApplyDisplayMode)
{
	CurrentSettings = InSettings;
	CurrentSettings.MasterVolume = FMath::Clamp(CurrentSettings.MasterVolume, 0.0f, 1.0f);
	CurrentSettings.MusicVolume = FMath::Clamp(CurrentSettings.MusicVolume, 0.0f, 1.0f);
	CurrentSettings.SfxVolume = FMath::Clamp(CurrentSettings.SfxVolume, 0.0f, 1.0f);
	CurrentSettings.ResolutionIndex = FMath::Clamp(CurrentSettings.ResolutionIndex, 0, 1);
	CurrentSettings.HDRDisplayNits = FMath::Clamp(CurrentSettings.HDRDisplayNits, 400, 2000);
	CurrentSettings.TabletopThemeIndex = FMath::Clamp(CurrentSettings.TabletopThemeIndex, 0, 2);

	if (bApplyDisplayMode)
	{
		ApplyVideoSettings();
	}

	UFoolCardsSettingsSaveGame* SaveObj = Cast<UFoolCardsSettingsSaveGame>(
		UGameplayStatics::CreateSaveGameObject(UFoolCardsSettingsSaveGame::StaticClass()));
	bool bSaved = false;
	if (SaveObj)
	{
		SaveObj->Settings = CurrentSettings;
		bSaved = UGameplayStatics::SaveGameToSlot(SaveObj, kSaveSlotName, kUserIndex);
	}

	OnSettingsChanged.Broadcast(CurrentSettings);
	return bSaved;
}

void UFoolCardsSettingsSubsystem::ResetToDefaults(bool bSaveToDisk)
{
	const FFoolCardsUserSettingsData Defaults;
	if (bSaveToDisk)
	{
		ApplyAndSaveSettings(Defaults, false);
	}
	else
	{
		CurrentSettings = Defaults;
		OnSettingsChanged.Broadcast(CurrentSettings);
	}
}

bool UFoolCardsSettingsSubsystem::IsHDRDisplaySupported() const
{
	if (GEngine)
	{
		if (const UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
		{
			return UserSettings->SupportsHDRDisplayOutput();
		}
	}
	return false;
}

void UFoolCardsSettingsSubsystem::ApplyVideoSettings() const
{
	if (!GEngine)
	{
		return;
	}
	if (UGameUserSettings* UserSettings = GEngine->GetGameUserSettings())
	{
		const FIntPoint TargetRes = (CurrentSettings.ResolutionIndex == 1)
			? FIntPoint(1280, 720)
			: FIntPoint(1920, 1080);
		UserSettings->SetScreenResolution(TargetRes);
		UserSettings->SetFullscreenMode(CurrentSettings.bBorderlessFullscreen
			? EWindowMode::WindowedFullscreen
			: EWindowMode::Windowed);

		if (UserSettings->SupportsHDRDisplayOutput())
		{
			UserSettings->EnableHDRDisplayOutput(CurrentSettings.bEnableHDRDisplay, CurrentSettings.HDRDisplayNits);
			if (CurrentSettings.bEnableHDRDisplay)
			{
				UserSettings->SetHDRPaperWhiteNits(200.0f);
			}
		}

		UserSettings->ApplySettings(false);
	}
}
