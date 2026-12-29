#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "CoreMinimal.h"
#include "AssetImportTask.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetToolsModule.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Factories/FbxImportUI.h"
#include "Factories/FbxStaticMeshImportData.h"
#include "HAL/FileManager.h"
#include "IAssetTools.h"
#include "Materials/Material.h"
#include "Materials/MaterialExpressionConstant.h"
#include "Materials/MaterialExpressionConstant3Vector.h"
#include "Materials/MaterialExpressionMultiply.h"
#include "Materials/MaterialExpressionScalarParameter.h"
#include "Materials/MaterialExpressionTextureSampleParameter2D.h"
#include "Materials/MaterialExpressionVectorParameter.h"
#include "Misc/AutomationTest.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Modules/ModuleManager.h"
#include "Scene/FoolCardsTabletopStage.h"
#include "Sound/SoundWave.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"

namespace
{
	bool SaveAssetPackage(UObject* Asset)
	{
		if (!Asset) return false;
		UPackage* Pkg = Asset->GetOutermost();
		if (!Pkg) return false;

		Pkg->MarkPackageDirty();
		const FString PackageFilename = FPackageName::LongPackageNameToFilename(
			Pkg->GetName(),
			Asset->IsA<UWorld>() ? FPackageName::GetMapPackageExtension() : FPackageName::GetAssetPackageExtension());

		IFileManager::Get().MakeDirectory(*FPaths::GetPath(PackageFilename), true);

		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.Error = GError;
		SaveArgs.bForceByteSwapping = false;
		SaveArgs.bWarnOfLongFilename = false;
		SaveArgs.SaveFlags = SAVE_NoError;

		const FSavePackageResultStruct Res = UPackage::Save(Pkg, Asset, *PackageFilename, SaveArgs);
		return Res.Result == ESavePackageResult::Success;
	}

	UMaterial* CreateOrReplaceMaterial(const FString& PackagePath, const FString& AssetName)
	{
		const FString FullPkgName = PackagePath + TEXT("/") + AssetName;
		UPackage* Pkg = CreatePackage(*FullPkgName);
		Pkg->FullyLoad();

		UMaterial* Mat = FindObject<UMaterial>(Pkg, *AssetName);
		if (!Mat)
		{
			Mat = NewObject<UMaterial>(Pkg, *AssetName, RF_Public | RF_Standalone);
			FAssetRegistryModule::AssetCreated(Mat);
		}
		else
		{
			Mat->GetExpressionCollection().Empty();
		}

		Mat->PreEditChange(nullptr);
		return Mat;
	}

	void FinalizeMaterial(UMaterial* Mat)
	{
		if (!Mat) return;
		Mat->PostEditChange();
		SaveAssetPackage(Mat);
	}

