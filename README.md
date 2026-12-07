# Florida Mobile RP

Android-first mobile open-world RP project. Native game/rendering code is C++20 with OpenGL ES 3.0; the Android application shell is Kotlin + Gradle + CMake.

## Importing owned San Andreas world data

The repository intentionally contains no copyrighted GTA files. To stage data from a legally owned PC copy for APK packaging, run:

```bash
python tools/import_sa_world_data.py --source "/path/to/GTA San Andreas"
```

The importer copies IMG/IDE/IPL files and standalone radar TXDs into `app/src/main/assets/florida/data/game/`, then generates the explicit APK manifest. The Android loader reads only those packaged paths. The staged directory is git-ignored.

## Current development status

The repository contains an Android application shell and the first native gameplay and asset systems:
- Kotlin landscape/immersive activity and OpenGL ES 3.0 surface.
- C++20 JNI library and native frame-update loop.
- Player state, health and armor fields, analog 360-degree joystick movement, edge-triggered jump physics, sprint speed, and a close third-person follow-camera with three distance presets.
- Starting cash of $4,000 with a timed counter-animation in the HUD data model.
- Multi-pointer Android touch forwarding, overlapping-finger-safe action aggregation, a floating analog joystick, and contextual aim/fire/punch/camera/jump/sprint buttons.
- Screen-space GLES3 HUD renderer inspired by the Definitive Edition mobile layout: compact cash/clock/health/armor panel, weapon-slot placeholder, circular radar, floating analog stick and icon-based action buttons. When supplied, the 144 `radar00`–`radar143` TXD tiles are assembled into a rotating 12×12 radar atlas.
- Defensive IMG VER1/VER2 archive directory reader with bounds-checked entry access.
- Archive store that indexes multiple IMG files and serves checked DFF/TXD spans; Android packages uncompressed IMG assets and memory-maps them read-only so the OS can page model data on demand.
- CPU-side model asset loader that reads resolved DFF/TXD entries, decodes geometry and texture dictionaries, resolves material names, and builds indexed render meshes.
- Thread-safe background model cache with deduplicated requests, bounded worker queue, retryable failures, LRU eviction and completion reporting.
- Visible-world prefetch bridge that queues each nearby model ID once for background import; world visibility supports placement budgets and rejects invalid coordinates.
- RenderWare chunk-tree reader with nested-container parsing and malformed-file checks.
- DFF decoder foundations for frame lists, geometry, UV0, triangle material indices and common material texture metadata.
- CPU mesh preparation with parent-frame transform composition, inverse-transpose normal handling, generated normals and per-material index ranges.
- DFF-to-TXD material resolver with case-insensitive texture/mask-name matching and explicit missing-texture diagnostics.
- GLES3 indexed mesh resource with validated buffer uploads and per-material draw submission.
- GLES3 RGBA texture upload resource with dimension/byte-count checks and mipmap generation.
- Combined GLES model resource that uploads indexed geometry and each referenced TXD texture, builds material-indexed GPU bindings, and keeps geometry drawable when an individual texture is unsupported.
- Render-thread GPU model cache with a per-frame upload budget and bounded LRU residency.
- Exterior world scene submission path with perspective/view transforms, IPL quaternion placement transforms, distance/placement budgets and model-cache draw submission.
- APK asset manifest loader for explicit IMG/IDE/IPL/radar-TXD paths, background native startup and no external-storage scanning; binary streamed IPL placements inside IMG archives are parsed as well as text IPL files.
- LOD-link resolution between high-detail and far-distance placements, with distance-based switching in the scene renderer.
- Unity Station spawn in Los Santos at X 1752.6039, Y -1894.1559, Z 13.5574, heading 270°.
- Preliminary TXD, COL, IDE/IPL, IMG catalog and world-streaming foundations.
- World-coordinate-to-radar projection math.

**The game is not yet playable or complete.** The JNI frame loop now calls the world scene renderer when valid APK data is loaded, but the committed manifest is empty and `florida/data/game/` contains only `.gitkeep`; no San Andreas archives or map files are included, so the app still has no 3D world to render. The WMOTR1 player model and skeletal animations are not implemented. The HUD is a Definitive-inspired layout, not a pixel-identical recreation; the weapon symbol remains a placeholder. The radar displays the actual tiled San Andreas map only when its 144 TXD tiles are supplied; without them it falls back to a plain dark field. Aim/fire/punch actions are not yet connected to a rendered character. Movement, sprint, jump and camera-distance controls update native gameplay state, but there is no rendered player model yet.

## Build policy

Do not start APK/debug/release builds until the requested game systems and required assets are implemented. The repository has a GitHub Actions workflow configured, but builds are intentionally being deferred during development.

## Remaining implementation

1. Validate DFF/TXD parsing against real San Andreas files and add binary fixtures/tests.
2. Validate DFF material-to-TXD bindings against original dictionaries and implement alpha/blend modes.
3. Obtain and validate the San Andreas world placement database plus matching model, texture, collision and animation files.
4. Stage legally obtained San Andreas IMG/IDE/IPL files with `tools/import_sa_world_data.py`, validate first rendered map regions, then implement byte-based GPU memory budgets and mobile texture residency.
5. Import the requested WMOTR1 pedestrian model and validate its skeleton and IFP animation clips.
6. Connect movement input to character locomotion, turning, jumping and combat. Vehicle gameplay remains deferred.
7. Integrate the character renderer and validate camera/world transforms in the Android GL frame loop.
8. Validate the 144-tile radar atlas orientation and TXD decoder against original files; replace the weapon placeholder and tune the Definitive-inspired HUD.
9. Add player interactions and RP systems; the initial spawn is now Unity Station.
10. Profile and optimize the complete game across Android devices.
11. Only after completion, run the first full build and fix all build/runtime issues.

See [docs/PROJECT_SPEC.md](docs/PROJECT_SPEC.md) for the full initial requirements.

## Map and asset status

The IDEbase 3D viewer is a reference/catalog/editor. A full world requires the actual placement database **and** corresponding model, texture, collision and animation files. Those assets have not yet been imported into this repository. Placeholder geometry or object-ID lists are not considered a completed map.

## Asset pipeline limitations

The current DFF implementation covers common RenderWare structures only. Parent frame transforms are composed and triangles are grouped into material-specific draw ranges, but there is no real-game fixture validation yet. The TXD native decoder still has platform/header assumptions that must be checked against original game archives. The COL parser is preliminary; IFP animation import, WMOTR1 skeleton binding, complete IDE/IPL coverage and actual game-asset acquisition remain outstanding.

GlesModel connects the CPU material table to uploaded GLES textures; GlesModelCache transfers completed models on the render thread. The JNI frame loop loads a packaged data manifest asynchronously and submits exterior IPL placements when the required archives are present. The checked-in manifest is a template only; no original game assets are bundled. RenderWare quaternion conventions, TXD decoding and material alpha behavior still need validation against original game fixtures. No APK, Gradle/CMake build or CI workflow has been run.
