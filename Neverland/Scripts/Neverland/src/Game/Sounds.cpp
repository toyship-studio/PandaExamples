#include "Game/Sounds.hpp"

#include <algorithm>
#include <cmath>

namespace nl {

namespace {
    namespace Audio = Bamboo::AudioAPI;

    // How loud the sounds are (0..1, before the bus): the hands over the air, the steps under
    // the hands.
    constexpr float HAND_VOLUME[] = {0.8f, 0.8f, 0.6f, 0.8f}; // place, erase, paint, use
    constexpr float STEP_VOLUME = 0.4f;
    constexpr float CLICK_VOLUME = 0.45f, HEART_VOLUME = 0.7f, HELLO_VOLUME = 0.7f;
    // Tomi's purr is a quiet recording: petted, he is heard a few steps away; asleep, only by
    // who stands next to him.
    constexpr float PURR_PETTED = 1.f, PURR_ASLEEP = 0.5f;
    constexpr float PURR_NEAR = 1.6f, PURR_HEARD = 12.f, PURR_ASLEEP_HEARD = 6.f;
    constexpr float PURR_REST_MIN = 5.f, PURR_REST_MAX = 12.f; // between two purrs of his sleep
    constexpr float DAY_AIR = 0.5f, NIGHT_AIR = 0.45f;
    constexpr float BIRD_VOLUME = 0.5f, CRICKET_VOLUME = 0.4f;
    // A sound of the island is at its full volume this near and is not heard beyond HEARD.
    constexpr float HAND_NEAR = 2.f, BIRD_NEAR = 5.f, CRICKET_NEAR = 4.f;
    constexpr float HEARD = 40.f;
    // A bird sings one to three phrases and is silent for a while; then another one sings.
    constexpr float BIRD_REST_MIN = 6.f, BIRD_REST_MAX = 15.f;
    // A cricket sings for some three seconds (the length of its clip), then the grass is quiet.
    constexpr float CRICKET_SONG = 3.3f;
    constexpr float CRICKET_REST_MIN = 5.f, CRICKET_REST_MAX = 12.f;
} // namespace

void Sounds::initialize(const SoundClips &clips, const MusicPieces &music) {
    m_clips = clips;
    m_bird = m_cricket = Singer();
    m_nextStep = 0;
    m_night = -1.f;
    m_purr = Bamboo::AudioVoice();
    m_purrWait = 3.f;
    // The air plays from the start, silent until the first frame says how much of the night it is.
    m_dayAir = Audio::play(m_clips.dayAir, {.volume = 0.f, .loop = true});
    m_nightAir = Audio::play(m_clips.nightAir, {.volume = 0.f, .loop = true});
    m_music.initialize(music);
}

float Sounds::random() {
    m_random = m_random * 1664525u + 1013904223u;
    return static_cast<float>(m_random >> 8) / static_cast<float>(1u << 24);
}

void Sounds::play(Bamboo::AudioClipHandle clip, const char *bus, float volume, float pitch) {
    Audio::play(clip, {.bus = bus, .volume = volume, .pitch = pitch});
}

void Sounds::playAt(Bamboo::AudioClipHandle clip, glm::vec3 position, float volume, float pitch, float near) {
    Audio::play(clip, {.volume = volume, .pitch = pitch, .spatial = true,
                       .position = Bamboo::Vec3(position.x, position.y, position.z), .minDistance = near, .maxDistance = HEARD});
}

void Sounds::hand(Hand hand, glm::vec3 position) {
    const Bamboo::AudioClipHandle clips[] = {m_clips.place, m_clips.erase, m_clips.paint, m_clips.use};
    // A little other pitch every time: a row of blocks does not sound like a machine.
    playAt(clips[static_cast<size_t>(hand)], position, HAND_VOLUME[static_cast<size_t>(hand)], random(0.93f, 1.07f), HAND_NEAR);
}

void Sounds::step() {
    if (m_clips.steps.empty()) { return; }
    // The left foot, the right one; no two steps quite alike.
    const Bamboo::AudioClipHandle clip = m_clips.steps[static_cast<size_t>(m_nextStep)];
    m_nextStep = (m_nextStep + 1) % static_cast<int>(m_clips.steps.size());
    play(clip, "sfx", STEP_VOLUME * random(0.85f, 1.f), random(0.96f, 1.04f));
}

void Sounds::click() {
    play(m_clips.click, "ui", CLICK_VOLUME);
}

void Sounds::heart() {
    play(m_clips.heart, "ui", HEART_VOLUME);
}

void Sounds::hello() {
    play(m_clips.hello, "ui", HELLO_VOLUME);
}

void Sounds::purr(glm::vec3 position) {
    if (!m_clips.purr.id()) { return; }
    const Bamboo::Vec3 place(position.x, position.y + 0.25f, position.z);
    // A purr that sounds goes on, louder: he is not made to begin again.
    if (Audio::isPlaying(m_purr)) {
        Audio::setVolume(m_purr, PURR_PETTED);
        Audio::setPosition(m_purr, place);
        return;
    }
    m_purr = Audio::play(m_clips.purr, {.volume = PURR_PETTED, .spatial = true, .position = place, .minDistance = PURR_NEAR,
                                        .maxDistance = PURR_HEARD});
}

void Sounds::pet(glm::vec3 position, bool asleep, float deltaTime) {
    if (!m_clips.purr.id()) { return; }
    const Bamboo::Vec3 place(position.x, position.y + 0.25f, position.z);
    if (Audio::isPlaying(m_purr)) {
        Audio::setPosition(m_purr, place); // the purr stays with him
        return;
    }
    if (!asleep) { return; }
    // Asleep he purrs now and then, softly.
    m_purrWait -= deltaTime;
    if (m_purrWait > 0.f) { return; }
    m_purrWait = random(PURR_REST_MIN, PURR_REST_MAX);
    m_purr = Audio::play(m_clips.purr, {.volume = PURR_ASLEEP, .fadeIn = 0.6f, .spatial = true, .position = place,
                                        .minDistance = 1.f, .maxDistance = PURR_ASLEEP_HEARD});
}

void Sounds::update(float night, glm::vec3 listener, float deltaTime) {
    m_music.update(deltaTime);

    // The air follows the night smoothly; it is set only when the volume moved.
    const float target = std::clamp(night, 0.f, 1.f);
    const float next = m_night < 0.f ? target : m_night + (target - m_night) * std::min(1.f, deltaTime * 1.5f);
    if (std::abs(next - m_night) >= 0.002f) {
        m_night = next;
        Audio::setVolume(m_dayAir, DAY_AIR * (1.f - m_night));
        Audio::setVolume(m_nightAir, NIGHT_AIR * m_night);
    }

    // The birds are gone by dusk and the crickets come with the dark, as the butterflies and the
    // fireflies do.
    const float day = std::clamp(1.f - target * 1.6f, 0.f, 1.f);
    const float dark = std::clamp((target - 0.5f) * 2.f, 0.f, 1.f);
    if (day > 0.05f && !m_clips.birds.empty()) {
        m_bird.wait -= deltaTime;
        if (m_bird.wait <= 0.f) {
            if (m_bird.left <= 0) {
                // Another bird, in a tree somewhere around: its phrase, its voice, one to three times.
                const int count = static_cast<int>(m_clips.birds.size());
                const int step = count > 1 ? 1 + static_cast<int>(random() * static_cast<float>(count - 1)) % (count - 1) : 0;
                m_bird.phrase = m_bird.phrase < 0 ? static_cast<int>(random() * static_cast<float>(count)) % count : (m_bird.phrase + step) % count;
                const float angle = random(0.f, 6.2831853f), distance = random(6.f, 22.f);
                m_bird.place = glm::vec3(std::cos(angle) * distance, random(1.f, 6.f), std::sin(angle) * distance);
                m_bird.pitch = random(0.92f, 1.1f);
                const float songs = random();
                m_bird.left = songs < 0.4f ? 1 : songs < 0.8f ? 2 : 3;
            }
            playAt(m_clips.birds[static_cast<size_t>(m_bird.phrase)], listener + m_bird.place, BIRD_VOLUME * (0.6f + 0.4f * day),
                   m_bird.pitch * random(0.99f, 1.01f), BIRD_NEAR);
            m_bird.left--;
            m_bird.wait = m_bird.left > 0 ? random(0.4f, 0.9f) : random(BIRD_REST_MIN, BIRD_REST_MAX);
        }
    }
    if (dark > 0.05f && !m_clips.crickets.empty()) {
        m_cricket.wait -= deltaTime;
        if (m_cricket.wait <= 0.f) {
            const int count = static_cast<int>(m_clips.crickets.size());
            m_cricket.phrase = (m_cricket.phrase + 1 + static_cast<int>(random() * 2.f)) % count;
            // In the grass: below the ears, not far.
            const float angle = random(0.f, 6.2831853f), distance = random(4.f, 14.f);
            playAt(m_clips.crickets[static_cast<size_t>(m_cricket.phrase)],
                   listener + glm::vec3(std::cos(angle) * distance, -1.3f, std::sin(angle) * distance), CRICKET_VOLUME * dark,
                   random(0.96f, 1.05f), CRICKET_NEAR);
            m_cricket.wait = CRICKET_SONG + random(CRICKET_REST_MIN, CRICKET_REST_MAX);
        }
    }
}

} // namespace nl