	UMaterial* BuildCardFaceMasterMaterial(UTexture2D* DefaultCardTex)
	{
		UMaterial* Mat = CreateOrReplaceMaterial(TEXT("/Game/Materials"), TEXT("M_FoolCardFace"));
		UMaterialEditorOnlyData* EditorData = Mat->GetEditorOnlyData();

		// Texture sample parameter "CardTexture" -> BaseColor
		auto* TexParam = NewObject<UMaterialExpressionTextureSampleParameter2D>(Mat);
		TexParam->ParameterName = TEXT("CardTexture");
		TexParam->Texture = DefaultCardTex;
		TexParam->SamplerType = SAMPLERTYPE_Color;
		Mat->GetExpressionCollection().AddExpression(TexParam);
		EditorData->BaseColor.Expression = TexParam;

		// Fine matte-satin Tarot cardstock (low glare so anime ink blacks stay crisp under spotlights!)
		auto* MetConst = NewObject<UMaterialExpressionConstant>(Mat);
		MetConst->R = 0.0f;
		Mat->GetExpressionCollection().AddExpression(MetConst);
		EditorData->Metallic.Expression = MetConst;

		auto* SpecConst = NewObject<UMaterialExpressionConstant>(Mat);
		SpecConst->R = 0.16f;
		Mat->GetExpressionCollection().AddExpression(SpecConst);
		EditorData->Specular.Expression = SpecConst;

		auto* RoughConst = NewObject<UMaterialExpressionConstant>(Mat);
		RoughConst->R = 0.68f;
		Mat->GetExpressionCollection().AddExpression(RoughConst);
		EditorData->Roughness.Expression = RoughConst;

		// Dynamic GlowColor * GlowIntensity -> EmissiveColor (for selected / winning card rim highlight)
		auto* GlowColorParam = NewObject<UMaterialExpressionVectorParameter>(Mat);
		GlowColorParam->ParameterName = TEXT("GlowColor");
		GlowColorParam->DefaultValue = FLinearColor(0.41f, 0.94f, 0.87f, 1.0f);
		Mat->GetExpressionCollection().AddExpression(GlowColorParam);

		auto* GlowScalarParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
		GlowScalarParam->ParameterName = TEXT("GlowIntensity");
		GlowScalarParam->DefaultValue = 0.0f;
		Mat->GetExpressionCollection().AddExpression(GlowScalarParam);

		auto* Mul = NewObject<UMaterialExpressionMultiply>(Mat);
		Mul->A.Expression = GlowColorParam;
		Mul->B.Expression = GlowScalarParam;
		Mat->GetExpressionCollection().AddExpression(Mul);
		EditorData->EmissiveColor.Expression = Mul;

		FinalizeMaterial(Mat);
		return Mat;
	}

	UMaterial* BuildSolidPbrMaterial(
		const FString& AssetName,
		const FLinearColor& BaseCol,
		float Metallic,
		float Roughness,
		bool bParametricGlow = false,
		const FLinearColor& DefaultGlow = FLinearColor::Black,
		float DefaultGlowIntensity = 0.0f)
	{
		UMaterial* Mat = CreateOrReplaceMaterial(TEXT("/Game/Materials"), AssetName);
		UMaterialEditorOnlyData* EditorData = Mat->GetEditorOnlyData();

		auto* ColExpr = NewObject<UMaterialExpressionConstant3Vector>(Mat);
		ColExpr->Constant = BaseCol;
		Mat->GetExpressionCollection().AddExpression(ColExpr);
		EditorData->BaseColor.Expression = ColExpr;

		auto* MetExpr = NewObject<UMaterialExpressionConstant>(Mat);
		MetExpr->R = Metallic;
		Mat->GetExpressionCollection().AddExpression(MetExpr);
		EditorData->Metallic.Expression = MetExpr;

		auto* RoughExpr = NewObject<UMaterialExpressionConstant>(Mat);
		RoughExpr->R = Roughness;
		Mat->GetExpressionCollection().AddExpression(RoughExpr);
		EditorData->Roughness.Expression = RoughExpr;

		if (bParametricGlow)
		{
			auto* GlowColorParam = NewObject<UMaterialExpressionVectorParameter>(Mat);
			GlowColorParam->ParameterName = TEXT("GlowColor");
			GlowColorParam->DefaultValue = DefaultGlow;
			Mat->GetExpressionCollection().AddExpression(GlowColorParam);

			auto* GlowScalarParam = NewObject<UMaterialExpressionScalarParameter>(Mat);
			GlowScalarParam->ParameterName = TEXT("GlowIntensity");
			GlowScalarParam->DefaultValue = DefaultGlowIntensity;
			Mat->GetExpressionCollection().AddExpression(GlowScalarParam);

			auto* Mul = NewObject<UMaterialExpressionMultiply>(Mat);
			Mul->A.Expression = GlowColorParam;
			Mul->B.Expression = GlowScalarParam;
			Mat->GetExpressionCollection().AddExpression(Mul);
			EditorData->EmissiveColor.Expression = Mul;
		}

		FinalizeMaterial(Mat);
		return Mat;
	}

