#pragma once

#include <string>

// Loads an image file into a mip-mapped, repeating GL_TEXTURE_2D.
// Returns 0 (and logs) on failure.
unsigned int loadTexture(const std::string &path);
