#include "android_game_data.h"

#include <android/asset_manager.h>

#include <algorithm>
#include <cstdint>
#include <limits>
#include <sstream>
#include <string_view>
#include <utility>

namespace florida::platform {
namespace {
constexpr char kManifestPath[]="florida/data_manifest.txt";
constexpr std::uint64_t kMaxManifestBytes=4ULL*1024ULL*1024ULL;
constexpr std::uint64_t kMaxTextAssetBytes=64ULL*1024ULL*1024ULL;
constexpr std::uint64_t kMaxArchiveBytes=3ULL*1024ULL*1024ULL*1024ULL;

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
    std::vector<std::string> archives,ideFiles,iplFiles;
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
        else report.warnings.push_back("Unknown manifest asset type: "+type);
    }

    for(const auto& path:archives) {
        std::vector<std::byte> bytes;
        std::string assetError;
        if(!readAsset(manager,path,kMaxArchiveBytes,bytes,&assetError)) {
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
        if(database_.parseIpl(asText(bytes),{},parseReport))
            ++report.iplFilesParsed;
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
