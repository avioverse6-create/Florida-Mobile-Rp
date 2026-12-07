#pragma once

#include "asset_catalog.h"
#include "img_archive.h"

#include <cstddef>
#include <memory>
#include <span>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace florida::assets {

struct ArchiveEntryView {
    std::string archiveName;
    std::string entryName;
    std::span<const std::byte> bytes;
};

struct ArchiveStoreReport {
    std::size_t archivesOpened = 0;
    std::size_t filesIndexed = 0;
    std::size_t duplicateNames = 0;
    std::size_t rejectedArchives = 0;
    std::vector<std::string> warnings;
};

// Owns archive bytes for the lifetime of every returned view. Add archives
// before handing views to worker jobs; clear() invalidates all outstanding views.
class ArchiveStore {
public:
    bool addArchive(std::string archiveName, std::vector<std::byte> bytes,
                    ArchiveStoreReport* report = nullptr,
                    std::string* error = nullptr);
    bool addArchiveView(std::string archiveName, std::span<const std::byte> bytes,
                        std::shared_ptr<void> backingOwner,
                        ArchiveStoreReport* report = nullptr,
                        std::string* error = nullptr);
    std::span<const std::byte> read(const AssetLocation& location) const;
    std::span<const std::byte> readEntry(const std::string& archiveName,
                                         const std::string& entryName) const;
    std::vector<ArchiveEntryView> entriesWithExtension(std::string_view extension) const;
    const AssetCatalog& catalog() const { return catalog_; }
    const ArchiveStoreReport& report() const { return report_; }
    void clear();

private:
    struct StoredArchive {
        std::vector<std::byte> ownedBytes;
        std::shared_ptr<void> externalOwner;
        std::span<const std::byte> bytes{};
        ImgArchive index;
    };
    std::unordered_map<std::string, std::unique_ptr<StoredArchive>> archives_;
    AssetCatalog catalog_;
    ArchiveStoreReport report_;
    static std::string normalize(std::string_view value);
};

} // namespace florida::assets
