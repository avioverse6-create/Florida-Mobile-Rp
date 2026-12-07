#include "gles_texture.h"

#include <limits>

namespace florida::render {

bool GlesTexture::upload(const assets::TxdTexture& source, std::string* error) {
    reset();
    if (source.width == 0 || source.height == 0 ||
        source.width > static_cast<std::uint32_t>(std::numeric_limits<GLsizei>::max()) ||
        source.height > static_cast<std::uint32_t>(std::numeric_limits<GLsizei>::max())) {
        if (error) *error = "Texture dimensions are invalid for OpenGL ES";
        return false;
    }
    const std::uint64_t pixelCount =
        static_cast<std::uint64_t>(source.width) * source.height;
    if (pixelCount > std::numeric_limits<std::size_t>::max() / 4U ||
        source.rgba.size() != static_cast<std::size_t>(pixelCount * 4U)) {
        if (error) *error = "Texture RGBA buffer size does not match its dimensions";
        return false;
    }

    GLint maxTextureSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
    if (maxTextureSize <= 0 ||
        source.width > static_cast<std::uint32_t>(maxTextureSize) ||
        source.height > static_cast<std::uint32_t>(maxTextureSize)) {
        if (error) *error = "Texture exceeds this device's GLES maximum size";
        return false;
    }

    GLint previousBinding = 0;
    GLint previousUnpackAlignment = 4;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousBinding);
    glGetIntegerv(GL_UNPACK_ALIGNMENT, &previousUnpackAlignment);

    glGenTextures(1, &texture_);
    if (!texture_) {
        if (error) *error = "OpenGL texture allocation failed";
        return false;
    }
    glBindTexture(GL_TEXTURE_2D, texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8,
                 static_cast<GLsizei>(source.width),
                 static_cast<GLsizei>(source.height), 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, source.rgba.data());
    glGenerateMipmap(GL_TEXTURE_2D);

    const GLenum glError = glGetError();
    glPixelStorei(GL_UNPACK_ALIGNMENT, previousUnpackAlignment);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousBinding));
    if (glError != GL_NO_ERROR) {
        if (error) *error = "OpenGL rejected texture upload (error " +
                            std::to_string(glError) + ")";
        reset();
        return false;
    }

    width_ = source.width;
    height_ = source.height;
    return true;
}

void GlesTexture::bind(GLuint textureUnit) const {
    if (!texture_) return;
    glActiveTexture(GL_TEXTURE0 + textureUnit);
    glBindTexture(GL_TEXTURE_2D, texture_);
}

void GlesTexture::reset() {
    if (texture_) glDeleteTextures(1, &texture_);
    texture_ = 0;
    width_ = height_ = 0;
}

} // namespace florida::render
