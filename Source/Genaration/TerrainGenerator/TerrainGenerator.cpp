// Fill out your copyright notice in the Description page of Project Settings.


#include "TerrainGenerator.h"

#include "ProceduralMeshComponent.h"
#include "KismetProceduralMeshLibrary.h"
#include "MarchingCubes/MarchingCubesTables.h"
#include "Async/ParallelFor.h"
#include "Async/Async.h"

static const FIntVector CornerOffsets[8] = 
{
    {0, 0, 0}, {1, 0, 0}, {1, 1, 0}, {0, 1, 0}, // Нижняя грань (z = 0)
    {0, 0, 1}, {1, 0, 1}, {1, 1, 1}, {0, 1, 1}  // Верхняя грань (z = 1)
};
void ATerrainGenerator::OnConstruction(const FTransform& Transform)
{
   
    Super::OnConstruction(Transform);
    ProceduralMeshComponent->ClearAllMeshSections();
    if (bEnableVoxel)
    {
        GenerateVoxelMesh();
    }
    else
    {
        GenerateGrid();
    }
    
    if (bEnableWater)
    {
        GenerateWater();
    }
    
   
}

ATerrainGenerator::ATerrainGenerator()
{
    ProceduralMeshComponent = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("TerrainGenerator"));
    ProceduralMeshComponent->bUseAsyncCooking = true;
    ProceduralMeshComponent->SetCanEverAffectNavigation(false);
    RootComponent = ProceduralMeshComponent;
    
}

FVoxelGenData ATerrainGenerator::BuildGenData() const
{
    FVoxelGenData Data;
    Data. ShiftCave =ShiftCave ;
    Data. ShiftCavern=ShiftCavern;
    Data.TDKoef =TDKoef ;
    Data.TunnelRadius=TunnelRadius;
    Data.CavesStrength=CavesStrength;
    Data.HeightScale=HeightScale;
    Data.Octaves=Octaves;
    Data.WorldSeed=WorldSeed;
    Data. NoiseScale=NoiseScale;
    Data. Lacunarity=Lacunarity;
    Data. Persistence=Persistence;
    Data. BaseGroundZ=BaseGroundZ;
    Data. VoxelGridSizeZ=VoxelGridSizeZ;
    Data. VoxelSize=VoxelSize;
    Data. CaveType=CaveType;
    Data. MinHeight=MinHeight;
    Data. MaxHeight=MaxHeight;
    Data. CaveDivider=CaveDivider;
    Data.LayerDepthAlpha=LayerDepthAlpha;
    Data. WorldBottomZ=WorldBottomZ;
    Data. StrateCaveThreshold=StrateCaveThreshold;
    Data.WaterLevel = WaterLevel;
    Data.BiomeNoiseScale = BiomeNoiseScale;
    Data.MaxCaveDepth = MaxCaveDepth;
    Data.ShoreBlendHeight = ShoreBlendHeight;

    FRandomStream BiomeRng(WorldSeed);
    Data.TempOffset = FVector2D(BiomeRng.FRandRange(-50000.0f, 50000.0f), BiomeRng.FRandRange(-50000.0f, 50000.0f));
    Data.HumidityOffset = FVector2D(BiomeRng.FRandRange(-50000.0f, 50000.0f), BiomeRng.FRandRange(-50000.0f, 50000.0f));
    return Data;
    
    
    
    
}


float FVoxelGenData::CalculatePerlinHeight(float GlobalX, float GlobalY) const
{
    float TotalHeight = 0.0f;
    float CurrentFrequency = 1.0f;
    float CurrentAmplitude = HeightScale;
    for (int o = 0; o < Octaves; ++o)
    {
        FVector2D SamplePos = (FVector2D(GlobalX+ WorldSeed, GlobalY) / NoiseScale) * CurrentFrequency;
        TotalHeight += FMath::PerlinNoise2D(SamplePos) * CurrentAmplitude;
        CurrentFrequency *= Lacunarity;
        CurrentAmplitude *= Persistence;
    }
    return TotalHeight;
}

