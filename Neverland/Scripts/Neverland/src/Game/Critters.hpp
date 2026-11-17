#pragma once

#include "World/VoxelWorld.hpp"

#include <Bamboo/Base.hpp>

#include <glm/glm.hpp>

#include <vector>

namespace nl {

// The little life of the island around the player: butterflies over the meadow by day, fireflies
// at night. They wander in a ring around the player and stay over the ground; going far, one comes
// back on the other side. The night moves them over: the butterflies go to sleep, the fireflies
// light up.
class Critters final {
public:
    void initialize(Bamboo::MaterialHandle glowing, Bamboo::MaterialHandle wings);
    void shutdown();
    void update(const VoxelWorld &world, glm::vec3 player, float night, float time, float deltaTime);

private:
    struct Critter {
        Bamboo::EntityHandle entity;
        glm::vec3 position{0.f};
        glm::vec3 velocity{0.f};
        float phase = 0.f;
        float height = 1.f; // over the ground
        bool firefly = true;
        bool placed = false;
    };
    void respawn(Critter &critter, const VoxelWorld &world, glm::vec3 player);
    float random();

    std::vector<Critter> m_critters;
    Bamboo::MeshHandle m_fireflyMesh;
    std::vector<Bamboo::MeshHandle> m_wingMeshes;
    uint32_t m_seed = 777;
};

} // namespace nl
