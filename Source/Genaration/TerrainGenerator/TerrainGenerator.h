// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"

#include "GameFramework/Actor.h"
#include "MarchingCubes/MarchingCubesTables.h"

class UProceduralMeshComponent;
UENUM(BlueprintType)
enum class ETerrainType : uint8
{
	PerlinNoise UMETA(DisplayName = "Perlin Noise"),
	VoronoiNoise UMETA(DisplayName = "Voronoi Noise"),
	HybridNoise UMETA(DisplayName = "Hybrid (Voronoi + Perlin)"),
};





UENUM(BlueprintType)
enum  class ECaveType : uint8
{
	None UMETA(DisplayName = "None"),
	Worms UMETA(DisplayName = "Perlin Worms (Dune/Glacier)"),
	StrataLayers UMETA (DisplayName = "Strata Layers (Astroneer)")
};
#include "TerrainGenerator.generated.h"
struct FVoxelGenData 
{
	FORCEINLINE float GetGroundZ() const { return BaseGroundZ + (VoxelGridSizeZ * VoxelSize * 0.5f); }
	void WormCaves ( float GlobalX,float GlobalY,float GlobalZ,float BaseDensity,float& Density , float EntranceFactor ) const;
	float GetGroundHeight(float GlobalX, float GlobalY) const;
	float CalculatePerlinHeight(float GlobalX, float GlobalY) const;
	float GetDensity(float GlobalX, float GlobalY, float GlobalZ) const;
	FVector CalculateNormal(const FVector& WorldPos) const;
	FColor CalculateVertexColor(const FVector& WorldPos) const;
	FVector InterpolateVertex(const FVector& P1,const FVector& P2,float Val1, float Val2 ) const;
	FVector ShiftCave;
	FVector ShiftCavern;
	float TDKoef;
	float TunnelRadius;
	float CavesStrength;
	float HeightScale;
	int Octaves;
	int32 WorldSeed;
	float NoiseScale;
	float Lacunarity;
	float Persistence;
	float BaseGroundZ;
	int VoxelGridSizeZ;
	float VoxelSize;
	ECaveType CaveType;
	float MinHeight;
	float MaxHeight;
	float CaveDivider;
	TArray<float> LayerDepthAlpha;
	float WorldBottomZ;
	float StrateCaveThreshold;
	float WaterLevel;
	float BiomeNoiseScale;
	float MaxCaveDepth;
	float ShoreBlendHeight;
	FVector2D TempOffset;
	FVector2D HumidityOffset;
	
};

UCLASS()
class GENARATION_API ATerrainGenerator : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ATerrainGenerator();
	

protected:
	// Called when the game starts or when spawned
	

