# Genaration

An **Unreal Engine 5.8 (C++)** procedural terrain and voxel world generation project built around `UProceduralMeshComponent`, **Marching Cubes**, asynchronous chunk generation, and dynamic world streaming.

## Project Goals

- Build a fast, extensible procedural world generator in C++ capable of producing both 2D heightmap terrain and 3D volumetric voxel terrain with caves and overhangs.
- Support infinite/large-scale worlds through dynamic player-centric chunk streaming and unloading.
- Keep heavy density and mesh computations off the game thread using Unreal Engine's async task system.
- Provide rich vertex-encoded biome, depth, and shoreline data so materials can blend seamlessly across different environments.

## Current Implementation

### 1. World & Chunk Streaming (`AAChunkManager`)
- **Player-Centric Streaming**: Dynamically spawns and unloads chunks around the player based on `ViewDistance` and `ExtraUnLoadDistance`.
- **Editor Utilities**: `CallInEditor` actions (`GenerateWorldChunks`, `ClearWorldChunks`) for previewing worlds directly in the Unreal Editor.
- **Dual Mode Support**: Supports switching between 3D Voxel mode (`bEnableVoxel`) and 2D Heightmap grid mode.
- **Water Queries**: Provides `GetWaterHeightAt` and `IsPointUnderwater` Blueprint-callable helpers with wave parameters (`WaterLevel`, `WaveAmplitude`, `WaveFrequency`, `WaveSpeed`).

### 2. Procedural Voxel & Terrain Generation (`ATerrainGenerator` & `FVoxelGenData`)
- **Marching Cubes Voxel Meshing**: Generates 3D terrain meshes from a cached 3D scalar density field (`DensityCache`) using lookup tables in `MarchingCubesTables.h`, edge vertex interpolation, and gradient-based normals (`CalculateNormal`).
- **Asynchronous Mesh Generation**: Evaluates voxel densities and builds mesh buffers on a background thread (`AsyncTask` via `ENamedThreads::AnyBackgroundThreadNormalTask`) before updating the `UProceduralMeshComponent`.
- **Terrain Noise Modes (`ETerrainType`)**:
  - `PerlinNoise`: Multi-octave fractal Perlin noise (`Octaves`, `Persistence`, `Lacunarity`, `NoiseScale`, `HeightScale`).
  - `VoronoiNoise`: Seeded Voronoi-based height generation.
  - `HybridNoise`: Combined Voronoi and Perlin noise.
- **3D Cave Systems (`ECaveType`)**:
  - `Worms`: Perlin worm tunnel systems with configurable radius, strength, and surface entrance blending.
  - `StrataLayers`: Astroneer-style layered subterranean strata caves (`LayerDepthAlpha`, `StrateCaveThreshold`).
- **Vertex Color Biome & Environment Encoding (`CalculateVertexColor`)**:
  - **R**: Temperature noise
  - **G**: Humidity noise
  - **B**: Subterranean / cave depth factor
  - **A**: Shoreline / water proximity blend factor
- **Water Mesh Generation**: Generates per-chunk water planes at `WaterLevel` when enabled (`bEnableWater`).

## Tech Stack & Dependencies

- **Engine**: Unreal Engine 5.8
- **Language**: C++
- **Core Modules**: `Core`, `CoreUObject`, `Engine`, `InputCore`, `EnhancedInput`, `AIModule`, `StateTreeModule`, `GameplayStateTreeModule`, `ProceduralMeshComponent`, `UMG`, `Slate`
- **Enabled Plugins**: `ModelingToolsEditorMode` (Editor), `StateTree`, `GameplayStateTree`

## Repository Structure

```text
├── Config/                         # Unreal Engine project configuration (.ini)
├── Content/                        # Assets, materials, levels, and template content
│   └── TerrainGen/                 # Terrain generation assets & materials
├── Source/
│   ├── Genaration.Target.cs
│   ├── GenarationEditor.Target.cs
│   └── Genaration/
│       ├── Genaration.Build.cs
│       ├── MarchingCubes/          # Marching Cubes lookup tables
│       ├── TerrainGenerator/       # ATerrainGenerator, FVoxelGenData, AAChunkManager
│       └── Variant_*/              # UE5 template gameplay variants
└── Genaration.uproject             # Unreal Engine project descriptor
```

## Getting Started

1. **Prerequisites**:
   - Unreal Engine **5.8**
   - Visual Studio 2022 (or Rider) with C++ game development workloads (see `.vsconfig`)
2. **Clone the repository**:
   ```bash
   git clone https://github.com/Havi-Dorgeir/Genaration.git
   ```
3. **Generate project files**:
   - Right-click `Genaration.uproject` and select **Generate Visual Studio project files**.
4. **Build & Run**:
   - Open `Genaration.sln` (or open `Genaration.uproject` directly in Unreal Editor 5.8) and build the **Development Editor** target.
