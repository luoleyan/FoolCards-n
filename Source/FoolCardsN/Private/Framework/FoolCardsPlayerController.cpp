#include "Framework/FoolCardsPlayerController.h"

#include "Audio/FoolCardsAudioSubsystem.h"
#include "Data/FoolCardsAssetService.h"
#include "EngineUtils.h"
#include "Framework/FoolCardsM6BenchRunner.h"
#include "Rules/FoolCardsMatchSubsystem.h"
#include "Scene/FoolCardsTabletopStage.h"
#include "Settings/FoolCardsSettingsSubsystem.h"
#include "UI/FoolCardsRootWidget.h"

AFoolCardsPlayerController::AFoolCardsPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
}

void AFoolCardsPlayerController::BeginPlay()
{
	Super::BeginPlay();

	if (!IsLocalPlayerController())
	{
		return;
	}

	// Preload cooked 55 card textures, audio assets, and sync settings
	bool bReducedMotion = false;
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UFoolCardsAssetService* Assets = GI->GetSubsystem<UFoolCardsAssetService>())
		{
			Assets->PreloadAllCoreTextures();
		}
		if (UFoolCardsSettingsSubsystem* SettingsSub = GI->GetSubsystem<UFoolCardsSettingsSubsystem>())
		{
			bReducedMotion = SettingsSub->GetSettings().bReducedMotion;
			if (UFoolCardsMatchSubsystem* MatchSub = GI->GetSubsystem<UFoolCardsMatchSubsystem>())
			{
				MatchSub->SetTurnTimerEnabled(SettingsSub->GetSettings().bEnableTurnTimer60s);
			}
		}
		if (UFoolCardsAudioSubsystem* AudioSub = GI->GetSubsystem<UFoolCardsAudioSubsystem>())
		{
			AudioSub->PreloadAllAudioAssets();
			AudioSub->EnsureBgmPlaying(GetWorld());
		}
	}

	// Locate or spawn the 2.5D Fate Theater 3D Tabletop Stage and lock camera view target
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AFoolCardsTabletopStage> It(World); It; ++It)
		{
			TabletopStage = *It;
			break;
		}
		if (!TabletopStage)
		{
			FActorSpawnParameters SpawnParams;
			SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			TabletopStage = World->SpawnActor<AFoolCardsTabletopStage>(
				AFoolCardsTabletopStage::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
		}
		if (TabletopStage)
		{
			TabletopStage->SetReducedMotion(bReducedMotion);
			if (UGameInstance* CurGI = GetGameInstance())
			{
				if (UFoolCardsSettingsSubsystem* SettingsSub = CurGI->GetSubsystem<UFoolCardsSettingsSubsystem>())
				{
					TabletopStage->SetVisualTheme(SettingsSub->GetSettings().TabletopThemeIndex);
					TabletopStage->SetGraphicsQualityPreset(SettingsSub->GetSettings().GraphicsQualityPreset);
				}
			}
			SetViewTarget(TabletopStage);
		}
	}

	RootWidget = CreateWidget<UFoolCardsRootWidget>(this, UFoolCardsRootWidget::StaticClass());
	if (RootWidget)
	{
		RootWidget->BindTabletopStage(TabletopStage);
		RootWidget->AddToViewport(10);

		FInputModeUIOnly InputMode;
		InputMode.SetWidgetToFocus(RootWidget->TakeWidget());
		InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(InputMode);
		bShowMouseCursor = true;
	}

	if (UFoolCardsM6BenchRunner::IsBenchOrSmokeRequested())
	{
		M6BenchRunner = NewObject<UFoolCardsM6BenchRunner>(this);
		M6BenchRunner->Start(this);
	}
}

void AFoolCardsPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	M6BenchRunner = nullptr;
	if (RootWidget)
	{
		RootWidget->RemoveFromParent();
		RootWidget = nullptr;
	}
	TabletopStage = nullptr;
	Super::EndPlay(EndPlayReason);
}

void AFoolCardsPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	if (UGameInstance* GI = GetGameInstance())
	{
		if (UFoolCardsMatchSubsystem* MatchSub = GI->GetSubsystem<UFoolCardsMatchSubsystem>())
		{
			MatchSub->TickTurnTimer(DeltaTime);
			if (UFoolCardsAudioSubsystem* AudioSub = GI->GetSubsystem<UFoolCardsAudioSubsystem>())
			{
				AudioSub->HandleLowTimeTick(MatchSub->GetPlayerVisibleView());
			}
		}
	}

	if (TabletopStage)
	{
		float MouseX = 0.0f, MouseY = 0.0f;
		int32 SizeX = 0, SizeY = 0;
		GetViewportSize(SizeX, SizeY);
		if (SizeX > 0 && SizeY > 0 && GetMousePosition(MouseX, MouseY))
		{
			const float NormX = (MouseX / static_cast<float>(SizeX)) * 2.0f - 1.0f;
			const float NormY = (MouseY / static_cast<float>(SizeY)) * 2.0f - 1.0f;
			TabletopStage->SetCursorNormalized(FVector2D(NormX, NormY));
		}
	}

	if (RootWidget)
	{
		RootWidget->RefreshTimerBannerIfNeeded(DeltaTime);
	}

	if (M6BenchRunner)
	{
		M6BenchRunner->Tick(DeltaTime);
	}
}
