#include "archive_store.h"

#include <algorithm>
#include <cctype>
#include <utility>

namespace florida::assets {

std::string ArchiveStore::normalize(std::string_view value) {
    std::string result(value);
    std::replace(result.begin(),result.end(),'\\','/');
    std::transform(result.begin(),result.end(),result.begin(),
        [](unsigned char c){return static_cast<char>(std::tolower(c));});
    return result;
}

bool ArchiveStore::addArchive(std::string archiveName,std::vector<std::byte> bytes,
    ArchiveStoreReport* report,std::string* error) {
    const auto key=normalize(archiveName);
    if(key.empty()) {
        if(error)*error="Archive name is empty";
        return false;
    }
    if(archives_.find(key)!=archives_.end()) {
        if(error)*error="Archive name is already registered";
        return false;
    }
    auto stored=std::make_unique<StoredArchive>();
    stored->bytes=std::move(bytes);
    if(!stored->index.open(stored->bytes,error)) {
        ++report_.rejectedArchives;
        report_.warnings.push_back("Rejected archive "+archiveName+
            (error&& !error->empty()?": "+*error:std::string{}));
        if(report)*report=report_;
        return false;
    }
    const auto before=catalog_.indexedFileCount();
    catalog_.indexArchive(archiveName,stored->index);
    const auto after=catalog_.indexedFileCount();
    const auto indexed=after-before;
    report_.duplicateNames+=stored->index.entries().size()-indexed;
    report_.filesIndexed+=indexed;
    archives_.emplace(key,std::move(stored));
    ++report_.archivesOpened;
    if(report)*report=report_;
    return true;
}

std::span<const std::byte> ArchiveStore::read(const AssetLocation& location) const {
    const auto found=archives_.find(normalize(location.archiveName));
    if(found==archives_.end())return {};
    const auto& bytes=found->second->bytes;
    if(location.offsetBytes>bytes.size()||
       location.sizeBytes>bytes.size()-location.offsetBytes)return {};
    return std::span<const std::byte>(bytes).subspan(
        static_cast<std::size_t>(location.offsetBytes),
        static_cast<std::size_t>(location.sizeBytes));
}

std::span<const std::byte> ArchiveStore::readEntry(
    const std::string& archiveName,const std::string& entryName) const {
    const auto found=archives_.find(normalize(archiveName));
    if(found==archives_.end())return {};
    for(const auto& entry:found->second->index.entries()) {
        if(normalize(entry.name)==normalize(entryName))
            return found->second->index.data(entry);
    }
    return {};
}

void ArchiveStore::clear() {
    archives_.clear();
    catalog_=AssetCatalog{};
    report_={};
}

} // namespace florida::assets
