#include "NeverlandGame.hpp"

#include "World/IslandGenerator.hpp"
#include "World/Models.hpp"
#include "World/Shapes.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Assets/MeshAPI.hpp>
#include <Bamboo/Components/CameraComponentAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/Haptics.hpp>
#include <Bamboo/Logger.hpp>

#include <glm/gtc/quaternion.hpp>

#if defined(__APPLE__)
#include <TargetConditionals.h>
#endif

#include <algorithm>
#include <chrono>
#include <cmath>
#include <random>

using namespace nl;

namespace {
    constexpr uint32_t DEFAULT_SEED = 20261117;
    constexpr float REACH = 14.f;        // how far a hand reaches, in cells: a wall is built from across the room
    constexpr float SAVE_PERIOD = 20.f;  // seconds between the saves of a changed island
    constexpr float NOTICE_TIME = 4.f;
    constexpr float TAG_DISTANCE = 48.f; // the names of the players farther away are not shown
    constexpr uint8_t EMOTE_HEART = 1;
    constexpr uint8_t EMOTE_SLEEP = 2;   // to the host: the guest went to bed

    // The height of the seat of a kind over the floor of its cell, 0 — not a seat.
    float seatHeight(Kind kind) {
        switch (kind) {
            case Kinds::CHAIR: return 10.f / 16.f;
            case Kinds::STOOL: return 10.5f / 16.f;
            case Kinds::ARMCHAIR:
            case Kinds::SOFA: return 9.f / 16.f;
            case Kinds::BENCH: return 8.f / 16.f;
            case Kinds::POUF: return 7.2f / 16.f;
            case Kinds::SWING: return 5.2f / 16.f;
            default: return 0.f;
        }
    }

    // The yaw a player has looking the way a facing does (yaw 0 looks along −Z).
    float yawOf(Facing facing) {
        const glm::ivec3 v = facingVector(facing);
        return std::atan2(-static_cast<float>(v.x), -static_cast<float>(v.z));
    }

    Sky::Time afterSleep(Sky::Time now) {
        return now == Sky::Time::Evening || now == Sky::Time::Night ? Sky::Time::Morning : Sky::Time::Evening;
    }

    double millisecondsSince(std::chrono::steady_clock::time_point start) {
        return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
    }

    Brush brush(Kind kind, Shape shape, uint8_t paint = 0) {
        Brush b;
        b.kind = kind;
        b.shape = shape;
        b.paint = paint;
        return b;
    }

    std::vector<Brush> defaultHotbar() {
        return {brush(Kinds::PLASTER, Shape::Cube),       brush(Kinds::PLANKS_WARM, Shape::Cube), brush(Kinds::ROOF_TILES, Shape::Slope),
                brush(Kinds::WINDOW, Shape::Model),       brush(Kinds::DOOR_LOW, Shape::Model),   brush(Kinds::PLANKS_WARM, Shape::Slab),
                brush(Kinds::FLOWER_TULIP, Shape::Cross), brush(Kinds::LANTERN, Shape::Model),    brush(Kinds::TABLE, Shape::Model)};
    }

    glm::quat viewRotation(const Player &player) {
        return glm::angleAxis(player.yaw(), glm::vec3(0, 1, 0)) * glm::angleAxis(player.pitch(), glm::vec3(1, 0, 0));
    }
} // namespace

/* ------------------------------ the island ------------------------------ */

void NeverlandGame::loadModels() {
    size_t read = 0, triangles = 0;
    for (size_t i = 0; i < models.size() && i < static_cast<size_t>(Model::COUNT); i++) {
        MeshData data;
        if (!models[i].id() || !MeshAPI::read(models[i], data)) {
            LOG_WARN("Neverland: the model %s is not there", Model::NAMES[i]);
            continue;
        }
        std::vector<Models::Vertex> vertices;
        vertices.reserve(data.vertices.size());
        for (const Vertex &v : data.vertices) {
            Models::Vertex vertex;
            vertex.position = glm::vec3(v.pos.x, v.pos.y, v.pos.z);
            vertex.normal = glm::vec3(v.normal.x, v.normal.y, v.normal.z);
            vertex.color = glm::vec3(v.color.x, v.color.y, v.color.z);
            vertex.part = Models::partOf(v.color.w);
            Models::pictureOf(v.uv.x, v.uv.y, vertex.tile, vertex.uv);
            vertices.push_back(vertex);
        }
        triangles += data.indices.size() / 3;
        Models::set(static_cast<Model::Id>(i), std::move(vertices), std::move(data.indices));
        read++;
    }
    if (read < static_cast<size_t>(Model::COUNT)) {
        LOG_WARN("Neverland: %zu of %d models of the furniture were read (the `models` field: Tools/make_world.py)", read,
                 static_cast<int>(Model::COUNT));
    } else {
        LOG_INFO("Neverland: %zu models of the furniture, %zu triangles", read, triangles);
    }
}

