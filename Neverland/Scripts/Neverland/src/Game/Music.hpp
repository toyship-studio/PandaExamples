#pragma once

#include <Bamboo/AudioAPI.hpp>

#include <cstdint>
#include <vector>

namespace nl {

// The recordings of the music: the files of Assets/Music/Calm and Assets/Music/Fast, held by the
// game script in its fields, each with the volume that makes all of them equally loud
// (Tools/make_world.py measures them and fills the fields).
struct MusicPieces {
    std::vector<Bamboo::AudioClipHandle> calm, lively;
    std::vector<float> calmVolumes, livelyVolumes;
};

// The music of the game: calm pieces and lively ones. A calm one plays first, then a lively one,
// then a calm one again — by turns, each taken by chance among those of its kind that were not
// played yet. A piece goes into the next one softly: over its last seconds the next comes in as
// it goes out. A kind with no pieces is passed over.
class Music final {
public:
    void initialize(const MusicPieces &pieces);
    // Switched off, nothing plays (and nothing is started); switched on, a piece comes in softly.
    void setOn(bool on);
    bool on() const {
        return m_on;
    }
    void update(float deltaTime);

private:
    // The pieces of a kind, and which of them this round has not played yet.
    struct Shelf {
        const char *name = "";
        std::vector<Bamboo::AudioClipHandle> pieces;
        std::vector<float> volumes; // what each plays at
        std::vector<int> left;
        int last = -1;
    };
    // A piece that plays: how much of it is heard, 0..1 — it comes in or goes out.
    struct Playing {
        Bamboo::AudioVoice voice;
        float volume = 0.f;
        float length = 0.f; // of its clip, seconds
        float level = 0.f;
        bool valid() const {
            return voice.isValid();
        }
    };
    int take(Shelf &shelf);
    void next();
    void silence(Playing &playing);
    float random();

    Shelf m_calm, m_lively;
    Playing m_now, m_before;
    bool m_livelyNext = false;
    bool m_on = false;
    float m_heard = 0.f; // the switch, as it is heard: 0..1
    float m_wait = 0.f;  // seconds until a piece that would not start is tried again
    float m_tail = 0.f;  // a test: every piece starts this many seconds before its end
    uint32_t m_random = 1;
};

} // namespace nl
