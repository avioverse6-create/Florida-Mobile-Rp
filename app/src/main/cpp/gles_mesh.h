#pragma once

#include "dff_mesh_builder.h"

#include <GLES3/gl3.h>

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace florida::render {

// Owns OpenGL objects for one combined DFF mesh. All methods except reset()
// require the app's GLES context to be current on the calling thread.
class GlesMesh {
public:
    GlesMesh() = default;
    ~GlesMesh() = default;
    GlesMesh(const GlesMesh&) = delete;
    GlesMesh& operator=(const GlesMesh&) = delete;

    bool upload(const std::vector<MeshVertex>& vertices,
                const std::vector<std::uint32_t>& indices,
                const std::vector<MeshRange>& ranges,
                std::string* error = nullptr);
    void draw(const std::array<float, 16>& mvp,
              const std::array<float, 3>& tint = {1.0F, 1.0F, 1.0F},
              GLuint texture = 0) const;
    // Material arrays are indexed by MeshRange::materialIndex. Missing entries
    // safely fall back to white tint and the untextured shader path.
    void drawMaterials(const std::array<float, 16>& mvp,
                       const std::vector<std::array<float, 3>>& materialTints,
                       const std::vector<GLuint>& materialTextures) const;
    void reset();

    bool ready() const { return program_ != 0 && vao_ != 0 && indexCount_ != 0; }

private:
    GLuint program_ = 0;
    GLuint vao_ = 0;
    GLuint vertexBuffer_ = 0;
    GLuint indexBuffer_ = 0;
    GLint mvpLocation_ = -1;
    GLint tintLocation_ = -1;
    GLint textureLocation_ = -1;
    GLint useTextureLocation_ = -1;
    GLsizei indexCount_ = 0;
    std::vector<MeshRange> ranges_;
};

} // namespace florida::render