float ATerrainGenerator::CalculateVoronoiHeight(float WorldX, float WorldY, TArray<FVector2D>& VoronoySeeds)
{
    if (VoronoySeeds.Num() == 0)
    {
        return 0.0f;
    }
   FVector2D currentpoint(WorldX, WorldY);
    float minDistanceSq  = FVector2D::DistSquared(currentpoint, VoronoySeeds[0]);

  
    for (int i = 0; i < VoronoySeeds.Num(); ++i)
    {
       float DistanceSq = FVector2D::DistSquared(currentpoint, VoronoySeeds[i]);
        if (DistanceSq < minDistanceSq)
            minDistanceSq = DistanceSq;
        
       
    }
    float MinDistance = FMath::Sqrt(minDistanceSq);
    float ClampDistance = FMath::Clamp(MinDistance/ NoiseScale, 0.0f, 1.0f);
    return (1.0f - ClampDistance) * HeightScale;
    
}



void ATerrainGenerator::GenerateWater()
{
    if (bEnableVoxel== true)
    {
        if (WaterLevel >= GetActorLocation().Z  + (VoxelGridSizeZ * VoxelSize) ||  WaterLevel < GetActorLocation().Z  )
        {
            return;
        }
    }
   
   
    TArray<FVector> Vertices;
        TArray<int32> Triangles;
        TArray<FVector2D> UV0;
        TArray<FVector> Normals;
        TArray<FProcMeshTangent> Tangents;
        TArray<FColor> Colors;
        TArray<FVector2D> VoronoySeeds;
        TArray<bool> IsSolid;
   
        float WorldX;
        float WorldY;
        float GlobalX;
        float GlobalY;
    
        
        float LocalZ = WaterLevel - GetActorLocation().Z;
        FVector Origin = GetActorLocation(); 
    const FVoxelGenData WaterGenData = BuildGenData();
        for (int32 y = 0; y <= WaterGridSizeY; ++y)
        {
            for (int32 x = 0; x <= WaterGridSizeX; ++x)
            {
                WorldX = x * WaterCellSize;
                WorldY = y * WaterCellSize;
                GlobalX = WorldX + Origin.X;
                GlobalY = WorldY + Origin.Y;
               
               
           
                Vertices.Add(FVector(WorldX, WorldY, LocalZ));
               
                
                if ( WaterGenData.GetDensity(GlobalX,GlobalY,WaterLevel) > 0.0f)
                {
                    IsSolid.Add(true);
                }
                else
                {
                    IsSolid.Add(false);
                }
            
                FVector Normal = FVector(0, 0, 1);
                Normals.Add(Normal); 
                FVector TangentX  = FVector(1, 0.0f, 0.0f).GetSafeNormal();
                Tangents.Add(FProcMeshTangent(TangentX,false));
                UV0.Add(FVector2D(GlobalX * WaterUVScale, GlobalY * WaterUVScale));
        
            }
        }
       
        for (int32 y = 0; y < WaterGridSizeY; ++y)
        {
            for (int32 x = 0; x < WaterGridSizeX; ++x)
            {
                
                int32 IndexA =y*(WaterGridSizeX+1) + x; 
                int32 IndexB = y*(WaterGridSizeX+1) + (x+1);
                int32 IndexC = (y+1)*(WaterGridSizeX+1) + x   ;
                int32 IndexD = (y+1)*(WaterGridSizeX+1) + (x+1);
                if (IsSolid[IndexA]  && IsSolid[IndexB] && IsSolid[IndexC]  && IsSolid[IndexD])
                {
                    continue;
                }
                Triangles.Add(IndexA);
                Triangles.Add(IndexC);
                Triangles.Add(IndexB);
            
                Triangles.Add(IndexC);
                Triangles.Add(IndexD);
                Triangles.Add(IndexB);
               
            
        
            }
        }
    if (Triangles.Num() == 0)
    {
        return;
    }
    
        ProceduralMeshComponent->CreateMeshSection(1, Vertices, Triangles, Normals, UV0, Colors, Tangents, false);
        if (WaterMaterial)
        {
            ProceduralMeshComponent->SetMaterial(1, WaterMaterial);
        }
       
    
  
    
}

