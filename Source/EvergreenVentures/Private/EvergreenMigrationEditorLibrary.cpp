#include "EvergreenMigrationEditorLibrary.h"
#include "EvergreenRegionManager.h"
#include "EvergreenMotelGuest.h"
#include "Animation/BlendSpace1D.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"

#if WITH_EDITOR
#include "Editor.h"
#include "Engine/Blueprint.h"
#include "K2Node_CallFunction.h"
#include "EdGraphSchema_K2.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Builders/CubeBuilder.h"
#include "ActorFactories/ActorFactoryVolume.h"
#include "NavMesh/NavMeshBoundsVolume.h"
#include "NavMesh/RecastNavMesh.h"
#include "NavigationSystem.h"
#include "NavigationData.h"
#include "Components/BrushComponent.h"
#include "EngineUtils.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "Animation/AnimData/IAnimationDataModel.h"
#include "Engine/World.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Landscape.h"
#include "LandscapeInfo.h"
#include "LandscapeLayerInfoObject.h"
#include "LandscapeProxy.h"
#include "Misc/PackageName.h"
#include "Misc/FileHelper.h"
#include "UObject/Package.h"
#include "UObject/SavePackage.h"
#endif

UBlendSpace* UEvergreenMigrationEditorLibrary::CreateMotelLocomotionBlendSpace()
{
#if WITH_EDITOR
	const FString PackageName = TEXT("/Game/Evergreen/Characters/Animation/BS_MotelLocomotion");
	if (UBlendSpace* Existing = LoadObject<UBlendSpace>(nullptr, *(PackageName + TEXT(".BS_MotelLocomotion"))))
		return Existing;
	UAnimSequence* Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Relaxed_Stand_Idle_Loop.M_Relaxed_Stand_Idle_Loop"));
	UAnimSequence* Walk = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Walk/M_Relaxed_Walk_Loop_F.M_Relaxed_Walk_Loop_F"));
	UAnimSequence* Run = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Run/M_Relaxed_Run_Loop_F.M_Relaxed_Run_Loop_F"));
	if (!Idle || !Walk || !Run) return nullptr;
	UPackage* Package = CreatePackage(*PackageName);
	UBlendSpace1D* Blend = NewObject<UBlendSpace1D>(Package, TEXT("BS_MotelLocomotion"), RF_Public | RF_Standalone | RF_Transactional);
	Blend->SetSkeleton(Idle->GetSkeleton());
	Blend->TargetWeightInterpolationSpeedPerSec = 8.0f;
	// The default speed axis is 0..100; 100 represents the gameplay run speed.
	Blend->AddSample(Idle, FVector::ZeroVector);
	Blend->AddSample(Walk, FVector(100.0f * 160.0f / 430.0f, 0, 0));
	Blend->AddSample(Run, FVector(100, 0, 0));
	Blend->ValidateSampleData();
	Blend->ResampleData();
	Blend->PostEditChange();
	Package->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(Blend);
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	return UPackage::SavePackage(Package, Blend, *Filename, Args) ? Blend : nullptr;
#else
	return nullptr;
#endif
}

