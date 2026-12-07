#pragma once

#include "asset_catalog.h"
#include "world_database.h"
#include "world_streamer.h"
#include "model_cache.h"

#include <cstddef>
#include <vector>

namespace florida::world {

struct PlacementAsset {
    std::size_t placementIndex = 0;
    std::int32_t modelId = -1;
    assets::ModelAssetPair files;
    bool hasDefinition = false;
};

struct WorldAssetReport {
    std::size_t totalPlacements = 0;
    std::size_t resolvedDefinitions = 0;
    std::size_t missingDefinitions = 0;
    std::size_t geometryFilesFound = 0;
    std::size_t textureDictionariesFound = 0;
    std::size_t incompleteAssets = 0;
};

class WorldAssetResolver {
public:
    WorldAssetReport rebuild(const WorldDatabase& database,
                             const assets::AssetCatalog& catalog);
    std::vector<PlacementAsset> visibleAssets(
        const WorldStreamer& streamer, float cameraX, float cameraY,
        float maxDistance = 0.0F, std::size_t maxPlacements = 0U) const;
    std::size_t requestVisibleModels(const WorldStreamer& streamer,
                                     float cameraX, float cameraY,
                                     assets::ModelCache& cache,
                                     float maxDistance = 0.0F,
                                     std::size_t maxPlacements = 0U) const;
    const std::vector<PlacementAsset>& allAssets() const { return assets_; }
    const WorldAssetReport& report() const { return report_; }

private:
    std::vector<PlacementAsset> assets_;
    WorldAssetReport report_;
};

} // namespace florida::world