void ATerrainGenerator::GenerateGrid()
{
    ProceduralMeshComponent->ClearAllMeshSections();
    TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector2D> UV0;
    TArray<FVector> Normals;
    TArray<FProcMeshTangent> Tangents;
    TArray<FColor> Colors;
    TArray<FVector2D> VoronoySeeds;
   
    
    float WorldX;
    float WorldY;
    if (TerrainType == ETerrainType::VoronoiNoise || TerrainType == ETerrainType::HybridNoise)
    {
        FRandomStream RandomStream(1588);
        for (int32 i = 0; i < NumberOfVoronoiSeeds; ++i)
        {
            float RandomX = RandomStream.FRandRange(0.00f,GridSizeX * CellSize);
            float RandomY = RandomStream.FRandRange(0.00f,GridSizeY * CellSize);
            VoronoySeeds.Add(FVector2D(RandomX,RandomY));
        
        }
    }
   
        FVector Origin = GetActorLocation();
    for (int32 y = 0; y <= GridSizeY; ++y)
    {
        for (int32 x = 0; x <= GridSizeX; ++x)
        {    WorldX = x * CellSize;
             WorldY = y * CellSize;
            
            
            float GlobalX =  Origin.X + WorldX;;
            float GlobalY =  Origin.Y + WorldY;
            float TotalHeight = GetGlobalHeight(GlobalX,GlobalY,VoronoySeeds);
            
            float HeightL = GetGlobalHeight(GlobalX - CellSize, GlobalY, VoronoySeeds);
            float HeightR = GetGlobalHeight(GlobalX + CellSize, GlobalY, VoronoySeeds);
            float HeightD = GetGlobalHeight(GlobalX, GlobalY - CellSize, VoronoySeeds);
            float HeightU = GetGlobalHeight(GlobalX, GlobalY + CellSize, VoronoySeeds);
            
            FVector Normal = FVector(-(HeightR-HeightL), -(HeightU-HeightD), 2.0f* CellSize).GetSafeNormal();
            Normals.Add(Normal); 
            FVector TangentX  = FVector(2.0f * CellSize, 0.0f, HeightR-HeightL).GetSafeNormal();
            Tangents.Add(FProcMeshTangent(TangentX,false));
            Vertices.Add(FVector(WorldX, WorldY, TotalHeight));
            UV0.Add(FVector2D(GlobalX * UVScale, GlobalY * UVScale));
            
            
        }
    }

   

    for (int32 y = 0; y < GridSizeY; ++y)
    {
        for (int32 x = 0; x < GridSizeX; ++x)
        {
           int32 IndexA =y*(GridSizeX+1) + x; 
            int32 IndexB = y*(GridSizeX+1) + (x+1);
            int32 IndexC = (y+1)*(GridSizeX+1) + x   ;
            int32 IndexD = (y+1)*(GridSizeX+1) + (x+1);
            Triangles.Add(IndexA);
            Triangles.Add(IndexC);
            Triangles.Add(IndexB);
            
            Triangles.Add(IndexC);
            Triangles.Add(IndexD);
            Triangles.Add(IndexB);
            
        
        }
    }
    
    ProceduralMeshComponent->CreateMeshSection(0, Vertices, Triangles, Normals, UV0, Colors, Tangents, true);
    if (TerrainMaterial)
    {
        ProceduralMeshComponent->SetMaterial(0, TerrainMaterial);
    }
}

float ATerrainGenerator::GetGlobalHeight(float GlobalX, float GlobalY ,TArray<FVector2D>& VoronoySeeds )
{
    switch (TerrainType)
    {
    case ETerrainType::PerlinNoise:
        return  BuildGenData().CalculatePerlinHeight(GlobalX, GlobalY);
       
    case ETerrainType ::VoronoiNoise:
        return CalculateVoronoiHeight(GlobalX, GlobalY, VoronoySeeds);
       
                
    case ETerrainType::HybridNoise:
        {
            float Voron = CalculateVoronoiHeight(GlobalX, GlobalY,VoronoySeeds);
            float Perlin = BuildGenData().CalculatePerlinHeight(GlobalX, GlobalY);
            return  Voron + (Perlin * DetailStrength);
            
        } 
    }
    return 0.0f;
}


