#pragma once

#include "model_asset_loader.h"

#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace florida::assets {

enum class ModelCacheState { Loading, Ready, Failed };

struct ModelCompletion {
    std::uint64_t modelKey = 0;
    bool success = false;
    std::string error;
};

struct ModelCacheStats {
    std::size_t queued = 0;
    std::size_t loading = 0;
    std::size_t ready = 0;
    std::size_t failed = 0;
    std::size_t cacheEvictions = 0;
};

// Thread-safe CPU model cache. The ArchiveStore must outlive this cache and
// must not be modified while worker threads are decoding its entry views.
// GPU upload is deliberately excluded and belongs on the GLES render thread.
class ModelCache {
public:
    explicit ModelCache(const ArchiveStore& archives,
                        std::size_t workerCount = 2,
                        std::size_t maxReadyModels = 128);
    ~ModelCache();
    ModelCache(const ModelCache&) = delete;
    ModelCache& operator=(const ModelCache&) = delete;

    bool request(std::uint64_t modelKey, const ModelAssetPair& files);
    std::shared_ptr<const LoadedModel> find(std::uint64_t modelKey);
    std::vector<ModelCompletion> takeCompletions();
    ModelCacheStats stats() const;
    void shutdown();

private:
    struct Job { std::uint64_t key; ModelAssetPair files; };
    struct Entry {
        ModelCacheState state = ModelCacheState::Loading;
        std::shared_ptr<LoadedModel> model;
        std::string error;
        std::uint64_t lastUse = 0;
    };

    const ArchiveStore& archives_;
    const std::size_t maxReadyModels_;
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::deque<Job> jobs_;
    std::unordered_map<std::uint64_t, Entry> entries_;
    std::vector<ModelCompletion> completions_;
    std::vector<std::thread> workers_;
    bool stopping_ = false;
    std::uint64_t useCounter_ = 0;
    std::size_t evictions_ = 0;

    void workerLoop();
    void evictReadyLocked();
};

} // namespace florida::assets
