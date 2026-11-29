#include "Game/IslandSave.hpp"

#include "Net/Wire.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Logger.hpp>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace nl {

namespace {
    constexpr uint32_t MAGIC = 0x444E4C4E; // "NLND"
    // The number of the format, and of the island a seed makes: it changes with either, and a
    // file of another number is not read.
    constexpr uint16_t VERSION = 9;

    std::string inSaveFolder(const char *name) {
        const std::string folder = Bamboo::ApplicationAPI::getPersistentDataPath();
        if (folder.empty()) { return {}; }
        return (std::filesystem::path(folder) / name).string();
    }
} // namespace

std::string IslandSave::path() {
    return inSaveFolder("island.nlsave");
}

namespace {

    // A kept island is a file of this name, and a parked one of that.
    constexpr const char *KEPT_START = "island.kept.";
    constexpr const char *PARKED_START = "island.unread.";
    constexpr const char *SAVE_END = ".nlsave";

    bool isKept(const std::filesystem::path &file) {
        const std::string name = file.filename().string();
        const std::string start = KEPT_START, end = SAVE_END;
        return name.size() > start.size() + end.size() && name.compare(0, start.size(), start) == 0 &&
               name.compare(name.size() - end.size(), end.size(), end) == 0;
    }

    // A name of that beginning for one more file, that no file has.
    std::string freePath(const char *start) {
        std::error_code error;
        for (int number = 1; number < 100000; number++) {
            const std::string file = inSaveFolder((std::string(start) + std::to_string(number) + SAVE_END).c_str());
            if (file.empty() || !std::filesystem::exists(file, error)) { return file; }
        }
        return {};
    }

    std::string freeKeptPath() {
        return freePath(KEPT_START);
    }

} // namespace

std::vector<std::string> IslandSave::kept() {
    std::vector<std::pair<std::filesystem::file_time_type, std::string>> found;
    const std::string folder = Bamboo::ApplicationAPI::getPersistentDataPath();
    std::error_code error;
    if (folder.empty() || !std::filesystem::is_directory(folder, error)) { return {}; }
    for (const auto &entry : std::filesystem::directory_iterator(folder, error)) {
        if (!entry.is_regular_file(error) || !isKept(entry.path())) { continue; }
        found.push_back({entry.last_write_time(error), entry.path().string()});
    }
    std::sort(found.begin(), found.end(), [](const auto &a, const auto &b) { return a.first != b.first ? a.first > b.first : a.second < b.second; });
    std::vector<std::string> files;
    for (const auto &[time, file] : found) { files.push_back(file); }
    return files;
}

bool IslandSave::putAway(bool keep) {
    const std::string file = path();
    if (file.empty()) { return false; }
    std::error_code error;
    if (!std::filesystem::exists(file, error)) { return true; }
    if (!keep) {
        // Whether the file goes or stays, the island that comes next is written over it.
        std::filesystem::remove(file, error);
        return true;
    }
    const std::string aside = freeKeptPath();
    if (aside.empty()) { return false; }
    std::filesystem::rename(file, aside, error);
    return !error;
}

bool IslandSave::bringBack(const std::string &kept, bool keep) {
    const std::string file = path();
    std::error_code error;
    if (file.empty() || kept.empty() || !isKept(kept) || !std::filesystem::exists(kept, error)) { return false; }
    if (keep && std::filesystem::exists(file, error)) {
        // The island at home becomes a kept one first, under a name of its own: whatever happens
        // next, it is one of the islands of the list.
        const std::string aside = freeKeptPath();
        if (aside.empty()) { return false; }
        std::filesystem::rename(file, aside, error);
        if (error) { return false; }
        std::filesystem::rename(kept, file, error);
        if (error) {
            std::error_code back;
            std::filesystem::rename(aside, file, back);
            return false;
        }
        return true;
    }
    // An island that is not kept gives its place at once: the file is written over.
    std::filesystem::rename(kept, file, error);
    return !error;
}

bool IslandSave::drop(const std::string &kept) {
    std::error_code error;
    if (kept.empty() || !isKept(kept) || !std::filesystem::exists(kept, error)) { return false; }
    return std::filesystem::remove(kept, error) && !error;
}

