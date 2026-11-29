#pragma once

#include "World/VoxelWorld.hpp"

#include <cstdint>

namespace nl {

// The island the game begins with: a floating island with a wide meadow in the middle to build
// on, gentle hills, trees, bushes and flowers around it, small islets floating nearby and clouds
// below. The same seed makes the same island on every device: a joining player generates it and
// takes only the edits over the network. The seed names an island.
class IslandGenerator final {
public:
    static void generate(VoxelWorld &world, uint32_t seed);
    // Where a player appears: the middle of the meadow, on the grass.
    static void spawnPoint(const VoxelWorld &world, float &x, float &y, float &z);

    // The middle of every island is the middle of the world.
    static constexpr int CENTER_X = VoxelWorld::SIZE_X / 2;
    static constexpr int CENTER_Z = VoxelWorld::SIZE_Z / 2;
    static constexpr int GROUND = 30;
    // How far from the middle the meadow reaches: flat ground at the height GROUND on every
    // island. What a ready-made island is built of stands inside it (World/Starters.hpp).
    static constexpr int MEADOW = 64;
    static constexpr int RADIUS = 112; // of the island, where it reaches farthest
};

} // namespace nl
