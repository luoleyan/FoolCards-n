#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Misc/AutomationTest.h"
#include "Sound/SoundWave.h"
#include "StaticMeshResources.h"

#include "Audio/FoolCardsAudioSubsystem.h"
#include "Data/FoolCardsAssetService.h"
#include "Rules/FoolCardsMatchSubsystem.h"
#include "Scene/FoolCardsTabletopStage.h"
#include "Settings/FoolCardsSettingsSubsystem.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsM4CookedAssetsAndMeshesTest,
	"FoolCardsN.M4.G4.BlenderMeshesAndCookedAssets",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsM4CookedAssetsAndMeshesTest::RunTest(const FString& Parameters)
{
	// 1. Verify all 5 imported Blender 5.3 Static Meshes in /Game/Meshes/
	struct FExpectedMesh
	{
		const TCHAR* Path;
		int32 MatSlots;
		FVector DimsCm;
	};
	const TArray<FExpectedMesh> Meshes = {
		{ TEXT("/Game/Meshes/SM_FoolCard.SM_FoolCard"),                       3, FVector(14.6f, 10.0f, 0.28f) },
		{ TEXT("/Game/Meshes/SM_FoolTabletop.SM_FoolTabletop"),               4, FVector(141.2f, 241.2f, 16.85f) },
		{ TEXT("/Game/Meshes/SM_FoolDeckShoe.SM_FoolDeckShoe"),               3, FVector(17.5f, 12.6f, 5.975f) },
		{ TEXT("/Game/Meshes/SM_FoolDiscardTray.SM_FoolDiscardTray"),         2, FVector(18.0f, 13.0f, 2.4f) },
		{ TEXT("/Game/Meshes/SM_ArenaPedestalPlaque.SM_ArenaPedestalPlaque"), 3, FVector(36.0f, 58.0f, 1.375f) },
	};

	for (const FExpectedMesh& Spec : Meshes)
	{
		UStaticMesh* Mesh = LoadObject<UStaticMesh>(nullptr, Spec.Path);
		TestNotNull(FString::Printf(TEXT("Cooked UStaticMesh loaded: %s"), Spec.Path), Mesh);
		if (!Mesh) continue;

		TestEqual(FString::Printf(TEXT("Mat slots on %s"), Spec.Path), Mesh->GetStaticMaterials().Num(), Spec.MatSlots);
		for (int32 s = 0; s < Mesh->GetStaticMaterials().Num(); ++s)
		{
			TestNotNull(FString::Printf(TEXT("Slot %d material bound on %s"), s, Spec.Path),
				Mesh->GetMaterial(s));
		}

		const FStaticMeshRenderData* RD = Mesh->GetRenderData();
		TestNotNull(FString::Printf(TEXT("RenderData on %s"), Spec.Path), RD);
		if (RD && RD->LODResources.Num() > 0)
		{
			TestTrue(FString::Printf(TEXT("Tris > 0 on %s"), Spec.Path), RD->LODResources[0].GetNumTriangles() > 0);
			TestTrue(FString::Printf(TEXT("UVs >= 1 on %s"), Spec.Path), RD->LODResources[0].GetNumTexCoords() >= 1);
		}

		const FVector ActualSize = Mesh->GetBoundingBox().GetSize();
		TestTrue(FString::Printf(TEXT("X bounds valid on %s"), Spec.Path), FMath::Abs(ActualSize.X - Spec.DimsCm.X) <= 2.5f);
		TestTrue(FString::Printf(TEXT("Y bounds valid on %s"), Spec.Path), FMath::Abs(ActualSize.Y - Spec.DimsCm.Y) <= 2.5f);
		TestTrue(FString::Printf(TEXT("Z bounds valid on %s"), Spec.Path), FMath::Abs(ActualSize.Z - Spec.DimsCm.Z) <= 2.5f);
	}

	// 2. Verify all 55 cooked card textures load directly from /Game/Cards/Textures/
	UGameInstance* DummyGI = NewObject<UGameInstance>();
	UFoolCardsAssetService* Assets = NewObject<UFoolCardsAssetService>(DummyGI);
	Assets->PreloadAllCoreTextures();

	for (int32 Id = 0; Id < 54; ++Id)
	{
		UTexture2D* Tex = Assets->GetCardTexture(Id);
		TestNotNull(FString::Printf(TEXT("Cooked Card Texture %d loaded"), Id), Tex);
		if (Tex)
		{
			TestTrue(FString::Printf(TEXT("Card %d loaded from /Game/Cards/Textures/"), Id),
				Tex->GetPathName().StartsWith(TEXT("/Game/Cards/Textures/")));
		}
	}
	UTexture2D* BackTex = Assets->GetCardBackTexture();
	TestNotNull(TEXT("Cooked CardBack texture loaded"), BackTex);
	if (BackTex)
	{
		TestTrue(TEXT("CardBack loaded from /Game/Cards/Textures/"),
			BackTex->GetPathName().StartsWith(TEXT("/Game/Cards/Textures/")));
	}

	// 3. Verify all 5 cooked UI textures (including app_icon_emblem) load from /Game/UI/Textures/
	const TArray<FString> UiPaths = {
		TEXT("ui/prototype/art_v5/bg_menu.jpg"),
		TEXT("ui/prototype/art_v5/bg_table.jpg"),
		TEXT("ui/prototype/art_v5/avatar_player_cel.jpg"),
		TEXT("ui/prototype/art_v5/avatar_opponent_cel.jpg"),
		TEXT("Art/UI/app_icon_emblem.png")
	};
	for (const FString& P : UiPaths)
	{
		UTexture2D* Tex = Assets->GetNamedArtTexture(P);
		TestNotNull(FString::Printf(TEXT("Cooked UI Art loaded: %s"), *P), Tex);
		if (Tex)
		{
			TestTrue(FString::Printf(TEXT("UI Art from /Game/UI/Textures/: %s"), *P),
				Tex->GetPathName().StartsWith(TEXT("/Game/UI/Textures/")));
		}
	}

	Assets->Deinitialize();
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsM4AudioDedupAndVolumeTest,
	"FoolCardsN.M4.G5.AudioAssetsAndNoDuplicateScoreTriggers",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsM4AudioDedupAndVolumeTest::RunTest(const FString& Parameters)
{
	UGameInstance* DummyGI = NewObject<UGameInstance>();
	UFoolCardsAudioSubsystem* Audio = NewObject<UFoolCardsAudioSubsystem>(DummyGI);
	UFoolCardsMatchSubsystem* Match = NewObject<UFoolCardsMatchSubsystem>(DummyGI);
	Audio->PreloadAllAudioAssets();

	// 1. Verify all 13 cooked USoundWave assets exist in /Game/Audio/
	TestNotNull(TEXT("BGM_FateTheater_Loop loaded"), Audio->GetLoadedBgmWave());
	if (Audio->GetLoadedBgmWave())
	{
		TestTrue(TEXT("BGM is looping"), Audio->GetLoadedBgmWave()->bLooping);
	}
	for (uint8 i = 0; i <= static_cast<uint8>(EFoolAudioCue::UIButtonClick); ++i)
	{
		const EFoolAudioCue Cue = static_cast<EFoolAudioCue>(i);
		TestNotNull(FString::Printf(TEXT("SFX cue %d loaded"), static_cast<int32>(i)), Audio->GetLoadedCueWave(Cue));
	}

	// 2. G5 Core Check: Audio MUST NOT re-trigger on repeated score recomputation / UI refresh!
	Audio->ResetAuditCounters();
	Match->StartNewMatch(20261229LL, true);
	const FFoolPlayerVisibleViewUE Turn1View = Match->GetPlayerVisibleView();

	Audio->HandleMatchViewTransition(Turn1View);
	const int32 TriggersAfterStart = Audio->GetTotalSfxTriggerCount();
	TestTrue(TEXT("StartNewMatch fired flip + reveal audio"), TriggersAfterStart >= 2);

	// Simulate 25 redundant score-recompute / UI-rebuild / hover-preview updates with identical match state
	for (int32 Rep = 0; Rep < 25; ++Rep)
	{
		Match->SimulatePlacementPreview(Turn1View.PlayerHand[0].CardId, Rep % 3);
		Audio->HandleMatchViewTransition(Match->GetPlayerVisibleView());
	}
	TestEqual(TEXT("G5: 25 repeated recomputes/previews triggered ZERO duplicate SFX"),
		Audio->GetTotalSfxTriggerCount(), TriggersAfterStart);

	// 3. Low-time warning deduplication (triggers once per integer second <= 10, never spammed per frame!)
	Audio->ResetAuditCounters();
	Match->TickTurnTimer(52.0f); // Remaining = 8.0s
	for (int32 Frame = 0; Frame < 60; ++Frame)
	{
		Audio->HandleLowTimeTick(Match->GetPlayerVisibleView());
	}
	TestEqual(TEXT("Low-time warning at 8s fired exactly ONCE across 60 frames"),
		Audio->GetCueTriggerCount(EFoolAudioCue::TimerWarning), 1);

	Match->TickTurnTimer(1.0f); // Remaining = 7.0s
	Audio->HandleLowTimeTick(Match->GetPlayerVisibleView());
	TestEqual(TEXT("Low-time warning fired a 2nd time when crossing to 7s"),
		Audio->GetCueTriggerCount(EFoolAudioCue::TimerWarning), 2);

	Match->Deinitialize();
	Audio->Deinitialize();
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
