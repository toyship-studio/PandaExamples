#pragma once

#include "World/VoxelWorld.hpp"

#include <glm/glm.hpp>

#include <vector>

namespace nl {

// What a new island begins with, over what its seed grows: nothing — the meadow is empty —, or a
// little house to move into. A starter is edits like those of a player, so a save and a guest
// take it as they take everything built; it stands in the meadow, which is flat on every island
// (World/IslandGenerator.cpp).
enum class Starter : uint8_t { Empty = 0, Cottage = 1, Acropolis = 2, Chapel = 3, Cathedral = 4, Villa = 5 };

namespace Starters {
    inline constexpr int COUNT = 6;
    // The name of an island that begins with it: what a player reads under its picture.
    const char *name(Starter starter);
    std::vector<CellEdit> edits(Starter starter);
    // Where a player appears on an island that begins with it, and which way it looks; false —
    // where it appears on any island (IslandGenerator::spawnPoint).
    bool spawn(Starter starter, glm::vec3 &feet, float &yaw);
} // namespace Starters

} // namespace nl
