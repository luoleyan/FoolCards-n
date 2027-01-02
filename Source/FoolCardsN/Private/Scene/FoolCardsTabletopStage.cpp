#include "Scene/FoolCardsTabletopStage.h"

#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Data/FoolCardsAssetService.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/GameInstance.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 kCardPoolCapacity = 36;
	constexpr int32 kAmbientMoteCount = 24;
	constexpr int32 kBurstMoteCount = 24;
	constexpr int32 kTotalMoteCapacity = kAmbientMoteCount + kBurstMoteCount;
	constexpr float kArenaLaneY[3] = { -72.0f, 0.0f, 72.0f };
	const FVector kDeckOrigin(-24.0f, -108.0f, 6.0f);
	const FVector kDiscardOrigin(24.0f, -108.0f, 1.4f);
	const FVector kPlayerHandOrigin(-78.0f, 0.0f, 14.0f);
	const FVector kOpponentHandOrigin(78.0f, 0.0f, 14.0f);
}

AFoolCardsTabletopStage::AFoolCardsTabletopStage()
{
	PrimaryActorTick.bCanEverTick = true;

	RootScene = CreateDefaultSubobject<USceneComponent>(TEXT("RootScene"));
	SetRootComponent(RootScene);

	// Fixed 2.5D Fate Theater camera framing the entire tabletop cleanly (both 1920x1080 and 1280x720)
	StageCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("StageCamera"));
	StageCamera->SetupAttachment(RootScene);
	StageCamera->SetRelativeLocation(FVector(-156.0f, 0.0f, 152.0f));
	StageCamera->SetRelativeRotation(FRotator(-43.0f, 0.0f, 0.0f));
	StageCamera->SetFieldOfView(45.0f);
	StageCamera->bConstrainAspectRatio = false;
	// Lock calibrated UE 5.9 EV100 Fate Theater exposure (EV100=3.22 deepens dark velvet for richer gold/card jewelry contrast!)
	StageCamera->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
	StageCamera->PostProcessSettings.AutoExposureMinBrightness = 3.22f;
	StageCamera->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	StageCamera->PostProcessSettings.AutoExposureMaxBrightness = 3.22f;
	StageCamera->PostProcessSettings.bOverride_AutoExposureBias = true;
	StageCamera->PostProcessSettings.AutoExposureBias = 0.0f;
	StageCamera->PostProcessSettings.bOverride_ColorContrast = true;
	StageCamera->PostProcessSettings.ColorContrast = FVector4(1.12f, 1.12f, 1.12f, 1.0f);
	StageCamera->PostProcessSettings.bOverride_ColorSaturation = true;
	StageCamera->PostProcessSettings.ColorSaturation = FVector4(1.14f, 1.14f, 1.14f, 1.0f);
	StageCamera->PostProcessSettings.bOverride_BloomIntensity = true;
	StageCamera->PostProcessSettings.BloomIntensity = 0.22f;
	StageCamera->PostProcessSettings.bOverride_VignetteIntensity = true;
	StageCamera->PostProcessSettings.VignetteIntensity = 0.58f;
	// Disable camera motion blur so gently swaying/flipping 3D Tarot artwork stays razor-sharp at 600+ FPS!
	StageCamera->PostProcessSettings.bOverride_MotionBlurAmount = true;
	StageCamera->PostProcessSettings.MotionBlurAmount = 0.0f;

	// Theater Moonlight Directional Key (balanced for EV100=3.0 crisp Tarot artwork & deep velvet contrast)
	KeyMoonLight = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("KeyMoonLight"));
	KeyMoonLight->SetupAttachment(RootScene);
	KeyMoonLight->SetRelativeRotation(FRotator(-56.0f, 18.0f, 0.0f));
	KeyMoonLight->SetIntensity(4.5f);
	KeyMoonLight->SetLightColor(FLinearColor(0.84f, 0.92f, 1.0f));
	KeyMoonLight->CastShadows = true;

	// Warm overhead antique-brass theater spotlight catching card bevels & brass lane rails
	WarmCenterLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WarmCenterLight"));
	WarmCenterLight->SetupAttachment(RootScene);
	WarmCenterLight->SetRelativeLocation(FVector(-40.0f, 22.0f, 120.0f));
	WarmCenterLight->SetIntensity(24000.0f);
	WarmCenterLight->SetAttenuationRadius(480.0f);
	WarmCenterLight->SetLightColor(FLinearColor(1.0f, 0.90f, 0.72f));
	WarmCenterLight->CastShadows = false;

	LeftCandleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LeftCandleLight"));
	LeftCandleLight->SetupAttachment(RootScene);
	LeftCandleLight->SetRelativeLocation(FVector(12.0f, -108.0f, 52.0f));
	LeftCandleLight->SetIntensity(7500.0f);
	LeftCandleLight->SetAttenuationRadius(280.0f);
	LeftCandleLight->SetLightColor(FLinearColor(0.32f, 0.88f, 0.84f));
	LeftCandleLight->CastShadows = false;

	RightCandleLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("RightCandleLight"));
	RightCandleLight->SetupAttachment(RootScene);
	RightCandleLight->SetRelativeLocation(FVector(12.0f, 108.0f, 52.0f));
	RightCandleLight->SetIntensity(8500.0f);
	RightCandleLight->SetAttenuationRadius(280.0f);
	RightCandleLight->SetLightColor(FLinearColor(1.0f, 0.80f, 0.50f));
	RightCandleLight->CastShadows = false;

	// 1. Tabletop
	TabletopMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TabletopMesh"));
	TabletopMeshComp->SetupAttachment(RootScene);
	TabletopMeshComp->SetRelativeLocation(FVector::ZeroVector);

	// 2. Shared Deck Shoe (left rail)
	DeckShoeMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DeckShoeMesh"));
	DeckShoeMeshComp->SetupAttachment(RootScene);
	DeckShoeMeshComp->SetRelativeLocation(FVector(-24.0f, -104.0f, 0.0f));

	// 3. Public Discard Tray (left-top rail)
	DiscardTrayMeshComp = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DiscardTrayMesh"));
	DiscardTrayMeshComp->SetupAttachment(RootScene);
	DiscardTrayMeshComp->SetRelativeLocation(FVector(24.0f, -104.0f, 0.0f));

	// 4. Three Arena Pedestal Plaques
	ArenaPlaqueComps.SetNum(3);
	for (int32 i = 0; i < 3; ++i)
	{
		const FName CompName(*FString::Printf(TEXT("ArenaPlaque_%d"), i));
		UStaticMeshComponent* Plaque = CreateDefaultSubobject<UStaticMeshComponent>(CompName);
		Plaque->SetupAttachment(RootScene);
		Plaque->SetRelativeLocation(FVector(0.0f, kArenaLaneY[i], 0.0f));
		ArenaPlaqueComps[i] = Plaque;
	}

	// 5. Pre-allocate 3D Card Pool
	CardPool.SetNum(kCardPoolCapacity);
	for (int32 i = 0; i < kCardPoolCapacity; ++i)
	{
		const FName CardName(*FString::Printf(TEXT("Card3D_%02d"), i));
		UStaticMeshComponent* Comp = CreateDefaultSubobject<UStaticMeshComponent>(CardName);
		Comp->SetupAttachment(RootScene);
		Comp->SetVisibility(false);
		Comp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		CardPool[i].MeshComp = Comp;
	}

	// 6. Single-draw-call Instanced Celestial Stardust & Sparkle Burst Pool (48 pooled micro-diamonds = 1 draw call!)
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (CubeMeshFinder.Succeeded())
	{
		StardustCubeMesh = CubeMeshFinder.Object;
	}

	StardustISM = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("FateStardustISM"));
	StardustISM->SetupAttachment(RootScene);
	StardustISM->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	StardustISM->SetCastShadow(false);
	StardustISM->bAffectDistanceFieldLighting = false;
	StardustISM->bAffectDynamicIndirectLighting = false;
	StardustISM->NumCustomDataFloats = 0;
}

void AFoolCardsTabletopStage::BeginPlay()
{
	Super::BeginPlay();

	// Disable any dense foreground ExponentialHeightFog (prevents milky haze washing out close-up 3D cards!)
	if (UWorld* World = GetWorld())
	{
		for (TActorIterator<AExponentialHeightFog> It(World); It; ++It)
		{
			if (UExponentialHeightFogComponent* FogComp = It->GetComponent())
			{
				FogComp->SetFogDensity(0.0f);
				FogComp->SetVisibility(false);
			}
		}
		for (TActorIterator<ASkyLight> It(World); It; ++It)
		{
			if (USkyLightComponent* SkyComp = It->GetLightComponent())
			{
				SkyComp->SetIntensity(0.22f);
			}
		}
	}

	LoadStageAssets();
	InitStardustPool();
	SetStageMode(EFoolStageVisualMode::MainMenu);
	// Snap initial camera immediately on cold boot
	StageCamera->SetRelativeLocation(BaseCamLocation);
	StageCamera->SetRelativeRotation(BaseCamRotation);
}

