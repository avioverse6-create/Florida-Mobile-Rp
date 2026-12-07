#include "world_asset_resolver.h"

#include <utility>

namespace florida::world {

WorldAssetReport WorldAssetResolver::rebuild(
    const WorldDatabase& database, const assets::AssetCatalog& catalog) {
    assets_.clear();
    report_ = {};
    const auto& placements = database.placements();
    assets_.reserve(placements.size());
    report_.totalPlacements = placements.size();

    for (std::size_t i = 0; i < placements.size(); ++i) {
        const auto& placement = placements[i];
        PlacementAsset item;
        item.placementIndex = i;
        item.modelId = placement.modelId;

        if (const auto* definition = database.findModel(placement.modelId)) {
            item.hasDefinition = true;
            ++report_.resolvedDefinitions;
            item.files = catalog.resolve(*definition);
            if (item.files.hasGeometry) ++report_.geometryFilesFound;
            if (item.files.hasTextureDictionary)
                ++report_.textureDictionariesFound;
            if (!item.files.hasGeometry || !item.files.hasTextureDictionary)
                ++report_.incompleteAssets;
        } else {
            ++report_.missingDefinitions;
            ++report_.incompleteAssets;
        }
        assets_.push_back(std::move(item));
    }
    return report_;
}

std::vector<PlacementAsset> WorldAssetResolver::visibleAssets(
    const WorldStreamer& streamer, float cameraX, float cameraY,
    float maxDistance, std::size_t maxPlacements) const {
    const auto indices = streamer.visiblePlacements(
        cameraX, cameraY, maxDistance, maxPlacements);
    std::vector<PlacementAsset> visible;
    visible.reserve(indices.size());
    for (const auto index : indices) {
        if (index < assets_.size()) visible.push_back(assets_[index]);
    }
    return visible;
}

std::size_t WorldAssetResolver::requestVisibleModels(
    const WorldStreamer& streamer,float cameraX,float cameraY,
    assets::ModelCache& cache,float maxDistance,std::size_t maxPlacements) const {
    const auto visible=visibleAssets(streamer,cameraX,cameraY,maxDistance,maxPlacements);
    std::size_t queued=0;
    for(const auto& item:visible) {
        if(!item.hasDefinition||!item.files.hasGeometry||item.modelId<0)continue;
        if(cache.request(static_cast<std::uint64_t>(item.modelId),item.files))++queued;
    }
    return queued;
}

} // namespace florida::world
