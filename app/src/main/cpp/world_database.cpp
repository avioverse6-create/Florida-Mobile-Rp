#include "world_database.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <sstream>
#include <cstring>
#include <cstdint>
#include <string>
#include <vector>

namespace florida::world {
namespace {

std::string trim(std::string value) {
    const auto first = value.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return {};
    const auto last = value.find_last_not_of(" \t\r\n");
    return value.substr(first, last - first + 1U);
}

std::vector<std::string> fields(std::string line) {
    const auto comment = line.find('#');
    if (comment != std::string::npos) line.resize(comment);
    for (char& ch : line) if (ch == ',') ch = ' ';
    std::istringstream stream(line);
    std::vector<std::string> out;
    std::string value;
    while (stream >> value) out.push_back(value);
    return out;
}

bool integer(const std::string& value, std::int32_t& out) {
    const auto* begin = value.data();
    const auto* end = begin + value.size();
    const auto result = std::from_chars(begin, end, out);
    return result.ec == std::errc{} && result.ptr == end;
}

bool number(const std::string& value, float& out) {
    char* end = nullptr;
    out = std::strtof(value.c_str(), &end);
    return end == value.c_str() + value.size() && std::isfinite(out);
}

bool parsePlacement(const std::vector<std::string>& f, std::string_view interior,
                    ObjectPlacement& p) {
    // IPL inst: id, model, interior, xyz, quaternion xyzw, lod index.
    if (f.size() < 11U || !integer(f[1], p.modelId)) return false;
    p.interior = interior.empty() ? f[2] : std::string(interior);
    if (!number(f[3], p.x) || !number(f[4], p.y) || !number(f[5], p.z) ||
        !number(f[6], p.rotationX) || !number(f[7], p.rotationY) ||
        !number(f[8], p.rotationZ) || !number(f[9], p.rotationW)) return false;
    if(f.size()>10U&&!integer(f[10],p.lodIndex))return false;
    return true;
}
}

bool WorldDatabase::parseIde(std::string_view text, std::string_view source,
                             WorldParseReport& report) {
    std::istringstream input{std::string(text)};
    std::string line;
    std::string section;
    std::size_t added = 0;
    while (std::getline(input, line)) {
        line = trim(std::move(line));
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == '\'') continue;
        if (line == "end") { section.clear(); continue; }
        if (section.empty()) {
            section = line;
            continue;
        }
        const auto f = fields(line);
        if (f.empty()) continue;
        // Common IDE object records: id, model, txd, [draw distance], [flags].
        if (section == "objs" || section == "tobj") {
            ModelDefinition model;
            if (f.size() < 3U || !integer(f[0], model.id)) {
                ++report.skippedLines;
                continue;
            }
            model.modelName = f[1];
            model.textureName = f[2];
            model.sourceFile = std::string(source);
            if (f.size() > 3U) {
                if (!integer(f[3], model.drawDistance)) {
                    ++report.skippedLines;
                    continue;
                }
            }
            model.timed = section == "tobj";
            models_[model.id] = std::move(model);
            ++added;
        }
    }
    report.definitions += added;
    return added > 0U;
}

bool WorldDatabase::parseIpl(std::string_view text, std::string_view interior,
                             WorldParseReport& report,std::string_view source) {
    std::istringstream input{std::string(text)};
    std::string line;
    std::string section;
    std::size_t added = 0;
    std::int32_t instanceIndex=0;
    while (std::getline(input, line)) {
        line = trim(std::move(line));
        if (line.empty() || line[0] == '#') continue;
        if (line[0] == '\'') continue;
        if (line == "end") { section.clear(); continue; }
        if (section.empty()) {
            section = line;
            continue;
        }
        if (section != "inst") continue;
        const auto f = fields(line);
        const std::int32_t currentIndex=instanceIndex++;
        ObjectPlacement placement;
        if (!parsePlacement(f, interior, placement)) {
            ++report.skippedLines;
            continue;
        }
        placement.sourceFile=std::string(source);
        placement.sourceIndex=currentIndex;
        placements_.push_back(std::move(placement));
        ++added;
    }
    report.placements += added;
    return added > 0U;
}


