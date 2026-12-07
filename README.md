# Florida Mobile RP

Android-first mobile open-world RP project. Native game/rendering code is C++20 with OpenGL ES 3.0; the Android application shell is Kotlin + Gradle + CMake.

## Current status

This repository was initially empty. The first Android application scaffold is now in place:
- Android app module and landscape, immersive launch activity.
- Kotlin `GLSurfaceView` host using an OpenGL ES 3.0 context.
- C++20 JNI library built with CMake and linked to GLESv3.
- Native render loop and touch-event bridge.

**This is an engine scaffold, not a playable GTA-style game yet.** The current renderer only clears the screen. No world, player model, HUD artwork, map data, or gameplay assets have been imported yet.

## Build requirements

- Android Studio with Android SDK Platform 35.
- Android NDK (side-by-side) and CMake 3.22.1.
- JDK 17.
- Android device with OpenGL ES 3.0 support (or a compatible emulator).

Open this repository in Android Studio and let it sync Gradle. Select the `app` run configuration and build for a device. The Gradle wrapper is not checked in yet; Android Studio can create/use the wrapper for the installed Gradle distribution.

## Planned implementation

1. Confirm renderer/device performance target and establish an on-device debug build.
2. Build the RenderWare asset import/conversion pipeline for DFF, TXD and COL.
3. Obtain and validate map placements, models, textures and collision data; build region streaming and LODs.
4. Import the requested WMOTR1 pedestrian model and validate its skeleton/animations.
5. Implement player movement, third-person follow camera and a railway-station spawn.
6. Implement the mobile HUD layout and live circular radar/map, then connect every touch control.
7. Add player stats and the first-login $4,000 balance animation.
8. Profile on target hardware and tune texture sizes, mipmaps, LODs, draw distance and streaming budgets.

See [docs/PROJECT_SPEC.md](docs/PROJECT_SPEC.md) for the full initial requirements and technical dependencies.

## Map and asset status

The IDEbase 3D viewer is a reference/catalog/editor. A full world requires the actual placement database **and** corresponding model, texture, collision and animation files. The repository does not currently contain those files. Do not substitute placeholder geometry or object-ID lists for the real world assets.
