#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace florida::assets {

struct ImgEntry {
    std::string name;
    std::uint64_t offsetBytes = 0;
    std::uint64_t sizeBytes = 0;
};

enum class ImgFormat { Ver1, Ver2 };

class ImgArchive {
public:
    bool open(std::span<const std::byte> bytes, std::string* error = nullptr);
    const std::vector<ImgEntry>& entries() const { return entries_; }
    ImgFormat format() const { return format_; }
    std::span<const std::byte> data(const ImgEntry& entry) const;

private:
    std::span<const std::byte> bytes_{};
    std::vector<ImgEntry> entries_{};
    ImgFormat format_ = ImgFormat::Ver2;
};

} // namespace florida::assets