bool WorldDatabase::parseBinaryIpl(std::span<const std::byte> bytes,
    std::string_view source,WorldParseReport& report) {
    constexpr std::size_t kHeaderSize=76U;
    constexpr std::size_t kInstanceSize=40U;
    constexpr std::uint32_t kMaxInstances=5'000'000U;
    if(bytes.size()<kHeaderSize||
       std::memcmp(bytes.data(),"bnry",4U)!=0) {
        report.warnings.push_back("Skipped non-binary or truncated IPL: "+std::string(source));
        return false;
    }
    const auto readU32=[&](std::size_t offset,std::uint32_t& value)->bool {
        if(offset>bytes.size()||bytes.size()-offset<4U)return false;
        std::memcpy(&value,bytes.data()+offset,4U);
        return true;
    };
    std::uint32_t instanceCount=0,instanceOffset=0;
    if(!readU32(4U,instanceCount)||!readU32(28U,instanceOffset)||
       instanceCount>kMaxInstances||instanceOffset<kHeaderSize||
       instanceOffset>bytes.size()||
       static_cast<std::uint64_t>(instanceCount)*kInstanceSize>
           static_cast<std::uint64_t>(bytes.size()-instanceOffset)) {
        report.warnings.push_back("Invalid binary IPL instance table: "+std::string(source));
        return false;
    }
    std::size_t added=0;
    for(std::uint32_t i=0;i<instanceCount;++i) {
        const std::size_t base=static_cast<std::size_t>(instanceOffset)+
            static_cast<std::size_t>(i)*kInstanceSize;
        float values[7]{};
        std::int32_t modelId=-1,interior=0,lod=-1;
        std::memcpy(values,bytes.data()+base,sizeof(values));
        std::memcpy(&modelId,bytes.data()+base+28U,4U);
        std::memcpy(&interior,bytes.data()+base+32U,4U);
        std::memcpy(&lod,bytes.data()+base+36U,4U);
        bool valid=modelId>=0;
        for(float value:values)valid=valid&&std::isfinite(value);
        if(!valid) {
            ++report.skippedLines;
            continue;
        }
        ObjectPlacement p;
        p.modelId=modelId;
        p.sourceFile=std::string(source);
        p.sourceIndex=static_cast<std::int32_t>(i);
        p.lodIndex=lod;
        if(interior!=0)p.interior=std::to_string(interior);
        p.x=values[0];p.y=values[1];p.z=values[2];
        p.rotationX=values[3];p.rotationY=values[4];
        p.rotationZ=values[5];p.rotationW=values[6];
        p.flags=static_cast<std::uint8_t>(lod<0?0:1);
        placements_.push_back(std::move(p));
        ++added;
    }
    report.placements+=added;
    return added>0U;
}


void WorldDatabase::resolveLodLinks() {
    std::unordered_map<std::string,std::size_t> bySourceIndex;
    bySourceIndex.reserve(placements_.size());
    for(std::size_t i=0;i<placements_.size();++i) {
        const auto& p=placements_[i];
        if(p.sourceFile.empty()||p.sourceIndex<0)continue;
        bySourceIndex[p.sourceFile+"#"+std::to_string(p.sourceIndex)]=i;
    }
    for(std::size_t i=0;i<placements_.size();++i) {
        auto& parent=placements_[i];
        if(parent.lodIndex<0||parent.sourceFile.empty())continue;
        const auto found=bySourceIndex.find(
            parent.sourceFile+"#"+std::to_string(parent.lodIndex));
        if(found==bySourceIndex.end()||found->second==i)continue;
        parent.lodPlacementIndex=static_cast<std::int32_t>(found->second);
        auto& lod=placements_[found->second];
        lod.isLod=true;
        lod.lodParentIndex=static_cast<std::int32_t>(i);
    }
}

const ModelDefinition* WorldDatabase::findModel(std::int32_t id) const {
    const auto found = models_.find(id);
    return found == models_.end() ? nullptr : &found->second;
}

} // namespace florida::world