UAnimSequence* UEvergreenMigrationEditorLibrary::CreateSeatedDriverAnimation()
{
#if WITH_EDITOR
	const FString PackageName = TEXT("/Game/Evergreen/Characters/Animation/AN_EllieSeatedDriver");
	UAnimSequence* Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Relaxed_Stand_Idle_Loop.M_Relaxed_Stand_Idle_Loop"));
	if (!Idle || !Idle->GetSkeleton()) return nullptr;
	UPackage* Package = CreatePackage(*PackageName);
	UAnimSequence* Seated = DuplicateObject<UAnimSequence>(Idle, Package, TEXT("AN_EllieSeatedDriver"));
	const FReferenceSkeleton& Skeleton = Idle->GetSkeleton()->GetReferenceSkeleton();
	TArray<FTransform> Pose = Skeleton.GetRefBonePose();
	TArray<int32> Changed;
	const int32 Pelvis = Skeleton.FindBoneIndex(TEXT("pelvis"));
	if (Pelvis != INDEX_NONE)
	{
		FVector Position = Pose[Pelvis].GetTranslation();
		Position.Z = 58.0f;
		Pose[Pelvis].SetTranslation(Position);
		Changed.Add(Pelvis);
	}
	auto ComponentRotation = [&Skeleton, &Pose](int32 Bone)
	{
		FQuat Rotation = Pose[Bone].GetRotation();
		for (int32 Parent = Skeleton.GetParentIndex(Bone); Parent != INDEX_NONE; Parent = Skeleton.GetParentIndex(Parent))
			Rotation = Pose[Parent].GetRotation() * Rotation;
		return Rotation;
	};
	auto AimBone = [&Skeleton, &Pose, &Changed, &ComponentRotation](const TCHAR* Name, const TCHAR* ChildName, FVector Direction)
	{
		const int32 Bone = Skeleton.FindBoneIndex(Name), Child = Skeleton.FindBoneIndex(ChildName);
		if (Bone == INDEX_NONE || Child == INDEX_NONE) return;
		const FQuat Current = ComponentRotation(Bone);
		const FVector OriginalDirection = Current.RotateVector(Pose[Child].GetTranslation()).GetSafeNormal();
		const FQuat Desired = FQuat::FindBetweenNormals(OriginalDirection, Direction.GetSafeNormal()) * Current;
		const int32 Parent = Skeleton.GetParentIndex(Bone);
		Pose[Bone].SetRotation((Parent == INDEX_NONE ? Desired : ComponentRotation(Parent).Inverse() * Desired).GetNormalized());
		Changed.AddUnique(Bone);
	};
	// The imported UEFN/MetaHuman meshes face +Y in their own mesh space.
	AimBone(TEXT("thigh_l"), TEXT("calf_l"), FVector(-0.05, 1, -0.08));
	AimBone(TEXT("thigh_r"), TEXT("calf_r"), FVector(0.05, 1, -0.08));
	AimBone(TEXT("calf_l"), TEXT("foot_l"), FVector(0, 0.2, -1));
	AimBone(TEXT("calf_r"), TEXT("foot_r"), FVector(0, 0.3, -1));
	AimBone(TEXT("upperarm_l"), TEXT("lowerarm_l"), FVector(-0.12, 0.65, -0.75));
	AimBone(TEXT("upperarm_r"), TEXT("lowerarm_r"), FVector(0.12, 0.65, -0.75));
	AimBone(TEXT("lowerarm_l"), TEXT("hand_l"), FVector(0.12, 1, 0.1));
	AimBone(TEXT("lowerarm_r"), TEXT("hand_r"), FVector(-0.12, 1, 0.1));
	IAnimationDataController& Controller = Seated->GetController();
	Controller.OpenBracket(FText::FromString(TEXT("Seat the existing imported character rig")), false);
	const int32 Keys = Seated->GetDataModel()->GetNumberOfKeys();
	for (const int32 Bone : Changed)
	{
		const FName Name = Skeleton.GetBoneName(Bone);
		TArray<FVector3f> Positions, Scales;
		TArray<FQuat4f> Rotations;
		Positions.Init(FVector3f(Pose[Bone].GetTranslation()), Keys);
		Rotations.Init(FQuat4f(Pose[Bone].GetRotation()), Keys);
		Scales.Init(FVector3f(Pose[Bone].GetScale3D()), Keys);
		Controller.AddBoneCurve(Name, false);
		Controller.SetBoneTrackKeys(Name, Positions, Rotations, Scales, false);
	}
	Controller.CloseBracket(false);
	Seated->bForceRootLock = true;
	Seated->bEnableRootMotion = false;
	Seated->PostEditChange();
	Package->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(Seated);
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	return UPackage::SavePackage(Package, Seated, *Filename, Args) ? Seated : nullptr;
#else
	return nullptr;
#endif
}

