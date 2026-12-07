#pragma once

#include "archive_store.h"
#include "world_asset_resolver.h"

#include <android/asset_manager.h>

#include <cstddef>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace florida::platform {

struct GameDataLoadReport {
    std::size_t archivesLoaded = 0;
    std::size_t ideFilesParsed = 0;
    std::size_t iplFilesParsed = 0;
    std::size_t modelDefinitions = 0;
    std::size_t placements = 0;
    std::vector<std::string> warnings;
};

// Loads a manifest and its data from APK assets. Game files are packaged in
// the application; this class never reads user-managed external storage.
class AndroidGameData {
public:
    bool load(AAssetManager* manager,GameDataLoadReport& report,
              std::string* error = nullptr);
    bool ready() const { return ready_; }

    const assets::ArchiveStore& archives() const { return archives_; }
    const world::WorldDatabase& database() const { return database_; }
    const world::WorldStreamer& streamer() const { return streamer_; }
    const world::WorldAssetResolver& resolver() const { return resolver_; }
    std::span<const std::byte> radarAtlasRgba() const { return radarAtlasRgba_; }
    std::uint32_t radarAtlasWidth() const { return radarAtlasWidth_; }
    std::uint32_t radarAtlasHeight() const { return radarAtlasHeight_; }

private:
    assets::ArchiveStore archives_;
    world::WorldDatabase database_;
    world::WorldStreamer streamer_;
    world::WorldAssetResolver resolver_;
    std::vector<std::byte> radarAtlasRgba_;
    std::uint32_t radarAtlasWidth_ = 0;
    std::uint32_t radarAtlasHeight_ = 0;
    bool ready_ = false;
};

} // namespace florida::platform
