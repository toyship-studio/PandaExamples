#include "Game/IslandSave.hpp"

#include "Net/Wire.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Logger.hpp>

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace nl {

namespace {
    constexpr uint32_t MAGIC = 0x444E4C4E; // "NLND"
    constexpr uint16_t VERSION = 5;
    constexpr uint16_t VERSION_BEFORE_SHAPE = 4;   // the first shape of an island, in a world 160 cells wide
    constexpr uint16_t VERSION_BEFORE_TOUCHED = 3; // no word on whether the island was built on: one with edits was
    constexpr uint16_t VERSION_WITH_TURN = 2;      // a slot of the hands had a turn of its own: read and dropped

    std::string inSaveFolder(const char *name) {
        const std::string folder = Bamboo::ApplicationAPI::getPersistentDataPath();
        if (folder.empty()) { return {}; }
        return (std::filesystem::path(folder) / name).string();
    }
} // namespace

std::string IslandSave::path() {
    return inSaveFolder("island.nlsave");
}

std::string IslandSave::beforePath() {
    return inSaveFolder("island.before.nlsave");
}

bool IslandSave::hasBefore() {
    const std::string before = beforePath();
    std::error_code error;
    return !before.empty() && std::filesystem::exists(before, error);
}

bool IslandSave::putAway(bool keep) {
    const std::string file = path(), before = beforePath();
    if (file.empty()) { return false; }
    std::error_code error;
    if (!std::filesystem::exists(file, error)) { return true; }
    if (keep) {
        std::filesystem::rename(file, before, error); // takes the place of an older one
    } else {
        std::filesystem::remove(file, error);
    }
    return !error;
}

bool IslandSave::bringBack(bool keep) {
    const std::string file = path(), before = beforePath();
    if (!hasBefore()) { return false; }
    std::error_code error;
    const std::string aside = file + ".aside";
    const bool current = std::filesystem::exists(file, error);
    if (current) {
        std::filesystem::rename(file, aside, error);
        if (error) { return false; }
    }
    std::filesystem::rename(before, file, error);
    if (error) {
        if (current) { std::filesystem::rename(aside, file, error); }
        return false;
    }
    if (current) {
        if (keep) {
            std::filesystem::rename(aside, before, error);
        } else {
            std::filesystem::remove(aside, error);
        }
    }
    return true;
}

bool IslandSave::save(const std::string &file) const {
    if (file.empty()) { return false; }
    Wire::Writer w;
    w.u32(MAGIC);
    w.u16(VERSION);
    w.u32(seed);
    w.u8(shape);
    w.u8(hasPlayer ? 1 : 0);
    w.f32(position.x);
    w.f32(position.y);
    w.f32(position.z);
    w.f32(yaw);
    w.u8(time);
    w.u8(music ? 1 : 0);
    w.u8(touched ? 1 : 0);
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
        w.u8(e.cell.form);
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
    const uint16_t version = r.u16();
    // An island built with the game before is not lost to a new one: the cells are the same.
    if (version > VERSION || version < VERSION_WITH_TURN) {
        LOG_WARN("Neverland: the save is of version %u, this game reads %u", version, VERSION);
        return false;
    }
    seed = r.u32();
    shape = version > VERSION_BEFORE_SHAPE ? r.u8() : IslandGenerator::SHAPE_FIRST;
    if (shape != IslandGenerator::SHAPE_FIRST && shape != IslandGenerator::SHAPE_WIDE) { return false; }
    hasPlayer = r.u8() != 0;
    position.x = r.f32();
    position.y = r.f32();
    position.z = r.f32();
    yaw = r.f32();
    time = static_cast<uint8_t>(r.u8() & 3);
    music = r.u8() != 0;
    const bool knowsTouched = version > VERSION_BEFORE_TOUCHED;
    if (knowsTouched) { touched = r.u8() != 0; }
    profile.name = r.str();
    profile.avatar = r.u8();
    const uint8_t slots = r.u8();
    hotbar.clear();
    for (uint8_t i = 0; i < slots; i++) {
        Brush b;
        b.kind = r.u8();
        b.shape = static_cast<Shape>(r.u8());
        b.paint = r.u8();
        if (version == VERSION_WITH_TURN) { r.u8(); }
        if (!Blocks::exists(b.kind) || b.kind == Kinds::AIR) { b.kind = Kinds::PLASTER; }
        // A slot shows what it places: a shape its kind does not take any more is the one a hand
        // puts instead.
        b.shape = Builder::fitShape(b.kind, b.shape);
        hotbar.push_back(b);
    }
    const uint32_t count = r.u32();
    if (!r.ok() || count > r.left() / 9 + 1) { return false; }
    edits.resize(count);
    for (CellEdit &e : edits) {
        e.x = r.i16();
        e.y = r.i16();
        e.z = r.i16();
        e.cell.kind = r.u8();
        e.cell.form = r.u8();
        e.cell.paint = r.u8();
        if (!Blocks::exists(e.cell.kind)) { e.cell = Cell(); }
    }
    if (!knowsTouched) { touched = !edits.empty(); }
    // The cells of a file written in the narrower world lie where its island lies in this one.
    if (version <= VERSION_BEFORE_SHAPE) {
        const int shift = IslandGenerator::shift(shape);
        position.x += static_cast<float>(shift);
        position.z += static_cast<float>(shift);
        for (CellEdit &e : edits) {
            e.x = static_cast<int16_t>(e.x + shift);
            e.z = static_cast<int16_t>(e.z + shift);
        }
    }
    return r.ok();
}

} // namespace nl
