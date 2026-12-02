#include "render/Texture.h"

#include <glad/glad.h>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <utility>

namespace
{
void uploadWhitePixel()
{
    const unsigned char white[4] = {255, 255, 255, 255};
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
}
} // namespace

Texture::Texture(const std::string &path)
{
    glGenTextures(1, &m_id);
    glBindTexture(GL_TEXTURE_2D, m_id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    int width = 0, height = 0, channels = 0;
    unsigned char *data = stbi_load(path.c_str(), &width, &height, &channels, 0);

    if (!data)
    {
        std::cerr << "Warning: failed to load texture '" << path << "': " << stbi_failure_reason() << '\n';
        uploadWhitePixel();
    }
    else
    {
        GLenum format = GL_RGB;
        GLint internal = GL_RGB8;
        switch (channels)
        {
        case 1: format = GL_RED; internal = GL_R8; break;
        case 2: format = GL_RG; internal = GL_RG8; break;
        case 3: format = GL_RGB; internal = GL_RGB8; break;
        case 4: format = GL_RGBA; internal = GL_RGBA8; break;
        }

        // stb rows are tightly packed; GL's default 4-byte row alignment
        // would skew RGB images whose width * 3 is not a multiple of 4.
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, internal, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 4);

        if (channels == 1)
        {
            // Show greyscale images as grey, not red.
            const GLint swizzle[4] = {GL_RED, GL_RED, GL_RED, GL_ONE};
            glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);
        }
        stbi_image_free(data);
    }

    glGenerateMipmap(GL_TEXTURE_2D);
}

Texture::~Texture()
{
    if (m_id)
        glDeleteTextures(1, &m_id);
}

Texture::Texture(Texture &&other) noexcept : m_id(std::exchange(other.m_id, 0)) {}

Texture &Texture::operator=(Texture &&other) noexcept
{
    if (this != &other)
    {
        if (m_id)
            glDeleteTextures(1, &m_id);
        m_id = std::exchange(other.m_id, 0);
    }
    return *this;
}

void Texture::bind(unsigned int unit) const
{
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, m_id);
}