void NeverlandGame::buildIsland(uint32_t islandSeed, uint8_t shape, const std::vector<CellEdit> &edits) {
    const auto started = std::chrono::steady_clock::now();
    m_seed = islandSeed;
    m_shape = shape;
    m_hasCorner = false;
    m_pet = Pet(); // it comes to the player on the next frame
    auto world = std::make_unique<VoxelWorld>();
    IslandGenerator::generate(*world, islandSeed, shape);
    const double generated = millisecondsSince(started);
    world->restore(edits);
    // An island built before the arch of roses grew: its arches take the cells over them. (A
    // guest gets the edits of the host, already whole: nothing is taken there.)
    if (Builder::completeThings(*world) > 0 && !m_visiting) { m_saveDirty = true; }
    world->lightAll();
    const double lit = millisecondsSince(started);
    // What can grow into the wide shape: an island of the first one with nothing built off its meadow.
    m_widens = shape == IslandGenerator::SHAPE_FIRST;
    for (const CellEdit &e : edits) { m_widens = m_widens && onFirstMeadow(e.x, e.z); }
    world->onEdit = [this](int x, int y, int z, const Cell &before, const Cell &after) {
        if (!m_applyingRemote) { m_session.localEdit(x, y, z, after); }
        m_widens = m_widens && onFirstMeadow(x, z);
        if (!m_visiting) {
            m_saveDirty = true;
            m_touched = true;
        }
        // What goes — by a hand, an area, Undo or a friend — goes in chips.
        if (!before.isAir() && after.isAir()) {
            m_chips.burst(*m_world, glm::ivec3(x, y, z), before, m_sky.light(), WorldView::lampIntensity(m_sky.night()));
        }
    };
    m_world = std::move(world);
    m_builder = std::make_unique<Builder>(*m_world);
    if (!m_viewReady) {
        m_view.initialize(*m_world, WorldView::Materials{opaqueMaterial, cutoutMaterial, glassMaterial, outlineMaterial});
        m_viewReady = true;
    } else {
        m_view.setWorld(*m_world);
    }
    m_view.update(0.f, m_player.eye(), true);
    LOG_INFO("Neverland: the island %u of shape %u with %zu edits — generated %.0f ms, lit %.0f ms, meshed %.0f ms, %zu vertices",
             islandSeed, static_cast<unsigned>(shape), edits.size(), generated, lit - generated, millisecondsSince(started) - lit,
             m_view.vertexCount());
}

void NeverlandGame::saveHome() {
    if (m_visiting || !m_world) { return; }
    IslandSave save;
    save.seed = m_seed;
    save.shape = m_shape;
    save.hasPlayer = true;
    save.position = m_player.feet();
    save.yaw = m_player.yaw();
    save.time = static_cast<uint8_t>(m_sky.time());
    save.music = m_sounds.music();
    save.touched = m_touched;
    save.profile = m_profile;
    save.hotbar = m_hotbar;
    save.edits = m_world->edits();
    const std::string path = IslandSave::path();
    if (save.save(path)) {
        m_saveDirty = false;
    } else {
        LOG_WARN("Neverland: the island cannot be saved to %s", path.c_str());
    }
    m_sinceSave = 0.f;
}

void NeverlandGame::goHome() {
    IslandSave save;
    const bool loaded = save.load(IslandSave::path());
    m_visiting = false;
    buildIsland(loaded ? save.seed : m_seed, loaded ? save.shape : m_shape, loaded ? save.edits : std::vector<CellEdit>());
    if (loaded && save.hasPlayer) {
        m_player.place(save.position, save.yaw);
    } else {
        float x = 0.f, y = 0.f, z = 0.f;
        IslandGenerator::spawnPoint(*m_world, x, y, z);
        m_player.place(glm::vec3(x, y, z), 0.f);
    }
    if (loaded) { m_sky.set(static_cast<Sky::Time>(save.time)); }
    m_touched = loaded && save.touched;
    // What changed in the hands while away goes into the save with the next one.
    m_saveDirty = true;
}

void NeverlandGame::newIsland(Starter starter) {
    if (m_visiting || !m_world) { return; }
    // The island there is goes into its file as it is, and the file is put away.
    saveHome();
    IslandSave::putAway(m_touched);
    std::random_device random;
    uint32_t islandSeed = random();
    if (islandSeed == 0) { islandSeed = DEFAULT_SEED; }
    buildIsland(islandSeed, IslandGenerator::SHAPE_NEW, Starters::edits(starter));
    float x = 0.f, y = 0.f, z = 0.f;
    IslandGenerator::spawnPoint(*m_world, x, y, z);
    m_player.place(glm::vec3(x, y, z), 0.f);
    m_player.setPitch(-0.12f);
    m_player.setFlying(false);
    m_sky.set(Sky::Time::Day);
    m_touched = false;
    saveHome();
    islandChanged(starter == Starter::Cottage ? "A new island, with a little house" : "A new island");
}

void NeverlandGame::islandBefore() {
    if (m_visiting || !m_world) { return; }
    saveHome();
    if (!IslandSave::bringBack(m_touched)) { return; }
    goHome();
    m_player.setFlying(false);
    islandChanged("Back on the island before");
}

bool NeverlandGame::onFirstMeadow(int x, int z) const {
    const float dx = static_cast<float>(x) + 0.5f - static_cast<float>(IslandGenerator::CENTER_X);
    const float dz = static_cast<float>(z) + 0.5f - static_cast<float>(IslandGenerator::CENTER_Z);
    return std::hypot(dx, dz) <= IslandGenerator::meadow(IslandGenerator::SHAPE_FIRST);
}

void NeverlandGame::widenIsland() {
    if (m_visiting || !m_world || !m_widens) { return; }
    // The island as it is goes into its file and is put away — the way back —, and the same
    // seed in the wide shape takes everything built: it stands on the same flat ground there.
    const std::vector<CellEdit> edits = m_world->edits();
    saveHome();
    IslandSave::putAway(true);
    buildIsland(m_seed, IslandGenerator::SHAPE_WIDE, edits);
    // Who stood off the meadow stood on a hill that is another hill now.
    const glm::vec3 feet = m_player.feet();
    if (!onFirstMeadow(static_cast<int>(std::floor(feet.x)), static_cast<int>(std::floor(feet.z)))) {
        float x = 0.f, y = 0.f, z = 0.f;
        IslandGenerator::spawnPoint(*m_world, x, y, z);
        m_player.place(glm::vec3(x, y, z), m_player.yaw());
    }
    m_touched = true;
    saveHome();
    islandChanged("The island is wider now");
}

