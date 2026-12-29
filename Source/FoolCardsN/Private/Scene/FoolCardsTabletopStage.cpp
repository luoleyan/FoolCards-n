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
	// Lock calibrated UE 5.9 EV100 Fate Theater exposure (prevents auto-exposure washing dark velvet into pale grey!)
	// Note: Under UE 5.9 ExtendDefaultLuminanceRange, Min/MaxBrightness are EV100 stops; ~3.0 gives rich ink blacks & crisp cards.
	StageCamera->PostProcessSettings.bOverride_AutoExposureMinBrightness = true;
	StageCamera->PostProcessSettings.AutoExposureMinBrightness = 3.0f;
	StageCamera->PostProcessSettings.bOverride_AutoExposureMaxBrightness = true;
	StageCamera->PostProcessSettings.AutoExposureMaxBrightness = 3.0f;
	StageCamera->PostProcessSettings.bOverride_AutoExposureBias = true;
	StageCamera->PostProcessSettings.AutoExposureBias = 0.0f;
	StageCamera->PostProcessSettings.bOverride_ColorContrast = true;
	StageCamera->PostProcessSettings.ColorContrast = FVector4(1.08f, 1.08f, 1.08f, 1.0f);
	StageCamera->PostProcessSettings.bOverride_ColorSaturation = true;
	StageCamera->PostProcessSettings.ColorSaturation = FVector4(1.12f, 1.12f, 1.12f, 1.0f);
	StageCamera->PostProcessSettings.bOverride_BloomIntensity = true;
	StageCamera->PostProcessSettings.BloomIntensity = 0.16f;
	StageCamera->PostProcessSettings.bOverride_VignetteIntensity = true;
	StageCamera->PostProcessSettings.VignetteIntensity = 0.50f;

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
			StardustGoldMID->SetVectorParameterValue(TEXT("GlowColor"), FLinearColor(0.96f, 0.85f, 0.56f, 1.0f));
			StardustGoldMID->SetScalarParameterValue(TEXT("GlowIntensity"), 2.4f);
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
		KnownCardWorldPositions.Empty();
		LastSyncedSeed = MIN_int64;
		LastRevealedMaskForBurst = 0;
		BuildMainMenuHeroCards();
		if (StardustGoldMID)
		{
			StardustGoldMID->SetVectorParameterValue(TEXT("GlowColor"), FLinearColor(0.96f, 0.86f, 0.56f, 1.0f));
			StardustGoldMID->SetScalarParameterValue(TEXT("GlowIntensity"), 2.3f);
		}
	}
	else if (NewMode == EFoolStageVisualMode::MatchResult)
	{
		// Slightly elevated ceremonial overview camera on MatchResult
		BaseCamLocation = FVector(-166.0f, 0.0f, 160.0f);
		BaseCamRotation = FRotator(-44.0f, 0.0f, 0.0f);
		InteractiveFocusArena = -1;
		bInteractiveHasSelectedCard = false;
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
		if (StardustGoldMID)
		{
			StardustGoldMID->SetVectorParameterValue(TEXT("GlowColor"), FLinearColor(0.45f, 0.94f, 0.88f, 1.0f));
			StardustGoldMID->SetScalarParameterValue(TEXT("GlowIntensity"), 1.9f);
		}
	}

	if (bReducedMotion && StageCamera)
	{
		StageCamera->SetRelativeLocation(BaseCamLocation);
		StageCamera->SetRelativeRotation(BaseCamRotation);
	}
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
				TriggerArenaBurst(i, false);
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
			const float RadiusX = 16.0f + 58.0f * FMath::Sqrt(Frac);
			const float RadiusY = 24.0f + 92.0f * FMath::Sqrt(Frac);
			M.BasePos = FVector(FMath::Cos(Angle) * RadiusX, FMath::Sin(Angle) * RadiusY, 10.0f + FMath::Fmod(i * 11.7f, 44.0f));
			M.Phase = static_cast<float>(i) * 0.73f;
			M.Speed = 0.45f + FMath::Fmod(i * 0.19f, 0.55f);
			M.Scale = 0.0075f + FMath::Fmod(i * 0.0029f, 0.0065f);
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
		const float RadialSpeed = bVictoryCelebration ? (28.0f + (k % 5) * 7.0f) : (18.0f + (k % 4) * 5.5f);

		FStardustMote& M = StardustMotes[SlotIdx];
		M.BasePos = FVector(-6.0f + FMath::Cos(Theta) * 8.0f, LaneY + FMath::Sin(Theta) * 10.0f, 5.0f);
		M.Velocity = FVector(FMath::Cos(Theta) * RadialSpeed, FMath::Sin(Theta) * RadialSpeed, bVictoryCelebration ? 58.0f : 38.0f);
		M.Scale = bVictoryCelebration ? 0.017f : 0.013f;
		M.Age = 0.0f;
		M.Lifetime = bVictoryCelebration ? 1.05f : 0.62f;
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
			const float BreathZ = FMath::Sin(AmbientTime * 0.75f) * (bIsMenu ? 0.9f : 0.35f);
			const float ParallaxY = SmoothedNormCursor.X * (bIsMenu ? 4.8f : 1.35f);
			const float ParallaxZ = -SmoothedNormCursor.Y * (bIsMenu ? 2.4f : 0.70f);
			const float ParallaxYaw = SmoothedNormCursor.X * (bIsMenu ? 1.35f : 0.35f);
			const float ParallaxPitch = -SmoothedNormCursor.Y * (bIsMenu ? 0.85f : 0.22f);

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
			WarmCenterLight->SetIntensity(24000.0f * WarmWave);
			const float TargetLightY = (CurrentMode == EFoolStageVisualMode::Battle && InteractiveFocusArena >= 0)
				? (kArenaLaneY[InteractiveFocusArena] * 0.55f)
				: (22.0f + FMath::Sin(AmbientTime * 0.55f) * 8.0f);
			FVector LightLoc = WarmCenterLight->GetRelativeLocation();
			LightLoc.Y = FMath::FInterpTo(LightLoc.Y, TargetLightY, DeltaTime, 4.5f);
			WarmCenterLight->SetRelativeLocation(LightLoc);
		}
		if (LeftCandleLight)
		{
			LeftCandleLight->SetIntensity(7500.0f * CyanWave);
		}
		if (RightCandleLight)
		{
			RightCandleLight->SetIntensity(8500.0f * AmberWave);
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

	// 4. Single-draw-call Instanced Celestial Stardust + Burst Update
	if (!StardustISM || StardustMotes.Num() < kTotalMoteCapacity || CachedStardustTransforms.Num() < kTotalMoteCapacity)
	{
		return;
	}

	static const FTransform HiddenTransform(FQuat::Identity, FVector(0.0f, 0.0f, -500.0f), FVector::ZeroVector);
	for (int32 i = 0; i < kTotalMoteCapacity; ++i)
	{
		FStardustMote& M = StardustMotes[i];
		if (i < kAmbientMoteCount)
		{
			if (bReducedMotion)
			{
				CachedStardustTransforms[i] = HiddenTransform;
				continue;
			}
			const float Cycle = FMath::Fmod(AmbientTime * M.Speed * 0.16f + M.Phase * 0.15f, 1.0f);
			const float Envelope = FMath::Sin(Cycle * PI); // Smooth fade in/out at top & bottom
			const float Twinkle = 0.65f + 0.35f * FMath::Sin(AmbientTime * (2.2f + M.Speed) + M.Phase * 3.1f);
			const float S = M.Scale * Envelope * Twinkle;
			const FVector Pos(
				M.BasePos.X + FMath::Sin(AmbientTime * 0.45f + M.Phase) * 6.0f,
				M.BasePos.Y + FMath::Cos(AmbientTime * 0.38f + M.Phase) * 7.5f,
				8.0f + Cycle * 58.0f);
			const FRotator Rot(
				45.0f + AmbientTime * 22.0f * M.Speed,
				35.0f + AmbientTime * 34.0f + M.Phase * 40.0f,
				45.0f);
			CachedStardustTransforms[i] = FTransform(Rot, Pos, FVector(S, S, S * 1.55f));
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
			const float S = M.Scale * FMath::Sin(T * PI) * 1.25f;
			const FRotator Rot(45.0f + T * 240.0f, M.Phase * 57.3f + T * 180.0f, 45.0f);
			CachedStardustTransforms[i] = FTransform(Rot, Pos, FVector(S, S, S * 1.6f));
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
	for (FFoolAnimated3DCardSlot& Slot : CardPool)
	{
		if (Slot.bActive && Slot.MeshComp)
		{
			Slot.Elapsed = Slot.Duration;
			Slot.MeshComp->SetRelativeLocation(Slot.TargetPos);
			Slot.MeshComp->SetRelativeRotation(Slot.TargetRot);
			if (Slot.bHideOnSettle)
			{
				Slot.bActive = false;
				Slot.MeshComp->SetVisibility(false);
			}
		}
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
		else if (Slot.bIdleSway && !bReducedMotion)
		{
			// Elegant floating hover sway + subtle magnetic cursor tilt catching theater brass light!
			const float BobZ = FMath::Sin(AmbientTime * 1.4f + Slot.SwayPhaseOffset) * 1.55f;
			const float RollDeg = FMath::Cos(AmbientTime * 1.1f + Slot.SwayPhaseOffset) * 2.2f;
			const float CursorPitch = -SmoothedNormCursor.Y * 3.8f;
			const float CursorYaw = SmoothedNormCursor.X * 5.2f;
			Slot.MeshComp->SetRelativeLocation(Slot.TargetPos + FVector(0.0f, 0.0f, BobZ));
			Slot.MeshComp->SetRelativeRotation(Slot.TargetRot + FRotator(CursorPitch, CursorYaw, RollDeg));
		}
	}
}
