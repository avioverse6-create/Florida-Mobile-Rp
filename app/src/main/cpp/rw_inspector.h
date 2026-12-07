#pragma once

#include "rw_chunk_reader.h"

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>

namespace florida::assets {

struct RwInspection {
    std::uint32_t clumps = 0;
    std::uint32_t frameLists = 0;
    std::uint32_t geometries = 0;
    std::uint32_t atomics = 0;
    std::uint32_t materials = 0;
    std::uint32_t textures = 0;
    std::size_t chunkCount = 0;
    bool looksLikeDff = false;
};

class RwInspector {
public:
    bool inspect(std::span<const std::byte> bytes, RwInspection& result,
                 std::string* error = nullptr) const;
};

} // namespace florida::assets
