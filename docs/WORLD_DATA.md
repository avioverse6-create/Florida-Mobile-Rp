# World data and streaming

Implemented native foundation:

- IDE parser for common `objs` and `tobj` model definitions.
- IPL parser for `inst` placements, including position and quaternion rotation.
- World database lookup by model ID.
- Spatial region index that groups placements into configurable grid cells and returns nearby region contents around the camera.

This is not yet a full GTA world importer. IDE/IPL contain additional section variants and format edge cases; the parser currently focuses on the common object-definition and instance-placement records. It does not load model files, resolve all LOD relationships, create collision data, or render objects.

Next work:
1. Add robust support for all required IDE/IPL section variants and LOD references.
2. Parse IPL `cull`, `path`, `grge`, `enex`, `pick` and related sections as needed.
3. Build an asset manifest that resolves model and texture names to IMG archive entries.
4. Connect region visibility to asynchronous asset loading and GPU upload.
