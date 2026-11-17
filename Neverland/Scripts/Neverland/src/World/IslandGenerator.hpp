#pragma once

#include "World/VoxelWorld.hpp"

#include <cstdint>

namespace nl {

// The island the game begins with: a floating island with a meadow in the middle for the house,
// gentle hills, trees, bushes and flowers around it, small islets floating nearby and clouds below.
// The same seed makes the same island on every device: a joining player generates it and takes
// only the edits over the network.
//
// An island has a shape: how wide it is laid out. The first islands were narrower; an island of
// a save made then stays the island it was, in the middle of today's wider world, and a new
// island is of the newest shape. The seed and the shape together name an island.
class IslandGenerator final {
public:
    static constexpr uint8_t SHAPE_FIRST = 1; // 52 cells from the middle to the edge, a meadow of 16
    static constexpr uint8_t SHAPE_WIDE = 2;  // 72 cells, a meadow of 26
    static constexpr uint8_t SHAPE_NEW = SHAPE_WIDE; // what a new island is

    static void generate(VoxelWorld &world, uint32_t seed, uint8_t shape);
    // Where a player appears: the middle of the meadow, on the grass.
    static void spawnPoint(const VoxelWorld &world, float &x, float &y, float &z);
    // How far along X and Z an island of a shape lies from where it lay in the world it was made
    // for: what the cells of a save written in that world are moved by.
    static int shift(uint8_t shape);
    // How far from the middle the meadow of a shape reaches: flat ground at the height GROUND
    // in every island of the shape. What stands on the meadow of a narrower shape stands on the
    // same ground in a wider one.
    static float meadow(uint8_t shape);

    // The middle of every island is the middle of the world.
    static constexpr int CENTER_X = VoxelWorld::SIZE_X / 2;
    static constexpr int CENTER_Z = VoxelWorld::SIZE_Z / 2;
    static constexpr int GROUND = 30;
};

} // namespace nl
