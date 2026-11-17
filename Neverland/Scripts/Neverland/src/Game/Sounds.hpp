#pragma once

#include "Game/Music.hpp"

#include <Bamboo/AudioAPI.hpp>

#include <glm/glm.hpp>

#include <array>
#include <vector>

namespace nl {

// The clips of the sounds: files of Assets/Sounds the game script holds in its fields
// (Tools/make_world.py fills them) and hands over at the start.
struct SoundClips {
    Bamboo::AudioClipHandle place, erase, paint, use; // the hands
    std::vector<Bamboo::AudioClipHandle> steps;       // the left foot, the right one
    Bamboo::AudioClipHandle click, heart, hello;
    Bamboo::AudioClipHandle purr; // Tomi's own: a recording of him
    Bamboo::AudioClipHandle dayAir, nightAir;
    std::vector<Bamboo::AudioClipHandle> birds, crickets; // their phrases
};

// The sounds of the game: clips played where they happen. The hands sound where the cell is — a
// friend building nearby is heard from there; the steps, the buttons and the music
// (Game/Music.hpp) are the player's own. How loud each is, and how far it carries, is written
// here, next to where it is played.
//
// The air of the island is two quiet loops, of the day and of the night, and the night moves
// their volumes. Over it a bird sings by day and a cricket by night: a phrase now and then, each
// time from another place around the player, and silence between — not a loop that never stops.
class Sounds final {
public:
    enum class Hand { Place, Erase, Paint, Use };

    void initialize(const SoundClips &clips, const MusicPieces &music);
    void hand(Hand hand, glm::vec3 position);
    void step();
    void click();
    void heart();
    void hello();
    // Tomi purrs where he is: petted — for as long as his purr is —, and softly in his sleep, for
    // who comes near. `pet` is told every frame he is on the island.
    void purr(glm::vec3 position);
    void pet(glm::vec3 position, bool asleep, float deltaTime);
    // `night` — how much of the night it is, 0..1; `listener` — where the player is.
    void update(float night, glm::vec3 listener, float deltaTime);
    // The music comes in and goes out softly; switched off, it is not started at all.
    void setMusic(bool on) {
        m_music.setOn(on);
    }
    bool music() const {
        return m_music.on();
    }

private:
    // Who sings over the air: where it is in its song.
    struct Singer {
        float wait = 3.f;     // seconds until it sings
        int left = 0;         // phrases left of the song it is in
        int phrase = -1;      // the phrase of that song
        glm::vec3 place{0.f}; // where it sits, from the player
        float pitch = 1.f;
    };
    float random();
    float random(float from, float to) {
        return from + (to - from) * random();
    }
    // A sound of the player's own, and one heard from a place of the island.
    void play(Bamboo::AudioClipHandle clip, const char *bus, float volume, float pitch = 1.f);
    void playAt(Bamboo::AudioClipHandle clip, glm::vec3 position, float volume, float pitch, float near);

    SoundClips m_clips;
    Bamboo::AudioVoice m_dayAir, m_nightAir;
    Music m_music;
    Singer m_bird, m_cricket;
    Bamboo::AudioVoice m_purr;
    float m_purrWait = 3.f; // until he purrs in his sleep again
    uint32_t m_random = 12345;
    int m_nextStep = 0;
    float m_night = -1.f;
};

} // namespace nl
