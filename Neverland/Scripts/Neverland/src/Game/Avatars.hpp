#pragma once

#include "Net/Session.hpp"
#include "World/VoxelWorld.hpp"

#include <Bamboo/Assets/MeshAPI.hpp>
#include <Bamboo/Base.hpp>

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace nl {

// The animals a player can be: the figure the others see.
namespace Animals {
    inline constexpr int COUNT = 6; // the animals a player can be
    inline constexpr uint8_t PET = Session::PET_AVATAR; // Tomi, the cat of an island
    const char *name(uint8_t animal);
} // namespace Animals

// The figures of the other players: a little animal of boxes — a body with a head, two legs and
// two arms that swing as it walks — in the colors of its animal. A figure is drawn with the
// material of the blocks and carries the light of the place it stands in, as they do: dim in a
// dark room, warm next to a lamp.
class Avatars final {
public:
    void initialize(Bamboo::MaterialHandle material);
    void shutdown();
    // `viewerYaw` turns what rises over the heads to the camera.
    void update(const VoxelWorld &world, const std::vector<RemotePlayer> &players, float time, float deltaTime, float viewerYaw);
    // What rises over a head, three of a kind one after another: stars over a player who sent
    // one to the others, hearts over the cat who is stroked.
    enum class Rising : uint8_t { Star, Heart };
    void rise(uint8_t player, Rising what);

private:
    struct Figure {
        uint8_t id = 0;
        uint8_t animal = 255;
        Bamboo::EntityHandle body, legLeft, legRight, armLeft, armRight;
        Bamboo::MeshHandle bodyMesh, legMesh, armMesh;
        Bamboo::MeshData bodyData, legData, armData;
        // The light of its place, as it is in the meshes now and as it follows the place.
        float sky = 1.f, lamp = 0.f;
        float shownSky = -1.f, shownLamp = -1.f;
        float lastWalked = 0.f;
        float stride = 0.f; // 0 standing .. 1 walking: how far the legs swing
        float phase = 0.f;  // where the legs are in their swing
    };
    void build(Figure &figure, uint8_t animal);
    void buildPet(Figure &figure);
    void destroy(Figure &figure);
    void light(Figure &figure, const VoxelWorld &world, glm::vec3 chest, float deltaTime);

    struct Risen {
        Bamboo::EntityHandle entity;
        uint8_t player = 0;
        float age = 0.f;
        float drift = 0.f;
    };

    Bamboo::MaterialHandle m_material;
    std::vector<Figure> m_figures;
    Bamboo::MeshHandle m_heartMesh, m_starMesh;
    std::vector<Risen> m_risen;
};

} // namespace nl
