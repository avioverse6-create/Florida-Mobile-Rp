#pragma once

#include "img_archive.h"
#include "world_database.h"

#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace florida::assets {

struct AssetLocation {
    std::string archiveName;
    std::string entryName;
    std::uint64_t offsetBytes = 0;
    std::uint64_t sizeBytes = 0;
};

struct ModelAssetPair {
    AssetLocation geometry;
    AssetLocation textureDictionary;
    bool hasGeometry = false;
    bool hasTextureDictionary = false;
};

class AssetCatalog {
public:
    void indexArchive(std::string archiveName, const ImgArchive& archive);
    ModelAssetPair resolve(const world::ModelDefinition& model) const;
    std::size_t indexedFileCount() const { return files_.size(); }

private:
    std::unordered_map<std::string, AssetLocation> files_;
    static std::string normalize(std::string_view value);
};

} // namespace florida::assets