	UAssetImportTask* MakeImportTask(const FString& FullSrcPath, const FString& DestPath, const FString& DestName, UObject* Options = nullptr)
	{
		UAssetImportTask* Task = NewObject<UAssetImportTask>();
		Task->Filename = FullSrcPath;
		Task->DestinationPath = DestPath;
		Task->DestinationName = DestName;
		Task->bAutomated = true;
		Task->bReplaceExisting = true;
		Task->bReplaceExistingSettings = true;
		Task->bSave = true;
		Task->bAsync = false;
		Task->Options = Options;
		return Task;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FFoolCardsM4AssetImportPipelineTest,
	"FoolCardsN.Pipeline.M4.ImportAllAssetsAndBuildLevel",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FFoolCardsM4AssetImportPipelineTest::RunTest(const FString& Parameters)
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	const FString ProjectRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir());

	// =========================================================================
	// 1. Import 55 Tarot Card PNGs -> /Game/Cards/Textures/
	// =========================================================================
	{
		const FString CardsSrcDir = FPaths::Combine(ProjectRoot, TEXT("ui/prototype/cards"));
		TArray<FString> PngFiles;
		IFileManager::Get().FindFiles(PngFiles, *FPaths::Combine(CardsSrcDir, TEXT("*.png")), true, false);
		TestEqual(TEXT("Found all 55 source card PNGs"), PngFiles.Num(), 55);

		TArray<UAssetImportTask*> Tasks;
		for (const FString& File : PngFiles)
		{
			const FString FullPath = FPaths::Combine(CardsSrcDir, File);
			const FString BaseName = FPaths::GetBaseFilename(File);
			Tasks.Add(MakeImportTask(FullPath, TEXT("/Game/Cards/Textures"), BaseName));
		}
		AssetTools.ImportAssetTasks(Tasks);

		int32 SavedCardTexCount = 0;
		for (UAssetImportTask* Task : Tasks)
		{
			for (UObject* Obj : Task->GetObjects())
			{
				if (UTexture2D* Tex = Cast<UTexture2D>(Obj))
				{
					Tex->LODGroup = TEXTUREGROUP_UI;
					Tex->MipGenSettings = TMGS_NoMipmaps;
					Tex->SRGB = true;
					Tex->CompressionSettings = TC_Default;
					Tex->PostEditChange();
					if (SaveAssetPackage(Tex))
					{
						SavedCardTexCount++;
					}
				}
			}
		}
		TestEqual(TEXT("Imported & saved all 55 /Game/Cards/Textures uassets"), SavedCardTexCount, 55);
	}

	// =========================================================================
	// 2. Import 5 Core UI / Art / Emblem Textures -> /Game/UI/Textures/
	// =========================================================================
	{
		const TArray<FString> ArtRelPaths = {
			TEXT("ui/prototype/art_v5/bg_menu.jpg"),
			TEXT("ui/prototype/art_v5/bg_table.jpg"),
			TEXT("ui/prototype/art_v5/avatar_player_cel.jpg"),
			TEXT("ui/prototype/art_v5/avatar_opponent_cel.jpg"),
			TEXT("Art/UI/app_icon_emblem.png")
		};
		TArray<UAssetImportTask*> Tasks;
		for (const FString& RelPath : ArtRelPaths)
		{
			const FString FullPath = FPaths::Combine(ProjectRoot, RelPath);
			Tasks.Add(MakeImportTask(FullPath, TEXT("/Game/UI/Textures"), FPaths::GetBaseFilename(RelPath)));
		}
		AssetTools.ImportAssetTasks(Tasks);

		int32 SavedUiTexCount = 0;
		for (UAssetImportTask* Task : Tasks)
		{
			for (UObject* Obj : Task->GetObjects())
			{
				if (UTexture2D* Tex = Cast<UTexture2D>(Obj))
				{
					Tex->LODGroup = TEXTUREGROUP_UI;
					Tex->MipGenSettings = TMGS_NoMipmaps;
					Tex->SRGB = true;
					Tex->PostEditChange();
					if (SaveAssetPackage(Tex))
					{
						SavedUiTexCount++;
					}
				}
			}
		}
		TestEqual(TEXT("Imported & saved all 5 /Game/UI/Textures uassets (incl. app_icon_emblem)"), SavedUiTexCount, 5);
	}

