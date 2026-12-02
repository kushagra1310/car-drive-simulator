#pragma once

#include <string>

// Mip-mapped, repeating GL_TEXTURE_2D loaded from an image file. Owns the GL
// texture; move-only.
//
// If the file cannot be loaded, a warning is printed and a 1x1 white texture
// is used instead, so the surface keeps its material colour rather than
// sampling an unbound (black) texture.
class Texture
{
public:
    explicit Texture(const std::string &path);
    ~Texture();

    Texture(const Texture &) = delete;
    Texture &operator=(const Texture &) = delete;
    Texture(Texture &&other) noexcept;
    Texture &operator=(Texture &&other) noexcept;

    // Binds to texture unit `unit` (0 by default).
    void bind(unsigned int unit = 0) const;
    unsigned int id() const { return m_id; }

private:
    unsigned int m_id = 0;
};
