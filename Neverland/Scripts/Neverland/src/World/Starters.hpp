#pragma once

#include "World/VoxelWorld.hpp"

#include <vector>

namespace nl {

// What a new island begins with, over what its seed grows: nothing — the meadow is empty —, or a
// little house to move into. A starter is edits like those of a player, so a save and a guest
// take it as they take everything built; it stands in the meadow, which is flat on every island
// (World/IslandGenerator.cpp).
enum class Starter : uint8_t { Empty = 0, Cottage = 1 };

namespace Starters {
    std::vector<CellEdit> edits(Starter starter);
} // namespace Starters

} // namespace nl
