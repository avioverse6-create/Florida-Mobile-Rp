#pragma once

#include "gles_model.h"
#include "model_cache.h"

#include <array>
#include <cstddef>
#include <deque>
#include <cstdint>
#include <memory>
#include <unordered_map>

namespace florida::render {

// Render-thread-only bridge from the asynchronous CPU cache to GLES resources.
// Call processUploads() and draw() only while the GLES context is current.
class GlesModelCache {
public:
    explicit GlesModelCache(std::size_t maxResidentModels = 96);
    ~GlesModelCache() = default;
    GlesModelCache(const GlesModelCache&) = delete;
    GlesModelCache& operator=(const GlesModelCache&) = delete;

    std::size_t processUploads(assets::ModelCache& cpuCache,
                               std::size_t uploadBudget = 2);
    bool draw(std::uint64_t modelKey,const std::array<float,16>& mvp);
    void reset();
    std::size_t residentCount() const { return models_.size(); }
    std::size_t uploadFailures() const { return uploadFailures_; }

private:
    struct Resident {
        std::unique_ptr<GlesModel> model;
        std::uint64_t lastUse = 0;
    };
    std::size_t maxResidentModels_;
    std::uint64_t useCounter_ = 0;
    std::size_t uploadFailures_ = 0;
    std::unordered_map<std::uint64_t,Resident> models_;
    std::deque<std::uint64_t> pendingUploads_;

    void evictIfNeeded();
};

} // namespace florida::render
