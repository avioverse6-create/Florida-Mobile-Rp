#include "gles_model_cache.h"

#include <algorithm>
#include <string>

namespace florida::render {

GlesModelCache::GlesModelCache(std::size_t maxResidentModels)
    : maxResidentModels_(std::max<std::size_t>(1,maxResidentModels)) {}

std::size_t GlesModelCache::processUploads(assets::ModelCache& cpuCache,
                                           std::size_t uploadBudget) {
    std::size_t uploaded=0;
    const auto completions=cpuCache.takeCompletions();
    for(const auto& completion:completions)
        if(completion.success&&models_.find(completion.modelKey)==models_.end())
            pendingUploads_.push_back(completion.modelKey);
    while(uploaded<uploadBudget&&!pendingUploads_.empty()) {
        const auto modelKey=pendingUploads_.front();
        pendingUploads_.pop_front();
        if(models_.find(modelKey)!=models_.end())continue;
        const auto cpuModel=cpuCache.find(modelKey);
        if(!cpuModel)continue;
        auto gpuModel=std::make_unique<GlesModel>();
        std::string error;
        if(!gpuModel->upload(*cpuModel,&error)) {
            ++uploadFailures_;
            continue;
        }
        models_.emplace(modelKey,
            Resident{std::move(gpuModel),++useCounter_});
        ++uploaded;
        evictIfNeeded();
    }
    return uploaded;
}

bool GlesModelCache::draw(std::uint64_t modelKey,
                          const std::array<float,16>& mvp) {
    const auto found=models_.find(modelKey);
    if(found==models_.end()||!found->second.model)return false;
    found->second.lastUse=++useCounter_;
    found->second.model->draw(mvp);
    return true;
}

void GlesModelCache::reset() {
    for(auto& item:models_)
        if(item.second.model)item.second.model->reset();
    models_.clear();
    pendingUploads_.clear();
    useCounter_=0;
}

void GlesModelCache::evictIfNeeded() {
    while(models_.size()>maxResidentModels_) {
        auto oldest=models_.end();
        for(auto it=models_.begin();it!=models_.end();++it)
            if(oldest==models_.end()||it->second.lastUse<oldest->second.lastUse)
                oldest=it;
        if(oldest==models_.end())break;
        if(oldest->second.model)oldest->second.model->reset();
        models_.erase(oldest);
    }
}

} // namespace florida::render
