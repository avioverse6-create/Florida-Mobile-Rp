#pragma once

#include "game_state.h"
#include "gles_model_cache.h"
#include "model_cache.h"
#include "world_database.h"
#include "world_streamer.h"
#include "world_asset_resolver.h"

#include <cstddef>
#include <cstdint>

namespace florida::render {

struct SceneRenderStats {
    std::size_t visiblePlacements = 0;
    std::size_t submittedPlacements = 0;
    std::size_t queuedModels = 0;
    std::size_t gpuUploads = 0;
};

// Minimal exterior-world submission path. It assumes world coordinates use
// Z-up and IPL placements use quaternion X/Y/Z/W. Call on the GLES thread.
class WorldSceneRenderer {
public:
    SceneRenderStats render(const world::WorldDatabase& database,
                            const world::WorldStreamer& streamer,
                            const world::WorldAssetResolver& assetResolver,
                            assets::ModelCache& cpuCache,
                            GlesModelCache& gpuCache,
                            const florida::CameraState& camera,
                            const florida::PlayerState& player,
                            int viewportWidth,int viewportHeight,
                            std::size_t uploadBudget = 2,
                            std::size_t placementBudget = 12000);
};

} // namespace florida::render
