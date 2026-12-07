#include "model_cache.h"

#include <algorithm>
#include <exception>
#include <utility>

namespace florida::assets {

ModelCache::ModelCache(const ArchiveStore& archives,std::size_t workerCount,
                       std::size_t maxReadyModels)
    : archives_(archives),maxReadyModels_(std::max<std::size_t>(1,maxReadyModels)) {
    workerCount=std::clamp<std::size_t>(workerCount,1,8);
    workers_.reserve(workerCount);
    for(std::size_t i=0;i<workerCount;++i)
        workers_.emplace_back(&ModelCache::workerLoop,this);
}

ModelCache::~ModelCache() { shutdown(); }

bool ModelCache::request(std::uint64_t modelKey,const ModelAssetPair& files) {
    std::lock_guard lock(mutex_);
    if(stopping_||jobs_.size()>=1024U||!files.hasGeometry)return false;
    auto found=entries_.find(modelKey);
    if(found!=entries_.end()) {
        if(found->second.state!=ModelCacheState::Failed)return false;
        found->second=Entry{};
        found->second.lastUse=++useCounter_;
    } else {
        auto [insertedIt,inserted]=entries_.emplace(modelKey,Entry{});
        if(!inserted)return false;
        insertedIt->second.lastUse=++useCounter_;
    }
    jobs_.push_back({modelKey,files});
    wake_.notify_one();
    return true;
}

std::shared_ptr<const LoadedModel> ModelCache::find(std::uint64_t modelKey) {
    std::lock_guard lock(mutex_);
    const auto found=entries_.find(modelKey);
    if(found==entries_.end()||found->second.state!=ModelCacheState::Ready)return {};
    found->second.lastUse=++useCounter_;
    return found->second.model;
}

std::vector<ModelCompletion> ModelCache::takeCompletions() {
    std::lock_guard lock(mutex_);
    std::vector<ModelCompletion> result;
    result.swap(completions_);
    return result;
}

ModelCacheStats ModelCache::stats() const {
    std::lock_guard lock(mutex_);
    ModelCacheStats result;
    result.queued=jobs_.size();
    result.cacheEvictions=evictions_;
    for(const auto& item:entries_) {
        switch(item.second.state) {
            case ModelCacheState::Loading: ++result.loading; break;
            case ModelCacheState::Ready: ++result.ready; break;
            case ModelCacheState::Failed: ++result.failed; break;
        }
    }
    return result;
}

void ModelCache::shutdown() {
    {
        std::lock_guard lock(mutex_);
        if(stopping_&&workers_.empty())return;
        stopping_=true;
    }
    wake_.notify_all();
    for(auto& worker:workers_)if(worker.joinable())worker.join();
    workers_.clear();
}

void ModelCache::workerLoop() {
    ModelAssetLoader loader;
    for(;;) {
        Job job{};
        {
            std::unique_lock lock(mutex_);
            wake_.wait(lock,[this]{return stopping_||!jobs_.empty();});
            if(stopping_&&jobs_.empty())return;
            job=std::move(jobs_.front());
            jobs_.pop_front();
        }

        auto model=std::make_shared<LoadedModel>();
        ModelLoadReport report;
        std::string error;
        bool ok=false;
        try {
            ok=loader.load(job.files,archives_,*model,report,&error);
            if(ok&&!report.meshBuilt) {
                ok=false;
                error="Model decoded but contains no drawable mesh";
            }
        } catch(const std::exception& exception) {
            error=std::string("Model worker exception: ")+exception.what();
        } catch(...) {
            error="Unknown exception while importing model";
        }

        std::lock_guard lock(mutex_);
        const auto found=entries_.find(job.key);
        if(found==entries_.end())continue;
        if(ok) {
            found->second.state=ModelCacheState::Ready;
            found->second.model=std::move(model);
            found->second.lastUse=++useCounter_;
        } else {
            found->second.state=ModelCacheState::Failed;
            found->second.error=error.empty()?"Unknown model import failure":error;
        }
        completions_.push_back({job.key,ok,ok?std::string{}:found->second.error});
        evictReadyLocked();
    }
}

void ModelCache::evictReadyLocked() {
    std::size_t ready=0;
    for(const auto& item:entries_)
        if(item.second.state==ModelCacheState::Ready)++ready;
    while(ready>maxReadyModels_) {
        auto oldest=entries_.end();
        for(auto it=entries_.begin();it!=entries_.end();++it) {
            if(it->second.state!=ModelCacheState::Ready)continue;
            if(oldest==entries_.end()||it->second.lastUse<oldest->second.lastUse)
                oldest=it;
        }
        if(oldest==entries_.end())break;
        entries_.erase(oldest);
        --ready;
        ++evictions_;
    }
}

} // namespace florida::assets
