# Asset pipeline engineering notes

## Current implementation

The native asset layer now has two defensive binary readers:

- `ImgArchive` reads GTA IMG directory entries for VER1 and VER2 archives, validates all offsets and sizes against the supplied archive buffer, and exposes bounded byte spans for individual files.
- `RwChunkReader` walks RenderWare chunk headers, records chunk type/version/payload ranges, recognizes common container chunks, and rejects truncated or out-of-range data.

These are low-level parsing foundations only. They do not yet decode DFF geometry, TXD texture dictionaries, COL collision meshes, IFP animation clips, IDE definitions or IPL placements, and they do not create GPU resources.

## Next importer milestones

1. Add binary fixtures and parser tests for valid and malformed IMG archives.
2. Parse DFF clumps: frame hierarchy, geometry, material lists, atomics and extensions.
3. Parse TXD dictionaries and convert supported raster formats to GPU upload data.
4. Parse COL collision data and expose broad-phase bounds.
5. Parse IFP animation hierarchy and keyframes; validate WMOTR1 skeleton compatibility.
6. Parse IDE/IPL world definitions and placements.
7. Build an indexed asset catalog and asynchronous region streamer with memory budgets and LOD selection.

## Safety and robustness requirements

- Every binary read must be bounds-checked before access.
- File offsets and lengths must use 64-bit arithmetic until validated.
- Untrusted asset files must not be able to request unbounded allocations or recursive nesting.
- GPU upload and Android GL object creation must occur on the GL render thread.
- Asset conversion should happen offline or on worker threads, not inside the frame callback.