bool IslandSave::park(const std::string &file) {
    std::error_code error;
    if (file.empty() || !std::filesystem::exists(file, error)) { return true; }
    const std::string aside = freePath(PARKED_START);
    if (aside.empty()) { return false; }
    std::filesystem::rename(file, aside, error);
    if (!error) { LOG_WARN("Neverland: %s is not a file of this game: it lies as %s now", file.c_str(), aside.c_str()); }
    return !error;
}

bool IslandSave::save(const std::string &file) const {
    if (file.empty()) { return false; }
    Wire::Writer w;
    w.u32(MAGIC);
    w.u16(VERSION);
    w.u32(seed);
    w.u8(hasPlayer ? 1 : 0);
    w.f32(position.x);
    w.f32(position.y);
    w.f32(position.z);
    w.f32(yaw);
    w.u8(time);
    w.u8(music ? 1 : 0);
    w.u8(pack);
    w.u8(touched ? 1 : 0);
    w.str(title);
    w.u8(starter);
    w.str(profile.name);
    w.u8(profile.avatar);
    w.u8(static_cast<uint8_t>(hotbar.size()));
    for (const Brush &b : hotbar) {
        w.u8(b.kind);
        w.u8(static_cast<uint8_t>(b.shape));
        w.u8(b.paint);
    }
    w.u32(static_cast<uint32_t>(edits.size()));
    for (const CellEdit &e : edits) {
        w.i16(e.x);
        w.i16(e.y);
        w.i16(e.z);
        w.u8(e.cell.kind);
        w.u8(e.cell.shapeId);
        w.u8(e.cell.stance);
        w.u8(e.cell.paint);
    }
    const std::string temporary = file + ".new";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        if (!out) { return false; }
        out.write(reinterpret_cast<const char *>(w.bytes.data()), static_cast<std::streamsize>(w.bytes.size()));
        if (!out) { return false; }
    }
    std::error_code error;
    std::filesystem::rename(temporary, file, error);
    return !error;
}

bool IslandSave::load(const std::string &file) {
    if (file.empty()) { return false; }
    std::ifstream in(file, std::ios::binary);
    if (!in) { return false; }
    const std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    Wire::Reader r(bytes.data(), bytes.size());
    if (r.u32() != MAGIC) { return false; }
    if (r.u16() != VERSION) { return false; }
    seed = r.u32();
    hasPlayer = r.u8() != 0;
    position.x = r.f32();
    position.y = r.f32();
    position.z = r.f32();
    yaw = r.f32();
    time = static_cast<uint8_t>(r.u8() & 3);
    music = r.u8() != 0;
    pack = r.u8();
    touched = r.u8() != 0;
    title = r.str();
    starter = r.u8();
    profile.name = r.str();
    profile.avatar = r.u8();
    const uint8_t slots = r.u8();
    hotbar.clear();
    for (uint8_t i = 0; i < slots; i++) {
        Brush b;
        b.kind = r.u8();
        b.shape = static_cast<Shape>(r.u8());
        b.paint = r.u8();
        if (!Blocks::exists(b.kind) || b.kind == Kinds::AIR) { b.kind = Kinds::PLASTER; }
        // A slot shows what it places: a shape its kind does not take any more is the one a hand
        // puts instead.
        b.shape = Builder::fitShape(b.kind, b.shape);
        hotbar.push_back(b);
    }
    const uint32_t count = r.u32();
    if (!r.ok() || count > r.left() / 10 + 1) { return false; }
    edits.resize(count);
    for (CellEdit &e : edits) {
        e.x = r.i16();
        e.y = r.i16();
        e.z = r.i16();
        e.cell.kind = r.u8();
        e.cell.shapeId = r.u8();
        e.cell.stance = r.u8();
        e.cell.paint = r.u8();
        // A kind or a shape this game does not know is nothing: air.
        if (!Blocks::exists(e.cell.kind) || Blocks::shape(e.cell.shape()).name[0] == '\0') { e.cell = Cell(); }
    }
    return r.ok();
}

} // namespace nl
