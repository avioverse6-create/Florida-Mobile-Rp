#include "asset_catalog.h"

#include <algorithm>
#include <cctype>

namespace florida::assets {

std::string AssetCatalog::normalize(std::string_view value) {
    std::string result(value);
    std::replace(result.begin(), result.end(), '\\', '/');
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    const auto slash = result.find_last_of('/');
    if (slash != std::string::npos) result.erase(0U, slash + 1U);
    return result;
}

void AssetCatalog::indexArchive(std::string archiveName, const ImgArchive& archive) {
    for (const auto& entry : archive.entries()) {
        const auto key = normalize(entry.name);
        if (key.empty()) continue;
        files_.try_emplace(key, AssetLocation{
            archiveName, entry.name, entry.offsetBytes, entry.sizeBytes
        });
    }
}

ModelAssetPair AssetCatalog::resolve(const world::ModelDefinition& model) const {
    ModelAssetPair result;
    const auto dff = files_.find(normalize(model.modelName + ".dff"));
    if (dff != files_.end()) {
        result.geometry = dff->second;
        result.hasGeometry = true;
    }
    const auto txd = files_.find(normalize(model.textureName + ".txd"));
    if (txd != files_.end()) {
        result.textureDictionary = txd->second;
        result.hasTextureDictionary = true;
    }
    return result;
}

} // namespace florida::assets
