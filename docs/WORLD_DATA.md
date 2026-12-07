# World data and asset resolution

Implemented native foundation:

- IDE parser for common `objs` and `tobj` model definitions.
- IPL parser for `inst` placements, including position and quaternion rotation.
- World database lookup by model ID.
- Spatial region index that groups placements into configurable grid cells and returns nearby region contents around the camera.
- IMG archive catalog that indexes DFF/TXD filenames and resolves each IDE model definition to its matching geometry and texture dictionary entries.

This is not yet a full GTA world importer. IDE/IPL contain additional section variants and format edge cases; the parser currently focuses on common object-definition and instance-placement records. The catalog resolves archive locations but does not decode DFF geometry or TXD pixels, load collisions, upload GPU resources, or render objects.

Next work:
1. Add robust support for all required IDE/IPL section variants and LOD references.
2. Parse IPL `cull`, `path`, `grge`, `enex`, `pick` and related sections as needed.
3. Decode DFF geometry and TXD raster formats into renderer-ready data.
4. Add COL collision and IFP animation decoders.
5. Connect region visibility to asynchronous asset loading and GPU upload.
