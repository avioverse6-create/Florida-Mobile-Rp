# Florida Mobile RP — initial project specification

## Product target
A mobile third-person open-world role-playing game inspired by the requested GTA: San Andreas Mobile / SA-MP presentation.

## Confirmed gameplay requirements
- Third-person camera, positioned close behind the player with a stable follow angle.
- Touch HUD modeled on the user's Definitive Edition HUD reference:
  - circular radar/minimap at the lower-left, showing the actual world map and player position;
  - money display, fist/weapon indicator in its frame, and clock in the upper HUD area as in the reference;
  - health and armor indicators;
  - movement, sprint, jump, attack, aim/fire, camera and contextual vehicle controls.
- HUD controls must be functional and connected to gameplay state, not decorative images.
- Player character requested: GTA SA pedestrian model WMOTR1 (model ID 78).
- Initial spawn: a suitable railway-station location on the world map.
- Initial balance: $4,000, with a visible money-increase animation on first entry.
- Full San Andreas world/map requested from the IDEbase 3D map, with mobile performance optimization and high-quality texture presentation.

## Technical investigation / implementation notes
- The repository initially contained only this README; no engine, build system, source code, or asset pipeline was present at inspection time.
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
6. Implement HUD layout, radar projection/world map data, and functional touch controls.
7. Implement player money/health/armor state and the $4,000 first-entry animation.
8. Profile on target mobile hardware and tune draw distance, LODs, texture sizes, and streaming.

## Open dependency
The user needs to confirm the target: Android native C++ (and which renderer/API), or an existing game engine/project. This determines the correct source layout and build configuration.
