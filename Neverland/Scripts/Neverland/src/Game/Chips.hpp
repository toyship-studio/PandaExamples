#pragma once

#include "World/VoxelWorld.hpp"

#include <Bamboo/Base.hpp>

#include <glm/glm.hpp>

namespace nl {

// The chips of what was taken away: a block that goes — broken by a hand, cleared with an area,
// taken back by Undo, removed by a friend — breaks into little squares of its own picture that
// fly apart and fall.
//
// They are particles of the engine (the Particles module): one emitter of the world, "Chips",
// with the atlas of the blocks for its texture and no rate of its own. A chip shows a bit of a
// tile of the block, in its paint; the particles are not lit, so each burst is tinted with the
// light of its place — the sky as bright as the time of day has it, the lamps around.
class Chips final {
public:
    void initialize();
    // Once a frame: the chips of one frame are counted, so that a cleared wall is a cloud of
    // them and not ten thousand.
    void update();
    // `skyLight` — the light on a thing under the open sky now, `lampLight` — how bright one is
    // next to a lamp.
    void burst(const VoxelWorld &world, glm::ivec3 cell, const Cell &was, glm::vec3 skyLight, float lampLight);

private:
    float random();

    Bamboo::EntityHandle m_emitter;
    uint32_t m_random = 4321;
    int m_left = 0; // chips this frame may still give
};

} // namespace nl
