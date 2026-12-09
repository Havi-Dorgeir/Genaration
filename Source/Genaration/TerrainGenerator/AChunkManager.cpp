// Fill out your copyright notice in the Description page of Project Settings.


#include "TerrainGenerator/AChunkManager.h"
#include "ProceduralMeshComponent.h"
#include <ThirdParty/ShaderConductor/ShaderConductor/External/DirectXShaderCompiler/include/dxc/DXIL/DxilConstants.h>

#include "TerrainGenerator.h"

// Sets default values
AAChunkManager::AAChunkManager()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));

  
}

float AAChunkManager::GetWaterHeightAt(float WorldX, float WorldY) const
{
	if (IsValid(GetWorld()))
	{
		
		return  WaterLevel + WaveAmplitude * FMath::Sin(WaveFrequency*WorldX - WaveSpeed  * (GetWorld()->GetTimeSeconds()));
	}
	else
	{
		return WaterLevel;
	}
}

bool AAChunkManager::IsPointUnderwater(const FVector& WorldPos) const
{
	if (!bEnableWater)
	{
		return false;
	}
	else
	{
		if (WorldPos.Z < GetWaterHeightAt(WorldPos.X,WorldPos.Y ))
		{
			return true;
		}
		else
		{
			return false;
		}
	}
}

void AAChunkManager::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	APlayerController* PC = GetWorld()->GetFirstPlayerController();
	if (!PC || !PC->GetPawn())
		return;
	FIntVector CurrentChunk =GetChunkFromWorldPosition(PC->GetPawn()->GetActorLocation());
	if (CurrentChunk != LastPlayerChunk)
	{
		LastPlayerChunk = CurrentChunk;
		UpdateWorldAroundPlayer(CurrentChunk);
	}
}

FIntVector AAChunkManager::GetChunkFromWorldPosition(const FVector& WorldPosition) const
{
	FVector RelativePosition = WorldPosition - GetActorLocation();
	float cx = FMath::FloorToInt32(RelativePosition.X/GetChunkWidth());
	float cy = FMath::FloorToInt32(RelativePosition.Y/GetChunkHeight());
	float cz = FMath::FloorToInt32(RelativePosition.Z/GetChunkDeep());
	return FIntVector(cx, cy, cz);
}

void AAChunkManager::UpdateWorldAroundPlayer(FIntVector PlayerChunk)
{
	 TArray<FIntVector> ChunksToRemove;
	for (auto& Pair : WorldChunks)
	{
		float DeltaX = FMath::Abs(Pair.Key.X - PlayerChunk.X);
		float DeltaY = FMath::Abs(Pair.Key.Y - PlayerChunk.Y);
		float DeltaZ = FMath::Abs(Pair.Key.Z - PlayerChunk.Z);
		float CurrentDistance = FMath::Max3(DeltaX, DeltaY,DeltaZ);
		if (CurrentDistance>GenUnloadDistance())
		{
			ChunksToRemove.Add(Pair.Key);
		}
		
	}
	
	for (const FIntVector& ChunkCoord : ChunksToRemove)
	{
		if (ATerrainGenerator* ChunkActor = WorldChunks.FindRef(ChunkCoord))
		{
			ChunkActor->Destroy();
		}
		WorldChunks.Remove(ChunkCoord);
	}

	 for (int32 cx = PlayerChunk.X - ViewDistance; cx <= PlayerChunk.X + ViewDistance; ++cx)
	 {
	 	for (int32 cy = PlayerChunk.Y - ViewDistance; cy <= PlayerChunk.Y + ViewDistance; ++cy)
	 	{
		    for (int32 cz = -ViewDistance; cz <= 0; ++cz)
		    {
		    	if (!WorldChunks.Contains(FIntVector(cx,cy,cz)))
		    	{
		    		SpawnChunkAtCoordinate (FIntVector(cx, cy, cz));
		    	
		    	}
		    }
		    
	 	}
	 }
}