void NeverlandGame::islandChanged(const std::string &notice) {
    m_hasBefore = IslandSave::hasBefore();
    m_area = false;
    m_hasCorner = false;
    // Who was visiting stood on the island that is gone: they go home, and can come again.
    m_session.host();
    notify(notice);
    m_sounds.hello();
}

void NeverlandGame::notify(const std::string &text) {
    m_notice = text;
    m_noticeLeft = NOTICE_TIME;
}

void NeverlandGame::chooseAnimal(uint8_t animal) {
    m_profile.avatar = animal;
    m_profile.name = Animals::name(animal);
    m_session.setProfile(m_profile);
    m_saveDirty = true;
}

void NeverlandGame::sleep() {
    if (m_visiting) {
        m_session.emote(EMOTE_SLEEP);
        notify("Zzz... sweet dreams");
        return;
    }
    const Sky::Time next = afterSleep(m_sky.time());
    m_sky.set(next);
    m_session.timeChanged(static_cast<uint8_t>(next));
    m_saveDirty = true;
    notify(next == Sky::Time::Morning ? "Good morning!" : "What a nice nap");
}

void NeverlandGame::chooseTime(Sky::Time time) {
    // The sky of an island is its host's.
    if (m_visiting) {
        notify("The time here is " + m_session.hostName() + "'s");
        return;
    }
    m_sky.set(time);
    m_session.timeChanged(static_cast<uint8_t>(time));
    m_saveDirty = true;
}

/* ------------------------------ the script ------------------------------ */

void NeverlandGame::start() {
    loadModels();
    IslandSave save;
    const bool loaded = save.load(IslandSave::path());
    const uint32_t fieldSeed = seed != 0 ? static_cast<uint32_t>(seed) : DEFAULT_SEED;
    buildIsland(loaded ? save.seed : fieldSeed, loaded ? save.shape : IslandGenerator::SHAPE_NEW,
                loaded ? save.edits : std::vector<CellEdit>());
    if (loaded && save.hasPlayer) {
        m_player.place(save.position, save.yaw);
    } else {
        float x = 0.f, y = 0.f, z = 0.f;
        IslandGenerator::spawnPoint(*m_world, x, y, z);
        m_player.place(glm::vec3(x, y, z), 0.f);
    }
    m_player.setPitch(-0.12f);
    if (camera.isValid()) { CameraComponentAPI::setFieldOfView(camera, fieldOfView); }

    m_hotbar = loaded && save.hotbar.size() == 9 ? save.hotbar : defaultHotbar();
    m_brush = m_hotbar[0];
    m_profile = loaded ? save.profile : Profile();
    // The first start picks an animal by chance: two phones that start together are not both a
    // bunny on two "Bunny's island"s.
    if (!loaded) { m_profile.avatar = static_cast<uint8_t>(std::random_device()() % Animals::COUNT); }
    if (m_profile.avatar >= Animals::COUNT) { m_profile.avatar = 0; }
    m_profile.name = Animals::name(m_profile.avatar);
    m_touched = loaded && save.touched;
    m_hasBefore = IslandSave::hasBefore();
#if defined(__APPLE__) && defined(TARGET_OS_IPHONE) && TARGET_OS_IPHONE
    m_touchSeen = true;
#endif
    if (!m_icons.initialize(atlas, icons)) {
        LOG_WARN("Neverland: the atlas or the icons field is empty: the buttons have no pictures (Tools/make_world.py)");
    }
    HudActions actions;
    actions.selectSlot = [this](int slot) {
        selectSlot(slot);
        m_sounds.click();
    };
    actions.selectTool = [this](Tool tool) {
        takeTool(tool);
        m_sounds.click();
    };
    actions.selectShape = [this](Shape shape) {
        m_brush.shape = shape;
        storeBrush();
        m_tool = Tool::Build;
        m_sounds.click();
    };
    actions.paintBlock = [this](uint8_t paint) {
        m_brush.paint = paint;
        storeBrush();
        m_tool = Tool::Build;
        m_sounds.click();
    };
    actions.selectPaint = [this](uint8_t paint) {
        m_paint = paint;
        m_sounds.click();
    };
    actions.chooseKind = [this](Kind kind) {
        takeIntoHands(brush(kind, Builder::defaultShape(kind)));
        m_sounds.click();
    };
    actions.undo = [this] {
        if (m_builder->undo()) { m_sounds.hand(Sounds::Hand::Erase, m_player.eye()); }
    };
    actions.openMenu = [this] {
        m_menu.show(!m_menu.isOpen());
        m_sounds.click();
    };
    actions.toggleArea = [this] {
        m_area = !m_area;
        m_hasCorner = false;
        m_sounds.click();
        if (m_area) { notify("Area: tap two corners"); }
    };
    actions.areaHeight = [this](int step) {
        m_areaHeight = std::clamp(m_areaHeight + step, 1, 12);
        m_sounds.click();
    };
    actions.sendHeart = [this] { sendHeart(); };
    m_hud.initialize(m_icons, std::move(actions));

    MenuActions menuActions;
    menuActions.chooseAnimal = [this](uint8_t animal) {
        chooseAnimal(animal);
        m_sounds.click();
    };
    menuActions.visit = [this](const Bamboo::Net::LocalService &island) {
        notify("Going to " + island.name + "...");
        m_session.join(island);
    };
    menuActions.goHome = [this] { m_session.leave(); };
    menuActions.chooseTime = [this](int time) {
        chooseTime(static_cast<Sky::Time>(time));
        m_sounds.click();
    };
    menuActions.photo = [this] {
        m_photo = true;
        m_hud.setHidden(true);
    };
    menuActions.setMusic = [this](bool on) {
        m_sounds.setMusic(on);
        m_sounds.click();
        m_saveDirty = true;
    };
    menuActions.newIsland = [this](int starter) { newIsland(static_cast<Starter>(starter)); };
    menuActions.islandBefore = [this] { islandBefore(); };
    menuActions.widenIsland = [this] { widenIsland(); };
    m_menu.initialize(m_hud.root(), m_icons, std::move(menuActions));

    m_sky.initialize(sun, sky, skyMaterial, Sky::Maps{skyMorning, skyDay, skyEvening, skyNight},
                     loaded ? static_cast<Sky::Time>(save.time) : Sky::Time::Day);
    m_avatars.initialize(opaqueMaterial);
    m_critters.initialize(glowMaterial.id() ? glowMaterial : outlineMaterial, cutoutMaterial);
    m_chips.initialize();
    m_sounds.initialize(
        SoundClips{soundPlace, soundErase, soundPaint, soundUse, soundSteps, soundClick, soundHeart, soundHello, soundPurr, airDay, airNight,
                   soundBirds, soundCrickets},
        MusicPieces{musicCalm, musicLively, musicCalmVolumes, musicLivelyVolumes}
    );
    m_sounds.setMusic(!loaded || save.music);
    m_session.initialize(this, m_profile);
    m_session.host();
    m_saveDirty = !loaded;
    m_showHint = !loaded;
    placeCamera();
}

