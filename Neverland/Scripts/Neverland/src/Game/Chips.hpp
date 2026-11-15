#pragma once

#include "World/VoxelWorld.hpp"

#include <Bamboo/Base.hpp>

#include <glm/glm.hpp>

#include <vector>

namespace nl {

// The chips of what was taken away: a block that goes — broken by a hand, cleared with an area,
// taken back by Undo, removed by a friend — breaks into little squares of its own picture that
// fly apart and fall.
//
// They are particles of the engine (the Particles module): an emitter of the world, "Chips",
// with a material of the atlas of the blocks (Materials/chips.mat, the particle shader of the
// module) and no rate of its own. A chip shows a bit of a tile of the block, in its paint; the
// particles are not lit, so each burst is tinted with the light of its place — the sky as bright
// as the time of day has it, the lamps around. An emitter shows one material, so every look of
// the blocks (Generated/Packs.hpp) has an emitter and a material of its own — "Chips 1" for the
// second, and so on — and the chips come from the one of the look chosen.
class Chips final {
public:
    void initialize();
    void setPack(int pack);
    // Once a frame: the chips of one frame are counted, so that a cleared wall is a cloud of
    // them and not ten thousand.
    void update();
    // `skyLight` — the light on a thing under the open sky now, `lampLight` — how bright one is
    // next to a lamp.
    void burst(const VoxelWorld &world, glm::ivec3 cell, const Cell &was, glm::vec3 skyLight, float lampLight);

private:
    float random();

    Bamboo::EntityHandle m_emitter;
    std::vector<Bamboo::EntityHandle> m_emitters; // by the number of the look
    uint32_t m_random = 4321;
    int m_left = 0; // chips this frame may still give
};

} // namespace nl
