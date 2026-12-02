#pragma once

#include <string>

// Resolves a path inside the assets/ directory, e.g. assetPath("shaders/scene.vert").
// The assets directory is looked up next to the executable first and then in
// the current working directory, so the game runs no matter where it is
// launched from.
std::string assetPath(const std::string &relative);
