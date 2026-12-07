# Asset pipeline engineering notes

## Current implementation

The native asset layer contains defensive binary readers and early conversion/rendering stages:

- ImgArchive reads GTA IMG directory entries for VER1 and VER2, validates offsets and sizes against the supplied archive buffer, and exposes bounded byte spans for individual files. ArchiveStore can enumerate embedded `.ipl` entries without copying them.
- RwChunkReader walks RenderWare chunk headers, records chunk type/version/payload ranges, recognizes common container chunks, and rejects truncated or out-of-range data.
- DffDecoder extracts common clump frame lists, geometry positions/normals, the first UV set, triangle material indices, diffuse material colors, and texture/mask names.
- DffMeshBuilder composes parent frame transforms, transforms normals using the inverse-transpose basis when invertible, generates missing normals, and groups triangle indices into contiguous per-material ranges.
- GlesMesh uploads indexed meshes and exposes material-indexed draw submission. The caller supplies GPU texture IDs and RGB tints for each material.
- GlesTexture uploads decoded RGBA data to GLES3 and generates mipmaps.
- GlesModel uploads one CPU LoadedModel, deduplicates referenced TXD texture uploads and supplies material-indexed texture/tint arrays to GlesMesh.
- GlesModelCache moves completed CPU models to GLES resources on the render thread with a per-frame upload budget and bounded LRU residency.
- WorldSceneRenderer requests nearby placement models through WorldAssetResolver, pumps a bounded number of CPU-to-GPU uploads, builds perspective/view/model matrices and submits visible exterior IPL placements through the GPU model cache.
- MaterialResolver matches DFF texture and mask names to decoded TXD entries (case-insensitive, extension-insensitive), returns material tints and dictionary indices, and reports unresolved names. ModelAssetLoader stores these resolved material tables with the CPU mesh.
- TxdDecoder currently targets a common D3D9 native-texture layout and DXT1/DXT3/DXT5 top-mip decoding. Its platform/header assumptions are not validated against real game fixtures.
- ArchiveStore owns backing storage for registered IMG archives and exposes bounds-checked entry views; Android's APK loader prefers read-only mmap for uncompressed IMG assets, while the general vector-backed registration path remains available. AssetCatalog indexes the archives.
- ModelAssetLoader joins the catalog, DFF/TXD decoders, MaterialResolver and DffMeshBuilder into one worker-thread CPU import operation.
- ModelCache runs bounded worker threads, deduplicates model-ID requests, stores completed CPU models with LRU eviction, exposes completion notifications, and permits retry after failure. The archive store must remain immutable and alive while workers run.
- WorldAssetResolver can prefetch visible placements into ModelCache, using the model ID as the shared cache key so repeated placements do not decode duplicate copies. WorldDatabase now parses both text IPL `inst` sections and the 40-byte `bnry` binary-IPL instance records found in streamed IMG entries.
- AndroidGameData reads an APK-packaged manifest containing explicit IMG/IDE/IPL and optional radar-TXD paths; the importer generates explicit rows so nested Android asset paths are reliable. It never scans external storage. Uncompressed IMG entries are opened through AAsset file descriptors and memory-mapped read-only, avoiding a second full archive copy in the native heap. IDE/IPL text is read into bounded buffers. It builds the world database, spatial streamer and placement resolver. Native startup performs this load on a background thread.
- WorldSceneRenderer requests nearby placement models, uploads completed CPU models to GLES within a per-frame budget, resolves IPL LOD links and switches between high-detail and far-distance placements before submitting exterior geometry.
- HudRenderer draws a Definitive-inspired GLES3 screen-space overlay after the world pass: cash/clock/health/armor panel, weapon-slot placeholder, circular radar, floating analog joystick and icon-based action buttons. If the 144 `radar00`–`radar143` TXD tiles are present, AndroidGameData assembles them into a 1536×1536 atlas and HudRenderer displays a rotating, player-centred map clipped to the radar circle. TouchController aggregates all active pointers, with a floating analog stick driving 360-degree movement and distinct aim/fire/punch/camera/jump/sprint targets. GameState supports analog locomotion, sprinting, edge-triggered jump physics and camera follow-distance cycling; combat is not connected to a rendered character yet.

These components are not yet a complete GTA asset pipeline. The TXD decoder has unverified native-header assumptions; material-name resolution and basic GPU texture binding exist but need fixture validation; alpha/blend states and additional UV sets are incomplete; COL coverage is preliminary; IFP animation parsing and real game-file validation are outstanding.

## Next importer milestones

1. Add representative original-game binary fixtures and parser tests for IMG, DFF, TXD and COL.
2. Validate RenderWare frame matrix conventions and parent hierarchy results against known models.
3. Validate per-model material-to-texture bindings against real game dictionaries, including masks and alpha/blend modes.
4. Basic texture alpha cutout is now applied in the GLES mesh shader; full translucent material blending, depth sorting and surface properties remain outstanding.
5. Expand COL support across collision format versions and validate broad-phase bounds.
6. Parse IFP animation hierarchy and keyframes; validate WMOTR1 skeleton compatibility.
7. Extend IDE/IPL parsing to all record types and connect it to asset catalog and region streamer.
8. Supply the actual legally obtained San Andreas IMG/IDE/IPL data in APK assets and validate the first rendered world; the loader now recognizes binary streaming IPLs inside IMG archives as well as text IPL files.
9. Add byte-based GPU residency budgets, texture streaming and LOD selection; validate placement quaternion conventions against known world objects.

## Safety and robustness requirements

- Every binary read must be bounds-checked before access.
- File offsets and lengths must use 64-bit arithmetic until validated.
- Untrusted asset files must not be able to request unbounded allocations or recursive nesting.
- GPU upload and Android GL object creation must occur on the GL render thread.
- Asset conversion should happen offline or on worker threads, not inside the frame callback.
- GPU resources must be explicitly released while the owning GL context is current.
- A parser result must not be treated as production-ready until checked against representative original game files.

## Current integration boundary

The native Android frame callback now invokes WorldSceneRenderer when AndroidGameData reports a valid packaged world. The committed APK manifest is only a template and contains no original San Andreas files, so no world is currently rendered. Character rendering, real map/weapon HUD artwork, and real-file parser validation remain outstanding. HudRenderer can upload and display a 1536×1536 atlas assembled from the 144 radar TXD tiles, clipped to a rotating circular radar. The texture atlas, tile order and orientation have not yet been validated against actual game files. No original San Andreas asset set has been imported and validated, and no APK/Gradle/CMake/CI build has been run.