void FVoxelGenData::WormCaves(float GlobalX, float GlobalY, float GlobalZ, float BaseDensity, float& Density,
    float EntranceFactor) const
{
    FVector CavePos = FVector(GlobalX, GlobalY, GlobalZ*2.2f)/5000.0f;
    float N1 = FMath::PerlinNoise3D(CavePos);
    float N2 = FMath::PerlinNoise3D(CavePos + ShiftCave);
    float N3 = FMath::PerlinNoise3D(CavePos + ShiftCavern);
    float RoughNoise = FMath::PerlinNoise3D(CavePos * 5.0f) * 0.005f;
    float TunnelDistance = (N1*N1) + (N2*N2)* TDKoef +RoughNoise  ;
    float DepthFactor = FMath::Clamp(BaseDensity / 1500.0f, 0.0f,1.0f);
    float CaverFactor= FMath::Clamp((N3 - 0.4f)/ 0.3f, 0.0f, 1.0f);
    float CavernBonus = CaverFactor * 0.025f * DepthFactor;
  
            
    float Opennes = FMath::Max(DepthFactor, EntranceFactor);
    float EffictiveRadius = FMath::Lerp(TunnelRadius, TunnelRadius*2.5f, EntranceFactor) *Opennes ;
    float FinalRadius= EffictiveRadius + CavernBonus;
    if (TunnelDistance< FinalRadius)
    {
        float TunnelDensity = (TunnelDistance - FinalRadius) * CavesStrength;
        Density = FMath::Min(Density, TunnelDensity);
    }
}



float FVoxelGenData::GetDensity(float GlobalX, float GlobalY, float GlobalZ) const
{
    
    float GroundHeight =  GetGroundHeight(GlobalX, GlobalY);
    float BaseDensity = GroundHeight - GlobalZ;
    float Density = BaseDensity;
   float EntranceNoise = FMath::PerlinNoise2D(FVector2D(GlobalX,GlobalY)/6000.0f);
    float EntranceFactor = FMath::Clamp((EntranceNoise - 0.2f) / 0.3f, 0.0f, 1.0f);
    switch (CaveType)
    {
    case ECaveType::Worms:
        {
            WormCaves(GlobalX, GlobalY, GlobalZ,BaseDensity,Density,EntranceFactor);
            break;
        }
    case ECaveType::StrataLayers:
        {
            float HeightAlpha =  ((FMath::PerlinNoise2D(FVector2D(GlobalX,GlobalY)/5000.0f)+1)*0.5);
             float Vs= FMath::Lerp(MinHeight,MaxHeight,HeightAlpha);
            float Tunnel = FMath::Clamp(1.0- FMath::Abs(FMath::PerlinNoise3D(FVector(GlobalX,GlobalY, GlobalZ) / CaveDivider)*1.0f),0.0f,1.0f);
            float CaveNoise =   Tunnel+ (FMath::PerlinNoise3D(FVector(GlobalX,GlobalY, GlobalZ) / CaveDivider*2.5f)*0.15);
            for (int i = 0; i < LayerDepthAlpha.Num(); ++i)
            {
                
               float Z_layer =FMath::Lerp(WorldBottomZ  ,GetGroundZ() ,LayerDepthAlpha[i]);
                Z_layer+= (FMath::PerlinNoise2D(FVector2D(GlobalX + i*19600.5f,GlobalY+i*22800.8f)/ 4000.0f)* 500.0f);
                float DeltaZ = FMath::Abs(GlobalZ - Z_layer);
                
                float V = FMath::Clamp(1.0f - FMath::Square(DeltaZ/Vs),0.0f,1.0f);
                float Cavity = (V *  CaveNoise)- StrateCaveThreshold ;
                float CaveDensity = -Cavity* CavesStrength ;
                Density = FMath::Min(Density, CaveDensity);
            }
            WormCaves(GlobalX, GlobalY, GlobalZ,BaseDensity,Density,EntranceFactor);
           
 
            
            break;
        }
    case  ECaveType::None:
        {
            break;
        }
    }
    return FMath::Min(BaseDensity, Density);
    
}

FVector FVoxelGenData::InterpolateVertex(const FVector& P1, const FVector& P2, float Val1, float Val2) const
{
    if (FMath::IsNearlyEqual(Val1,Val2))
    {
        return (P1+P2)* 0.5;
    }
   
    return FMath::Lerp(P1,P2,(0.0f - Val1)/(Val2 - Val1));
}

