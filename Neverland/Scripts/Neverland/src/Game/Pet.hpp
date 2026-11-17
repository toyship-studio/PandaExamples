#pragma once

#include "Net/Session.hpp"
#include "World/VoxelWorld.hpp"

#include <glm/glm.hpp>

namespace nl {

// Tomi, the cat of an island (Avatars::buildPet draws him, Sounds has his purr). He keeps near
// the player: trots after one who walks away — and gallops after one who runs —, wanders and sits
// about one who stays, and at night lies down — in a pet bed if there is one near, at the feet of
// the player if not. He is only ever on the ground: a player who flies has him below on the
// island, and one who went too far finds him put down on the ground near — never in the air,
// never on a tree, never off the island. The host of the island runs him; the guests see him as
// the host tells them (Session::PET_ID).
class Pet final {
public:
    void update(const VoxelWorld &world, glm::vec3 player, float night, float deltaTime);
    // Petted: he stops, turns to the player and sits a while, purring.
    void pet(glm::vec3 player);
    // The pet as a figure to draw and to send.
    const RemotePlayer &figure() const {
        return m_figure;
    }

private:
    enum class Mood { Wander, Follow, Sit, Sleep };
    float random();
    // Puts him down on the ground near a point (see the class); false — there is no ground near
    // it (a player over the edge of the island): he stays where he is.
    bool placeNear(const VoxelWorld &world, glm::vec3 point);
    // The height a body stands at in the column of a point: the top of the first solid cell
    // under it (from a little above), −1 — none.
    static float groundAt(const VoxelWorld &world, glm::vec3 point);
    bool findBed(const VoxelWorld &world, glm::vec3 around, glm::vec3 &bed) const;
    void walkTo(const VoxelWorld &world, glm::vec3 target, float speed, float deltaTime);
    void face(glm::vec3 point);

    RemotePlayer m_figure;
    Mood m_mood = Mood::Wander;
    glm::vec3 m_target{0.f};
    float m_heading = 0.f; // where he turns to; the yaw of the figure follows it
    float m_moodLeft = 0.f;
    float m_blocked = 0.f;
    float m_sinceBedSearch = 10.f;
    bool m_hasBed = false;
    glm::vec3 m_bed{0.f};
    bool m_placed = false;
    glm::vec3 m_lastPlayer{0.f};
    float m_playerSpeed = 0.f; // m/s over the ground, smoothed
    uint32_t m_seed = 4242;
};

} // namespace nl
