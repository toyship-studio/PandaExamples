#pragma once

#include "Game/Builder.hpp"
#include "Net/Session.hpp"
#include "World/IslandGenerator.hpp"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace nl {

// The island of this device, kept between the games: its seed and shape, the player on it and
// everything built — only the edits, the island itself comes back from the seed. The file is
// written whole to a new name and then takes the place of the old one, so a game killed while
// saving keeps the last good island. A file of the game before is read: an island made in the
// narrower world of then is the same island in the middle of this one.
//
// Next to it lies the island before: the one a player left for a new island (putAway).
// One is kept, so starting anew is never the loss of a house — and only an island somebody built
// on is worth keeping: a new one left untouched does not take the place of the one before.
struct IslandSave {
    uint32_t seed = 0;
    uint8_t shape = IslandGenerator::SHAPE_NEW; // with the seed it names the island (IslandGenerator)
    glm::vec3 position{0.f};
    float yaw = 0.f;
    bool hasPlayer = false;
    uint8_t time = 1; // Sky::Time
    bool music = true;
    bool touched = false; // somebody built on it since it began
    Profile profile;
    std::vector<Brush> hotbar;
    std::vector<CellEdit> edits;

    static std::string path();       // in the save folder of the game; empty — the host gave none
    static std::string beforePath(); // the island before
    bool load(const std::string &file);
    bool save(const std::string &file) const;
    // The island of `path` is left for a new one: when `keep`, it becomes the island before (the
    // one that was there goes); otherwise it is dropped. false — a file would not move.
    static bool putAway(bool keep);
    // The island before comes back; the one of `path` takes its place when `keep`, else it is
    // dropped. false — there is no island before.
    static bool bringBack(bool keep);
    static bool hasBefore();
};

} // namespace nl