void NeverlandGame::onApplicationPause(bool paused) {
    if (paused && m_saveDirty) { saveHome(); }
}

void NeverlandGame::shutdown() {
    if (m_saveDirty) { saveHome(); }
    ApplicationAPI::setCursorLocked(false);
    m_session.shutdown();
    m_avatars.shutdown();
    m_critters.shutdown();
    m_menu.shutdown();
    m_hud.shutdown();
    m_icons.shutdown();
    m_view.shutdown();
}

/* ------------------------------ the network ------------------------------ */

void NeverlandGame::sessionJoined(uint32_t islandSeed, uint8_t shape, uint8_t time, const std::vector<CellEdit> &edits) {
    // The island at home goes into the save as it is before the visit.
    if (!m_visiting) { saveHome(); }
    m_visiting = true;
    buildIsland(islandSeed, shape, edits);
    float x = 0.f, y = 0.f, z = 0.f;
    IslandGenerator::spawnPoint(*m_world, x, y, z);
    m_player.place(glm::vec3(x + 1.5f, y, z + 1.5f), m_player.yaw());
    m_player.setFlying(false);
    m_sky.set(static_cast<Sky::Time>(time & 3));
    notify("Welcome to " + m_session.hostName() + "'s island");
    m_sounds.hello();
}

void NeverlandGame::sessionEdits(const std::vector<CellEdit> &edits) {
    m_applyingRemote = true;
    bool sounded = false;
    for (const CellEdit &e : edits) {
        // An edit of this player coming back from the host changes nothing and is not heard twice.
        if (!m_world->edit(e.x, e.y, e.z, e.cell) || sounded) { continue; }
        sounded = true;
        m_sounds.hand(e.cell.isAir() ? Sounds::Hand::Erase : Sounds::Hand::Place, glm::vec3(e.x, e.y, e.z) + glm::vec3(0.5f));
    }
    m_applyingRemote = false;
}

void NeverlandGame::sessionEmote(uint8_t player, uint8_t emote) {
    std::string name = "A friend";
    for (const RemotePlayer &p : m_session.players()) {
        if (p.id == player) { name = p.name; }
    }
    if (emote == EMOTE_SLEEP) {
        // A guest lay down in a bed of this island: the sky of the host turns for everyone.
        if (m_session.role() != Session::Role::Hosting) { return; }
        const Sky::Time next = afterSleep(m_sky.time());
        m_sky.set(next);
        m_session.timeChanged(static_cast<uint8_t>(next));
        m_saveDirty = true;
        notify(name + " slept: " + (next == Sky::Time::Morning ? "good morning!" : "it is evening"));
        return;
    }
    m_avatars.hearts(player);
    m_sounds.heart();
    notify(name + " sent you a heart");
}

void NeverlandGame::sessionTime(uint8_t time) {
    m_sky.set(static_cast<Sky::Time>(time & 3));
}

void NeverlandGame::sessionEnded(const std::string &why) {
    notify(why);
    if (m_visiting) { goHome(); }
    m_session.host();
}

void NeverlandGame::sessionPeer(const RemotePlayer &player, bool joined) {
    if (joined) { m_sounds.hello(); }
    if (m_session.role() == Session::Role::Hosting) {
        notify(player.name + (joined ? " came to visit" : " went home"));
    } else if (player.id != 0) {
        notify(player.name + (joined ? " is here too" : " left"));
    }
}

void NeverlandGame::sessionIsland(uint32_t &islandSeed, uint8_t &shape) {
    islandSeed = m_seed;
    shape = m_shape;
}

uint8_t NeverlandGame::sessionTimeOfDay() {
    return static_cast<uint8_t>(m_sky.time());
}

std::vector<CellEdit> NeverlandGame::sessionSnapshot() {
    return m_world->edits();
}

/* ------------------------------ the frame ------------------------------ */

