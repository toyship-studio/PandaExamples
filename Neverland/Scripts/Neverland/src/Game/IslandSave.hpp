#pragma once

#include "Game/Builder.hpp"
#include "Net/Session.hpp"
#include "World/IslandGenerator.hpp"

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace nl {

// An island of this device, kept between the games: its seed, the player on it and everything
// built — only the edits, the island itself comes back from the seed. The file is written whole
// to a new name and then takes the place of the old one, so a game killed while saving keeps the
// last good island. Only a file of this very format is read: a game that lays its islands out
// another way has no use for the edits of an older one, and a file it cannot read is parked
// under a name of its own (`park`), never written over.
//
// One island is the one at home now (`path`). Next to it lie the islands kept: every island a
// player left for another one (putAway) — so starting anew, or trying a ready-made island, is
// never the loss of a house. Only an island somebody built on is worth keeping: one left
// untouched is dropped. A kept island comes back in the place of the one at home (bringBack),
// which is kept in its turn; one is given up for good only when a player asks (drop).
struct IslandSave {
    uint32_t seed = 0; // it names the island (IslandGenerator)
    glm::vec3 position{0.f};
    float yaw = 0.f;
    bool hasPlayer = false;
    uint8_t time = 1; // Sky::Time
    bool music = true;
    uint8_t pack = 0; // the look of the blocks (Generated/Packs.hpp): a choice of this device
    bool touched = false; // somebody built on it since it began
    // The name of the island: what it began as, with a number where two are alike.
    std::string title;
    static constexpr uint8_t NO_STARTER = 255;
    uint8_t starter = NO_STARTER; // what it began with (World/Starters.hpp), NO_STARTER — the file does not say
    Profile profile;
    std::vector<Brush> hotbar;
    std::vector<CellEdit> edits;

    static std::string path(); // the island at home now, in the save folder of the game; empty — the host gave none
    bool load(const std::string &file);
    bool save(const std::string &file) const;
    // The files of the islands kept, the one played on last first.
    static std::vector<std::string> kept();
    // The island of `path` is left for another: when `keep`, it becomes a kept island; otherwise
    // it is dropped. false — it was to be kept and its file would not move: `path` is still that
    // island, and must not be written over.
    static bool putAway(bool keep);
    // A kept island comes back to `path`; the one that was there is kept when `keep`, else it is
    // dropped. false — there is no such island, or a file would not move: nothing changed.
    static bool bringBack(const std::string &file, bool keep);
    // A kept island is given up: its file is gone.
    static bool drop(const std::string &file);
    // A file this game cannot read — the island at home, a kept one — gets a name the game does
    // not look under: it stays on the disk, in nobody's way. false — it would not move.
    static bool park(const std::string &file);
};

} // namespace nl
