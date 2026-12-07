#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace florida::assets {

struct ColSphere {
    std::array<float, 3> center{};
    float radius = 0.0F;
    std::uint8_t surface = 0;
};
struct ColBox {
    std::array<float, 3> minimum{};
    std::array<float, 3> maximum{};
    std::uint8_t surface = 0;
};
struct ColTriangle {
    std::uint16_t a = 0, b = 0, c = 0;
    std::uint8_t surface = 0;
};
struct ColModel {
    std::string name;
    std::uint32_t version = 0;
    std::array<float, 3> boundsMinimum{};
    std::array<float, 3> boundsMaximum{};
    std::vector<ColSphere> spheres;
    std::vector<ColBox> boxes;
    std::vector<std::array<float, 3>> vertices;
    std::vector<ColTriangle> triangles;
};
struct ColDecodeReport {
    std::size_t models = 0;
    std::size_t vertices = 0;
    std::size_t triangles = 0;
    std::vector<std::string> warnings;
};

class ColDecoder {
public:
    bool decode(std::span<const std::byte> bytes, std::vector<ColModel>& models,
                ColDecodeReport& report, std::string* error = nullptr) const;
};

} // namespace florida::assets
