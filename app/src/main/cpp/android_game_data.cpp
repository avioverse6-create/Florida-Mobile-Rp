#include "android_game_data.h"

#include <android/asset_manager.h>

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <limits>
#include <sstream>
#include <span>
#include <string_view>
#include <memory>
#include <sys/mman.h>
#include <sys/types.h>
#include <unistd.h>
#include <utility>
#include <unordered_set>

namespace florida::platform {
namespace {
constexpr char kManifestPath[]="florida/data_manifest.txt";
constexpr std::uint64_t kMaxManifestBytes=4ULL*1024ULL*1024ULL;
constexpr std::uint64_t kMaxTextAssetBytes=64ULL*1024ULL*1024ULL;
constexpr std::uint64_t kMaxArchiveBytes=3ULL*1024ULL*1024ULL*1024ULL;
constexpr std::uint64_t kMaxBufferedArchiveBytes=512ULL*1024ULL*1024ULL;

bool readAsset(AAssetManager* manager,const std::string& path,
               std::uint64_t limit,std::vector<std::byte>& output,
               std::string* error) {
    AAsset* asset=AAssetManager_open(manager,path.c_str(),AASSET_MODE_STREAMING);
    if(!asset) {
        if(error)*error="APK asset not found: "+path;
        return false;
    }
    const auto closeAsset=[asset]{AAsset_close(asset);};
    const auto length=AAsset_getLength64(asset);
    if(length<0||static_cast<std::uint64_t>(length)>limit||
       static_cast<std::uint64_t>(length)>std::numeric_limits<std::size_t>::max()) {
        closeAsset();
        if(error)*error="APK asset exceeds the allowed size: "+path;
        return false;
    }
    output.clear();
    output.resize(static_cast<std::size_t>(length));
    std::size_t offset=0;
    while(offset<output.size()) {
        const auto remaining=output.size()-offset;
        const int request=static_cast<int>(std::min<std::size_t>(
            remaining,static_cast<std::size_t>(std::numeric_limits<int>::max())));
        const int count=AAsset_read(asset,output.data()+offset,static_cast<std::size_t>(request));
        if(count<=0) {
            closeAsset();
            output.clear();
            if(error)*error="Failed while reading APK asset: "+path;
            return false;
        }
        offset+=static_cast<std::size_t>(count);
    }
    closeAsset();
    return true;
}

struct MappedAsset {
    void* address = MAP_FAILED;
    std::size_t mappedLength = 0;
    std::span<const std::byte> bytes{};

