#pragma once

#include "txd_decoder.h"

#include <GLES3/gl3.h>

#include <cstdint>
#include <string>

namespace florida::render {

// Uploads decoded RGBA top mip data to a GLES 3 texture.
// Call upload/reset only while the owning GLES context is current.
class GlesTexture {
public:
    GlesTexture() = default;
    GlesTexture(const GlesTexture&) = delete;
    GlesTexture& operator=(const GlesTexture&) = delete;

    bool upload(const assets::TxdTexture& source, std::string* error = nullptr);
    void bind(GLuint textureUnit) const;
    void reset();

    bool ready() const { return texture_ != 0; }
    GLuint handle() const { return texture_; }
    std::uint32_t width() const { return width_; }
    std::uint32_t height() const { return height_; }

private:
    GLuint texture_ = 0;
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
};

} // namespace florida::render