	// =========================================================================
	// 3. Import 13 Synthesized WAV Audio Assets -> /Game/Audio/
	// =========================================================================
	{
		const FString AudioSrcDir = FPaths::Combine(ProjectRoot, TEXT("Art/Audio/Exports"));
		TArray<FString> WavFiles;
		IFileManager::Get().FindFiles(WavFiles, *FPaths::Combine(AudioSrcDir, TEXT("*.wav")), true, false);
		TestEqual(TEXT("Found all 13 source WAV audio files"), WavFiles.Num(), 13);

		TArray<UAssetImportTask*> Tasks;
		for (const FString& File : WavFiles)
		{
			const FString FullPath = FPaths::Combine(AudioSrcDir, File);
			Tasks.Add(MakeImportTask(FullPath, TEXT("/Game/Audio"), FPaths::GetBaseFilename(File)));
		}
		AssetTools.ImportAssetTasks(Tasks);

		int32 SavedAudioCount = 0;
		for (UAssetImportTask* Task : Tasks)
		{
			for (UObject* Obj : Task->GetObjects())
			{
				if (USoundWave* Wave = Cast<USoundWave>(Obj))
				{
					if (Wave->GetName().Contains(TEXT("BGM_")))
					{
						Wave->bLooping = true;
					}
					Wave->PostEditChange();
					if (SaveAssetPackage(Wave))
					{
						SavedAudioCount++;
					}
				}
			}
		}
		TestEqual(TEXT("Imported & saved all 13 /Game/Audio USoundWave uassets"), SavedAudioCount, 13);
	}

	// =========================================================================
	// 4. Create PBR Master Materials -> /Game/Materials/
	// =========================================================================
	UTexture2D* DefaultCardTex = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Cards/Textures/joker_big.joker_big"));
	UMaterial* MatCardFace    = BuildCardFaceMasterMaterial(DefaultCardTex);
	UMaterial* MatCardGoldRim = BuildSolidPbrMaterial(TEXT("M_FoolCardGoldRim"), FLinearColor(0.84f, 0.64f, 0.24f), 0.92f, 0.24f);
	UMaterial* MatTableWood   = BuildSolidPbrMaterial(TEXT("M_TableWood"),       FLinearColor(0.014f, 0.018f, 0.025f), 0.10f, 0.36f);
	UMaterial* MatTableVelvet = BuildSolidPbrMaterial(TEXT("M_TableVelvet"),     FLinearColor(0.008f, 0.042f, 0.062f), 0.00f, 0.94f);
	UMaterial* MatTableBrass  = BuildSolidPbrMaterial(TEXT("M_TableBrass"),      FLinearColor(0.84f, 0.64f, 0.24f), 0.94f, 0.24f);
	UMaterial* MatArenaPlate  = BuildSolidPbrMaterial(TEXT("M_ArenaPlate"),      FLinearColor(0.016f, 0.072f, 0.105f), 0.08f, 0.68f,
		/*bParametricGlow=*/true, FLinearColor(0.28f, 0.78f, 0.76f), 0.14f);
	UMaterial* MatDeckStack   = BuildSolidPbrMaterial(TEXT("M_DeckStackSide"),   FLinearColor(0.76f, 0.68f, 0.52f), 0.24f, 0.45f);

	TestNotNull(TEXT("Built M_FoolCardFace"), MatCardFace);
	TestNotNull(TEXT("Built M_TableVelvet"), MatTableVelvet);
	TestNotNull(TEXT("Built M_ArenaPlate"), MatArenaPlate);

	// =========================================================================
	// 5. Import 5 Blender 5.3 FBX Static Meshes -> /Game/Meshes/ & Verify Bounds/UV/Materials
	// =========================================================================
	struct FMeshSpec
	{
		const TCHAR* Name;
		int32 ExpectedMatSlots;
		FVector ExpectedDimsCm;
		TArray<UMaterial*> SlotMaterials;
	};