void NeverlandGame::storeBrush() {
    if (m_slot >= 0 && m_slot < static_cast<int>(m_hotbar.size())) { m_hotbar[static_cast<size_t>(m_slot)] = m_brush; }
    m_saveDirty = true;
}

void NeverlandGame::selectSlot(int slot) {
    if (slot < 0 || slot >= static_cast<int>(m_hotbar.size())) { return; }
    m_slot = slot;
    m_brush = m_hotbar[static_cast<size_t>(slot)];
    // A block taken into the hand is there to be built with.
    m_tool = Tool::Build;
}

void NeverlandGame::takeTool(Tool tool) {
    m_tool = tool;
    // The brush, the first time it is taken: where its paints are.
    if (tool == Tool::Paint && !m_brushExplained) {
        m_brushExplained = true;
        notify(m_touchSeen ? "Tap the brush again for its paints" : "Q opens the paints of the brush");
    }
}

void NeverlandGame::takeIntoHands(const Brush &thing) {
    const auto held = std::find(m_hotbar.begin(), m_hotbar.end(), thing);
    if (held != m_hotbar.end()) {
        m_slot = static_cast<int>(held - m_hotbar.begin());
    } else {
        m_hotbar.insert(m_hotbar.begin(), thing);
        m_hotbar.pop_back();
        m_slot = 0;
        m_saveDirty = true;
    }
    m_brush = thing;
    m_tool = Tool::Build;
}

void NeverlandGame::sendHeart() {
    m_session.emote(EMOTE_HEART);
    m_hud.burstHearts();
    m_sounds.heart();
}

std::string NeverlandGame::statusLine() const {
    switch (m_session.role()) {
        case Session::Role::Guest: return m_session.hostName() + "'s island";
        case Session::Role::Connecting: return "On the way...";
        case Session::Role::Hosting:
        case Session::Role::Offline: break;
    }
    std::string line = "Your island";
    const auto &players = m_session.players();
    if (!players.empty()) {
        line += " · ";
        for (size_t i = 0; i < players.size(); i++) { line += (i ? ", " : "") + players[i].name; }
        line += players.size() == 1 ? " is here" : " are here";
    }
    return line;
}

HudState NeverlandGame::hudState(const ControlFrame &frame) const {
    HudState state;
    state.tool = m_tool;
    state.hotbar = m_hotbar;
    state.slot = m_slot;
    state.brush = m_brush;
    state.paint = m_paint;
    state.flying = m_player.flying();
    state.area = m_area;
    state.areaHeight = m_areaHeight;
    state.canUndo = m_builder->canUndo();
    state.touch = m_touchSeen;
    state.crosshair = !m_photo && ApplicationAPI::isCursorLocked();
    state.status = statusLine();
    state.notice = m_noticeLeft > 0.f ? m_notice : std::string();
    // The title stays a moment and fades; the first touch takes it away.
    state.title = m_photo ? 0.f : std::clamp(1.f - (m_time - 2.4f) / 1.2f, 0.f, 1.f);
    if (m_showHint) {
        state.hint = m_touchSeen ? "Left thumb walks, pushed far it runs · drag to look · tap builds · hold breaks\n"
                                   "Tap the block in hand again for its shapes and paints · jump twice to fly"
                                 : "WASD walk, Shift runs · the mouse looks · right click builds · left click breaks\n"
                                   "E blocks · Q shapes and paints · P brush · Space twice to fly, Ctrl sinks · Alt frees the cursor · Esc menu";
    }
    state.stickActive = frame.stickActive;
    state.stickOrigin = frame.stickOrigin;
    state.stickThumb = frame.stickThumb;
    state.pace = glm::length(frame.intent.move);
    if (!m_menu.isOpen() && !m_hud.overlayOpen()) {
        for (const RemotePlayer &p : m_session.players()) {
            if (p.id == Session::PET_ID) { continue; }
            const glm::vec3 head = p.position + glm::vec3(0.f, 2.05f, 0.f);
            const glm::vec3 toHead = head - m_player.eye();
            const float distance = glm::length(toHead);
            if (distance > TAG_DISTANCE || distance < 0.5f) { continue; }
            // A name behind a wall is not shown.
            RayHit hit;
            if (raycast(*m_world, m_player.eye(), toHead / distance, distance - 0.6f, hit, false)) { continue; }
            glm::vec2 point;
            if (worldToScreen(head, point)) { state.tags.push_back({p.name, point}); }
        }
    }
    return state;
}

MenuState NeverlandGame::menuState() const {
    MenuState state;
    state.animal = m_profile.avatar;
    state.guest = m_visiting;
    state.hostName = m_session.hostName();
    for (const RemotePlayer &p : m_session.players()) {
        if (!(m_visiting && p.id == 0) && p.id != Session::PET_ID) { state.here.push_back(p.name); }
    }
    if (!m_visiting) { state.islands = m_session.islands(); }
    state.timeChoice = static_cast<int>(m_sky.time());
    state.music = m_sounds.music();
    state.islandBefore = m_hasBefore;
    state.islandBuilt = m_touched;
    state.islandWidens = m_widens && !m_visiting;
    return state;
}

void NeverlandGame::placeCamera() {
    if (!camera.isValid()) { return; }
    const glm::vec3 eye = m_player.eye();
    const glm::quat q = viewRotation(m_player);
    TransformComponentAPI::setPosition(camera, Vec3(eye.x, eye.y, eye.z));
    TransformComponentAPI::setRotation(camera, Quat(q.x, q.y, q.z, q.w));
}

