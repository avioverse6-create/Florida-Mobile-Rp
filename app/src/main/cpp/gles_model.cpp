#include "gles_model.h"

#include <algorithm>
#include <unordered_map>

namespace florida::render {

bool GlesModel::upload(const assets::LoadedModel& source,std::string* error) {
    reset();
    if(source.vertices.empty()||source.indices.empty()) {
        if(error)*error="CPU model has no drawable geometry";
        return false;
    }

    std::size_t materialCount=source.materials.size();
    for(const auto& range:source.ranges)
        materialCount=std::max(materialCount,static_cast<std::size_t>(range.materialIndex)+1U);
    materialTints_.assign(materialCount,{1.0F,1.0F,1.0F});
    materialTextures_.assign(materialCount,0U);

    std::unordered_map<std::int32_t,GLuint> uploadedBySourceIndex;
    for(std::size_t i=0;i<source.materials.size();++i) {
        const auto& material=source.materials[i];
        materialTints_[i]=material.tint;
        const auto textureIndex=material.textureIndex;
        if(!material.textured||textureIndex<0||
           static_cast<std::size_t>(textureIndex)>=source.textures.size())continue;
        const auto existing=uploadedBySourceIndex.find(textureIndex);
        if(existing!=uploadedBySourceIndex.end()) {
            materialTextures_[i]=existing->second;
            continue;
        }
        const auto& textureSource=source.textures[static_cast<std::size_t>(textureIndex)];
        if(textureSource.rgba.empty())continue;
        auto texture=std::make_unique<GlesTexture>();
        std::string textureError;
        if(!texture->upload(textureSource,&textureError)) {
            if(error)*error="Texture '"+textureSource.name+"' upload failed: "+textureError;
            reset();
            return false;
        }
        const GLuint handle=texture->handle();
        textures_.push_back(std::move(texture));
        uploadedBySourceIndex.emplace(textureIndex,handle);
        materialTextures_[i]=handle;
    }

    if(!mesh_.upload(source.vertices,source.indices,source.ranges,error)) {
        reset();
        return false;
    }
    return true;
}

void GlesModel::draw(const std::array<float,16>& mvp) const {
    if(!ready())return;
    mesh_.drawMaterials(mvp,materialTints_,materialTextures_);
}

void GlesModel::reset() {
    mesh_.reset();
    materialTextures_.clear();
    materialTints_.clear();
    for(auto it=textures_.rbegin();it!=textures_.rend();++it)
        if(*it)(*it)->reset();
    textures_.clear();
}

} // namespace florida::render