	const TArray<FMeshSpec> MeshSpecs = {
		{ TEXT("SM_FoolCard"),            3, FVector(14.6f, 10.0f, 0.28f),  { MatCardFace, MatCardFace, MatCardGoldRim } },
		{ TEXT("SM_FoolTabletop"),        4, FVector(141.2f, 241.2f, 16.85f), { MatTableWood, MatTableVelvet, MatTableBrass, MatArenaPlate } },
		{ TEXT("SM_FoolDeckShoe"),        3, FVector(17.5f, 12.6f, 5.975f), { MatTableWood, MatTableBrass, MatDeckStack } },
		{ TEXT("SM_FoolDiscardTray"),     2, FVector(18.0f, 13.0f, 2.4f),   { MatTableVelvet, MatTableBrass } },
		{ TEXT("SM_ArenaPedestalPlaque"), 3, FVector(36.0f, 58.0f, 1.375f), { MatTableWood, MatArenaPlate, MatTableBrass } },
	};

	const FString FbxSrcDir = FPaths::Combine(ProjectRoot, TEXT("Art/Blender/Exports"));
	for (const FMeshSpec& Spec : MeshSpecs)
	{
		const FString FbxPath = FPaths::Combine(FbxSrcDir, FString::Printf(TEXT("%s.fbx"), Spec.Name));
		TestTrue(FString::Printf(TEXT("FBX exists: %s"), Spec.Name), FPaths::FileExists(FbxPath));

		UFbxImportUI* FbxUI = NewObject<UFbxImportUI>();
		FbxUI->bImportMesh = true;
		FbxUI->bImportTextures = false;
		FbxUI->bImportMaterials = false; // We assign our deterministic PBR master materials cleanly below
		FbxUI->bImportAnimations = false;
		FbxUI->MeshTypeToImport = FBXIT_StaticMesh;
		FbxUI->StaticMeshImportData->bCombineMeshes = true;
		FbxUI->StaticMeshImportData->bAutoGenerateCollision = true;
		FbxUI->StaticMeshImportData->bGenerateLightmapUVs = false;

		UAssetImportTask* Task = MakeImportTask(FbxPath, TEXT("/Game/Meshes"), Spec.Name, FbxUI);
		AssetTools.ImportAssetTasks({ Task });

		UStaticMesh* Mesh = nullptr;
		for (UObject* Obj : Task->GetObjects())
		{
			if (UStaticMesh* SM = Cast<UStaticMesh>(Obj))
			{
				Mesh = SM;
				break;
			}
		}
		if (!Mesh)
		{
			const FString MeshAssetPath = FString::Printf(TEXT("/Game/Meshes/%s.%s"), Spec.Name, Spec.Name);
			Mesh = LoadObject<UStaticMesh>(nullptr, *MeshAssetPath);
		}

		TestNotNull(FString::Printf(TEXT("Imported UStaticMesh %s"), Spec.Name), Mesh);
		if (!Mesh) continue;

		// Assign clean UE PBR materials to every slot
		const int32 SlotCount = Mesh->GetStaticMaterials().Num();
		TestEqual(FString::Printf(TEXT("%s material slot count"), Spec.Name), SlotCount, Spec.ExpectedMatSlots);
		for (int32 s = 0; s < SlotCount && s < Spec.SlotMaterials.Num(); ++s)
		{
			Mesh->SetMaterial(s, Spec.SlotMaterials[s]);
		}
		Mesh->Build(false);
		Mesh->PostEditChange();
		TestTrue(FString::Printf(TEXT("Saved UStaticMesh %s"), Spec.Name), SaveAssetPackage(Mesh));

		// Verify geometry, UVs, and cm bounding box dimensions (G1/G4 traceability)
		const FStaticMeshRenderData* RD = Mesh->GetRenderData();
		TestNotNull(FString::Printf(TEXT("%s has RenderData"), Spec.Name), RD);
		if (RD && RD->LODResources.Num() > 0)
		{
			const FStaticMeshLODResources& LOD0 = RD->LODResources[0];
			TestTrue(FString::Printf(TEXT("%s triangles > 0"), Spec.Name), LOD0.GetNumTriangles() > 0);
			TestTrue(FString::Printf(TEXT("%s has UV channel"), Spec.Name), LOD0.GetNumTexCoords() >= 1);

			const FVector ActualSize = Mesh->GetBoundingBox().GetSize();
			UE_LOG(LogTemp, Display, TEXT("[FoolCards-M4-Import] %s: Tris=%d, UVs=%d, Mats=%d, BoundsCm=(%.2f, %.2f, %.2f)"),
				Spec.Name, LOD0.GetNumTriangles(), LOD0.GetNumTexCoords(), SlotCount,
				ActualSize.X, ActualSize.Y, ActualSize.Z);

			// Verify unit scale (no 100x mismatch!) by checking sorted or exact axis dimensions within 2.5 cm
			TestTrue(FString::Printf(TEXT("%s X-extent matches Blender cm (got %.2f, exp %.2f)"), Spec.Name, ActualSize.X, Spec.ExpectedDimsCm.X),
				FMath::Abs(ActualSize.X - Spec.ExpectedDimsCm.X) <= 2.5f);
			TestTrue(FString::Printf(TEXT("%s Y-extent matches Blender cm (got %.2f, exp %.2f)"), Spec.Name, ActualSize.Y, Spec.ExpectedDimsCm.Y),
				FMath::Abs(ActualSize.Y - Spec.ExpectedDimsCm.Y) <= 2.5f);
			TestTrue(FString::Printf(TEXT("%s Z-extent matches Blender cm (got %.2f, exp %.2f)"), Spec.Name, ActualSize.Z, Spec.ExpectedDimsCm.Z),
				FMath::Abs(ActualSize.Z - Spec.ExpectedDimsCm.Z) <= 2.5f);
		}
	}

