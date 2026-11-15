#include "Game/Run.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Logger.hpp>

#include <algorithm>
#include <fstream>
#include <sstream>

namespace pf {

namespace {
    constexpr const char *NUMERALS[LEVEL_COUNT] = {"I", "II", "III"};
    constexpr const char *TITLES[LEVEL_COUNT] = {"The Edge of the Wood", "The Old Trail", "The Heart of the Wood"};

    std::string saveFile() {
        const std::string folder = Bamboo::ApplicationAPI::getPersistentDataPath();
        return folder.empty() ? std::string() : folder + "/progress.txt";
    }
} // namespace

const char *levelNumeral(int level) {
    return NUMERALS[std::clamp(level, 0, LEVEL_COUNT - 1)];
}

const char *levelTitle(int level) {
    return TITLES[std::clamp(level, 0, LEVEL_COUNT - 1)];
}

Progress &Progress::get() {
    static Progress progress;
    return progress;
}

// The file is lines of words: "unlocked 2", "last 1", "level 0 1 12 14 83.5" (the chapter, whether
// it was cleared, the coins, of how many, the time). A line that is not understood is skipped.
Progress::Progress() {
    const std::string path = saveFile();
    if (path.empty()) { return; }
    std::ifstream file(path);
    std::string line;
    while (std::getline(file, line)) {
        std::istringstream words(line);
        std::string key;
        words >> key;
        if (key == "unlocked") {
            words >> m_unlocked;
        } else if (key == "last") {
            words >> m_lastLevel;
            m_begun = true;
        } else if (key == "level") {
            int level = -1, cleared = 0;
            Record record;
            words >> level >> cleared >> record.coins >> record.coinsOf >> record.time;
            record.cleared = cleared != 0;
            if (words && level >= 0 && level < LEVEL_COUNT) { m_records[static_cast<size_t>(level)] = record; }
        }
    }
    m_unlocked = std::clamp(m_unlocked, 1, LEVEL_COUNT);
    m_lastLevel = std::clamp(m_lastLevel, 0, m_unlocked - 1);
}

void Progress::save() const {
    const std::string path = saveFile();
    if (path.empty()) { return; }
    std::ofstream file(path, std::ios::trunc);
    if (!file) {
        LOG_ERROR("The progress is not saved: %s cannot be written", path.c_str());
        return;
    }
    file << "unlocked " << m_unlocked << "\n";
    if (m_begun) { file << "last " << m_lastLevel << "\n"; }
    for (int level = 0; level < LEVEL_COUNT; level++) {
        const Record &record = m_records[static_cast<size_t>(level)];
        if (!record.cleared) { continue; }
        file << "level " << level << " 1 " << record.coins << " " << record.coinsOf << " " << record.time << "\n";
    }
}

void Progress::entered(int level) {
    level = std::clamp(level, 0, LEVEL_COUNT - 1);
    if (m_begun && m_lastLevel == level) { return; }
    m_begun = true;
    m_lastLevel = level;
    save();
}

void Progress::cleared(int level, int coins, int coinsOf, float time) {
    level = std::clamp(level, 0, LEVEL_COUNT - 1);
    Record &record = m_records[static_cast<size_t>(level)];
    record.coins = record.cleared ? std::max(record.coins, coins) : coins;
    record.time = record.cleared ? std::min(record.time, time) : time;
    record.coinsOf = coinsOf;
    record.cleared = true;
    m_unlocked = std::clamp(std::max(m_unlocked, level + 2), 1, LEVEL_COUNT);
    m_lastLevel = std::min(level + 1, LEVEL_COUNT - 1);
    m_begun = true;
    save();
}

void Progress::forget() {
    m_unlocked = 1;
    m_lastLevel = 0;
    m_begun = false;
    m_records = {};
    save();
}

Run &Run::now() {
    static Run run;
    return run;
}

void Run::begin(int newLevel, int coinsInLevel, Bamboo::Vec3 start) {
    *this = Run();
    level = std::clamp(newLevel, 0, LEVEL_COUNT - 1);
    coinsOf = coinsInLevel;
    checkpoint = start;
}

void Run::say(const std::string &text) {
    notice = text;
    noticeLeft = 2.6f;
}

} // namespace pf
