#pragma once

#include <Bamboo/Base.hpp>

#include <array>
#include <string>

namespace pf {

inline constexpr int LEVEL_COUNT = 3;
inline constexpr int MAX_HEARTS = 3;

// The chapters of the tale, in their order: a number as the stones of a road have it, and a name.
const char *levelNumeral(int level);
const char *levelTitle(int level);

// What a chapter is remembered by.
struct Record {
    bool cleared = false;
    int coins = 0;   // the most coins brought out of it
    int coinsOf = 0; // of how many
    float time = 0.f; // the fastest way through, in seconds
};

// What the game keeps between its runs: how far the knight came and the best of every chapter.
// A file in the folder of the saves of the game (ApplicationAPI::getPersistentDataPath), read at
// the first question and written on every change.
class Progress final {
public:
    static Progress &get();

    int unlocked() const {
        return m_unlocked; // the chapters that are open: 1..LEVEL_COUNT
    }
    bool begun() const {
        return m_begun; // a chapter was entered: there is a journey to go on with
    }
    int lastLevel() const {
        return m_lastLevel;
    }
    const Record &record(int level) const {
        return m_records[static_cast<size_t>(level)];
    }

    void entered(int level);
    void cleared(int level, int coins, int coinsOf, float time);
    void forget(); // a new journey: nothing is remembered

private:
    Progress();
    void save() const;

    int m_unlocked = 1;
    int m_lastLevel = 0;
    bool m_begun = false;
    std::array<Record, LEVEL_COUNT> m_records;
};

// The chapter that is being played. The scripts of a level read and write it: the knight his
// hearts and where he comes back to, a coin itself, the gate the end, the director the time and
// what the screen shows. Playing — the world moves; in every other phase it stands still.
enum class Phase { Playing, Paused, Fallen, Cleared };

struct Run {
    int level = 0;
    Phase phase = Phase::Playing;
    int hearts = MAX_HEARTS;
    int coins = 0;
    int coinsOf = 0;
    int falls = 0;
    float time = 0.f;
    float fallen = 0.f;            // seconds since the knight fell (Phase::Fallen)
    Bamboo::Vec3 checkpoint;       // where he comes back to
    std::string notice;            // a line the screen shows for a while
    float noticeLeft = 0.f;

    static Run &now();

    void begin(int level, int coinsOf, Bamboo::Vec3 start);
    void say(const std::string &text);
    bool playing() const {
        return phase == Phase::Playing;
    }
};

} // namespace pf
