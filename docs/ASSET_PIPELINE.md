# Asset pipeline engineering notes

## Current implementation

The native asset layer now has two defensive binary readers:

- `ImgArchive` reads GTA IMG directory entries for VER1 and VER2 archives, validates all offsets and sizes against the supplied archive buffer, and exposes bounded byte spans for individual files.
- `RwChunkReader` walks RenderWare chunk headers, records chunk type/version/payload ranges, recognizes common container chunks, and rejects truncated or out-of-range data.
- `DffDecoder` decodes the first clump's frame transforms, geometry vertex positions/normals, triangle indices, material counts and atomic references. It applies allocation/count limits and validates index bounds before exposing decoded arrays.\n- `TxdDecoder` walks texture dictionaries, reads the common D3D9 native-texture metadata layout, and decodes DXT1/DXT3/DXT5 top mip levels to RGBA. Unsupported platform/raster layouts are retained as metadata with warnings, not guessed.

These are importer foundations, not a complete GTA asset pipeline. DFF decoding currently targets common RenderWare clump/frame/geometry structures; platform-native geometry variants, material-to-texture binding, non-D3D9 TXD raster layouts, COL collision meshes, IFP animation clips and GPU resource creation are not implemented yet.

## Next importer milestones

1. Add binary fixtures and parser tests for valid and malformed IMG archives.
1. Add binary fixtures and parser tests for valid and malformed IMG and DFF assets.
2. Add RenderWare material/texture binding and support additional DFF platform variants.
3. Parse TXD dictionaries and convert supported raster formats to GPU upload data.
4. Parse COL collision data and expose broad-phase bounds.
5. Parse IFP animation hierarchy and keyframes; validate WMOTR1 skeleton compatibility.
6. Extend IDE/IPL parsing to all record types and connect it to the asset catalog and region streamer.
7. Upload decoded meshes on the GL thread and render streamed world regions with memory budgets and LOD selection.

## Safety and robustness requirements

- Every binary read must be bounds-checked before access.
- File offsets and lengths must use 64-bit arithmetic until validated.
- Untrusted asset files must not be able to request unbounded allocations or recursive nesting.
- GPU upload and Android GL object creation must occur on the GL render thread.
- Asset conversion should happen offline or on worker threads, not inside the frame callback.