    ~MappedAsset() {
        if(address!=MAP_FAILED&&mappedLength>0) munmap(address,mappedLength);
    }
};

std::shared_ptr<MappedAsset> mapUncompressedAsset(AAssetManager* manager,
    const std::string& path,std::uint64_t limit,std::string* error) {
    AAsset* asset=AAssetManager_open(manager,path.c_str(),AASSET_MODE_RANDOM);
    if(!asset) {
        if(error)*error="APK asset not found: "+path;
        return {};
    }
    off64_t start=0,length=0;
    const int fd=AAsset_openFileDescriptor64(asset,&start,&length);
    AAsset_close(asset);
    if(fd<0) {
        if(error)*error="Asset is compressed or cannot be memory-mapped: "+path;
        return {};
    }
    if(start<0||length<=0||static_cast<std::uint64_t>(length)>limit||
       static_cast<std::uint64_t>(length)>std::numeric_limits<std::size_t>::max()) {
        close(fd);
        if(error)*error="Mapped APK asset exceeds allowed size: "+path;
        return {};
    }
    const long pageSize=sysconf(_SC_PAGE_SIZE);
    if(pageSize<=0) {
        close(fd);
        if(error)*error="Unable to determine memory page size";
        return {};
    }
    const off64_t alignedStart=start-(start%pageSize);
    const std::size_t delta=static_cast<std::size_t>(start-alignedStart);
    const std::size_t payloadLength=static_cast<std::size_t>(length);
    if(payloadLength>std::numeric_limits<std::size_t>::max()-delta) {
        close(fd);
        if(error)*error="Mapped asset length overflow: "+path;
        return {};
    }
    const std::size_t mappedLength=delta+payloadLength;
    auto mapped=std::make_shared<MappedAsset>();
    void* address=mmap(nullptr,mappedLength,PROT_READ,MAP_PRIVATE,fd,
                       static_cast<off_t>(alignedStart));
    close(fd);
    if(address==MAP_FAILED) {
        if(error)*error="mmap failed for APK asset: "+path;
        return {};
    }
    mapped->address=address;
    mapped->mappedLength=mappedLength;
    mapped->bytes=std::span<const std::byte>(
        static_cast<const std::byte*>(address)+delta,payloadLength);
    return mapped;
}


struct DiscoveredFiles {
    std::vector<std::string> archives;
    std::vector<std::string> ide;
    std::vector<std::string> ipl;
    std::size_t visited = 0;
};

void scanAssetDirectory(AAssetManager* manager,const std::string& directory,
    unsigned depth,DiscoveredFiles& files) {
    constexpr unsigned kMaxDepth=16U;
    constexpr std::size_t kMaxFiles=100'000U;
    if(depth>kMaxDepth||files.visited>=kMaxFiles)return;
    AAssetDir* listing=AAssetManager_openDir(manager,directory.c_str());
    if(!listing)return;
    while(const char* item=AAssetDir_getNextFileName(listing)) {
        if(files.visited>=kMaxFiles)break;
        const std::string path=directory.empty()?item:directory+"/"+item;
        ++files.visited;
        AAsset* asset=AAssetManager_open(manager,path.c_str(),AASSET_MODE_UNKNOWN);
        if(asset) {
            AAsset_close(asset);
            const auto dot=path.find_last_of('.');
            if(dot==std::string::npos)continue;
            std::string extension=path.substr(dot);
            std::transform(extension.begin(),extension.end(),extension.begin(),
                [](unsigned char ch){return static_cast<char>(std::tolower(ch));});
            if(extension==".img")files.archives.push_back(path);
            else if(extension==".ide")files.ide.push_back(path);
            else if(extension==".ipl")files.ipl.push_back(path);
        } else {
            scanAssetDirectory(manager,path,depth+1U,files);
        }
    }
    AAssetDir_close(listing);
}

void appendUnique(std::vector<std::string>& destination,
    const std::vector<std::string>& source,std::unordered_set<std::string>& seen) {
    for(const auto& path:source)
        if(seen.insert(path).second)destination.push_back(path);
}

std::string asText(const std::vector<std::byte>& bytes) {
    if(bytes.empty())return {};
    return std::string(reinterpret_cast<const char*>(bytes.data()),bytes.size());
}
}

bool AndroidGameData::load(AAssetManager* manager,GameDataLoadReport& report,
                           std::string* error) {
    ready_=false;
    report={};
    if(!manager) {
        if(error)*error="Android AssetManager is unavailable";
        return false;
    }
    std::vector<std::byte> manifestBytes;
    if(!readAsset(manager,kManifestPath,kMaxManifestBytes,manifestBytes,error))
        return false;

    std::istringstream manifest(asText(manifestBytes));
    std::string line;
    std::vector<std::string> archives,ideFiles,iplFiles,scanRoots;
    while(std::getline(manifest,line)) {
        const auto first=line.find_first_not_of(" \t\r");
        if(first==std::string::npos||line[first]=='#')continue;
        std::istringstream fields(line.substr(first));
        std::string type,path,extra;
        if(!(fields>>type>>path)||(fields>>extra)) {
            report.warnings.push_back("Invalid manifest row: "+line);
            continue;
        }
        if(type=="img")archives.push_back(path);
        else if(type=="ide")ideFiles.push_back(path);
        else if(type=="ipl")iplFiles.push_back(path);
        else if(type=="scan")scanRoots.push_back(path);
        else report.warnings.push_back("Unknown manifest asset type: "+type);
    }


    DiscoveredFiles discovered;
    for(const auto& root:scanRoots)scanAssetDirectory(manager,root,0U,discovered);
    if(discovered.visited>=100'000U)
        report.warnings.push_back("Asset scan reached the 100,000-entry safety limit");
    std::unordered_set<std::string> seenArchives(archives.begin(),archives.end());
    std::unordered_set<std::string> seenIde(ideFiles.begin(),ideFiles.end());
    std::unordered_set<std::string> seenIpl(iplFiles.begin(),iplFiles.end());
    appendUnique(archives,discovered.archives,seenArchives);
    appendUnique(ideFiles,discovered.ide,seenIde);
    appendUnique(iplFiles,discovered.ipl,seenIpl);
    const auto byPath=[](const std::string& a,const std::string& b){return a<b;};
    std::sort(archives.begin(),archives.end(),[](const std::string& a,const std::string& b) {
        const auto rank=[](const std::string& path) {
            std::string lower=path;
            std::transform(lower.begin(),lower.end(),lower.begin(),
                [](unsigned char c){return static_cast<char>(std::tolower(c));});
            if(lower.find("gta3.img")!=std::string::npos)return 0;
            if(lower.find("gta_int.img")!=std::string::npos)return 1;
            if(lower.find("cutscene.img")!=std::string::npos)return 2;
            return 3;
        };
        const int ra=rank(a),rb=rank(b);
        return ra==rb?a<b:ra<rb;
    });
    std::sort(ideFiles.begin(),ideFiles.end(),byPath);
    std::sort(iplFiles.begin(),iplFiles.end(),byPath);
    for(const auto& path:archives) {
        std::string assetError;
        auto mapped=mapUncompressedAsset(manager,path,kMaxArchiveBytes,&assetError);
        if(mapped) {
            if(!archives_.addArchiveView(path,mapped->bytes,mapped,nullptr,&assetError))
                report.warnings.push_back("IMG rejected: "+path+": "+assetError);
            else ++report.archivesLoaded;
            continue;
        }
        // Keep compatibility with compressed assets, but prefer uncompressed
        // APK entries so large IMG archives can be paged by the OS on demand.
        std::vector<std::byte> bytes;
        if(!readAsset(manager,path,kMaxBufferedArchiveBytes,bytes,&assetError)) {
            report.warnings.push_back(assetError);
            continue;
        }
        if(!archives_.addArchive(path,std::move(bytes),nullptr,&assetError))
            report.warnings.push_back("IMG rejected: "+path+": "+assetError);
        else ++report.archivesLoaded;
    }

    world::WorldParseReport parseReport;
    for(const auto& path:ideFiles) {
        std::vector<std::byte> bytes;
        std::string assetError;
        if(!readAsset(manager,path,kMaxTextAssetBytes,bytes,&assetError)) {
            report.warnings.push_back(assetError);
            continue;
        }
        if(database_.parseIde(asText(bytes),path,parseReport))
            ++report.ideFilesParsed;
    }
    for(const auto& path:iplFiles) {
        std::vector<std::byte> bytes;
        std::string assetError;
        if(!readAsset(manager,path,kMaxTextAssetBytes,bytes,&assetError)) {
            report.warnings.push_back(assetError);
            continue;
        }
        if(bytes.size()>=4U&&std::memcmp(bytes.data(),"bnry",4U)==0) {
            if(database_.parseBinaryIpl(bytes,path,parseReport))
                ++report.iplFilesParsed;
        } else if(database_.parseIpl(asText(bytes),{},parseReport)) {
            ++report.iplFilesParsed;
        }
    }

    // Streaming map chunks are binary IPLs stored inside IMG archives.
    for(const auto& entry:archives_.entriesWithExtension(".ipl")) {
        if(entry.bytes.size()>=4U&&std::memcmp(entry.bytes.data(),"bnry",4U)==0)
            database_.parseBinaryIpl(entry.bytes,entry.archiveName+":"+entry.entryName,parseReport);
    }
    report.modelDefinitions=parseReport.definitions;
    report.placements=parseReport.placements;
    report.warnings.insert(report.warnings.end(),
        parseReport.warnings.begin(),parseReport.warnings.end());

    if(report.archivesLoaded==0||report.modelDefinitions==0||report.placements==0) {
        if(error)*error="Game data is incomplete: APK manifest must reference IMG, IDE and IPL files";
        return false;
    }
    streamer_.rebuild(database_.placements());
    resolver_.rebuild(database_,archives_.catalog());
    ready_=true;
    return true;
}

} // namespace florida::platform
