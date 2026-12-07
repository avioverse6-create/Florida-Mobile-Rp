#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <span>
#include <cstddef>
#include <unordered_map>
#include <vector>

namespace florida::world {

struct ModelDefinition {
    std::int32_t id = -1;
    std::string modelName;
    std::string textureName;
    std::string sourceFile;
    std::int32_t drawDistance = 0;
    bool timed = false;
};

struct ObjectPlacement {
    std::int32_t modelId = -1;
    std::string interior;
    float x = 0.0F;
    float y = 0.0F;
    float z = 0.0F;
    float rotationX = 0.0F;
    float rotationY = 0.0F;
    float rotationZ = 0.0F;
    float rotationW = 1.0F;
    std::uint8_t flags = 0;
    std::string sourceFile;
    std::int32_t sourceIndex = -1;
    std::int32_t lodIndex = -1;
    std::int32_t lodPlacementIndex = -1;
    std::int32_t lodParentIndex = -1;
    bool isLod = false;
};

struct WorldParseReport {
    std::size_t definitions = 0;
    std::size_t placements = 0;
    std::size_t skippedLines = 0;
    std::vector<std::string> warnings;
};

class WorldDatabase {
public:
    bool parseIde(std::string_view text, std::string_view source,
                  WorldParseReport& report);
    bool parseIpl(std::string_view text, std::string_view interior,
                  WorldParseReport& report,std::string_view source = {});
    bool parseBinaryIpl(std::span<const std::byte> bytes,std::string_view source,
                        WorldParseReport& report);
    void resolveLodLinks();

    const std::unordered_map<std::int32_t, ModelDefinition>& models() const {
        return models_;
    }
    const std::vector<ObjectPlacement>& placements() const { return placements_; }
    const ModelDefinition* findModel(std::int32_t id) const;

private:
    std::unordered_map<std::int32_t, ModelDefinition> models_;
    std::vector<ObjectPlacement> placements_;
};

} // namespace florida::world