UAnimSequence* UEvergreenMigrationEditorLibrary::CreateDinerSeatedAnimation()
{
#if WITH_EDITOR
	const FString PackageName = TEXT("/Game/Evergreen/Characters/Animation/AN_DinerSeated");
	UAnimSequence* Idle = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Characters/UEFN_Mannequin/Animations/Idle/M_Relaxed_Stand_Idle_Loop.M_Relaxed_Stand_Idle_Loop"));
	if (!Idle || !Idle->GetSkeleton()) return nullptr;
	UPackage* Package = CreatePackage(*PackageName);
	UAnimSequence* Seated = DuplicateObject<UAnimSequence>(Idle, Package, TEXT("AN_DinerSeated"));
	const FReferenceSkeleton& Skeleton = Idle->GetSkeleton()->GetReferenceSkeleton();
	TArray<FTransform> Pose = Skeleton.GetRefBonePose();
	TArray<int32> Changed;
	const int32 Pelvis = Skeleton.FindBoneIndex(TEXT("pelvis"));
	if (Pelvis != INDEX_NONE)
	{
		FVector Position = Pose[Pelvis].GetTranslation();
		Position.Z = 50.0f;
		Pose[Pelvis].SetTranslation(Position);
		Changed.Add(Pelvis);
	}
	auto ComponentRotation = [&Skeleton, &Pose](int32 Bone)
	{
		FQuat Rotation = Pose[Bone].GetRotation();
		for (int32 Parent = Skeleton.GetParentIndex(Bone); Parent != INDEX_NONE; Parent = Skeleton.GetParentIndex(Parent))
			Rotation = Pose[Parent].GetRotation() * Rotation;
		return Rotation;
	};
	auto AimBone = [&Skeleton, &Pose, &Changed, &ComponentRotation](const TCHAR* Name, const TCHAR* ChildName, FVector Direction)
	{
		const int32 Bone = Skeleton.FindBoneIndex(Name), Child = Skeleton.FindBoneIndex(ChildName);
		if (Bone == INDEX_NONE || Child == INDEX_NONE) return;
		const FQuat Current = ComponentRotation(Bone);
		const FVector OriginalDirection = Current.RotateVector(Pose[Child].GetTranslation()).GetSafeNormal();
		const FQuat Desired = FQuat::FindBetweenNormals(OriginalDirection, Direction.GetSafeNormal()) * Current;
		const int32 Parent = Skeleton.GetParentIndex(Bone);
		Pose[Bone].SetRotation((Parent == INDEX_NONE ? Desired : ComponentRotation(Parent).Inverse() * Desired).GetNormalized());
		Changed.AddUnique(Bone);
	};
	// The imported UEFN/MetaHuman meshes face +Y in their own mesh space.
	AimBone(TEXT("thigh_l"), TEXT("calf_l"), FVector(-0.05, 1, -0.08));
	AimBone(TEXT("thigh_r"), TEXT("calf_r"), FVector(0.05, 1, -0.08));
	AimBone(TEXT("calf_l"), TEXT("foot_l"), FVector(0, 0.2, -1));
	AimBone(TEXT("calf_r"), TEXT("foot_r"), FVector(0, 0.3, -1));
	AimBone(TEXT("upperarm_l"), TEXT("lowerarm_l"), FVector(-0.12, 0.65, -0.75));
	AimBone(TEXT("upperarm_r"), TEXT("lowerarm_r"), FVector(0.12, 0.65, -0.75));
	AimBone(TEXT("lowerarm_l"), TEXT("hand_l"), FVector(0.12, 0.7, -0.7));
	AimBone(TEXT("lowerarm_r"), TEXT("hand_r"), FVector(-0.12, 0.7, -0.7));
	IAnimationDataController& Controller = Seated->GetController();
	Controller.OpenBracket(FText::FromString(TEXT("Seat the existing imported character rig")), false);
	const int32 Keys = Seated->GetDataModel()->GetNumberOfKeys();
	for (const int32 Bone : Changed)
	{
		const FName Name = Skeleton.GetBoneName(Bone);
		TArray<FVector3f> Positions, Scales;
		TArray<FQuat4f> Rotations;
		Positions.Init(FVector3f(Pose[Bone].GetTranslation()), Keys);
		Rotations.Init(FQuat4f(Pose[Bone].GetRotation()), Keys);
		Scales.Init(FVector3f(Pose[Bone].GetScale3D()), Keys);
		Controller.AddBoneCurve(Name, false);
		Controller.SetBoneTrackKeys(Name, Positions, Rotations, Scales, false);
	}
	Controller.CloseBracket(false);
	Seated->bForceRootLock = true;
	Seated->bEnableRootMotion = false;
	Seated->PostEditChange();
	Package->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(Seated);
	FSavePackageArgs Args;
	Args.TopLevelFlags = RF_Public | RF_Standalone;
	const FString Filename = FPackageName::LongPackageNameToFilename(PackageName, FPackageName::GetAssetPackageExtension());
	return UPackage::SavePackage(Package, Seated, *Filename, Args) ? Seated : nullptr;
#else
	return nullptr;
#endif
}

#if WITH_EDITOR
namespace
{
	FString MakeLayerAssetName(const FName LayerName)
	{
		FString Safe = LayerName.ToString();
		for (TCHAR& Character : Safe)
			if (!FChar::IsAlnum(Character) && Character != TEXT('_'))
				Character = TEXT('_');
		return TEXT("LI_") + Safe;
	}

	ULandscapeLayerInfoObject* LoadOrCreateLayerInfo(const FName LayerName)
	{
		const FString AssetName = MakeLayerAssetName(LayerName);
		const FString PackageName = TEXT("/Game/Migration/Landscape/Layers/") + AssetName;
		const FString ObjectPath = PackageName + TEXT(".") + AssetName;
		if (ULandscapeLayerInfoObject* Existing = LoadObject<ULandscapeLayerInfoObject>(nullptr, *ObjectPath))
			return Existing;

		UPackage* Package = CreatePackage(*PackageName);
		if (!Package)
			return nullptr;
		ULandscapeLayerInfoObject* LayerInfo = NewObject<ULandscapeLayerInfoObject>(
			Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
		if (!LayerInfo)
			return nullptr;
		LayerInfo->SetLayerName(LayerName, false);
		Package->MarkPackageDirty();
		FAssetRegistryModule::AssetCreated(LayerInfo);

		const FString Filename = FPackageName::LongPackageNameToFilename(
			PackageName, FPackageName::GetAssetPackageExtension());
		FSavePackageArgs SaveArgs;
		SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
		SaveArgs.SaveFlags = SAVE_NoError;
		if (!UPackage::SavePackage(Package, LayerInfo, *Filename, SaveArgs))
		{
			UE_LOG(LogTemp, Error, TEXT("Failed to save Landscape LayerInfo asset %s."), *ObjectPath);
			return nullptr;
		}
		return LayerInfo;
	}
}
#endif

bool UEvergreenMigrationEditorLibrary::ImportUnityLandscapeTiles(
	const TArray<FString>& HeightmapPaths,
	const TArray<int32>& TileX,
	const TArray<int32>& TileY,
	const TArray<FString>& WeightmapPaths,
	const TArray<FName>& LayerNames,
	const int32 TileResolution,
	const FVector LandscapeOriginCm,
	const FVector LandscapeScaleCm,
	FString ActorLabel)
{
#if WITH_EDITOR
	if (!GEditor || HeightmapPaths.IsEmpty() || HeightmapPaths.Num() != TileX.Num() ||
		HeightmapPaths.Num() != TileY.Num() || TileResolution < 2 ||
		WeightmapPaths.Num() != HeightmapPaths.Num() * LayerNames.Num())
	{
		UE_LOG(LogTemp, Error, TEXT("Unity Landscape import rejected: inconsistent tile or layer arrays."));
		return false;
	}

	UWorld* World = GEditor->GetEditorWorldContext().World();
	if (!World)
	{
		UE_LOG(LogTemp, Error, TEXT("Unity Landscape import rejected: no active editor world."));
		return false;
	}

	int32 MinTileX = TileX[0], MaxTileX = TileX[0];
	int32 MinTileY = TileY[0], MaxTileY = TileY[0];
	TSet<FIntPoint> OccupiedTiles;
	for (int32 Index = 0; Index < HeightmapPaths.Num(); ++Index)
	{
		const FIntPoint Coord(TileX[Index], TileY[Index]);
		if (OccupiedTiles.Contains(Coord))
		{
			UE_LOG(LogTemp, Error, TEXT("Unity Landscape import rejected: duplicate tile coordinate (%d,%d)."), Coord.X, Coord.Y);
			return false;
		}
		OccupiedTiles.Add(Coord);
		MinTileX = FMath::Min(MinTileX, Coord.X);
		MaxTileX = FMath::Max(MaxTileX, Coord.X);
		MinTileY = FMath::Min(MinTileY, Coord.Y);
		MaxTileY = FMath::Max(MaxTileY, Coord.Y);
	}

	for (int32 X = MinTileX; X <= MaxTileX; ++X)
		for (int32 Y = MinTileY; Y <= MaxTileY; ++Y)
			if (!OccupiedTiles.Contains(FIntPoint(X, Y)))
			{
				UE_LOG(LogTemp, Error, TEXT("Unity Landscape import rejected: tile grid contains a gap at (%d,%d)."), X, Y);
				return false;
			}

	const int32 QuadsPerTile = TileResolution - 1;
	const int32 SizeX = (MaxTileX - MinTileX) * QuadsPerTile + TileResolution;
	const int32 SizeY = (MaxTileY - MinTileY) * QuadsPerTile + TileResolution;
	const int32 LandscapeVertexCount = SizeX * SizeY;
	TArray<uint16> HeightData;
	HeightData.SetNumZeroed(LandscapeVertexCount);
	TBitArray<> HeightWritten(false, LandscapeVertexCount);

	for (int32 TileIndex = 0; TileIndex < HeightmapPaths.Num(); ++TileIndex)
	{
		TArray<uint8> Bytes;
		if (!FFileHelper::LoadFileToArray(Bytes, *HeightmapPaths[TileIndex]) || Bytes.Num() != TileResolution * TileResolution * 2)
		{
			UE_LOG(LogTemp, Error, TEXT("Unity Landscape import rejected: invalid uint16 heightmap %s."), *HeightmapPaths[TileIndex]);
			return false;
		}
		const int32 BaseX = (TileX[TileIndex] - MinTileX) * QuadsPerTile;
		const int32 BaseY = (TileY[TileIndex] - MinTileY) * QuadsPerTile;
		for (int32 SourceZ = 0; SourceZ < TileResolution; ++SourceZ)
			for (int32 SourceX = 0; SourceX < TileResolution; ++SourceX)
			{
				// Unity height samples are [world-Z row, world-X column]. UE landscape X is
				// Unity +Z and UE landscape Y is Unity +X, so preserve that basis explicitly.
				const int32 LandscapeX = BaseX + SourceZ;
				const int32 LandscapeY = BaseY + SourceX;
				const int32 OutputIndex = LandscapeX + LandscapeY * SizeX;
				const int32 SourceIndex = SourceZ * TileResolution + SourceX;
				const uint16 Value = static_cast<uint16>(Bytes[SourceIndex * 2]) |
					(static_cast<uint16>(Bytes[SourceIndex * 2 + 1]) << 8);
				if (HeightWritten[OutputIndex] && HeightData[OutputIndex] != Value)
				{
					UE_LOG(LogTemp, Error, TEXT("Unity Landscape tile edges disagree at Landscape vertex (%d,%d)."), LandscapeX, LandscapeY);
					return false;
				}
				HeightData[OutputIndex] = Value;
				HeightWritten[OutputIndex] = true;
			}
	}

	for (int32 Index = 0; Index < HeightWritten.Num(); ++Index)
		if (!HeightWritten[Index])
		{
			UE_LOG(LogTemp, Error, TEXT("Unity Landscape import rejected: output heightmap has an unpopulated vertex."));
			return false;
		}

	TArray<FLandscapeImportLayerInfo> ImportLayers;
	TArray<ULandscapeLayerInfoObject*> LayerInfoObjects;
	ImportLayers.Reserve(LayerNames.Num());
	LayerInfoObjects.Reserve(LayerNames.Num());
	for (int32 LayerIndex = 0; LayerIndex < LayerNames.Num(); ++LayerIndex)
	{
		ULandscapeLayerInfoObject* LayerInfo = LoadOrCreateLayerInfo(LayerNames[LayerIndex]);
		if (!LayerInfo)
		{
			UE_LOG(LogTemp, Error, TEXT("Unity Landscape import rejected: failed to create LayerInfo for %s."), *LayerNames[LayerIndex].ToString());
			return false;
		}
		LayerInfoObjects.Add(LayerInfo);
		FLandscapeImportLayerInfo Layer(LayerNames[LayerIndex]);
		Layer.LayerInfo = LayerInfo;
		Layer.LayerData.SetNumZeroed(LandscapeVertexCount);
		Layer.SourceFilePath = TEXT("Unity TerrainData weightmap import");
		ImportLayers.Add(MoveTemp(Layer));
	}

	if (!LayerNames.IsEmpty())
	{
		TArray<uint32> WeightAccum;
		WeightAccum.SetNumZeroed(LandscapeVertexCount * LayerNames.Num());
		TArray<uint8> WeightSamples;
		WeightSamples.SetNumZeroed(LandscapeVertexCount);
		for (int32 TileIndex = 0; TileIndex < HeightmapPaths.Num(); ++TileIndex)
		{
			const int32 BaseX = (TileX[TileIndex] - MinTileX) * QuadsPerTile;
			const int32 BaseY = (TileY[TileIndex] - MinTileY) * QuadsPerTile;
			for (int32 LayerIndex = 0; LayerIndex < LayerNames.Num(); ++LayerIndex)
			{
				TArray<uint8> Bytes;
				const FString& Path = WeightmapPaths[TileIndex * LayerNames.Num() + LayerIndex];
				if (!FFileHelper::LoadFileToArray(Bytes, *Path) || Bytes.Num() != TileResolution * TileResolution)
				{
					UE_LOG(LogTemp, Error, TEXT("Unity Landscape import rejected: invalid uint8 weightmap %s."), *Path);
					return false;
				}
				for (int32 SourceZ = 0; SourceZ < TileResolution; ++SourceZ)
					for (int32 SourceX = 0; SourceX < TileResolution; ++SourceX)
					{
						const int32 LandscapeX = BaseX + SourceZ;
						const int32 LandscapeY = BaseY + SourceX;
						const int32 OutputIndex = LandscapeX + LandscapeY * SizeX;
						const int32 SourceIndex = SourceZ * TileResolution + SourceX;
						WeightAccum[LayerIndex * LandscapeVertexCount + OutputIndex] += Bytes[SourceIndex];
						if (LayerIndex == 0)
							++WeightSamples[OutputIndex];
					}
			}
		}

		for (int32 Index = 0; Index < LandscapeVertexCount; ++Index)
		{
			uint32 Total = 0;
			for (int32 LayerIndex = 0; LayerIndex < LayerNames.Num(); ++LayerIndex)
				Total += WeightAccum[LayerIndex * LandscapeVertexCount + Index] / FMath::Max<uint32>(WeightSamples[Index], 1);
			if (Total == 0 || WeightSamples[Index] == 0)
				continue;

			uint32 QuantizedTotal = 0;
			int32 LargestLayer = 0;
			uint32 LargestValue = 0;
			for (int32 LayerIndex = 0; LayerIndex < LayerNames.Num(); ++LayerIndex)
			{
				const uint32 AverageWeight = WeightAccum[LayerIndex * LandscapeVertexCount + Index] / WeightSamples[Index];
				const uint8 Quantized = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt(255.0 * AverageWeight / Total), 0, 255));
				ImportLayers[LayerIndex].LayerData[Index] = Quantized;
				QuantizedTotal += Quantized;
				if (AverageWeight > LargestValue)
				{
					LargestValue = AverageWeight;
					LargestLayer = LayerIndex;
				}
			}
			const int32 Corrected = FMath::Clamp(static_cast<int32>(ImportLayers[LargestLayer].LayerData[Index]) + 255 - static_cast<int32>(QuantizedTotal), 0, 255);
			ImportLayers[LargestLayer].LayerData[Index] = static_cast<uint8>(Corrected);
		}
	}

	FActorSpawnParameters SpawnParameters;
	// A previous import can have destroyed a Landscape actor without its UObject
	// being garbage-collected yet. MakeUniqueObjectName can then return the same
	// pending-kill name and UE 5.8 fatally rejects the spawn. A fresh GUID keeps
	// the actor name unique across repeated imports; the human-facing label stays
	// stable and is cleaned up by the importer before the next pass.
	SpawnParameters.Name = FName(*FString::Printf(TEXT("UnityTerrainLandscape_%s"), *FGuid::NewGuid().ToString(EGuidFormats::Digits)));
	ALandscape* Landscape = World->SpawnActor<ALandscape>(LandscapeOriginCm, FRotator::ZeroRotator, SpawnParameters);
	if (!Landscape)
		return false;

	Landscape->SetActorScale3D(LandscapeScaleCm);
	Landscape->Modify();
	const FGuid LandscapeGuid = FGuid::NewGuid();
	const FGuid FinalLayerGuid;
	TMap<FGuid, TArray<uint16>> HeightByLayer;
	HeightByLayer.Add(FinalLayerGuid, MoveTemp(HeightData));
	TMap<FGuid, TArray<FLandscapeImportLayerInfo>> WeightsByLayer;
	WeightsByLayer.Add(FinalLayerGuid, MoveTemp(ImportLayers));
	// Landscape::Import looks up final (non-edit-layer) payloads using the zero FGuid.
	// Keep that key separate from the Landscape actor's persistent identity GUID.
	Landscape->Import(LandscapeGuid, 0, 0, SizeX - 1, SizeY - 1, 1, TileResolution - 1, HeightByLayer, nullptr,
		WeightsByLayer, ELandscapeImportAlphamapType::Additive, TArrayView<const FLandscapeLayer>());

	if (ULandscapeInfo* LandscapeInfo = Landscape->GetLandscapeInfo())
	{
		LandscapeInfo->UpdateLayerInfoMap(Landscape);
		for (int32 LayerIndex = 0; LayerIndex < LayerNames.Num(); ++LayerIndex)
			if (!Landscape->HasTargetLayer(LayerNames[LayerIndex]))
				Landscape->AddTargetLayer(LayerNames[LayerIndex], FLandscapeTargetLayerSettings(LayerInfoObjects[LayerIndex]));
	}

	Landscape->SetActorLabel(ActorLabel.IsEmpty() ? TEXT("UnityImportedLandscape") : ActorLabel, true);
	Landscape->MarkPackageDirty();
	GEditor->RedrawAllViewports();
	UE_LOG(LogTemp, Display, TEXT("Imported Unity Landscape %dx%d from %d height tiles with %d layers."), SizeX, SizeY, HeightmapPaths.Num(), LayerNames.Num());
	return true;
#else
	return false;
#endif
}


bool UEvergreenMigrationEditorLibrary::BuildMotelNavigation()
{
#if WITH_EDITOR
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World) return false;
	ANavMeshBoundsVolume* Bounds = nullptr;
	for (TActorIterator<ANavMeshBoundsVolume> It(World); It; ++It)
		if (It->ActorHasTag(TEXT("EvergreenPedestrianNavigation"))) Bounds = *It;
	if (!Bounds)
	{
		Bounds = World->SpawnActor<ANavMeshBoundsVolume>(FVector(1400, -1400, 350), FRotator::ZeroRotator);
		UCubeBuilder* Builder = NewObject<UCubeBuilder>();
		Builder->X = 4400; Builder->Y = 5000; Builder->Z = 1100;
		if (!Bounds) return false;
		UActorFactory::CreateBrushForVolumeActor(Bounds, Builder);
		Bounds->Tags.Add(TEXT("EvergreenPedestrianNavigation"));
		Bounds->SetActorLabel(TEXT("Motel pedestrian navigation - reception and both floors"));
	}
	if (UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(World))
	{
		FlushAsyncLoading();
		Navigation->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock | ENavigationBuildLock::NoUpdateInEditor);
		UCubeBuilder* Builder = NewObject<UCubeBuilder>();
		Builder->X = 4400; Builder->Y = 5000; Builder->Z = 1100;
		UActorFactory::CreateBrushForVolumeActor(Bounds, Builder);
		Bounds->GetBrushComponent()->ReregisterComponent();
		Navigation->OnNavigationBoundsUpdated(Bounds);
		Navigation->GetDefaultNavDataInstance(FNavigationSystem::Create);
		if (ARecastNavMesh* Mesh = Cast<ARecastNavMesh>(Navigation->GetDefaultNavDataInstance()))
		{
			for (int32 Index = 0; Index < static_cast<int32>(ENavigationDataResolution::MAX); ++Index)
			{
				const auto Resolution = static_cast<ENavigationDataResolution>(Index);
				Mesh->SetCellSize(Resolution, 5.f);
				Mesh->SetCellHeight(Resolution, 3.f);
				Mesh->SetAgentMaxStepHeight(Resolution, 25.f);
			}
			Mesh->AgentHeight = 176.f;
			Mesh->AgentMaxSlope = 46.f;
		}
		Navigation->Build();
		if (ANavigationData* Data = Navigation->GetDefaultNavDataInstance()) Data->EnsureBuildCompletion();
		World->MarkPackageDirty();
		return true;
	}
#endif
	return false;
}


bool UEvergreenMigrationEditorLibrary::CreateServiceAnimations()
{
#if WITH_EDITOR
	UAnimSequence* Idle = EvergreenMotelSample::LoadMotion(TEXT("Idle"));
	UAnimSequence* Walk = EvergreenMotelSample::LoadMotion(TEXT("Walk"));
	UAnimSequence* Seated = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Evergreen/Characters/Animation/AN_EllieSeatedDriver.AN_EllieSeatedDriver"));
	if (!Idle || !Walk || !Seated) return false;
	for (int32 Kind = 0; Kind < 5; ++Kind)
	{
		const FString Name = Kind == 0 ? TEXT("AN_BellhopCarryIdle") : Kind == 1 ? TEXT("AN_BellhopCarryWalk") : Kind==2?TEXT("AN_MotelCleaning"):Kind==3?TEXT("AN_MotelPushCartIdle"):TEXT("AN_MotelPushCartWalk");
		const FString Path = TEXT("/Game/Evergreen/Characters/Animation/") + Name;
		if (LoadObject<UAnimSequence>(nullptr, *(Path + TEXT(".") + Name))) continue;
		UPackage* Package = CreatePackage(*Path);
		UAnimSequence* Asset = DuplicateObject<UAnimSequence>(Kind == 1 || Kind==4 ? Walk : Idle, Package, *Name);
		UAnimSequence* ArmPose = Kind >= 2 ? Seated : Idle;
		IAnimationDataController& Controller = Asset->GetController();
		Controller.OpenBracket(FText::FromString(TEXT("Adapt imported motion for the physical service task")), false);
		const int32 Keys = Asset->GetDataModel()->GetNumberOfKeys();
		TArray<FName> Bones={TEXT("upperarm_r"),TEXT("lowerarm_r"),TEXT("hand_r")};if(Kind>=3)Bones.Append({TEXT("upperarm_l"),TEXT("lowerarm_l"),TEXT("hand_l")});
 for (const FName Bone : Bones)
		{
			const auto* Track = ArmPose->GetDataModel()->GetBoneAnimationTracks().FindByPredicate([Bone](const FBoneAnimationTrack& T){ return T.Name == Bone; });
			if (!Track) continue;
			const FTransform Pose = ArmPose->GetDataModel()->GetBoneTrackTransform(Bone, FFrameNumber(0));
			TArray<FVector3f> Positions, Scales;
			TArray<FQuat4f> Rotations;
			Positions.Init(FVector3f(Pose.GetTranslation()), Keys);
			Scales.Init(FVector3f(Pose.GetScale3D()), Keys);
			for (int32 Key = 0; Key < Keys; ++Key)
			{
				const float Angle = Kind == 2 ? FMath::Sin(2.f * PI * Key / FMath::Max(1, Keys-1)) * .16f : 0.f;
				Rotations.Add(FQuat4f((Pose.GetRotation() * FQuat(FVector::UpVector, Angle)).GetNormalized()));
			}
			Controller.AddBoneCurve(Bone, false);
			Controller.SetBoneTrackKeys(Bone, Positions, Rotations, Scales, false);
		}
		Controller.CloseBracket(false);
		Asset->bForceRootLock = true;
		Asset->bEnableRootMotion = false;
		Asset->PostEditChange();
		FAssetRegistryModule::AssetCreated(Asset);
		FSavePackageArgs Args; Args.TopLevelFlags = RF_Public | RF_Standalone;
		const FString Filename = FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension());
		if (!UPackage::SavePackage(Package, Asset, *Filename, Args)) return false;
	}
	return true;
#else
	return false;
#endif
}

bool UEvergreenMigrationEditorLibrary::RepairKellanAnimationPrerequisites()
{
#if WITH_EDITOR
 auto* Blueprint=LoadObject<UBlueprint>(nullptr,TEXT("/Game/MetaHumans/Kellan/BP_Kellan.BP_Kellan"));if(!Blueprint)return false;
 TArray<UEdGraph*> Graphs;Blueprint->GetAllGraphs(Graphs);bool Changed=false;
 for(auto* Graph:Graphs)
 {
  auto Nodes=Graph->Nodes;
  for(UEdGraphNode* Node:Nodes)if(auto* Call=Cast<UK2Node_CallFunction>(Node))
   if(Call->FunctionReference.GetMemberName()==TEXT("AddTickPrerequisiteComponent"))
   {
    auto* Exec=Call->FindPin(UEdGraphSchema_K2::PN_Execute);auto* Then=Call->FindPin(UEdGraphSchema_K2::PN_Then);
    TArray<UEdGraphPin*> Inputs=Exec?Exec->LinkedTo:TArray<UEdGraphPin*>(),Outputs=Then?Then->LinkedTo:TArray<UEdGraphPin*>();
    if(Exec)Exec->BreakAllPinLinks();if(Then)Then->BreakAllPinLinks();
    for(auto* From:Inputs)for(auto* To:Outputs)Graph->GetSchema()->TryCreateConnection(From,To);
    FBlueprintEditorUtils::RemoveNode(Blueprint,Call,true);Changed=true;
   }
 }
 // The motel runtime supplies Body -> locomotion source and Face/outfit ->
 // Body prerequisites explicitly, without assumptions about sample BP parents.
 if(Changed){FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);Blueprint->MarkPackageDirty();}
 return true;
#else
 return false;
#endif
}

bool UEvergreenMigrationEditorLibrary::BuildRegionalNavigation()
{
#if WITH_EDITOR
 UWorld* World=GEditor?GEditor->GetEditorWorldContext().World():nullptr;auto* Region=AEvergreenRegionManager::Find(World);if(!Region)return false;
 auto* Nav=FNavigationSystem::GetCurrent<UNavigationSystemV1>(World);if(!Nav)return false;
 for(const auto& D:Region->Destinations)
 {
  if(D.Id!=TEXT("diner") && D.Id!=TEXT("supply"))continue;
  const FName Tag(*FString::Printf(TEXT("EvergreenTownNavigation=%s"),*D.Id.ToString()));ANavMeshBoundsVolume* Volume=nullptr;
  for(TActorIterator<ANavMeshBoundsVolume> It(World);It;++It)if(It->ActorHasTag(Tag))Volume=*It;
  if(!Volume){Volume=World->SpawnActor<ANavMeshBoundsVolume>(D.Location+FVector(0,-500,300),FRotator::ZeroRotator);if(!Volume)return false;Volume->Tags.Add(Tag);}
  UCubeBuilder* Builder=NewObject<UCubeBuilder>();Builder->X=5000;Builder->Y=5500;Builder->Z=1000;
  UActorFactory::CreateBrushForVolumeActor(Volume,Builder);Volume->GetBrushComponent()->ReregisterComponent();Nav->OnNavigationBoundsUpdated(Volume);
 }
 Nav->RemoveNavigationBuildLock(ENavigationBuildLock::AsyncLoadLock|ENavigationBuildLock::NoUpdateInEditor);Nav->Build();if(auto* Data=Nav->GetDefaultNavDataInstance())Data->EnsureBuildCompletion();World->MarkPackageDirty();return true;
#else
 return false;
#endif
}