bool NeverlandGame::rayFromScreen(glm::vec2 point, glm::vec3 &origin, glm::vec3 &direction) const {
    const float width = static_cast<float>(ApplicationAPI::getWidth());
    const float height = static_cast<float>(ApplicationAPI::getHeight());
    if (width <= 0.f || height <= 0.f) { return false; }
    const float tanHalf = std::tan(glm::radians(fieldOfView) * 0.5f);
    const float nx = 2.f * point.x / width - 1.f, ny = 1.f - 2.f * point.y / height;
    const glm::vec3 local = glm::normalize(glm::vec3(nx * tanHalf * width / height, ny * tanHalf, -1.f));
    origin = m_player.eye();
    direction = viewRotation(m_player) * local;
    return true;
}

bool NeverlandGame::worldToScreen(glm::vec3 point, glm::vec2 &out) const {
    const float width = static_cast<float>(ApplicationAPI::getWidth());
    const float height = static_cast<float>(ApplicationAPI::getHeight());
    if (width <= 0.f || height <= 0.f) { return false; }
    const glm::vec3 local = glm::inverse(viewRotation(m_player)) * (point - m_player.eye());
    if (local.z > -0.2f) { return false; } // behind the eye
    const float tanHalf = std::tan(glm::radians(fieldOfView) * 0.5f);
    const float nx = local.x / (-local.z * tanHalf * width / height);
    const float ny = local.y / (-local.z * tanHalf);
    if (std::abs(nx) > 1.1f || std::abs(ny) > 1.1f) { return false; }
    out = glm::vec2((nx + 1.f) * 0.5f * width, (1.f - ny) * 0.5f * height);
    return true;
}

namespace {
    // The distance along a ray to a box, or a negative number when the ray misses it.
    float rayBox(glm::vec3 origin, glm::vec3 direction, glm::vec3 lo, glm::vec3 hi) {
        float near = 0.f, far = 1e9f;
        for (int a = 0; a < 3; a++) {
            if (std::abs(direction[a]) < 1e-6f) {
                if (origin[a] < lo[a] || origin[a] > hi[a]) { return -1.f; }
                continue;
            }
            float t0 = (lo[a] - origin[a]) / direction[a], t1 = (hi[a] - origin[a]) / direction[a];
            if (t0 > t1) { std::swap(t0, t1); }
            near = std::max(near, t0);
            far = std::min(far, t1);
            if (near > far) { return -1.f; }
        }
        return near;
    }
} // namespace

void NeverlandGame::applyTap(const ControlFrame::Tap &tap) {
    using TapKind = ControlFrame::TapKind;
    glm::vec3 origin, direction;
    if (!rayFromScreen(tap.position, origin, direction)) { return; }
    RayHit hit;
    // A block is placed through the grass and the flowers; everything else touches them.
    const bool throughPlants = tap.kind == TapKind::Use && m_tool == Tool::Build && Blocks::info(m_brush.kind).shape != Shape::Cross;
    const bool hitWorld = raycast(*m_world, origin, direction, REACH, hit, !throughPlants);
    // A tap on Tomi pets him, whatever is in the hand: he purrs.
    if (tap.kind == TapKind::Use) {
        for (const RemotePlayer &p : m_figures) {
            if (p.id != Session::PET_ID) { continue; }
            // A generous box: a cat is small and a finger is not.
            const float t = rayBox(origin, direction, p.position - glm::vec3(0.45f, 0.f, 0.45f), p.position + glm::vec3(0.45f, 0.75f, 0.45f));
            if (t >= 0.f && t < REACH && (!hitWorld || t < hit.distance + 0.3f)) {
                if (!m_visiting) { m_pet.pet(m_player.feet()); }
                m_avatars.hearts(p.id);
                m_sounds.purr(p.position);
                notify("Tomi purrs");
                return;
            }
        }
    }
    if (!hitWorld) { return; }
    const Cell target = m_world->get(hit.cell.x, hit.cell.y, hit.cell.z);
    const glm::vec3 at = glm::vec3(hit.cell) + glm::vec3(0.5f);
    if (tap.kind == TapKind::Pick) {
        Brush picked;
        if (m_builder->pick(hit, picked)) {
            takeIntoHands(picked);
            m_sounds.click();
        }
        return;
    }
    // A finger held on a block breaks it; with the paint in hand it takes the paint of the block —
    // once: a finger that stays takes nothing more.
    if (tap.kind == TapKind::Hold && m_tool == Tool::Paint) {
        if (tap.again) { return; }
        if (Blocks::info(target.kind).paintable) {
            m_paint = target.paint;
            m_sounds.click();
            notify(std::string("Paint: ") + Palette::color(m_paint).name);
        }
        return;
    }
    const Tool tool = tap.kind == TapKind::Use ? m_tool : Tool::Erase;
    if (m_area) {
        applyAreaTap(hit, tool);
        return;
    }
    switch (tool) {
        case Tool::Build: {
            // A door and a lamp are used, a bed is slept in, a seat is sat on — not built upon.
            // With Control held the block goes there anyway.
            if (!m_sneaking) {
                if (target.kind == Kinds::BED_FOOT || target.kind == Kinds::BED_HEAD) {
                    sleep();
                    return;
                }
                if (seatHeight(target.kind) > 0.f) {
                    // Facing where the seat faces, standing up in front of it.
                    const glm::ivec3 front = facingVector(target.facing());
                    const glm::vec3 floor(static_cast<float>(hit.cell.x) + 0.5f, static_cast<float>(hit.cell.y), static_cast<float>(hit.cell.z) + 0.5f);
                    m_player.sit(floor, yawOf(target.facing()), floor + glm::vec3(front));
                    m_player.setPitch(-0.1f);
                    m_sounds.hand(Sounds::Hand::Use, at);
                    return;
                }
                if (Builder::usable(target) && m_builder->use(hit)) {
                    m_sounds.hand(Sounds::Hand::Use, at);
                    return;
                }
            }
            if (m_builder->build(hit, m_player, m_brush)) {
                m_sounds.hand(Sounds::Hand::Place, at + glm::vec3(hit.normal));
                m_showHint = false;
            }
            return;
        }
        case Tool::Erase:
            if (m_builder->erase(hit)) {
                m_sounds.hand(Sounds::Hand::Erase, at);
                Bamboo::Haptics::play(Bamboo::Haptic::Light); // felt in the hand on a phone
            }
            return;
        case Tool::Paint:
            if (m_builder->paint(hit, m_paint)) {
                m_sounds.hand(Sounds::Hand::Paint, at);
            } else if (!Blocks::info(target.kind).paintable) {
                // Grass, a flower, a lantern: nothing of it takes paint.
                notify(std::string(Blocks::info(target.kind).name) + " takes no paint");
            }
            return;
    }
}