public:	
	
	// void WormCaves ( float GlobalX,float GlobalY,float GlobalZ,float BaseDensity,float& Density , float EntranceFactor ) const;
	// float CalculatePerlinHeight(float GlobalX, float GlobalY) const;
	
	
	
	FVoxelGenData BuildGenData() const;
	float CalculateVoronoiHeight(float WorldX, float WorldY,  TArray<FVector2D>& VoronoySeeds);
	
	virtual void OnConstruction(const FTransform& Transform) override;
	
	//------------------------TerrainType
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain")
	ETerrainType TerrainType = ETerrainType::PerlinNoise;
	UPROPERTY(EditAnywhere, Category = "Terrain")
	float DetailStrength = 0.25f;
	//------------------------TerrainType
	
	//------------------------Grid
	UPROPERTY(EditAnywhere, Category = "Terrain")
	float CellSize = 10;
	UPROPERTY(EditAnywhere, Category = "Terrain")
	int32  GridSizeX = 11;
	UPROPERTY(EditAnywhere, Category = "Terrain")
	int32  GridSizeY = 11;
	UPROPERTY(EditAnywhere, Category = "Terrain")
	float UVScale = 0.002f;
	//------------------------Grid
	
	//------------------------Water
	UPROPERTY(EditAnywhere, Category = "Terrain|Water")
	bool bEnableWater = true;
	UPROPERTY(EditAnywhere, Category = "Terrain|Water")
	float WaterLevel = 250.0f;
	UPROPERTY(EditAnywhere, Category = "Terrain|Water")
	float WaterUVScale = 0.002f;
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Water")
	float WaterCellSize = 10;
	UPROPERTY(EditAnywhere, Category = "Terrain|Water")
	int32  WaterGridSizeX = 11;
	UPROPERTY(EditAnywhere, Category = "Terrain|Water")
	int32  WaterGridSizeY = 11;
	
	void GenerateWater();
	//------------------------Water
	
	UPROPERTY(EditAnywhere)
	float HeightScale = 500.0f;
	
	UPROPERTY(EditAnywhere)
	float NoiseScale = 2000.0f;
	
	UPROPERTY(EditAnywhere)
	int32 Octaves = 4;
	//------------------------Fractal
	UPROPERTY(EditAnywhere)
	float Persistence = 0.5f;

	UPROPERTY(EditAnywhere)
	float Lacunarity = 2.0f;
	//------------------------Fractal
	
	
	UPROPERTY(EditAnywhere, Category = "Terrain")
	int32 NumberOfVoronoiSeeds = 10;
	
	UPROPERTY(VisibleAnywhere)
	UProceduralMeshComponent*  ProceduralMeshComponent;
	
	UFUNCTION(CallInEditor, Category = "Terrain")
	void GenerateGrid();
	float  GetGlobalHeight(float GlobalX, float GlobalY,TArray<FVector2D>& VoronoySeeds);
	
	//------------------------Materials
	UPROPERTY(EditAnywhere, Category = "Terrain|Material")
	UMaterialInterface* WaterMaterial;
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Material")
	UMaterialInterface* TerrainMaterial;
	//------------------------Materials
	
	//------------------------Voxel
	
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	bool bEnableVoxel = true;
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	int32 VoxelGridSizeX = 32	;
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	int32 VoxelGridSizeY = 32;
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	int32 VoxelGridSizeZ = 32;
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	float VoxelSize = 100.0f;
	
	
	
	
	
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	FVector ShiftCave = FVector(123.4f, 567.8f, 910.1f);
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	FVector ShiftCavern =FVector(423.4f, 867.8f, 1210.1f) ;
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	float TunnelRadius = 0.04f;
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	float CavernThreshold = 0.5f;
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	float CavernDip = 2500.0f;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite, Category = "Terrain|Voxel")
	float MinHeight = 600.0f;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite, Category = "Terrain|Voxel")
	float CaveDivider = 2000.0f;
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	float MaxHeight = 1200.0f;
	
	UPROPERTY(EditAnywhere,BlueprintReadWrite, Category = "Terrain|Voxel")
	TArray<float> LayerDepthAlpha = { 0.1f, 0.5f,0.8f } ;
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	float StrateCaveThreshold = 0.70f;
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	float TDKoef = 1.5f;
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	float CavesStrength = 2500.0f;
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	float EnthranceThreshold = 0.4f;
	
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Voxel")
	ECaveType  CaveType = ECaveType::Worms;
	// float GetDensity(float GlobalX, float GlobalY, float GlobalZ) const;
	// FVector InterpolateVertex(const FVector& P1,const FVector& P2,float Val1, float Val2 ) const;
	void GenerateVoxelMesh();
	
	
	
	// FVector CalculateNormal(const FVector& WorldPos) const;
	//------------------------Voxel

	
	UPROPERTY(EditAnywhere, Category = "Terrain|Chunk")
	float BaseGroundZ = 0.0f;
	UPROPERTY(EditAnywhere, Category = "Terrain|Chunk")
	float WorldBottomZ  = 0.0f;
	UPROPERTY(EditAnywhere, Category = "Terrain|Chunk")
	int32 WorldSeed = 1337;

	//------------------------Biomes
	UPROPERTY(EditAnywhere, Category = "Terrain|Biomes")
	float BiomeNoiseScale = 12000.0f;
	UPROPERTY(EditAnywhere, Category = "Terrain|Biomes")
	float MaxCaveDepth = 500.0f;
	UPROPERTY(EditAnywhere, Category = "Terrain|Biomes")
	float ShoreBlendHeight = 150.0f;
	//------------------------Biomes
	
	
	

};