	// =========================================================================
	// 6. Build & Save Dedicated Playable 2.5D Fate Theater Level /Game/Maps/L_FoolCardsTabletop
	//    (Idempotent: if already created & currently loaded as EditorStartupMap, verify package presence cleanly.)
	// =========================================================================
	{
		const FString MapPkgName = TEXT("/Game/Maps/L_FoolCardsTabletop");
		if (FPackageName::DoesPackageExist(MapPkgName))
		{
			TestTrue(TEXT("/Game/Maps/L_FoolCardsTabletop.umap already exists on disk"), true);
		}
		else
		{
			UPackage* MapPkg = CreatePackage(*MapPkgName);
			UWorld* NewWorld = UWorld::CreateWorld(EWorldType::Editor, false, TEXT("L_FoolCardsTabletop"), MapPkg, true);
			TestNotNull(TEXT("Created UWorld L_FoolCardsTabletop"), NewWorld);

			if (NewWorld)
			{
				NewWorld->SetFlags(RF_Public | RF_Standalone);

				if (AExponentialHeightFog* Fog = NewWorld->SpawnActor<AExponentialHeightFog>(FVector::ZeroVector, FRotator::ZeroRotator))
				{
					if (UExponentialHeightFogComponent* FogComp = Fog->GetComponent())
					{
						FogComp->SetFogInscatteringColor(FLinearColor(0.012f, 0.038f, 0.058f, 1.0f));
						FogComp->SetFogDensity(0.015f);
					}
				}

				if (ASkyLight* Sky = NewWorld->SpawnActor<ASkyLight>(FVector(0, 0, 300), FRotator::ZeroRotator))
				{
					if (USkyLightComponent* SkyComp = Sky->GetLightComponent())
					{
						SkyComp->SourceType = ESkyLightSourceType::SLS_SpecifiedCubemap;
						SkyComp->SetIntensity(0.45f);
						SkyComp->SetLightColor(FLinearColor(0.10f, 0.28f, 0.36f));
					}
				}

				AFoolCardsTabletopStage* Stage = NewWorld->SpawnActor<AFoolCardsTabletopStage>(FVector::ZeroVector, FRotator::ZeroRotator);
				TestNotNull(TEXT("Spawned AFoolCardsTabletopStage in L_FoolCardsTabletop"), Stage);

				FAssetRegistryModule::AssetCreated(NewWorld);
				const bool bSavedMap = SaveAssetPackage(NewWorld);
				TestTrue(TEXT("Saved /Game/Maps/L_FoolCardsTabletop.umap"), bSavedMap);

				NewWorld->DestroyWorld(false);
			}
		}
	}

	return true;
}

#endif // WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS
