#pragma once

#include "archive_store.h"
#include "dff_decoder.h"
#include "dff_mesh_builder.h"
#include "material_resolver.h"
#include "txd_decoder.h"

#include <string>
#include <vector>

namespace florida::assets {

struct LoadedModel {
    std::vector<DffFrame> frames;
    std::vector<DffGeometry> geometries;
    std::vector<DffAtomic> atomics;
    std::vector<TxdTexture> textures;
    std::vector<ResolvedMaterial> materials;
    std::vector<render::MeshVertex> vertices;
    std::vector<std::uint32_t> indices;
    std::vector<render::MeshRange> ranges;
    DffDecodeReport dffReport;
    TxdDecodeReport txdReport;
    MaterialResolveReport materialReport;
    render::MeshBuildReport meshReport;
};

struct ModelLoadReport {
    bool geometryDecoded = false;
    bool texturesDecoded = false;
    bool meshBuilt = false;
    std::vector<std::string> warnings;
};

// Synchronous CPU-side importer. Call from a worker thread; GPU upload must
// happen later on the thread owning the current GLES context.
class ModelAssetLoader {
public:
    bool load(const ModelAssetPair& files, const ArchiveStore& archives,
              LoadedModel& output, ModelLoadReport& report,
              std::string* error = nullptr) const;
};

} // namespace florida::assets