void NeverlandGame::areaBox(glm::ivec3 a, glm::ivec3 b, glm::ivec3 &lo, glm::ivec3 &hi) const {
    lo = glm::min(a, b);
    hi = glm::max(a, b);
    hi.y = std::min(VoxelWorld::SIZE_Y - 1, hi.y + m_areaHeight - 1);
}

void NeverlandGame::applyAreaTap(const RayHit &hit, Tool tool) {
    // The box is of the tool its first corner was named with.
    if (m_hasCorner) { tool = m_cornerTool; }
    glm::ivec3 corner;
    if (!m_builder->areaCorner(hit, tool, corner)) { return; }
    if (!m_hasCorner) {
        m_hasCorner = true;
        m_corner = corner;
        m_cornerTool = tool;
        m_sounds.click();
        notify("Now the other corner");
        return;
    }
    m_hasCorner = false;
    glm::ivec3 lo, hi;
    areaBox(m_corner, corner, lo, hi);
    if (Builder::areaSize(lo, hi) > Builder::MAX_AREA) {
        notify("That is too big: up to 4096 blocks at once");
        return;
    }
    const glm::vec3 middle = (glm::vec3(lo) + glm::vec3(hi)) * 0.5f + glm::vec3(0.5f);
    bool done = false;
    switch (tool) {
        case Tool::Build:
            done = m_builder->buildArea(lo, hi, m_player, m_brush);
            if (done) { m_sounds.hand(Sounds::Hand::Place, middle); }
            if (!done && Blocks::parts(m_brush.kind).size() > 1) { notify("This one goes one by one"); }
            break;
        case Tool::Erase:
            done = m_builder->eraseArea(lo, hi);
            if (done) {
                m_sounds.hand(Sounds::Hand::Erase, middle);
                Bamboo::Haptics::play(Bamboo::Haptic::Medium); // a whole box of blocks at once
            }
            break;
        case Tool::Paint:
            done = m_builder->paintArea(lo, hi, m_paint);
            if (done) { m_sounds.hand(Sounds::Hand::Paint, middle); }
            break;
    }
    if (done) {
        m_showHint = false;
        m_noticeLeft = 0.f;
    }
}

void NeverlandGame::handleShortcuts(const ControlFrame &frame) {
    // Esc closes what is open, and opens the menu when nothing is.
    if (frame.menu) {
        if (m_hud.overlayOpen()) {
            m_hud.closeOverlays();
        } else {
            m_menu.show(!m_menu.isOpen());
        }
    }
    if (m_menu.isOpen()) { return; }
    if (frame.catalog) { m_hud.toggleCatalog(); }
    if (frame.choices) { m_hud.toggleChoices(); }
    if (m_hud.overlayOpen()) { return; }
    if (frame.slot >= 0) { selectSlot(frame.slot); }
    if (frame.slotStep != 0 && !m_hotbar.empty()) {
        const int count = static_cast<int>(m_hotbar.size());
        selectSlot((m_slot + frame.slotStep + count) % count);
    }
    if (frame.undo && m_builder->undo()) { m_sounds.hand(Sounds::Hand::Erase, m_player.eye()); }
    if (frame.paintTool) { takeTool(m_tool == Tool::Paint ? Tool::Build : Tool::Paint); }
    if (frame.area) {
        m_area = !m_area;
        m_hasCorner = false;
    }
    if (frame.areaStep != 0) { m_areaHeight = std::clamp(m_areaHeight + frame.areaStep, 1, 12); }
    if (frame.heart) { sendHeart(); }
}

