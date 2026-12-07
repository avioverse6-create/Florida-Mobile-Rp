#include "material_resolver.h"

#include <algorithm>
#include <cctype>
#include <unordered_map>

namespace florida::assets {
namespace {
std::string key(std::string value) {
    std::replace(value.begin(),value.end(),'\\\\','/');
    const auto slash=value.find_last_of('/');
    if(slash!=std::string::npos)value.erase(0,slash+1);
    const auto dot=value.find_last_of('.');
    if(dot!=std::string::npos)value.resize(dot);
    std::transform(value.begin(),value.end(),value.begin(),
        [](unsigned char c){return static_cast<char>(std::tolower(c));});
    return value;
}
}
bool MaterialResolver::resolve(const DffGeometry& geometry,
    const std::vector<TxdTexture>& dictionary,
    std::vector<ResolvedMaterial>& output,MaterialResolveReport& report,
    std::string* error) const {
    output.clear();report={};
    if(geometry.materials.size()>65536U) {
        if(error)*error="Material list exceeds resolver safety limit";
        return false;
    }
    std::unordered_map<std::string,std::size_t> lookup;
    lookup.reserve(dictionary.size());
    for(std::size_t i=0;i<dictionary.size();++i) {
        const auto normalized=key(dictionary[i].name);
        if(!normalized.empty()) lookup.try_emplace(normalized,i);
    }
    output.reserve(geometry.materials.size());
    for(std::size_t i=0;i<geometry.materials.size();++i) {
        const auto& source=geometry.materials[i];
        ResolvedMaterial resolved;
        for(std::size_t c=0;c<3U;++c)
            resolved.tint[c]=static_cast<float>(source.color[c])/255.0F;
        resolved.textured=source.textured;
        if(source.textured&&!source.textureName.empty()) {
            const auto found=lookup.find(key(source.textureName));
            if(found!=lookup.end()) {
                resolved.textureIndex=static_cast<std::int32_t>(found->second);
                ++report.textureMatches;
            } else {
                ++report.missingTextures;
                report.warnings.push_back("Material "+std::to_string(i)+
                    " texture not found in TXD: "+source.textureName);
            }
        } else if(source.textured) {
            ++report.missingTextures;
            report.warnings.push_back("Textured material "+std::to_string(i)+
                " has no texture name");
        }
        if(!source.maskName.empty()) {
            const auto found=lookup.find(key(source.maskName));
            if(found!=lookup.end()) {
                resolved.maskTextureIndex=static_cast<std::int32_t>(found->second);
                ++report.maskMatches;
            } else {
                report.warnings.push_back("Material "+std::to_string(i)+
                    " mask not found in TXD: "+source.maskName);
            }
        }
        output.push_back(resolved);
    }
    report.materialCount=output.size();
    return true;
}
} // namespace florida::assets