ATerrainGenerator* AAChunkManager::SpawnChunkAtCoordinate(FIntVector Position)
{
	FVector SpawnPosition = GetActorLocation() + FVector(Position.X * GetChunkWidth(), Position.Y * GetChunkHeight(), Position.Z * GetChunkDeep());
	FTransform SpawnTransform(GetActorLocation() + FVector(Position.X * GetChunkWidth(), Position.Y * GetChunkHeight(), Position.Z * GetChunkDeep()));
	ATerrainGenerator* NewChunk = GetWorld()->SpawnActorDeferred<ATerrainGenerator>(ChunkClass, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (NewChunk != nullptr)
	{
		if (bEnableVoxel == false)
		{
			NewChunk->CellSize = this->CellSize;
			NewChunk->GridSizeX = ChunkGridSizeX;
			NewChunk->GridSizeY = ChunkGridSizeY;
			NewChunk->WaterCellSize = this->CellSize;
			NewChunk->WaterMaterial = this->WaterMaterial;
			NewChunk->WaterLevel = this->WaterLevel;
			NewChunk->WaterGridSizeX = ChunkGridSizeX;
			NewChunk->WaterGridSizeY = ChunkGridSizeY;
			NewChunk->WorldSeed = this->WorldSeed;
			NewChunk->BaseGroundZ = GetActorLocation().Z;
			NewChunk->FinishSpawning(FTransform(FRotator::ZeroRotator, SpawnPosition));
			WorldChunks.Add(FIntVector(Position.X, Position.Y, Position.Z), NewChunk);
		
		}
		else
		{
			NewChunk->VoxelSize = this->VoxelSize;
			NewChunk->VoxelGridSizeX = VoxelGridSizeX;
			NewChunk->VoxelGridSizeY = VoxelGridSizeY;
			NewChunk->VoxelGridSizeZ = VoxelGridSizeZ;
			NewChunk->WaterCellSize = this->VoxelSize;
			NewChunk->WaterGridSizeX = VoxelGridSizeX;
			NewChunk->WaterGridSizeY = VoxelGridSizeY;
			NewChunk->WorldSeed = this->WorldSeed;
			NewChunk->CaveType = this->CaveType;
			NewChunk->BaseGroundZ = GetActorLocation().Z;
			NewChunk->bEnableVoxel = this->bEnableVoxel;
			NewChunk->bEnableWater = this->bEnableWater;
			NewChunk->WaterLevel = this->WaterLevel;
			NewChunk->WaterMaterial = this->WaterMaterial;
			NewChunk->FinishSpawning(FTransform(FRotator::ZeroRotator, SpawnPosition));
			WorldChunks.Add(FIntVector(Position.X, Position.Y,Position.Z), NewChunk);
		}
				
	}
	return NewChunk;
}

void AAChunkManager::GenerateWorldChunks()
{
	ClearWorldChunks();
	if (!ChunkClass )
	{
		return	;
	}
	float StartTime= FPlatformTime::Seconds();
	
	for (int32 cx = -ViewDistance; cx <= ViewDistance; cx++)
	{
		for (int32 cy = -ViewDistance; cy <= ViewDistance; cy++)
		{
			for (int32 cz = -ViewDistance; cz <= 0; cz++)
			{
				SpawnChunkAtCoordinate(FIntVector(cx, cy,cz));
			}
			
				

		}
	}
	const double ElapsedMs = (FPlatformTime::Seconds() - StartTime) * 1000.0;
	UE_LOG(LogTemp, Warning, TEXT("Voxel  time generated: %.2f ms"), ElapsedMs);
	
	
}

void AAChunkManager::ClearWorldChunks()
{
	const double StartTime= FPlatformTime::Seconds();
	for (auto& Pair : WorldChunks)
	{
		if (IsValid(Pair.Value))
		{
			Pair.Value->ClearFlags(RF_Transactional);
			if (Pair.Value->ProceduralMeshComponent)
			{
				Pair.Value->ProceduralMeshComponent->ClearFlags(RF_Transactional);
				Pair.Value->ProceduralMeshComponent->ClearAllMeshSections();
			}
			Pair.Value->Destroy();
		}
	}
	
	
	WorldChunks.Empty();
	const double ElapsedMs = (FPlatformTime::Seconds() - StartTime) * 1000.0;
	UE_LOG(LogTemp, Warning, TEXT("Voxel  time clear: %.2f ms"), ElapsedMs);
}