void ATerrainGenerator::GenerateVoxelMesh()
{
    UE_LOG(LogTemp, Warning, TEXT("=== VOXEL START: Grid=(%d, %d, %d), VoxelSize=%f ==="), VoxelGridSizeX, VoxelGridSizeY, VoxelGridSizeZ, VoxelSize);  
   
    const  FVector Origin = GetActorLocation();
    const int32 GridX = VoxelGridSizeX;
    const int32 GridY = VoxelGridSizeY;
    const int32 GridZ = VoxelGridSizeZ;
     const float VSize = VoxelSize;
    FVoxelGenData Data = BuildGenData();
    TWeakObjectPtr<ATerrainGenerator> WeakThis(this);
    AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask, [WeakThis,Origin,Data = MoveTemp(Data),GridX, GridY, GridZ,VSize]()
    {
        TArray<FColor> Colors;
        TArray<FVector> Vertices;
    TArray<int32> Triangles;
    TArray<FVector> Normals;
     
        const int32 SizeX = GridX + 1;
    const  int32 SizeY = GridY + 1;
    const int32 SizeZ = GridZ + 1;
        TArray<float> DensityCache; 
    DensityCache.SetNumUninitialized(SizeX * SizeY * SizeZ);
        
        if (!WeakThis.IsValid())
        {
            return;
        }
       for (int32 z = 0; z < SizeZ; ++z)
       {
           for (int y = 0; y < SizeY; ++y)
           {
               for (int x = 0; x < SizeX; ++x)
               {
                   FVector WorldPos = Origin + FVector(x,y,z) * VSize;
                   DensityCache[z * (SizeX * SizeY) + y*SizeX + x] = Data.GetDensity(WorldPos.X, WorldPos.Y, WorldPos.Z);
               }
           } 
       }
        for (int32 x = 0; x < GridX; ++x)
        {
        for (int32 y = 0; y < GridY; ++y)
        {
            for (int32 z = 0; z < GridZ; ++z)
            {
                FVector CornerPos[8];
                float CornedDensity[8];


                for (int32 i = 0; i < 8; ++i)
                {
                    CornerPos[i] = FVector(x + CornerOffsets[i].X,
                        y + CornerOffsets[i].Y,
                        z + CornerOffsets[i].Z
                    ) * VSize;
                    
                   
                    int32 cx = x+ CornerOffsets[i].X;
                    int32 cy = y+ CornerOffsets[i].Y;
                    int32 cz = z+ CornerOffsets[i].Z;
                    CornedDensity[i] = DensityCache[cz *(SizeX * SizeY) + cy*SizeX + cx];
                }
                
                
                int32 CubeIndex = 0;
                for (int32 i = 0; i <8 ; ++i)
                {
                  
                        
                    if (CornedDensity[i] > 0.0f)
                    {
                        CubeIndex |= (1 << i);
                    }
                }
                if (CubeIndex == 0 || CubeIndex == 255)
                {
                    continue;
                }
                FVector VertexList[12];
                for (int32 i = 0; i < 12; ++i)
                {
                    if (MarchingCubes::edgeTable[CubeIndex] & (1<<i))
                    {
                       int32 CornerA = MarchingCubes::edgeConnection[i][0];
                        int32 CornerB = MarchingCubes::edgeConnection[i][1];
                        
                        VertexList[i] =Data.InterpolateVertex(CornerPos[CornerA],CornerPos[CornerB],CornedDensity[CornerA], CornedDensity[CornerB]);
                        
                    }
                }
                
                
                
                

                for (int32 i = 0; i<16&& MarchingCubes::triTable[CubeIndex][i] !=-1; i+=3)
                {
                    int32 Edge0 = MarchingCubes::triTable[CubeIndex][i];
                    int32 Edge1 = MarchingCubes::triTable[CubeIndex][i+1];
                    int32 Edge2 = MarchingCubes::triTable[CubeIndex][i+2];
                    
                    FVector V0 = VertexList[Edge0];
                    
                    FVector V1 = VertexList[Edge1];
                    
                    FVector V2 = VertexList[Edge2];
                   
                    int32 StartIndex = Vertices.Num();
                    
                    Vertices.Add(V0);
                    Vertices.Add(V1);
                    Vertices.Add(V2);
                   
                    Triangles.Add(StartIndex);
                    Triangles.Add(StartIndex+1);
                    Triangles.Add(StartIndex+2);    
                }
                    
            }
        }
        }
            Normals.SetNumUninitialized(Vertices.Num());
            Colors.SetNumUninitialized(Vertices.Num());
        for (int i = 0; i < Vertices.Num(); ++i)
        {
            Normals[i] = Data.CalculateNormal(Origin+Vertices[i]);
            Colors[i] = Data.CalculateVertexColor(Origin+Vertices[i]);
        }
            
            
   
        AsyncTask(ENamedThreads::GameThread,[WeakThis,Vertices = MoveTemp(Vertices),
            Triangles = MoveTemp(Triangles),
           Colors=  MoveTemp(Colors),
            Normals = MoveTemp(Normals)]()
        
        {
            TArray<FVector2D> UV0;
  
    TArray<FProcMeshTangent> Tangents;
            if (!WeakThis.IsValid() || Vertices.Num() == 0)
            {
                return;
            }
            WeakThis-> ProceduralMeshComponent->CreateMeshSection(0, Vertices, Triangles, Normals, UV0, Colors, Tangents, true);
            if (WeakThis->TerrainMaterial)
            {
                WeakThis->ProceduralMeshComponent->SetMaterial(0,  WeakThis->TerrainMaterial);
            }
            UE_LOG(LogTemp, Warning, TEXT("=== VOXEL END: Vertices=%d, Triangles=%d ==="), Vertices.Num(), Triangles.Num());
        });
    });
  
    
  
   
    
    
}

