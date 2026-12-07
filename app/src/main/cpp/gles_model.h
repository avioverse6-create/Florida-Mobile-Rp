#pragma once

#include "gles_mesh.h"
#include "gles_texture.h"
#include "model_asset_loader.h"

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

namespace florida::render {

// GPU-side counterpart of one CPU LoadedModel. Construct, upload, draw and
// reset only while the owning GLES context is current on this thread.
class GlesModel {
public:
    GlesModel() = default;
    ~GlesModel() = default;
    GlesModel(const GlesModel&) = delete;
    GlesModel& operator=(const GlesModel&) = delete;

    bool upload(const assets::LoadedModel& source,std::string* error = nullptr);
    void draw(const std::array<float,16>& mvp) const;
    void reset();
    bool ready() const { return mesh_.ready(); }
    std::size_t gpuTextureCount() const { return textures_.size(); }

private:
    GlesMesh mesh_;
    std::vector<std::unique_ptr<GlesTexture>> textures_;
    std::vector<std::array<float,3>> materialTints_;
    std::vector<GLuint> materialTextures_;
};

} // namespace florida::render