void NeverlandGame::updateOutline(const ControlFrame &frame) {
    // Fingers point at nothing between their taps: there is no cell to frame.
    const bool pointing = frame.hasAim && !m_touchSeen;
    const bool screenOpen = m_menu.isOpen() || m_hud.overlayOpen();
    // In the area mode the first corner stays framed — with the box to the cell the hand points at.
    if (m_area && m_hasCorner && !m_photo) {
        glm::ivec3 other = m_corner;
        glm::vec3 origin, direction;
        RayHit hit;
        glm::ivec3 pointed;
        if (pointing && !screenOpen && rayFromScreen(frame.aim, origin, direction) && raycast(*m_world, origin, direction, REACH, hit) &&
            m_builder->areaCorner(hit, m_cornerTool, pointed) && Builder::areaSize(m_corner, pointed) <= Builder::MAX_AREA) {
            other = pointed;
        }
        glm::ivec3 lo, hi;
        areaBox(m_corner, other, lo, hi);
        m_view.showOutline(true, lo, glm::vec3(0.f), glm::vec3(hi - lo + glm::ivec3(1)));
        return;
    }
    glm::vec3 origin, direction;
    RayHit hit;
    if (!pointing || m_photo || screenOpen || !rayFromScreen(frame.aim, origin, direction) ||
        !raycast(*m_world, origin, direction, REACH, hit)) {
        m_view.showOutline(false, glm::ivec3(0));
        return;
    }
    // The frame is around the thing itself: a chair, a slab, the corner of a roof.
    std::vector<Box> boxes;
    cellBoxesAt(*m_world, hit.cell.x, hit.cell.y, hit.cell.z, boxes);
    glm::vec3 mn(1.f), mx(0.f);
    for (const Box &b : boxes) {
        mn = glm::min(mn, b.min);
        mx = glm::max(mx, b.max);
    }
    if (boxes.empty()) {
        mn = glm::vec3(0.f);
        mx = glm::vec3(1.f);
    }
    m_view.showOutline(true, hit.cell, mn, mx);
}

void NeverlandGame::update(float deltaTime) {
    m_time += deltaTime;
    m_noticeLeft = std::max(0.f, m_noticeLeft - deltaTime);
    const float width = static_cast<float>(ApplicationAPI::getWidth());
    const float height = static_cast<float>(ApplicationAPI::getHeight());
    ControlFrame frame;
    m_controls.update(deltaTime, width, height, ApplicationAPI::isCursorLocked(), m_player.flying(), m_buttons, frame);
    // Fingers or a mouse with keys: whichever was used last. Fingers get the buttons of the right
    // thumb and no cursor to lock.
    if (frame.touched) {
        m_touchSeen = true;
    } else if (frame.desktop) {
        m_touchSeen = false;
    }
    m_sneaking = frame.sneak || frame.intent.down;
    // A picture was taken: a tap, a click or Esc brings the screen back, and does nothing else.
    if (m_photo && (!frame.taps.empty() || frame.menu)) {
        m_photo = false;
        m_hud.setHidden(false);
        frame.taps.clear();
        frame.menu = false;
    }
    handleShortcuts(frame);
    const bool screenOpen = m_menu.isOpen() || m_hud.overlayOpen();
    if (!screenOpen) { m_player.look(frame.look.x, frame.look.y); }
    m_player.update(*m_world, screenOpen ? MoveIntent() : frame.intent, deltaTime);
    if (m_player.fellOff()) {
        float x = 0.f, y = 0.f, z = 0.f;
        IslandGenerator::spawnPoint(*m_world, x, y, z);
        m_player.place(glm::vec3(x, y + 6.f, z), m_player.yaw());
        m_player.clearFellOff();
    }
    // A step every 1.7 m walked on the ground; a run has a longer stride.
    if (!m_player.onGround() || m_player.flying()) { m_stepWalked = m_player.walked(); }
    if (m_player.walked() - m_stepWalked > 1.7f + 0.8f * std::clamp(m_player.pace() - 1.f, 0.f, 1.f)) {
        m_stepWalked = m_player.walked();
        m_sounds.step();
    }
    if (!screenOpen) {
        for (const ControlFrame::Tap &tap : frame.taps) { applyTap(tap); }
    }
    // The cursor is the game's while the island is played with a mouse: locked, it looks around.
    // It is let go for everything that is chosen with it — the blocks, the shapes, the menu —
    // and while Alt is held, for the buttons of the screen.
    const bool lock = !m_touchSeen && !m_menu.isOpen() && !m_hud.overlayOpen() && !frame.freeCursor;
    if (ApplicationAPI::isCursorLocked() != lock) { ApplicationAPI::setCursorLocked(lock); }

    LocalPlayerState me;
    me.position = m_player.feet();
    me.yaw = m_player.yaw();
    me.pitch = m_player.pitch();
    me.flying = m_player.flying();
    if (m_player.sitting()) {
        const glm::vec3 f = m_player.feet();
        me.seat = seatHeight(m_world->get(static_cast<int>(std::floor(f.x)), static_cast<int>(std::floor(f.y)), static_cast<int>(std::floor(f.z))).kind);
    }
    me.held = m_brush.kind;
    // Tomi lives on the island at home; on a visit the host's one is among the players.
    if (!m_visiting) {
        m_pet.update(*m_world, m_player.feet(), m_sky.night(), deltaTime);
        m_session.setPet(&m_pet.figure());
    } else {
        m_session.setPet(nullptr);
    }
    m_session.update(deltaTime, me);
    m_figures = m_session.players();
    if (!m_visiting) { m_figures.push_back(m_pet.figure()); }
    for (const RemotePlayer &p : m_figures) {
        if (p.id == Session::PET_ID) { m_sounds.pet(p.position, p.resting, deltaTime); }
    }
    m_avatars.update(*m_world, m_figures, m_time, deltaTime, m_player.yaw());

    m_hud.update(hudState(frame), m_buttons);
    m_menu.update(menuState());
    m_sky.update(deltaTime);
    m_sounds.update(m_sky.night(), m_player.eye(), deltaTime);
    m_critters.update(*m_world, m_player.feet(), m_sky.night(), m_time, deltaTime);
    m_chips.update();
    m_view.setNight(m_sky.night());
    m_view.update(6.f, m_player.eye());
    updateOutline(frame);
    placeCamera();

    m_sinceSave += deltaTime;
    if (m_saveDirty && !m_visiting && m_sinceSave >= SAVE_PERIOD) { saveHome(); }
}