void AFoolCardsTabletopStage::LoadStageAssets()
{
	if (UStaticMesh* TableMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_FoolTabletop.SM_FoolTabletop")))
	{
		TabletopMeshComp->SetStaticMesh(TableMesh);
	}
	if (UStaticMesh* ShoeMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_FoolDeckShoe.SM_FoolDeckShoe")))
	{
		DeckShoeMeshComp->SetStaticMesh(ShoeMesh);
	}
	if (UStaticMesh* DiscardMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_FoolDiscardTray.SM_FoolDiscardTray")))
	{
		DiscardTrayMeshComp->SetStaticMesh(DiscardMesh);
	}
	if (UStaticMesh* PlaqueMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_ArenaPedestalPlaque.SM_ArenaPedestalPlaque")))
	{
		ArenaPlaqueGlowMIDs.SetNum(3);
		for (int32 i = 0; i < 3; ++i)
		{
			ArenaPlaqueComps[i]->SetStaticMesh(PlaqueMesh);
			if (UMaterialInterface* BaseGlowMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_ArenaPlate.M_ArenaPlate")))
			{
				UMaterialInstanceDynamic* MID = UMaterialInstanceDynamic::Create(BaseGlowMat, this);
				ArenaPlaqueComps[i]->SetMaterial(1, MID);
				ArenaPlaqueGlowMIDs[i] = MID;
			}
		}
	}

	CardStaticMesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Game/Meshes/SM_FoolCard.SM_FoolCard"));
	CardFaceMasterMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_FoolCardFace.M_FoolCardFace"));
	CardGoldRimMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_FoolCardGoldRim.M_FoolCardGoldRim"));

	if (StardustISM && StardustCubeMesh)
	{
		StardustISM->SetStaticMesh(StardustCubeMesh);
		if (UMaterialInterface* BaseGlowMat = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Materials/M_ArenaPlate.M_ArenaPlate")))
		{
			StardustGoldMID = UMaterialInstanceDynamic::Create(BaseGlowMat, this);
			StardustGoldMID->SetVectorParameterValue(TEXT("GlowColor"), FLinearColor(1.0f, 0.80f, 0.34f, 1.0f));
			StardustGoldMID->SetScalarParameterValue(TEXT("GlowIntensity"), 5.5f);
			StardustISM->SetMaterial(0, StardustGoldMID);
		}
	}

	UTexture2D* BackTex = nullptr;
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UFoolCardsAssetService* Assets = GI->GetSubsystem<UFoolCardsAssetService>())
		{
			BackTex = Assets->GetCardBackTexture();
		}
	}

	for (FFoolAnimated3DCardSlot& Slot : CardPool)
	{
		if (Slot.MeshComp && CardStaticMesh)
		{
			Slot.MeshComp->SetStaticMesh(CardStaticMesh);
			if (CardFaceMasterMat)
			{
				Slot.FrontMID = UMaterialInstanceDynamic::Create(CardFaceMasterMat, this);
				Slot.BackMID = UMaterialInstanceDynamic::Create(CardFaceMasterMat, this);
				if (BackTex && Slot.BackMID)
				{
					Slot.BackMID->SetTextureParameterValue(TEXT("CardTexture"), BackTex);
				}
				Slot.MeshComp->SetMaterial(0, Slot.FrontMID);
				Slot.MeshComp->SetMaterial(1, Slot.BackMID);
			}
			if (CardGoldRimMat)
			{
				Slot.MeshComp->SetMaterial(2, CardGoldRimMat);
			}
		}
	}
}

void AFoolCardsTabletopStage::SetStageMode(EFoolStageVisualMode NewMode)
{
	const EFoolStageVisualMode PrevMode = CurrentMode;
	CurrentMode = NewMode;
	if (NewMode == EFoolStageVisualMode::MainMenu)
	{
		// Hero framing showcasing the rich velvet tabletop and all 5 floating 3D Tarot cards cleanly on the right 58%
		BaseCamLocation = FVector(-162.0f, 0.0f, 118.0f);
		BaseCamRotation = FRotator(-34.0f, 0.0f, 0.0f);
		InteractiveFocusArena = -1;
		bInteractiveHasSelectedCard = false;
		bHasResultAtmosphere = false;
		SweepTimer = 0.0f;
		KnownCardWorldPositions.Empty();
		LastSyncedSeed = MIN_int64;
		LastRevealedMaskForBurst = 0;
		BuildMainMenuHeroCards();
		if (StardustGoldMID)
		{
			StardustGoldMID->SetScalarParameterValue(TEXT("GlowIntensity"), 5.5f);
		}
		SetVisualTheme(CurrentThemeIndex);
	}
	else if (NewMode == EFoolStageVisualMode::CardShowroom)
	{
		// Museum spotlight camera framing the grand interactive 3D SM_FoolCard cleanly in the right 44% viewport
		BaseCamLocation = FVector(-154.0f, 0.0f, 112.0f);
		BaseCamRotation = FRotator(-33.0f, 0.0f, 0.0f);
		InteractiveFocusArena = -1;
		bInteractiveHasSelectedCard = false;
		bHasResultAtmosphere = false;
		SweepTimer = 0.0f;
		if (StardustGoldMID)
		{
			StardustGoldMID->SetScalarParameterValue(TEXT("GlowIntensity"), 5.8f);
		}
		SetVisualTheme(CurrentThemeIndex);
		// Reset arena plaques to muted ceremonial gold glow
		for (int32 i = 0; i < ArenaPlaqueGlowMIDs.Num() && i < 3; ++i)
		{
			BasePlaqueGlowColors[i] = FLinearColor(0.55f, 0.48f, 0.28f, 1.0f);
			BasePlaqueGlowStrength[i] = 0.14f;
			if (UMaterialInstanceDynamic* MID = ArenaPlaqueGlowMIDs[i])
			{
				MID->SetVectorParameterValue(TEXT("GlowColor"), BasePlaqueGlowColors[i]);
				MID->SetScalarParameterValue(TEXT("GlowIntensity"), BasePlaqueGlowStrength[i]);
			}
		}
		SetShowroomInspectCard(ShowroomCardId, bShowroomBackFace);
	}
	else if (NewMode == EFoolStageVisualMode::MatchResult)
	{
		// Slightly elevated ceremonial overview camera on MatchResult; clear any lingering in-flight battle cards cleanly
		BaseCamLocation = FVector(-166.0f, 0.0f, 160.0f);
		BaseCamRotation = FRotator(-44.0f, 0.0f, 0.0f);
		InteractiveFocusArena = -1;
		bInteractiveHasSelectedCard = false;
		SweepTimer = 0.0f;
		HideUnusedSlotsFrom(0);
		if (StardustGoldMID)
		{
			StardustGoldMID->SetScalarParameterValue(TEXT("GlowIntensity"), 5.8f);
		}
		if (bHasResultAtmosphere)
		{
			SetMatchResultAtmosphere(LastResultOutcome);
		}
		else
		{
			SetVisualTheme(CurrentThemeIndex);
		}
		if (PrevMode != EFoolStageVisualMode::MatchResult)
		{
			TriggerArenaBurst(-1, true);
		}
	}
	else
	{
		// Symmetric overhead 2.5D tabletop framing aligned with 3 lanes
		BaseCamLocation = FVector(-156.0f, 0.0f, 152.0f);
		BaseCamRotation = FRotator(-43.0f, 0.0f, 0.0f);
		bHasResultAtmosphere = false;
		if (StardustGoldMID)
		{
			StardustGoldMID->SetScalarParameterValue(TEXT("GlowIntensity"), 4.6f);
		}
		SetVisualTheme(CurrentThemeIndex);
	}

	if (bReducedMotion && StageCamera)
	{
		StageCamera->SetRelativeLocation(BaseCamLocation);
		StageCamera->SetRelativeRotation(BaseCamRotation);
	}
}

void AFoolCardsTabletopStage::SetShowroomInspectCard(int32 CardId, bool bShowBackFace)
{
	const bool bSameCard = (ShowroomCardId == CardId && CurrentMode == EFoolStageVisualMode::CardShowroom && CardPool.Num() > 0 && CardPool[0].bActive);
	const bool bFlipChanged = (bShowroomBackFace != bShowBackFace);
	ShowroomCardId = FMath::Clamp(CardId, -1, 53);
	bShowroomBackFace = bShowBackFace;

	// Reset manual orbit drag smoothly on card change or explicit flip so flip lands cleanly square
	ShowroomTargetOrbitSpin = 0.0f;
	ShowroomTargetOrbitTilt = 0.0f;
	if (!bSameCard)
	{
		ShowroomOrbitSpin = 0.0f;
		ShowroomOrbitTilt = 0.0f;
		ShowroomTargetZoomScale = 1.0f;
		ShowroomZoomScale = 1.0f;
	}

	if (CurrentMode != EFoolStageVisualMode::CardShowroom)
	{
		return;
	}

	const FVector TargetPos(-46.0f, 29.5f, 44.0f);
	const FRotator TargetRot(56.0f, 0.0f, bShowroomBackFace ? 180.0f : 0.0f);
	const FVector TargetScale = FVector(1.72f * ShowroomZoomScale);

	FVector FromPos = TargetPos + FVector(0.0f, 0.0f, -9.0f);
	FRotator FromRot = TargetRot + FRotator(0.0f, -14.0f, 0.0f);
	if (bSameCard && bFlipChanged && CardPool.Num() > 0 && CardPool[0].MeshComp)
	{
		// Smooth in-place 180-deg flip around the card's vertical spine without Euler wrap jump!
		FromPos = TargetPos;
		FromRot = FRotator(56.0f, 0.0f, bShowroomBackFace ? 0.0f : 180.0f);
	}

	ConfigureCardSlot(
		0,
		ShowroomCardId,
		FromPos,
		FromRot,
		TargetPos,
		TargetRot,
		TargetScale,
		/*bAnimateFlight=*/true,
		/*bGlow=*/true,
		FLinearColor(0.96f, 0.85f, 0.56f, 1.0f),
		/*bIdleSway=*/true,
		0.0f,
		/*bHideOnSettle=*/false);

	if (CardPool.Num() > 0)
	{
		CardPool[0].ArcHeight = (bSameCard && bFlipChanged) ? 2.5f : (bReducedMotion ? 1.0f : 6.0f);
		CardPool[0].Duration = bReducedMotion ? 0.05f : 0.42f;
	}
	HideUnusedSlotsFrom(1);

	if (!bReducedMotion)
	{
		TriggerArenaBurst(2, false);
	}
}

void AFoolCardsTabletopStage::AddShowroomDragRotation(float DeltaSpinDeg, float DeltaTiltDeg)
{
	if (CurrentMode != EFoolStageVisualMode::CardShowroom)
	{
		return;
	}
	ShowroomTargetOrbitSpin = FMath::Fmod(ShowroomTargetOrbitSpin + DeltaSpinDeg, 360.0f);
	ShowroomTargetOrbitTilt = FMath::Clamp(ShowroomTargetOrbitTilt + DeltaTiltDeg, -26.0f, 26.0f);
	if (bReducedMotion)
	{
		ShowroomOrbitSpin = ShowroomTargetOrbitSpin;
		ShowroomOrbitTilt = ShowroomTargetOrbitTilt;
	}
}

void AFoolCardsTabletopStage::AddShowroomZoomDelta(float WheelDelta)
{
	if (CurrentMode != EFoolStageVisualMode::CardShowroom)
	{
		return;
	}
	ShowroomTargetZoomScale = FMath::Clamp(ShowroomTargetZoomScale + WheelDelta * 0.12f, 0.78f, 1.32f);
	if (bReducedMotion)
	{
		ShowroomZoomScale = ShowroomTargetZoomScale;
	}
}

void AFoolCardsTabletopStage::ResetShowroomInspectPose()
{
	bShowroomAutoTurntable = false;
	ShowroomTargetOrbitSpin = 0.0f;
	ShowroomTargetOrbitTilt = 0.0f;
	ShowroomTargetZoomScale = 1.0f;
	if (bReducedMotion)
	{
		ShowroomOrbitSpin = 0.0f;
		ShowroomOrbitTilt = 0.0f;
		ShowroomZoomScale = 1.0f;
	}
}

void AFoolCardsTabletopStage::SetShowroomAutoTurntable(bool bEnabled)
{
	bShowroomAutoTurntable = bEnabled;
}

void AFoolCardsTabletopStage::BuildMainMenuHeroCards()
{
	// All 5 floating 3D Blender Tarot cards framed cleanly in the right 58% of the viewport (zero clipping!)
	// card_back(-1), swords_Q(11), joker_big(53), cups_J(23), stars_A(39)
	const int32 HeroIds[5] = { -1, 11, 53, 23, 39 };
	for (int32 i = 0; i < 5; ++i)
	{
		const float FanOffset = static_cast<float>(i - 2); // -2, -1, 0, +1, +2
		const bool bCenter = (i == 2);
		const FVector TargetPos(
			-22.0f - FMath::Abs(FanOffset) * 4.5f,
			28.0f + FanOffset * 13.8f,
			bCenter ? 31.0f : (25.5f - FMath::Abs(FanOffset) * 1.8f));
		// Pitch +55 deg faces card front squarely into camera (-34 deg pitch) with top (+X) upright!
		const FRotator TargetRot(55.0f, FanOffset * 4.5f, 0.0f);
		const FVector Scale = bCenter ? FVector(1.36f, 1.36f, 1.36f) : FVector(1.12f, 1.12f, 1.12f);

		ConfigureCardSlot(
			i,
			HeroIds[i],
			TargetPos + FVector(0.0f, 0.0f, -10.0f),
			TargetRot,
			TargetPos,
			TargetRot,
			Scale,
			/*bAnimateFlight=*/true,
			/*bGlow=*/bCenter,
			FLinearColor(0.96f, 0.84f, 0.54f, 1.0f),
			/*bIdleSway=*/true,
			static_cast<float>(i) * 1.15f,
			/*bHideOnSettle=*/false);
	}
	HideUnusedSlotsFrom(5);

	// Reset plaques to subtle theater teal-gold glow
	for (int32 i = 0; i < ArenaPlaqueGlowMIDs.Num() && i < 3; ++i)
	{
		BasePlaqueGlowColors[i] = FLinearColor(0.24f, 0.62f, 0.66f, 1.0f);
		BasePlaqueGlowStrength[i] = 0.16f;
		if (UMaterialInstanceDynamic* MID = ArenaPlaqueGlowMIDs[i])
		{
			MID->SetVectorParameterValue(TEXT("GlowColor"), BasePlaqueGlowColors[i]);
			MID->SetScalarParameterValue(TEXT("GlowIntensity"), BasePlaqueGlowStrength[i]);
		}
	}
}

void AFoolCardsTabletopStage::SyncWithMatchView(const FFoolPlayerVisibleViewUE& View)
{
	if (View.Phase == EFoolMatchPhase::NotStarted)
	{
		return;
	}

	if (LastSyncedSeed != View.MatchSeed)
	{
		KnownCardWorldPositions.Empty();
		LastSyncedSeed = View.MatchSeed;
		LastRevealedMaskForBurst = 0;
	}

	// Emit a refined golden-teal sparkle burst whenever a new Arena effect reveals!
	uint8 RevealedMask = 0;
	for (int32 i = 0; i < View.Arenas.Num() && i < 3; ++i)
	{
		if (View.Arenas[i].bEffectRevealed)
		{
			RevealedMask |= static_cast<uint8>(1u << i);
			if ((LastRevealedMaskForBurst & static_cast<uint8>(1u << i)) == 0)
			{
				TriggerRevealComet(i);
				TriggerTurnRevealSweep(i);
			}
		}
	}
	LastRevealedMaskForBurst = RevealedMask;

	// Subtly scale deck shoe height indicator to reflect shared deck depletion
	const float DeckFrac = FMath::Clamp(static_cast<float>(View.DeckRemainingCount) / 54.0f, 0.15f, 1.0f);
	if (DeckShoeMeshComp)
	{
		DeckShoeMeshComp->SetRelativeScale3D(FVector(1.0f, 1.0f, 0.55f + 0.45f * DeckFrac));
	}

	UpdateArenaPlaqueVisuals(View);

	int32 NextSlot = 0;
	const FRotator FaceUpRot(0.0f, 0.0f, 0.0f);
	const FRotator FaceDownStartRot(0.0f, 0.0f, 180.0f);

	// 1. Persistent 3D Card-Back resting visibly on top of SM_FoolDeckShoe whenever deck has cards!
	if (View.DeckRemainingCount > 0 && NextSlot < kCardPoolCapacity)
	{
		const FVector DeckTopPos(-24.0f, -104.0f, 3.0f + 2.2f * DeckFrac);
		ConfigureCardSlot(
			NextSlot++,
			-1, // card_back
			DeckTopPos,
			FaceUpRot,
			DeckTopPos,
			FaceUpRot,
			FVector(0.96f, 0.96f, 0.96f),
			false,
			false,
			FLinearColor::Black,
			false,
			0.0f,
			/*bHideOnSettle=*/false);
	}

	// 2. Persistent 3D Top Public Discard Card resting inside SM_FoolDiscardTray!
	if (View.PublicDiscardPile.Num() > 0 && NextSlot < kCardPoolCapacity)
	{
		const int32 TopDiscardId = View.PublicDiscardPile.Last().CardId;
		const FVector TargetPos(24.0f, -104.0f, 1.3f);
		const FVector* PrevPos = KnownCardWorldPositions.Find(TopDiscardId);
		const bool bNewDiscard = (PrevPos == nullptr) || (!PrevPos->Equals(TargetPos, 0.5f));

		ConfigureCardSlot(
			NextSlot++,
			TopDiscardId,
			bNewDiscard ? kPlayerHandOrigin : *PrevPos,
			FaceUpRot,
			TargetPos,
			FRotator(0.0f, 5.0f, 0.0f),
			FVector(0.96f, 0.96f, 0.96f),
			bNewDiscard,
			false,
			FLinearColor::Black,
			false,
			0.0f,
			/*bHideOnSettle=*/false);
		KnownCardWorldPositions.Add(TopDiscardId, TargetPos);
	}

	// 3. Transient 3D Flight & 180-deg Flip FX Cards for newly revealed/placed lane cards:
	//    Cards fly smoothly across the 3D tabletop and hand off cleanly to the crisp HUD slots (bHideOnSettle=true),
	//    eliminating any ghost-duplicate misalignment behind the interactive HUD cards!
	for (int32 ArenaIdx = 0; ArenaIdx < View.Arenas.Num() && ArenaIdx < 3; ++ArenaIdx)
	{
		const FFoolArenaViewUE& Arena = View.Arenas[ArenaIdx];
		const float LaneY = kArenaLaneY[ArenaIdx];

		for (int32 p = 0; p < Arena.PublicCards.Num() && NextSlot < kCardPoolCapacity; ++p)
		{
			const int32 CardId = Arena.PublicCards[p].CardId;
			const FVector TargetPos(0.0f, LaneY + ((p == 0) ? -8.5f : 8.5f), 1.8f);
			if (!KnownCardWorldPositions.Contains(CardId))
			{
				ConfigureCardSlot(
					NextSlot++, CardId, kDeckOrigin, FaceDownStartRot, TargetPos, FaceUpRot,
					FVector(1.05f, 1.05f, 1.05f), true, false, FLinearColor(0.41f, 0.94f, 0.87f, 1.0f),
					false, 0.0f, /*bHideOnSettle=*/true);
				KnownCardWorldPositions.Add(CardId, TargetPos);
			}
		}

		for (int32 a = 0; a < Arena.AICommitted.Num() && NextSlot < kCardPoolCapacity; ++a)
		{
			const int32 CardId = Arena.AICommitted[a].CardId;
			const FVector TargetPos(34.0f, LaneY + (a - 1.5f) * 11.5f, 1.0f);
			if (!KnownCardWorldPositions.Contains(CardId))
			{
				ConfigureCardSlot(
					NextSlot++, CardId, kOpponentHandOrigin, FaceDownStartRot, TargetPos, FaceUpRot,
					FVector(0.95f, 0.95f, 0.95f), true, false, FLinearColor(0.95f, 0.55f, 0.46f, 1.0f),
					false, 0.0f, /*bHideOnSettle=*/true);
				KnownCardWorldPositions.Add(CardId, TargetPos);
			}
		}

		for (const FFoolStagedPlacementUE& S : View.PlayerStagedPlays)
		{
			if (S.ArenaIndex == ArenaIdx && NextSlot < kCardPoolCapacity && !KnownCardWorldPositions.Contains(S.CardId))
			{
				const FVector TargetPos(-34.0f, LaneY, 2.5f);
				ConfigureCardSlot(
					NextSlot++, S.CardId, kPlayerHandOrigin, FRotator(18.0f, 0.0f, 0.0f), TargetPos, FaceUpRot,
					FVector(1.05f, 1.05f, 1.05f), true, true, FLinearColor(0.96f, 0.86f, 0.61f, 1.0f),
					false, 0.0f, /*bHideOnSettle=*/true);
				KnownCardWorldPositions.Add(S.CardId, TargetPos);
			}
		}
	}

	HideUnusedSlotsFrom(NextSlot);
}

void AFoolCardsTabletopStage::UpdateArenaPlaqueVisuals(const FFoolPlayerVisibleViewUE& View)
{
	for (int32 i = 0; i < 3 && i < View.Arenas.Num() && i < ArenaPlaqueGlowMIDs.Num(); ++i)
	{
		UMaterialInstanceDynamic* MID = ArenaPlaqueGlowMIDs[i];
		if (!MID) continue;

		const FFoolArenaViewUE& A = View.Arenas[i];
		FLinearColor Col(0.12f, 0.30f, 0.38f, 1.0f);
		float Strength = 0.15f;

		if (A.bEffectRevealed)
		{
			Col = FLinearColor(0.88f, 0.72f, 0.34f, 1.0f); // Gold revealed
			Strength = 0.45f;
		}
		if (A.Leader == EFoolArenaWinner::Player)
		{
			Col = FLinearColor(0.32f, 0.90f, 0.84f, 1.0f); // Cyan lead
			Strength = 0.72f;
		}
		else if (A.Leader == EFoolArenaWinner::AI)
		{
			Col = FLinearColor(0.92f, 0.42f, 0.36f, 1.0f); // Crimson lead
			Strength = 0.65f;
		}

		BasePlaqueGlowColors[i] = Col;
		BasePlaqueGlowStrength[i] = Strength;
		MID->SetVectorParameterValue(TEXT("GlowColor"), Col);
		MID->SetScalarParameterValue(TEXT("GlowIntensity"), Strength);
	}
}

void AFoolCardsTabletopStage::SetCursorNormalized(const FVector2D& InNormCursor)
{
	TargetNormCursor.X = FMath::Clamp(InNormCursor.X, -1.0f, 1.0f);
	TargetNormCursor.Y = FMath::Clamp(InNormCursor.Y, -1.0f, 1.0f);
}

void AFoolCardsTabletopStage::SetInteractiveArenaFocus(int32 ArenaIndex, bool bHasSelectedCard)
{
	InteractiveFocusArena = (ArenaIndex >= 0 && ArenaIndex < 3) ? ArenaIndex : -1;
	bInteractiveHasSelectedCard = bHasSelectedCard;
}

void AFoolCardsTabletopStage::InitStardustPool()
{
	StardustMotes.SetNum(kTotalMoteCapacity);
	CachedStardustTransforms.SetNum(kTotalMoteCapacity);

	if (StardustISM)
	{
		StardustISM->ClearInstances();
	}

	// Deterministic golden-ratio distribution of 24 ambient celestial dust motes floating above the tabletop
	for (int32 i = 0; i < kTotalMoteCapacity; ++i)
	{
		FStardustMote& M = StardustMotes[i];
		if (i < kAmbientMoteCount)
		{
			const float Frac = static_cast<float>(i) / static_cast<float>(kAmbientMoteCount);
			const float Angle = static_cast<float>(i) * 2.3999632f; // Golden angle
			const float RadiusX = 14.0f + 40.0f * FMath::Sqrt(Frac);
			const float RadiusY = 24.0f + 86.0f * FMath::Sqrt(Frac);
			// Keep ambient motes well behind camera plane (X >= -26) so no particle ever drifts close to the lens
			M.BasePos = FVector(FMath::Max(-26.0f, FMath::Cos(Angle) * RadiusX), FMath::Sin(Angle) * RadiusY, 10.0f + FMath::Fmod(i * 11.7f, 40.0f));
			M.Phase = static_cast<float>(i) * 0.73f;
			M.Speed = 0.45f + FMath::Fmod(i * 0.19f, 0.55f);
			M.Scale = 0.0060f + FMath::Fmod(i * 0.0022f, 0.0048f);
			M.Lifetime = 0.0f;
			M.bActive = true;
			CachedStardustTransforms[i] = FTransform(
				FRotator(45.0f, 35.0f + i * 15.0f, 45.0f),
				M.BasePos,
				FVector(M.Scale, M.Scale, M.Scale * 1.45f));
		}
		else
		{
			M.bActive = false;
			M.Lifetime = 0.65f;
			M.Age = 0.65f;
			CachedStardustTransforms[i] = FTransform(FQuat::Identity, FVector(0.0f, 0.0f, -500.0f), FVector::ZeroVector);
		}
	}

	if (StardustISM)
	{
		StardustISM->AddInstances(CachedStardustTransforms, false);
	}
}

void AFoolCardsTabletopStage::TriggerArenaBurst(int32 ArenaIndex, bool bVictoryCelebration)
{
	if (bReducedMotion || StardustMotes.Num() < kTotalMoteCapacity)
	{
		return;
	}

	const int32 BurstCount = bVictoryCelebration ? 18 : 8;
	for (int32 k = 0; k < BurstCount; ++k)
	{
		const int32 SlotIdx = kAmbientMoteCount + ((NextBurstSlot - kAmbientMoteCount + k) % kBurstMoteCount);
		const int32 TargetLane = (ArenaIndex >= 0 && ArenaIndex < 3) ? ArenaIndex : (k % 3);
		const float LaneY = kArenaLaneY[TargetLane];
		const float Theta = (2.0f * PI * static_cast<float>(k)) / static_cast<float>(BurstCount) + AmbientTime * 0.7f;
		const float RadialSpeed = bVictoryCelebration ? (20.0f + (k % 5) * 4.5f) : (14.0f + (k % 4) * 4.0f);

		FStardustMote& M = StardustMotes[SlotIdx];
		// Keep bursts over the tabletop far from the camera lens (no near-plane out-of-focus squares!)
		M.BasePos = FVector(4.0f + FMath::Cos(Theta) * 6.0f, LaneY + FMath::Sin(Theta) * 8.0f, 5.0f);
		M.Velocity = FVector(FMath::Cos(Theta) * RadialSpeed * 0.65f, FMath::Sin(Theta) * RadialSpeed, bVictoryCelebration ? 34.0f : 26.0f);
		M.Scale = bVictoryCelebration ? 0.0085f : 0.0072f;
		M.Age = 0.0f;
		M.Lifetime = bVictoryCelebration ? 0.90f : 0.58f;
		M.Phase = Theta;
		M.bActive = true;
	}
	NextBurstSlot = kAmbientMoteCount + ((NextBurstSlot - kAmbientMoteCount + BurstCount) % kBurstMoteCount);
}

void AFoolCardsTabletopStage::UpdateStardustAndAtmosphere(float DeltaTime)
{
	// 1. Smooth cursor parallax & camera transition glide (ultra-restrained in Battle, richer in MainMenu)
	if (StageCamera)
	{
		if (bReducedMotion)
		{
			StageCamera->SetRelativeLocation(BaseCamLocation);
			StageCamera->SetRelativeRotation(BaseCamRotation);
		}
		else
		{
			SmoothedNormCursor.X = FMath::FInterpTo(SmoothedNormCursor.X, TargetNormCursor.X, DeltaTime, 4.2f);
			SmoothedNormCursor.Y = FMath::FInterpTo(SmoothedNormCursor.Y, TargetNormCursor.Y, DeltaTime, 4.2f);

			const bool bIsMenu = (CurrentMode == EFoolStageVisualMode::MainMenu);
			const bool bIsShowroom = (CurrentMode == EFoolStageVisualMode::CardShowroom);
			const bool bIsBattle = (CurrentMode == EFoolStageVisualMode::Battle);
			const float BreathZ = FMath::Sin(AmbientTime * 0.75f) * (bIsMenu ? 0.9f : (bIsShowroom ? 0.55f : 0.35f));
			// v1.4 Subtle theater camera focus lean toward active battle arena lane (max ±1.0 deg / ±2.4 cm)
			const float FocusLaneBiasY = (bIsBattle && InteractiveFocusArena >= 0 && InteractiveFocusArena < 3)
				? (kArenaLaneY[InteractiveFocusArena] * 0.042f) : 0.0f;
			const float FocusLaneBiasYaw = (bIsBattle && InteractiveFocusArena >= 0 && InteractiveFocusArena < 3)
				? (static_cast<float>(InteractiveFocusArena - 1) * 1.0f) : 0.0f;
			const float ParallaxY = SmoothedNormCursor.X * (bIsMenu ? 4.8f : (bIsShowroom ? 2.2f : 1.35f)) + FocusLaneBiasY;
			const float ParallaxZ = -SmoothedNormCursor.Y * (bIsMenu ? 2.4f : (bIsShowroom ? 1.1f : 0.70f));
			const float ParallaxYaw = SmoothedNormCursor.X * (bIsMenu ? 1.35f : (bIsShowroom ? 0.65f : 0.35f)) + FocusLaneBiasYaw;
			const float ParallaxPitch = -SmoothedNormCursor.Y * (bIsMenu ? 0.85f : (bIsShowroom ? 0.40f : 0.22f));

			const FVector DesiredLoc = BaseCamLocation + FVector(0.0f, ParallaxY, ParallaxZ + BreathZ);
			const FRotator DesiredRot = BaseCamRotation + FRotator(ParallaxPitch, ParallaxYaw, 0.0f);

			StageCamera->SetRelativeLocation(FMath::VInterpTo(StageCamera->GetRelativeLocation(), DesiredLoc, DeltaTime, 5.5f));
			StageCamera->SetRelativeRotation(FMath::RInterpTo(StageCamera->GetRelativeRotation(), DesiredRot, DeltaTime, 5.5f));
		}
	}

	// 2. Organic Theater Candlelight Shimmer & Active Lane Spotlight Drift (zero extra draw calls!)
	if (!bReducedMotion)
	{
		const float WarmWave = 1.0f + 0.065f * FMath::Sin(AmbientTime * 1.65f) + 0.03f * FMath::Sin(AmbientTime * 3.8f);
		const float CyanWave = 1.0f + 0.085f * FMath::Sin(AmbientTime * 1.25f + 1.1f);
		const float AmberWave = 1.0f + 0.080f * FMath::Cos(AmbientTime * 1.45f + 2.3f);

		if (WarmCenterLight)
		{
			const bool bSweeping = (SweepTimer > 0.0f && CurrentMode == EFoolStageVisualMode::Battle && SweepArenaIndex >= 0 && SweepArenaIndex < 3);
			if (bSweeping)
			{
				SweepTimer = FMath::Max(0.0f, SweepTimer - DeltaTime);
			}
			const float SweepBoost = bSweeping ? (1.0f + 0.55f * FMath::Sin((SweepTimer / 0.65f) * PI)) : 1.0f;
			const float ModeBase = (CurrentMode == EFoolStageVisualMode::CardShowroom) ? (ThemeWarmBaseIntensity * 1.18f) : ThemeWarmBaseIntensity;
			WarmCenterLight->SetIntensity(ModeBase * WarmWave * SweepBoost);
			const float TargetLightY = bSweeping
				? kArenaLaneY[SweepArenaIndex]
				: ((CurrentMode == EFoolStageVisualMode::Battle && InteractiveFocusArena >= 0)
					? (kArenaLaneY[InteractiveFocusArena] * 0.58f)
					: (CurrentMode == EFoolStageVisualMode::CardShowroom
						? (32.0f + SmoothedNormCursor.X * 18.0f + FMath::Sin(FMath::DegreesToRadians(ShowroomOrbitSpin)) * 16.0f)
						: (22.0f + FMath::Sin(AmbientTime * 0.55f) * 8.0f)));
			FVector LightLoc = WarmCenterLight->GetRelativeLocation();
			LightLoc.Y = FMath::FInterpTo(LightLoc.Y, TargetLightY, DeltaTime, bSweeping ? 8.5f : 5.2f);
			WarmCenterLight->SetRelativeLocation(LightLoc);
		}
		if (LeftCandleLight)
		{
			LeftCandleLight->SetIntensity(ThemeLeftBaseIntensity * CyanWave);
		}
		if (RightCandleLight)
		{
			RightCandleLight->SetIntensity(ThemeRightBaseIntensity * AmberWave);
		}

		// 3. Interactive 3D Arena Plaque Breathing Pulse
		for (int32 i = 0; i < 3 && i < ArenaPlaqueGlowMIDs.Num(); ++i)
		{
			UMaterialInstanceDynamic* MID = ArenaPlaqueGlowMIDs[i];
			if (!MID) continue;
			const bool bFocused = (CurrentMode == EFoolStageVisualMode::Battle && InteractiveFocusArena == i);
			const float Pulse = 0.5f + 0.5f * FMath::Sin(AmbientTime * (bFocused ? 4.2f : 1.7f) + i * 1.2f);
			const float ExtraGlow = bFocused ? (bInteractiveHasSelectedCard ? (0.35f + 0.30f * Pulse) : (0.18f + 0.14f * Pulse)) : (0.04f * Pulse);
			MID->SetScalarParameterValue(TEXT("GlowIntensity"), BasePlaqueGlowStrength[i] + ExtraGlow);
			if (bFocused && bInteractiveHasSelectedCard)
			{
				MID->SetVectorParameterValue(TEXT("GlowColor"), FLinearColor(0.45f, 0.96f, 0.90f, 1.0f));
			}
			else
			{
				MID->SetVectorParameterValue(TEXT("GlowColor"), BasePlaqueGlowColors[i]);
			}
		}
	}

	// 4. Single-draw-call Instanced Celestial Stardust + Burst + MatchResult Celebratory Fountain / Twilight Dust
	if (!StardustISM || StardustMotes.Num() < kTotalMoteCapacity || CachedStardustTransforms.Num() < kTotalMoteCapacity)
	{
		return;
	}

	if (CurrentMode == EFoolStageVisualMode::MatchResult && !bReducedMotion)
	{
		ResultAmbientBurstCooldown -= DeltaTime;
		if (ResultAmbientBurstCooldown <= 0.0f)
		{
			ResultAmbientBurstCooldown = (CurrentGraphicsQualityPreset == 0) ? 3.2f : 2.1f;
			const bool bWin = (LastResultOutcome == EFoolMatchOutcome::PlayerWin);
			const int32 EmitCount = (CurrentGraphicsQualityPreset == 0) ? 4 : 8;
			for (int32 k = 0; k < EmitCount; ++k)
			{
				const int32 SlotIdx = kAmbientMoteCount + ((NextBurstSlot - kAmbientMoteCount + k) % kBurstMoteCount);
				const float LaneY = kArenaLaneY[k % 3] + FMath::Sin(AmbientTime * 1.3f + k * 1.9f) * 18.0f;
				FStardustMote& M = StardustMotes[SlotIdx];
				M.BasePos = bWin ? FVector(-6.0f + (k % 3) * 8.0f, LaneY, 4.0f) : FVector(-8.0f + (k % 3) * 7.0f, LaneY, 54.0f);
				M.Velocity = bWin
					? FVector(FMath::Cos(k * 1.7f) * 5.0f, FMath::Sin(k * 1.7f) * 8.0f, 32.0f + (k % 3) * 5.0f)
					: FVector(FMath::Cos(k * 1.3f) * 3.0f, FMath::Sin(k * 1.3f) * 4.0f, -12.0f);
				M.Scale = bWin ? 0.0076f : 0.0056f;
				M.Age = 0.0f;
				M.Lifetime = bWin ? 1.35f : 1.70f;
				M.Phase = static_cast<float>(k) * 0.9f;
				M.bActive = true;
			}
			NextBurstSlot = kAmbientMoteCount + ((NextBurstSlot - kAmbientMoteCount + EmitCount) % kBurstMoteCount);
		}
	}

	static const FTransform HiddenTransform(FQuat::Identity, FVector(0.0f, 0.0f, -500.0f), FVector::ZeroVector);
	const bool bShowroomRing = (CurrentMode == EFoolStageVisualMode::CardShowroom);
	const int32 ActiveAmbientCap = (CurrentGraphicsQualityPreset == 0) ? 10 : kAmbientMoteCount;
	for (int32 i = 0; i < kTotalMoteCapacity; ++i)
	{
		FStardustMote& M = StardustMotes[i];
		if (i < kAmbientMoteCount)
		{
			if (bReducedMotion || i >= ActiveAmbientCap)
			{
				CachedStardustTransforms[i] = HiddenTransform;
				continue;
			}
			// In CardShowroom, 16 fine gold dust fireflies orbit gently in a constellation ring cleanly behind the 3D Tarot card!
			if (bShowroomRing)
			{
				if (i >= 16)
				{
					CachedStardustTransforms[i] = HiddenTransform;
					continue;
				}
				const float BaseAngle = (2.0f * PI * static_cast<float>(i)) / 16.0f + AmbientTime * 0.34f;
				const float RingRadiusY = 25.0f + 3.0f * FMath::Sin(AmbientTime * 0.9f + i * 0.7f);
				const float RingRadiusZ = 29.0f + 2.6f * FMath::Cos(AmbientTime * 0.8f + i * 0.5f);
				const float Twinkle = 0.55f + 0.45f * FMath::Sin(AmbientTime * 2.8f + i * 1.3f);
				const float S = (0.0034f + (i % 3) * 0.0008f) * Twinkle;
				const FVector Pos(
					-18.0f + FMath::Sin(BaseAngle * 2.0f) * 3.0f,
					29.5f + FMath::Cos(BaseAngle) * RingRadiusY,
					44.0f + FMath::Sin(BaseAngle) * RingRadiusZ);
				const FRotator Rot(35.0f + AmbientTime * 28.0f, BaseAngle * 57.3f, 45.0f);
				CachedStardustTransforms[i] = FTransform(Rot, Pos, FVector(S * 0.62f, S * 0.62f, S * 1.45f));
				continue;
			}

			const float Cycle = FMath::Fmod(AmbientTime * M.Speed * 0.16f + M.Phase * 0.15f, 1.0f);
			const float Envelope = FMath::Sin(Cycle * PI); // Smooth fade in/out at top & bottom
			const float Twinkle = 0.60f + 0.40f * FMath::Sin(AmbientTime * (2.2f + M.Speed) + M.Phase * 3.1f);
			const float S = M.Scale * 0.55f * Envelope * Twinkle;
			const FVector Pos(
				M.BasePos.X + FMath::Sin(AmbientTime * 0.45f + M.Phase) * 6.0f,
				M.BasePos.Y + FMath::Cos(AmbientTime * 0.38f + M.Phase) * 7.5f,
				8.0f + Cycle * 58.0f);
			const FRotator Rot(
				25.0f + AmbientTime * 18.0f * M.Speed,
				35.0f + AmbientTime * 34.0f + M.Phase * 40.0f,
				45.0f);
			CachedStardustTransforms[i] = FTransform(Rot, Pos, FVector(S * 0.62f, S * 0.62f, S * 1.45f));
		}
		else
		{
			if (!M.bActive || bReducedMotion)
			{
				M.bActive = false;
				CachedStardustTransforms[i] = HiddenTransform;
				continue;
			}
			M.Age += DeltaTime;
			if (M.Age >= M.Lifetime)
			{
				M.bActive = false;
				CachedStardustTransforms[i] = HiddenTransform;
				continue;
			}
			const float T = M.Age / FMath::Max(0.01f, M.Lifetime);
			const float Eased = 1.0f - FMath::Pow(1.0f - T, 2.5f);
			const FVector Pos = M.BasePos + FVector(
				M.Velocity.X * Eased,
				M.Velocity.Y * Eased,
				M.Velocity.Z * T - 44.0f * T * T);
			const float S = M.Scale * 0.62f * FMath::Sin(T * PI) * 1.25f;
			const FRotator Rot(35.0f + T * 240.0f, M.Phase * 57.3f + T * 180.0f, 45.0f);
			CachedStardustTransforms[i] = FTransform(Rot, Pos, FVector(S * 0.65f, S * 0.65f, S * 1.50f));
		}
	}

	StardustISM->BatchUpdateInstancesTransforms(0, CachedStardustTransforms, /*bWorldSpace=*/false, /*bMarkRenderStateDirty=*/true, /*bTeleport=*/true);
}

void AFoolCardsTabletopStage::ConfigureCardSlot(
	int32 SlotIdx,
	int32 CardId,
	const FVector& FromPos,
	const FRotator& FromRot,
	const FVector& ToPos,
	const FRotator& ToRot,
	const FVector& Scale,
	bool bAnimateFlight,
	bool bGlow,
	const FLinearColor& GlowCol,
	bool bIdleSway,
	float SwayOffset,
	bool bHideOnSettle)
{
	if (!CardPool.IsValidIndex(SlotIdx))
	{
		return;
	}
	FFoolAnimated3DCardSlot& Slot = CardPool[SlotIdx];
	if (!Slot.MeshComp)
	{
		return;
	}

	Slot.bActive = true;
	Slot.CardId = CardId;
	Slot.StartPos = FromPos;
	Slot.TargetPos = ToPos;
	Slot.StartRot = FromRot;
	Slot.TargetRot = ToRot;
	Slot.TargetScale = Scale;
	Slot.bGlowHighlight = bGlow;
	Slot.GlowColor = GlowCol;
	Slot.bIdleSway = bIdleSway;
	Slot.bHideOnSettle = bHideOnSettle;
	Slot.SwayPhaseOffset = SwayOffset;
	Slot.Duration = bReducedMotion ? 0.05f : 0.36f;
	Slot.Elapsed = bAnimateFlight ? 0.0f : Slot.Duration;
	Slot.ArcHeight = bReducedMotion ? 1.5f : 14.0f;

	// Bind dynamic Tarot texture from UFoolCardsAssetService (prefers cooked /Game/Cards/Textures)
	if (UGameInstance* GI = GetGameInstance())
	{
		if (UFoolCardsAssetService* Assets = GI->GetSubsystem<UFoolCardsAssetService>())
		{
			UTexture2D* Tex = (CardId < 0) ? Assets->GetCardBackTexture() : Assets->GetCardTexture(CardId);
			if (Tex && Slot.FrontMID)
			{
				Slot.FrontMID->SetTextureParameterValue(TEXT("CardTexture"), Tex);
				Slot.FrontMID->SetVectorParameterValue(TEXT("GlowColor"), GlowCol);
				Slot.FrontMID->SetScalarParameterValue(TEXT("GlowIntensity"), bGlow ? 0.04f : 0.0f);
			}
		}
	}

	Slot.MeshComp->SetVisibility(true);
	Slot.MeshComp->SetRelativeScale3D(Scale);
	if (!bAnimateFlight)
	{
		Slot.MeshComp->SetRelativeLocation(ToPos);
		Slot.MeshComp->SetRelativeRotation(ToRot);
	}
	else
	{
		Slot.MeshComp->SetRelativeLocation(FromPos);
		Slot.MeshComp->SetRelativeRotation(FromRot);
	}
}

void AFoolCardsTabletopStage::HideUnusedSlotsFrom(int32 FirstUnusedIndex)
{
	for (int32 i = FirstUnusedIndex; i < CardPool.Num(); ++i)
	{
		CardPool[i].bActive = false;
		if (CardPool[i].MeshComp)
		{
			CardPool[i].MeshComp->SetVisibility(false);
		}
	}
}

void AFoolCardsTabletopStage::SetVisualTheme(int32 ThemeIndex)
{
	CurrentThemeIndex = FMath::Clamp(ThemeIndex, 0, 2);

	FLinearColor MoonCol(0.76f, 0.90f, 1.0f);
	FLinearColor WarmCol(1.0f, 0.89f, 0.68f);
	FLinearColor LeftCol(0.24f, 0.90f, 0.84f);
	FLinearColor RightCol(1.0f, 0.78f, 0.44f);
	FLinearColor DustCol(1.0f, 0.82f, 0.36f, 1.0f);
	FLinearColor PlaqueCol(0.24f, 0.70f, 0.76f, 1.0f);
	ThemeWarmBaseIntensity = 24500.0f;
	ThemeLeftBaseIntensity = 8200.0f;
	ThemeRightBaseIntensity = 9000.0f;

	if (CurrentThemeIndex == 1)
	{
		// Crimson Opera: dramatic burgundy-ruby theater lighting + gilded amber key + rose-gold stardust
		MoonCol   = FLinearColor(1.0f, 0.52f, 0.56f);
		WarmCol   = FLinearColor(1.0f, 0.58f, 0.34f);
		LeftCol   = FLinearColor(0.98f, 0.16f, 0.30f);
		RightCol  = FLinearColor(1.0f, 0.44f, 0.22f);
		DustCol   = FLinearColor(1.0f, 0.68f, 0.48f, 1.0f);
		PlaqueCol = FLinearColor(0.95f, 0.28f, 0.38f, 1.0f);
		ThemeWarmBaseIntensity = 29000.0f;
		ThemeLeftBaseIntensity = 13500.0f;
		ThemeRightBaseIntensity = 13000.0f;
	}
	else if (CurrentThemeIndex == 2)
	{
		// Emerald Sanctum: lush jade-emerald canopy lighting + pale brass center + silver-mint stardust
		MoonCol   = FLinearColor(0.58f, 0.98f, 0.78f);
		WarmCol   = FLinearColor(0.84f, 1.0f, 0.76f);
		LeftCol   = FLinearColor(0.12f, 0.96f, 0.56f);
		RightCol  = FLinearColor(0.46f, 0.98f, 0.68f);
		DustCol   = FLinearColor(0.56f, 1.0f, 0.76f, 1.0f);
		PlaqueCol = FLinearColor(0.20f, 0.88f, 0.58f, 1.0f);
		ThemeWarmBaseIntensity = 27500.0f;
		ThemeLeftBaseIntensity = 12800.0f;
		ThemeRightBaseIntensity = 12200.0f;
	}

	if (KeyMoonLight)     KeyMoonLight->SetLightColor(MoonCol);
	if (WarmCenterLight)
	{
		WarmCenterLight->SetLightColor(WarmCol);
		WarmCenterLight->SetIntensity(CurrentMode == EFoolStageVisualMode::CardShowroom ? (ThemeWarmBaseIntensity * 1.18f) : ThemeWarmBaseIntensity);
	}
	if (LeftCandleLight)
	{
		LeftCandleLight->SetLightColor(LeftCol);
		LeftCandleLight->SetIntensity(ThemeLeftBaseIntensity);
	}
	if (RightCandleLight)
	{
		RightCandleLight->SetLightColor(RightCol);
		RightCandleLight->SetIntensity(ThemeRightBaseIntensity);
	}
	if (StardustGoldMID)  StardustGoldMID->SetVectorParameterValue(TEXT("GlowColor"), DustCol);

	if (CurrentMode == EFoolStageVisualMode::MainMenu)
	{
		for (int32 i = 0; i < ArenaPlaqueGlowMIDs.Num() && i < 3; ++i)
		{
			BasePlaqueGlowColors[i] = PlaqueCol;
			BasePlaqueGlowStrength[i] = (CurrentThemeIndex == 0) ? 0.22f : 0.42f;
			if (UMaterialInstanceDynamic* MID = ArenaPlaqueGlowMIDs[i])
			{
				MID->SetVectorParameterValue(TEXT("GlowColor"), PlaqueCol);
				MID->SetScalarParameterValue(TEXT("GlowIntensity"), BasePlaqueGlowStrength[i]);
			}
		}
	}
}

void AFoolCardsTabletopStage::SetMatchResultAtmosphere(EFoolMatchOutcome Outcome)
{
	LastResultOutcome = Outcome;
	bHasResultAtmosphere = true;

	if (Outcome == EFoolMatchOutcome::PlayerWin)
	{
		// Celebratory warm champagne-gold cathedral lighting
		if (KeyMoonLight)     KeyMoonLight->SetLightColor(FLinearColor(1.0f, 0.88f, 0.58f));
		if (WarmCenterLight)  { WarmCenterLight->SetLightColor(FLinearColor(1.0f, 0.84f, 0.44f)); WarmCenterLight->SetIntensity(36000.0f); }
		if (LeftCandleLight)  { LeftCandleLight->SetLightColor(FLinearColor(0.98f, 0.78f, 0.34f)); LeftCandleLight->SetIntensity(14000.0f); }
		if (RightCandleLight) { RightCandleLight->SetLightColor(FLinearColor(0.42f, 0.96f, 0.86f)); RightCandleLight->SetIntensity(12500.0f); }
		if (StardustGoldMID)  StardustGoldMID->SetVectorParameterValue(TEXT("GlowColor"), FLinearColor(1.0f, 0.86f, 0.38f, 1.0f));
	}
	else if (Outcome == EFoolMatchOutcome::AIWin)
	{
		// Restrained cool twilight indigo atmosphere
		if (KeyMoonLight)     KeyMoonLight->SetLightColor(FLinearColor(0.56f, 0.68f, 0.96f));
		if (WarmCenterLight)  { WarmCenterLight->SetLightColor(FLinearColor(0.76f, 0.64f, 0.78f)); WarmCenterLight->SetIntensity(18500.0f); }
		if (LeftCandleLight)  { LeftCandleLight->SetLightColor(FLinearColor(0.38f, 0.46f, 0.88f)); LeftCandleLight->SetIntensity(9000.0f); }
		if (RightCandleLight) { RightCandleLight->SetLightColor(FLinearColor(0.84f, 0.36f, 0.42f)); RightCandleLight->SetIntensity(9500.0f); }
		if (StardustGoldMID)  StardustGoldMID->SetVectorParameterValue(TEXT("GlowColor"), FLinearColor(0.68f, 0.76f, 0.96f, 1.0f));
	}
	else
	{
		SetVisualTheme(CurrentThemeIndex);
	}
}

void AFoolCardsTabletopStage::TriggerTurnRevealSweep(int32 ArenaIndex)
{
	if (bReducedMotion || ArenaIndex < 0 || ArenaIndex >= 3)
	{
		return;
	}
	SweepArenaIndex = ArenaIndex;
	SweepTimer = 0.65f;
}

void AFoolCardsTabletopStage::TriggerRevealComet(int32 ArenaIndex)
{
	if (bReducedMotion || ArenaIndex < 0 || ArenaIndex >= 3 || StardustMotes.Num() < kTotalMoteCapacity)
	{
		return;
	}
	// Arc 10 golden motes smoothly from the deck shoe into the newly revealed arena lane (0 extra draw calls)
	const FVector TargetLanePos(2.0f, kArenaLaneY[ArenaIndex], 10.0f);
	const FVector TravelVec = TargetLanePos - kDeckOrigin;
	const int32 CometCount = (CurrentGraphicsQualityPreset == 0) ? 5 : 10;
	for (int32 k = 0; k < CometCount; ++k)
	{
		const int32 SlotIdx = kAmbientMoteCount + ((NextBurstSlot - kAmbientMoteCount + k) % kBurstMoteCount);
		const float Stagger = static_cast<float>(k) / static_cast<float>(CometCount);
		const float Spread = (static_cast<float>(k % 3) - 1.0f) * 4.5f;
		FStardustMote& M = StardustMotes[SlotIdx];
		M.BasePos = kDeckOrigin + TravelVec * (Stagger * 0.28f) + FVector(Spread, 0.0f, 3.0f);
		M.Velocity = TravelVec * (1.28f - Stagger * 0.18f) + FVector(0.0f, Spread * 1.4f, 38.0f);
		M.Scale = 0.0082f - Stagger * 0.0018f;
		M.Age = 0.0f;
		M.Lifetime = 0.72f + Stagger * 0.14f;
		M.Phase = Stagger * 3.14f;
		M.bActive = true;
	}
	NextBurstSlot = kAmbientMoteCount + ((NextBurstSlot - kAmbientMoteCount + CometCount) % kBurstMoteCount);
}

void AFoolCardsTabletopStage::SetGraphicsQualityPreset(int32 PresetIndex)
{
	CurrentGraphicsQualityPreset = FMath::Clamp(PresetIndex, 0, 2);
	const bool bEnableCandleShadows = (CurrentGraphicsQualityPreset >= 2);
	if (LeftCandleLight)  LeftCandleLight->SetCastShadows(bEnableCandleShadows);
	if (RightCandleLight) RightCandleLight->SetCastShadows(bEnableCandleShadows);
	if (WarmCenterLight)  WarmCenterLight->SetCastShadows(CurrentGraphicsQualityPreset >= 1);
}

void AFoolCardsTabletopStage::SetReducedMotion(bool bInReducedMotion)
{
	bReducedMotion = bInReducedMotion;
	if (bReducedMotion)
	{
		SkipActiveAnimations();
	}
}

void AFoolCardsTabletopStage::SkipActiveAnimations()
{
	if (StageCamera)
	{
		StageCamera->SetRelativeLocation(BaseCamLocation);
		StageCamera->SetRelativeRotation(BaseCamRotation);
	}
	ShowroomOrbitSpin = ShowroomTargetOrbitSpin;
	ShowroomOrbitTilt = ShowroomTargetOrbitTilt;
	ShowroomZoomScale = ShowroomTargetZoomScale;
	SmoothedNormCursor = TargetNormCursor;

	for (int32 SlotIdx = 0; SlotIdx < CardPool.Num(); ++SlotIdx)
	{
		FFoolAnimated3DCardSlot& Slot = CardPool[SlotIdx];
		if (Slot.bActive && Slot.MeshComp)
		{
			Slot.Elapsed = Slot.Duration;
			Slot.MeshComp->SetRelativeLocation(Slot.TargetPos);
			if (CurrentMode == EFoolStageVisualMode::CardShowroom && SlotIdx == 0)
			{
				const float BaseFlipRoll = bShowroomBackFace ? 180.0f : 0.0f;
				const FQuat BaseQuat = FRotator(56.0f, 0.0f, 0.0f).Quaternion();
				const FQuat TiltLocalY(FVector::RightVector, FMath::DegreesToRadians(ShowroomOrbitTilt));
				const FQuat SpinLocalX(FVector::ForwardVector, FMath::DegreesToRadians(BaseFlipRoll + ShowroomOrbitSpin));
				Slot.MeshComp->SetRelativeRotation((BaseQuat * TiltLocalY * SpinLocalX).Rotator());
				Slot.MeshComp->SetRelativeScale3D(FVector(1.72f * ShowroomZoomScale));
			}
			else
			{
				Slot.MeshComp->SetRelativeRotation(Slot.TargetRot);
				Slot.MeshComp->SetRelativeScale3D(Slot.TargetScale);
			}
			if (Slot.bHideOnSettle)
			{
				Slot.bActive = false;
				Slot.MeshComp->SetVisibility(false);
			}
		}
	}

	// Dismiss transient burst particles immediately when settling animations
	if (StardustISM && StardustMotes.Num() >= kTotalMoteCapacity && CachedStardustTransforms.Num() >= kTotalMoteCapacity)
	{
		static const FTransform HiddenTransform(FQuat::Identity, FVector(0.0f, 0.0f, -500.0f), FVector::ZeroVector);
		for (int32 i = kAmbientMoteCount; i < kTotalMoteCapacity; ++i)
		{
			StardustMotes[i].bActive = false;
			CachedStardustTransforms[i] = HiddenTransform;
		}
		StardustISM->BatchUpdateInstancesTransforms(0, CachedStardustTransforms, false, true, true);
	}
}

bool AFoolCardsTabletopStage::HasActiveCardAnimations() const
{
	for (const FFoolAnimated3DCardSlot& Slot : CardPool)
	{
		if (Slot.bActive && Slot.Elapsed < Slot.Duration)
		{
			return true;
		}
	}
	return false;
}

bool AFoolCardsTabletopStage::AreAllBlenderMeshesLoaded() const
{
	if (!TabletopMeshComp || !TabletopMeshComp->GetStaticMesh()) return false;
	if (!DeckShoeMeshComp || !DeckShoeMeshComp->GetStaticMesh()) return false;
	if (!DiscardTrayMeshComp || !DiscardTrayMeshComp->GetStaticMesh()) return false;
	if (!CardStaticMesh) return false;
	for (const UStaticMeshComponent* Plaque : ArenaPlaqueComps)
	{
		if (!Plaque || !Plaque->GetStaticMesh()) return false;
	}
	return true;
}

int32 AFoolCardsTabletopStage::GetActive3DCardCount() const
{
	int32 Count = 0;
	for (const FFoolAnimated3DCardSlot& Slot : CardPool)
	{
		if (Slot.bActive) Count++;
	}
	return Count;
}

void AFoolCardsTabletopStage::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	AmbientTime += DeltaTime;

	UpdateStardustAndAtmosphere(DeltaTime);

	for (FFoolAnimated3DCardSlot& Slot : CardPool)
	{
		if (!Slot.bActive || !Slot.MeshComp)
		{
			continue;
		}

		if (Slot.Elapsed < Slot.Duration)
		{
			Slot.Elapsed = FMath::Min(Slot.Duration, Slot.Elapsed + DeltaTime);
			const float Alpha = (Slot.Duration > KINDA_SMALL_NUMBER) ? (Slot.Elapsed / Slot.Duration) : 1.0f;
			// Smooth cubic-out ease
			const float Eased = 1.0f - FMath::Pow(1.0f - Alpha, 3.0f);
			FVector Pos = FMath::Lerp(Slot.StartPos, Slot.TargetPos, Eased);
			Pos.Z += FMath::Sin(Alpha * PI) * Slot.ArcHeight;
			const FRotator Rot = FMath::Lerp(Slot.StartRot, Slot.TargetRot, Eased);

			Slot.MeshComp->SetRelativeLocation(Pos);
			Slot.MeshComp->SetRelativeRotation(Rot);
			if (Slot.Elapsed >= Slot.Duration && Slot.bHideOnSettle)
			{
				Slot.bActive = false;
				Slot.MeshComp->SetVisibility(false);
			}
		}
		else if (Slot.bIdleSway)
		{
			const bool bShowroomHero = (CurrentMode == EFoolStageVisualMode::CardShowroom);
			if (bShowroomHero)
			{
				// v1.4 Zero-cost slow 3D museum turntable orbit (respects ReducedMotion)
				if (bShowroomAutoTurntable && !bReducedMotion)
				{
					ShowroomTargetOrbitSpin = FMath::Fmod(ShowroomTargetOrbitSpin + DeltaTime * 24.0f, 360.0f);
				}

				// Spring-damped 360-deg interactive drag turntable + wheel zoom + cursor glint (gimbal-lock-free quaternion!)
				const float SpringSpeed = bReducedMotion ? 60.0f : 11.0f;
				ShowroomOrbitSpin = FMath::FInterpTo(ShowroomOrbitSpin, ShowroomTargetOrbitSpin, DeltaTime, SpringSpeed);
				ShowroomOrbitTilt = FMath::FInterpTo(ShowroomOrbitTilt, ShowroomTargetOrbitTilt, DeltaTime, SpringSpeed);
				ShowroomZoomScale = FMath::FInterpTo(ShowroomZoomScale, ShowroomTargetZoomScale, DeltaTime, SpringSpeed);

				const float BobZ = bReducedMotion ? 0.0f : (FMath::Sin(AmbientTime * 1.25f) * 1.65f);
				const float SwaySpin = bReducedMotion ? 0.0f : (FMath::Cos(AmbientTime * 1.05f) * 2.1f + FMath::Sin(AmbientTime * 0.52f) * 1.4f);
				const float SwayTilt = bReducedMotion ? 0.0f : (FMath::Sin(AmbientTime * 0.72f) * 1.1f);
				const float CursorPitch = bReducedMotion ? 0.0f : (-SmoothedNormCursor.Y * 5.2f);
				const float CursorSpin = bReducedMotion ? 0.0f : (SmoothedNormCursor.X * 7.8f);

				const float BaseFlipRoll = bShowroomBackFace ? 180.0f : 0.0f;
				const float TotalSpinDeg = BaseFlipRoll + ShowroomOrbitSpin + CursorSpin + SwaySpin;
				const float TotalTiltDeg = ShowroomOrbitTilt + CursorPitch + SwayTilt;

				const FQuat BaseQuat = FRotator(56.0f, 0.0f, 0.0f).Quaternion();
				const FQuat TiltLocalY(FVector::RightVector, FMath::DegreesToRadians(TotalTiltDeg));
				const FQuat SpinLocalX(FVector::ForwardVector, FMath::DegreesToRadians(TotalSpinDeg));

				Slot.MeshComp->SetRelativeLocation(Slot.TargetPos + FVector(0.0f, 0.0f, BobZ));
				Slot.MeshComp->SetRelativeRotation((BaseQuat * TiltLocalY * SpinLocalX).Rotator());
				Slot.MeshComp->SetRelativeScale3D(FVector(1.72f * ShowroomZoomScale));
			}
			else if (!bReducedMotion)
			{
				// Elegant floating hover sway + magnetic cursor tilt catching theater brass light!
				const float BobZ = FMath::Sin(AmbientTime * 1.4f + Slot.SwayPhaseOffset) * 1.55f;
				const float RollDeg = FMath::Cos(AmbientTime * 1.1f + Slot.SwayPhaseOffset) * 2.2f;
				const float CursorPitch = -SmoothedNormCursor.Y * 3.8f;
				const float CursorYaw = SmoothedNormCursor.X * 5.2f;
				Slot.MeshComp->SetRelativeLocation(Slot.TargetPos + FVector(0.0f, 0.0f, BobZ));
				Slot.MeshComp->SetRelativeRotation(Slot.TargetRot + FRotator(CursorPitch, CursorYaw, RollDeg));
			}
		}
	}
}
