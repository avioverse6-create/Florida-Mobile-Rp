#include "img_archive.h"

#include <algorithm>
#include <cstring>
#include <limits>

namespace florida::assets {
namespace {
constexpr std::uint64_t kSectorBytes = 2048U;
constexpr std::size_t kEntryBytes = 32U;
constexpr std::size_t kNameBytes = 24U;

std::uint32_t readU32(const std::byte* p) {
    return static_cast<std::uint32_t>(std::to_integer<unsigned char>(p[0]))
         | (static_cast<std::uint32_t>(std::to_integer<unsigned char>(p[1])) << 8U)
         | (static_cast<std::uint32_t>(std::to_integer<unsigned char>(p[2])) << 16U)
         | (static_cast<std::uint32_t>(std::to_integer<unsigned char>(p[3])) << 24U);
}
}

bool ImgArchive::open(std::span<const std::byte> bytes, std::string* error) {
    entries_.clear();
    bytes_ = {};
    auto fail = [&](const char* message) {
        if (error) *error = message;
        return false;
    };

    if (bytes.size() < 8U) return fail("IMG header is truncated");
    const char* magic = reinterpret_cast<const char*>(bytes.data());
    if (std::memcmp(magic, "VER2", 4U) == 0) {
        format_ = ImgFormat::Ver2;
    } else if (std::memcmp(magic, "VER1", 4U) == 0) {
        format_ = ImgFormat::Ver1;
    } else {
        return fail("Unsupported IMG archive signature");
    }

    const std::uint32_t count = readU32(bytes.data() + 4U);
    if (count > (bytes.size() - 8U) / kEntryBytes)
        return fail("IMG directory exceeds archive bounds");

    entries_.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        const std::byte* record = bytes.data() + 8U + static_cast<std::size_t>(i) * kEntryBytes;
        const std::uint64_t offsetUnits = readU32(record);
        const std::uint64_t sizeUnits = readU32(record + 4U);
        const char* rawName = reinterpret_cast<const char*>(record + 8U);
        const auto end = std::find(rawName, rawName + kNameBytes, '\0');
        std::string name(rawName, end);
        if (name.empty()) return fail("IMG directory contains an empty filename");

        const std::uint64_t offset = format_ == ImgFormat::Ver2
            ? offsetUnits * kSectorBytes : offsetUnits;
        const std::uint64_t size = format_ == ImgFormat::Ver2
            ? sizeUnits * kSectorBytes : sizeUnits;
        if (offset > bytes.size() || size > bytes.size() - offset)
            return fail("IMG entry points outside archive bounds");
        entries_.push_back({std::move(name), offset, size});
    }

    bytes_ = bytes;
    return true;
}

std::span<const std::byte> ImgArchive::data(const ImgEntry& entry) const {
    if (entry.offsetBytes > bytes_.size() ||
        entry.sizeBytes > bytes_.size() - entry.offsetBytes) return {};
    return bytes_.subspan(static_cast<std::size_t>(entry.offsetBytes),
                          static_cast<std::size_t>(entry.sizeBytes));
}

} // namespace florida::assets
