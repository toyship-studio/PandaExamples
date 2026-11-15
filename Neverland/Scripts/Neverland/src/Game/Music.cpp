#include "Game/Music.hpp"

#include <Bamboo/Logger.hpp>

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <random>

namespace nl {

namespace {
    namespace Audio = Bamboo::AudioAPI;

    constexpr float CROSSFADE = 4.f;  // seconds a piece takes to go into the next
    constexpr float SWITCH_IN = 2.5f; // seconds the music takes to come in when it is switched on
    constexpr float SWITCH_OUT = 0.8f; // and to go out
    constexpr float RETRY = 5.f;
    constexpr float VOLUME = 0.25f; // of a piece nobody measured

    // A piece that comes in and one that goes out are as loud together as either alone when each
    // follows a quarter of a sine (two pieces of music do not add like two copies of one sound).
    float gain(float level) {
        return std::sin(std::clamp(level, 0.f, 1.f) * 1.5707963f);
    }
} // namespace

void Music::initialize(const MusicPieces &pieces) {
    m_calm = Shelf{"calm", pieces.calm, pieces.calmVolumes, {}, -1};
    m_lively = Shelf{"lively", pieces.lively, pieces.livelyVolumes, {}, -1};
    for (Shelf *shelf : {&m_calm, &m_lively}) { shelf->volumes.resize(shelf->pieces.size(), VOLUME); }
    m_now = m_before = Playing();
    m_livelyNext = false;
    m_on = false;
    m_heard = 0.f;
    m_wait = 0.f;
    // Another order every time the game starts.
    m_random = std::random_device()() | 1u;
    // To hear how the pieces go into each other without waiting for their ends:
    // NEVERLAND_MUSIC_TAIL=12 starts every piece twelve seconds before its end.
    const char *tail = std::getenv("NEVERLAND_MUSIC_TAIL");
    m_tail = tail != nullptr ? std::max(static_cast<float>(std::atof(tail)), CROSSFADE + 2.f) : 0.f;
    LOG_INFO("Neverland: the music — %zu calm pieces, %zu lively ones", m_calm.pieces.size(), m_lively.pieces.size());
}

float Music::random() {
    m_random = m_random * 1664525u + 1013904223u;
    return static_cast<float>(m_random >> 8) / static_cast<float>(1u << 24);
}

int Music::take(Shelf &shelf) {
    const int count = static_cast<int>(shelf.pieces.size());
    if (count == 0) { return -1; }
    if (shelf.left.empty()) {
        // A new round: all of them again, and not the one just heard first.
        for (int i = 0; i < count; i++) {
            if (i != shelf.last || count == 1) { shelf.left.push_back(i); }
        }
    }
    const size_t pick = static_cast<size_t>(random() * static_cast<float>(shelf.left.size())) % shelf.left.size();
    shelf.last = shelf.left[pick];
    shelf.left.erase(shelf.left.begin() + static_cast<std::ptrdiff_t>(pick));
    return shelf.last;
}

void Music::silence(Playing &playing) {
    Audio::stop(playing.voice);
    playing = Playing();
}

void Music::next() {
    // By turns; a kind with no pieces gives its turn to the other.
    Shelf *shelf = m_livelyNext ? &m_lively : &m_calm;
    if (shelf->pieces.empty()) { shelf = shelf == &m_lively ? &m_calm : &m_lively; }
    const int piece = take(*shelf);
    if (piece < 0) { return; }
    m_livelyNext = !m_livelyNext;
    // The piece that played goes out as this one comes in; one that was still going out is cut.
    silence(m_before);
    m_before = m_now;
    m_now = Playing();
    const Bamboo::AudioClipHandle clip = shelf->pieces[static_cast<size_t>(piece)];
    const float length = Audio::getLength(clip);
    const Bamboo::AudioVoice voice = Audio::play(
        clip, {.bus = "music", .volume = 0.f, .startTime = m_tail > 0.f && length > m_tail ? length - m_tail : 0.f}
    );
    if (!voice.isValid()) {
        // It would not start (its file is not there): another one is tried in a while.
        LOG_WARN("Neverland: the music — the %s piece %d does not play", shelf->name, piece + 1);
        m_wait = RETRY;
        return;
    }
    m_now.voice = voice;
    m_now.volume = shelf->volumes[static_cast<size_t>(piece)];
    m_now.length = length;
    LOG_INFO("Neverland: the music — the %s piece %d of %zu, %.0f s", shelf->name, piece + 1, shelf->pieces.size(), length);
}

void Music::setOn(bool on) {
    m_on = on;
}

void Music::update(float deltaTime) {
    // The switch is heard softly: the music comes in and goes out.
    const float goal = m_on ? 1.f : 0.f;
    if (m_heard != goal) {
        m_heard = goal > m_heard ? std::min(goal, m_heard + deltaTime / SWITCH_IN) : std::max(goal, m_heard - deltaTime / SWITCH_OUT);
    }
    if (!m_on && m_heard <= 0.f) {
        // Off: nothing plays.
        silence(m_now);
        silence(m_before);
        return;
    }
    m_wait = std::max(0.f, m_wait - deltaTime);
    if (m_on && m_wait <= 0.f && !(m_calm.pieces.empty() && m_lively.pieces.empty())) {
        if (!m_now.valid()) {
            next();
        } else {
            // The next piece comes in over the last seconds of this one — or at once, when this
            // one has ended by itself.
            const bool ending = m_now.length > CROSSFADE && Audio::getTime(m_now.voice) >= m_now.length - CROSSFADE;
            if (ending || !Audio::isPlaying(m_now.voice)) { next(); }
        }
    }
    if (m_now.valid()) {
        m_now.level = std::min(1.f, m_now.level + deltaTime / CROSSFADE);
        Audio::setVolume(m_now.voice, m_now.volume * gain(m_now.level) * m_heard);
    }
    if (m_before.valid()) {
        m_before.level = std::max(0.f, m_before.level - deltaTime / CROSSFADE);
        if (m_before.level <= 0.f || !Audio::isPlaying(m_before.voice)) {
            silence(m_before);
        } else {
            Audio::setVolume(m_before.voice, m_before.volume * gain(m_before.level) * m_heard);
        }
    }
}

} // namespace nl