FVector FVoxelGenData::CalculateNormal(const FVector& WorldPos) const
{
    float step = 1.0f;
    float Dx = GetDensity(WorldPos.X+step, WorldPos.Y, WorldPos.Z) - GetDensity(WorldPos.X-step, WorldPos.Y, WorldPos.Z);
    float Dy = GetDensity(WorldPos.X, WorldPos.Y+step, WorldPos.Z) -  GetDensity(WorldPos.X, WorldPos.Y-step, WorldPos.Z);
    float Dz = GetDensity(WorldPos.X, WorldPos.Y, WorldPos.Z+step) - GetDensity(WorldPos.X, WorldPos.Y, WorldPos.Z-step);
    FVector Normal = FVector(Dx,Dy,Dz) * -1;
    return Normal.GetSafeNormal(0.0f);
   
    
}

float FVoxelGenData::GetGroundHeight(float GlobalX, float GlobalY) const
{
    
    return  GetGroundZ() + (CalculatePerlinHeight(GlobalX, GlobalY) * 0.3f);
    
    
}

FColor FVoxelGenData::CalculateVertexColor(const FVector& WorldPos) const
{
    FColor Color = FColor::White;
    Color.R = static_cast<uint8>
    (FMath::Clamp(((
        FMath::PerlinNoise2D((
            FVector2D(WorldPos.X, WorldPos.Y) + TempOffset)/FMath::Max(BiomeNoiseScale, 1.0f)))+1.0f)*0.5f,0.0f,1.0f) * 255.0f);
    Color.G = static_cast<uint8>
    (FMath::Clamp(((
        FMath::PerlinNoise2D((
            FVector2D(WorldPos.X, WorldPos.Y) + HumidityOffset)/FMath::Max(BiomeNoiseScale, 1.0f)))+1.0f)*0.5f,0.0f,1.0f) * 255.0f);
    Color.B = static_cast<uint8>(FMath::Clamp<float>( ((GetGroundHeight(WorldPos.X,WorldPos.Y) - WorldPos.Z) / FMath::Max(MaxCaveDepth,0.1f)),0.0f,1.0f) * 255.0f);  
    Color.A = static_cast<uint8>(
            FMath::GetMappedRangeValueClamped(
                FVector2D(
                    WaterLevel,WaterLevel + FMath::Max(ShoreBlendHeight,1.0f)),
                    FVector2D(1.0f,0.0f) ,WorldPos.Z) * 255.0f);

    
    return Color;
}



