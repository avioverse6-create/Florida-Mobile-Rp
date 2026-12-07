# Florida Mobile RP — initial project specification

## Product target
A mobile third-person open-world role-playing game inspired by the requested GTA: San Andreas Mobile / SA-MP presentation.

## Confirmed gameplay requirements
- Third-person camera, positioned close behind the player with a stable follow angle.
- Touch HUD modeled on the user's Definitive Edition HUD reference:
  - circular radar/minimap at the lower-left, showing the actual world map and player position;
  - money display, fist/weapon indicator in its frame, and clock in the upper HUD area as in the reference;
  - health and armor indicators;
  - analog movement joystick, sprint, jump, attack, aim/fire and camera controls. Vehicle controls are intentionally deferred.
- HUD controls must be functional and connected to gameplay state, not decorative images.
- Player character requested: GTA SA pedestrian model WMOTR1 (model ID 78).
- Initial spawn: Unity Station, Los Santos (1752.6039, -1894.1559, 13.5574; heading 270°).
- Initial balance: $4,000, with a visible money-increase animation on first entry.
- Full San Andreas world/map requested from the IDEbase 3D map, with mobile performance optimization and high-quality texture presentation.

## Current implementation progress
- Android Kotlin/JNI/OpenGL ES 3.0 shell and native frame loop are present.
- A Definitive-inspired GLES3 HUD pass is rendered every frame, including while world data is unavailable: cash/clock/health/armor panel, weapon placeholder, circular radar, analog joystick and icon-based action buttons.
- The HUD can assemble the 144 radar TXD tiles into a 12×12 map atlas and render a rotating player-centred minimap; actual tile data is not bundled yet.
- Multi-touch actions are aggregated across active pointers; a floating analog joystick drives 360-degree movement, sprint changes speed, jump is edge-triggered, and the camera button cycles three follow distances.
- IMG assets in the APK can be memory-mapped read-only when packaged uncompressed; IDE/IPL files are read through bounded buffers. Text and binary streamed IPL placements are parsed, and LOD pairs are resolved for distance switching.

## Technical investigation / implementation notes
- The repository initially contained only a README; the Android native engine shell and asset pipeline have since been added.
- IDEbase describes a catalog/viewer/editor with model data, TXD textures, and map placements. Its public description reports 68,657 map placements. The 3D viewer/editor is not, by itself, confirmed to be a downloadable complete game-ready asset pack.
- Before implementing world streaming, obtain/verify the actual placement data and corresponding model, texture, collision, and animation assets. Do not treat a list of object IDs or exported SA-MP Pawn snippets as complete model assets.
- WMOTR1 is the male homeless pedestrian model, ID 78. Its DFF/TXD and compatible skeletal animation data still need to be sourced and validated in the target renderer.
- The target engine, graphics API, Android build setup, and available asset files must be identified before writing engine-specific renderer code.

## Proposed implementation sequence
1. Identify target platform, engine/rendering API, and build entry point.
2. Establish asset import pipeline for DFF/TXD/COL (or convert to an engine-native format), including texture filtering/mipmaps and collision data.
3. Build world placement database and region-based streaming with distance/LOD culling and memory budgets.
4. Import WMOTR1 and validate skeleton, idle/walk/run/attack animations.
5. Implement third-person camera, player controller, and spawn.
6. Validate the 144-tile radar atlas against original TXDs; connect combat controls to the character runtime. Vehicle gameplay remains deferred.
7. Implement player money/health/armor state and the $4,000 first-entry animation.
8. Profile on target mobile hardware and tune draw distance, LODs, texture sizes, and streaming.

## Open dependency
The target is Android native C++20 with OpenGL ES 3.0. The remaining external dependency is a legally owned San Andreas asset set for packaging; no game data is included in this repository. Vehicle gameplay is explicitly out of the current scope.
