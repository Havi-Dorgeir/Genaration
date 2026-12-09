// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "TerrainGenerator.h"

#include "GameFramework/Actor.h"

class ATerrainGenerator;
#include "AChunkManager.generated.h"

UCLASS()
class GENARATION_API AAChunkManager : public AActor
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	AAChunkManager();

public:	
	// Called every frame
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Water")
	float WaterLevel = 250.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Water")
	float WaveAmplitude = 25.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Water")
	float WaveFrequency = 0.005f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Terrain|Water")
	float WaveSpeed = 1.5f;
	
	UFUNCTION(BlueprintCallable, Category = "Terrain|Water")
	float GetWaterHeightAt(float WorldX, float WorldY) const;
	UFUNCTION(BlueprintCallable, Category = "Terrain|Water")
	bool IsPointUnderwater(const FVector& WorldPos) const;
	
	
	virtual void Tick(float DeltaTime) override;
	
	UPROPERTY(EditAnywhere, Category = "Terrain|Water")
	bool bEnableWater = false;
	UPROPERTY(EditAnywhere, Category = "Terrain|Material")
	UMaterialInterface* WaterMaterial;
	
	UPROPERTY(EditAnywhere, Category = "World")
	TSubclassOf<ATerrainGenerator> ChunkClass;
	
	UPROPERTY(EditAnywhere, Category = "World", meta = (ClampMin= "1"))
	int32 ViewDistance = 2;
	
	UPROPERTY(EditAnywhere, Category = "World", meta = (ClampMin= "0"))
	int32 ExtraUnLoadDistance = 1;
	
	FORCEINLINE int32 GenUnloadDistance() const { return ViewDistance + ExtraUnLoadDistance; } 
	
	UPROPERTY(EditAnywhere, Category = "World")
	int32 ChunkGridSizeX = 30;
	UPROPERTY(EditAnywhere, Category = "World")
	int32 ChunkGridSizeY = 30;
	UPROPERTY(EditAnywhere, Category = "World")
	float CellSize = 100.0f;
	UPROPERTY(EditAnywhere, Category = "World")
	int32 WorldSeed = 1337;
	
	FORCEINLINE float GetChunkWidth() const { return !bEnableVoxel ? ChunkGridSizeX * CellSize :(VoxelGridSizeX * VoxelSize); }
	FORCEINLINE float GetChunkHeight() const { return !bEnableVoxel ? ChunkGridSizeY * CellSize : (VoxelGridSizeY * VoxelSize); }
	FORCEINLINE float GetChunkDeep() const { return VoxelGridSizeZ * VoxelSize; }
	UPROPERTY(EditAnywhere, Category = "World")
	TMap<FIntVector, ATerrainGenerator*> WorldChunks;
	
	FIntVector  LastPlayerChunk =  FIntVector (INT32_MAX, INT32_MAX,INT32_MAX);
	FIntVector  GetChunkFromWorldPosition( const FVector& WorldPosition) const;
	void UpdateWorldAroundPlayer(FIntVector  PlayerChunk);
	ATerrainGenerator* SpawnChunkAtCoordinate(FIntVector  Position) ;
	
	
	//Buttons
	UFUNCTION(CallInEditor, Category="World")
	void GenerateWorldChunks();
	
	UFUNCTION(CallInEditor, Category="World")
	void ClearWorldChunks();
	
	
	//Voxel
	UPROPERTY(EditAnywhere, Category = "World|Voxel")
	bool bEnableVoxel = true;
	UPROPERTY(EditAnywhere, Category = "World|Voxel")
	int32 VoxelGridSizeX = 32;
	UPROPERTY(EditAnywhere, Category = "World|Voxel")
	int32 VoxelGridSizeY = 32;
	UPROPERTY(EditAnywhere, Category = "World|Voxel")
	int32 VoxelGridSizeZ = 32;
	UPROPERTY(EditAnywhere, Category = "World|Voxel")
	float VoxelSize = 100.0f;
	
	UPROPERTY(EditAnywhere) 
	ECaveType CaveType = ECaveType::StrataLayers;
	//Voxel

};
