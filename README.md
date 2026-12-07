# Florida Mobile RP

Android-first mobile open-world RP project. Native game/rendering code is C++20 with OpenGL ES 3.0; the Android application shell is Kotlin + Gradle + CMake.

## Current development status

The repository contains an Android application shell and the first native gameplay systems:
- Kotlin landscape/immersive activity and OpenGL ES 3.0 surface.
- C++20 JNI library and native frame-update loop.
- Player state, health and armor fields, movement action state, and a close third-person follow-camera state.
- Starting cash of $4,000 with a timed counter-animation in the HUD data model.
- Multi-pointer Android touch forwarding and a first-pass touch action mapper.
- HUD anchor definitions for radar, cash, weapon, clock, health and armor.
- Defensive IMG VER1/VER2 archive directory reader with bounds-checked entry access.
- RenderWare chunk-tree reader with nested-container parsing and malformed-file checks.
- DFF structural preflight inspector for clumps, frame lists, geometries, atomics, materials and textures.
- IDE object-definition and IPL instance-placement parsing foundations.
- Spatial world-region index for camera-centered placement visibility.
- IMG archive catalog that resolves IDE model/texture names to DFF/TXD archive entries.
- World-coordinate-to-radar projection math.

**The game is not yet playable or complete.** The current OpenGL frame still clears the screen; the player, world, HUD artwork, radar texture, animations, and imported assets are not rendered yet. Touch controls currently update native action state, but do not yet drive a visible player in a 3D world.

## Build policy

Do not start APK/debug/release builds until the requested game systems and required assets are implemented. The repository has a GitHub Actions workflow configured, but builds are intentionally being deferred during development.

## Remaining implementation

1. Build the RenderWare asset import/conversion pipeline for DFF, TXD, COL and IFP.
2. Obtain and validate the San Andreas world placement database plus the matching model, texture, collision and animation files.
3. Implement region-based world streaming, texture mipmaps and LODs.
4. Import the requested WMOTR1 pedestrian model and validate its skeleton and animation clips.
5. Connect movement input to character locomotion, turning, jumping, combat and vehicle interactions.
6. Render the close third-person camera view and the actual world geometry.
7. Render the requested Definitive Edition-style HUD and live circular radar/map, then tune the touch layout.
8. Add the railway-station spawn, player interactions and RP systems.
9. Profile and optimize the complete game for a range of Android devices.
10. Only after completion, run the first full build and fix all build/runtime issues.

See [docs/PROJECT_SPEC.md](docs/PROJECT_SPEC.md) for the full initial requirements.

## Map and asset status

The IDEbase 3D viewer is a reference/catalog/editor. A full world requires the actual placement database **and** corresponding model, texture, collision and animation files. Those assets have not yet been imported into this repository. Placeholder geometry or object-ID lists are not considered a completed map.


## DFF importer status

The native code now includes an initial bounded RenderWare DFF decoder (`dff_decoder.h/.cpp`). It extracts common clump frame transforms, first-morph-target vertex positions/normals, triangle indices, material counts and atomic references. It is not yet a full GTA San Andreas asset importer: native platform geometry variants, TXD decoding, material texture binding, collision/animation import and GPU rendering remain outstanding. No APK or CI build has been run.


## TXD importer status

An initial TXD decoder (`txd_decoder.h/.cpp`) now traverses RenderWare texture dictionaries, extracts common D3D9 native texture metadata, and decodes DXT1/DXT3/DXT5 top mip levels to RGBA. Other native platforms and raster formats are reported as unsupported metadata rather than misinterpreted. Texture-to-material binding and GPU upload are not implemented yet.


## World streaming update

The CPU-side spatial streamer caches placement coordinates, supports radial visibility culling, sorts visible placements nearest-first, and accepts an optional per-frame candidate budget. This is groundwork for mobile-friendly streaming, not GPU rendering: asset loading, per-model draw-distance/LOD selection, asynchronous IO and actual world rendering remain pending.


## World-to-asset resolution layer

Added `world_asset_resolver.h/.cpp` to connect parsed IPL placements with IDE model definitions and the IMG-backed asset catalog. It creates a per-placement asset plan, reports missing model definitions and missing DFF/TXD pairs, and can return asset plans for the currently visible placement indices supplied by the spatial streamer. This is a CPU-side integration layer only; archive IO, decoded mesh/texture upload, materials, and draw calls are not connected to the Android frame loop yet. No real San Andreas asset set has been imported or validated.


## DFF CPU mesh preparation

Added `dff_mesh_builder.h/.cpp`. It converts decoded DFF atomics/geometries into indexed CPU mesh buffers, applies the referenced frame transform to positions and normals, records per-atomic index ranges, skips invalid atomic references with warnings, and generates normals for vertices that lack source normals. This is preparation data only: it is not yet uploaded to OpenGL ES, and material/texture binding, hierarchy evaluation, real model fixture validation, and world draw calls remain outstanding.


## OpenGL ES mesh upload and draw layer

Added `gles_mesh.h/.cpp`. The `GlesMesh` resource uploads prepared indexed CPU meshes into GLES 3 vertex/index buffers, creates a small lit shader program, validates index and draw-range bounds, and exposes MVP/tint-based drawing. GPU resources must be explicitly released with `reset()` while the owning GLES context is current; the destructor intentionally does not issue GL calls. The layer is not yet connected to the game frame loop or fed real imported world/player assets. Automatic material/texture selection, frame-hierarchy evaluation, camera matrices, and live scene submission remain outstanding. No build or workflow was run.


## OpenGL ES texture resource layer

Added `gles_texture.h/.cpp`. `GlesTexture` accepts decoded RGBA top-mip data from the TXD decoder, validates dimensions and byte counts against the active device's maximum texture size, uploads RGBA8 data, generates mipmaps, and provides texture-unit binding. GPU objects must be reset while the GLES context is current. This is a standalone upload resource: TXD parsing still has unvalidated platform-specific assumptions, the mesh shader can sample one explicitly supplied texture, but material-name matching/texture dictionaries are not connected to world draws. No build or CI workflow was run.


## DFF material and UV metadata

Extended the DFF decoder to retain the first texture-coordinate set per vertex, read the RenderWare textured/textured2 UV-set flags, and parse material-list entries including RGBA diffuse color plus texture/mask names. The mesh builder now carries UVs into GPU vertex buffers, and the GLES mesh shader can sample one explicitly supplied texture for a draw. This is still an intermediate material path: per-triangle material grouping, automatic TXD name lookup, per-material texture binding, alpha/blend modes, second UV sets, and real-file validation are not complete. The TXD D3D9 native-header assumptions also remain unverified against game archives. No build or CI workflow was run.
