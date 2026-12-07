#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace florida::assets {

struct RwChunk {
    std::uint32_t type = 0;
    std::uint32_t version = 0;
    std::size_t headerOffset = 0;
    std::size_t payloadOffset = 0;
    std::size_t payloadSize = 0;
    std::vector<RwChunk> children{};
};

class RwChunkReader {
public:
    bool parse(std::span<const std::byte> bytes, std::vector<RwChunk>& roots,
               std::string* error = nullptr) const;

private:
    bool parseRange(std::span<const std::byte> bytes, std::size_t begin,
                    std::size_t end, unsigned depth, std::vector<RwChunk>& out,
                    std::string* error) const;
};

} // namespace florida::assets
