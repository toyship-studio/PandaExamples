#pragma once

#include "Game/Avatars.hpp"
#include "Game/Builder.hpp"
#include "Game/Chips.hpp"
#include "Game/Controls.hpp"
#include "Game/Critters.hpp"
#include "Game/IslandSave.hpp"
#include "Game/Pet.hpp"
#include "Game/Player.hpp"
#include "Game/Sky.hpp"
#include "Game/Sounds.hpp"
#include "Game/WorldView.hpp"
#include "Net/Session.hpp"
#include "UI/Hud.hpp"
#include "UI/IconRenderer.hpp"
#include "UI/Menu.hpp"
#include "World/IslandGenerator.hpp"
#include "World/Starters.hpp"
#include "World/VoxelWorld.hpp"

#include <Bamboo/Bamboo.hpp>
#include <Bamboo/Script.hpp>

#include <memory>
#include <vector>

using namespace Bamboo;

// The game: the island, the two of you on it and everything you build. One script on one entity
// owns the parts and gives them the frames: the world and its view, the player and the hands, the
// sky, the network and the screen.
//
// Every device has an island of its own, kept in its save and open to the local network. A
// visit goes to the island of another device: the world is made from the seed and the edits of
// the host, and going home brings back the island of the save.
class NeverlandGame : public Script, private nl::SessionListener {
public:
    MaterialHandle opaqueMaterial;
    MaterialHandle cutoutMaterial;
    MaterialHandle glassMaterial;
    MaterialHandle outlineMaterial;
    MaterialHandle glowMaterial; // the fireflies
    MaterialHandle skyMaterial;  // the sky: the maps of the time of day and the sun (Game/Sky.hpp)
    TextureHandle atlas; // the albedo atlas: the pictures of the blocks on the screen
    TextureHandle icons; // the sheet of the signs of the screen (Tools/make_icons.py)
    TextureHandle skyMorning;
    TextureHandle skyDay;
    TextureHandle skyEvening;
    TextureHandle skyNight;
    // The models of the furniture, in the order of Generated/ModelList.hpp (Tools/make_world.py
    // fills the list): the game reads their triangles and puts them into the meshes of the chunks.
    std::vector<MeshHandle> models;
    // The sounds: clips of Assets/Sounds (Game/Sounds.hpp says who plays what and how loud).
    AudioClipHandle soundPlace, soundErase, soundPaint, soundUse;
    std::vector<AudioClipHandle> soundSteps; // the left foot, the right one
    AudioClipHandle soundClick, soundHeart, soundHello;
    AudioClipHandle soundPurr; // Tomi's purr: a recording of him
    AudioClipHandle airDay, airNight;                  // the loops of the air
    std::vector<AudioClipHandle> soundBirds, soundCrickets; // their phrases
    // The music: the recordings of Assets/Music/Calm and Assets/Music/Fast, and for each the
    // volume that makes them all equally loud (Tools/make_world.py measures and fills both).
    std::vector<AudioClipHandle> musicCalm, musicLively;
    std::vector<float> musicCalmVolumes, musicLivelyVolumes;
    EntityHandle camera;
    EntityHandle sun;
    EntityHandle sky; // the sky of the world: its light follows the time of day (Game/Sky.hpp)
    int seed = 0;
    float fieldOfView = 70.f;

    PANDA_FIELDS_BEGIN(NeverlandGame)
    PANDA_FIELD(opaqueMaterial)
    PANDA_FIELD(cutoutMaterial)
    PANDA_FIELD(glassMaterial)
    PANDA_FIELD(outlineMaterial)
    PANDA_FIELD(glowMaterial)
    PANDA_FIELD(skyMaterial)
    PANDA_FIELD(atlas)
    PANDA_FIELD(icons)
    PANDA_FIELD(skyMorning)
    PANDA_FIELD(skyDay)
    PANDA_FIELD(skyEvening)
    PANDA_FIELD(skyNight)
    PANDA_FIELD(models)
    PANDA_FIELD(soundPlace)
    PANDA_FIELD(soundErase)
    PANDA_FIELD(soundPaint)
    PANDA_FIELD(soundUse)
    PANDA_FIELD(soundSteps)
    PANDA_FIELD(soundClick)
    PANDA_FIELD(soundHeart)
    PANDA_FIELD(soundHello)
    PANDA_FIELD(soundPurr)
    PANDA_FIELD(airDay)
    PANDA_FIELD(airNight)
    PANDA_FIELD(soundBirds)
    PANDA_FIELD(soundCrickets)
    PANDA_FIELD(musicCalm)
    PANDA_FIELD(musicLively)
    PANDA_FIELD(musicCalmVolumes)
    PANDA_FIELD(musicLivelyVolumes)
    PANDA_FIELD(camera)
    PANDA_FIELD(sun)
    PANDA_FIELD(sky)
    PANDA_FIELD(seed)
    PANDA_FIELD(fieldOfView)
    PANDA_FIELDS_END

    void start() override;
    void update(float deltaTime) override;
    void shutdown() override;
    // A phone sends the game to the background (and may end it there): the island is saved.
    void onApplicationPause(bool paused) override;

private:
    // The triangles of the furniture, from the meshes of the `models` field.
    void loadModels();
    // The island in the world: generated from its seed in its shape (IslandGenerator), the edits
    // over it, lit and meshed.
    void buildIsland(uint32_t islandSeed, uint8_t shape, const std::vector<nl::CellEdit> &edits);
    void goHome(); // the island of the save, after a visit
    void saveHome();
    // A new island takes the place of the one at home: another seed, and what the starter puts
    // on it. The island there is put away — the island before — when somebody built on it.
    void newIsland(nl::Starter starter);
    // The island before comes back, and the one there takes its place (when it was built on).
    void islandBefore();
    // An island of the first shape whose buildings all stand on its meadow grows into the wide
    // shape around them: the meadow is the same ground in both. The island as it was is put away.
    void widenIsland();
    bool onFirstMeadow(int x, int z) const;
    // The island at home is another one: who visits goes home, the island is open again.
    void islandChanged(const std::string &notice);
    void notify(const std::string &text);
    void chooseAnimal(uint8_t animal);
    void chooseTime(nl::Sky::Time time);
    // A bed was used: the night passes into the morning, a day into the evening. On the island
    // of another the host's sky turns: the wish goes to the host.
    void sleep();

    bool rayFromScreen(glm::vec2 point, glm::vec3 &origin, glm::vec3 &direction) const;
    bool worldToScreen(glm::vec3 point, glm::vec2 &out) const;
    void applyTap(const nl::ControlFrame::Tap &tap);
    // A tap in the area mode: the first names a corner, the second fills the box.
    void applyAreaTap(const nl::RayHit &hit, nl::Tool tool);
    void placeCamera();
    void updateOutline(const nl::ControlFrame &frame);
    void handleShortcuts(const nl::ControlFrame &frame);
    void selectSlot(int slot);
    void takeTool(nl::Tool tool);
    void storeBrush(); // the block in hand goes back into its slot
    // A block chosen among all the blocks, or picked from the island, comes into the hands: the
    // slot that holds it already is chosen, else it takes the first place, the others move over
    // and the last one leaves.
    void takeIntoHands(const nl::Brush &thing);
    void sendHeart();
    nl::HudState hudState(const nl::ControlFrame &frame) const;
    nl::MenuState menuState() const;
    std::string statusLine() const;

    // nl::SessionListener
    void sessionJoined(uint32_t islandSeed, uint8_t shape, uint8_t time, const std::vector<nl::CellEdit> &edits) override;
    void sessionEdits(const std::vector<nl::CellEdit> &edits) override;
    void sessionEmote(uint8_t player, uint8_t emote) override;
    void sessionTime(uint8_t time) override;
    void sessionEnded(const std::string &why) override;
    void sessionPeer(const nl::RemotePlayer &player, bool joined) override;
    void sessionIsland(uint32_t &islandSeed, uint8_t &shape) override;
    uint8_t sessionTimeOfDay() override;
    std::vector<nl::CellEdit> sessionSnapshot() override;

    std::unique_ptr<nl::VoxelWorld> m_world;
    std::unique_ptr<nl::Builder> m_builder;
    uint32_t m_seed = 0;
    uint8_t m_shape = nl::IslandGenerator::SHAPE_NEW; // of the island in the world
    bool m_viewReady = false;
    nl::WorldView m_view;
    nl::Sky m_sky;
    nl::Sounds m_sounds;
    nl::Critters m_critters;
    nl::Chips m_chips;
    nl::Pet m_pet; // Tomi, the cat of the island at home
    std::vector<nl::RemotePlayer> m_figures; // what the avatars draw: the others and the pet
    float m_stepWalked = 0.f; // where the last step sounded
    nl::Player m_player;
    nl::Controls m_controls;
    nl::HudButtons m_buttons;
    nl::Tool m_tool = nl::Tool::Build;
    nl::Brush m_brush;
    std::vector<nl::Brush> m_hotbar;
    int m_slot = 0;
    uint8_t m_paint = 6; // the paint on the brush: what the Paint tool paints with
    bool m_brushExplained = false; // where the paints of the brush are was said once
    float m_time = 0.f;
    nl::IconRenderer m_icons;
    nl::Hud m_hud;
    nl::Menu m_menu;
    bool m_touchSeen = false; // fingers play: no cursor to lock, the buttons of the thumb are shown

    nl::Session m_session;
    nl::Avatars m_avatars;
    nl::Profile m_profile;
    bool m_visiting = false;      // the world is the island of another device
    bool m_applyingRemote = false; // edits of the network are not sent back to it
    bool m_saveDirty = false;
    bool m_touched = false;   // somebody built on the island at home since it began
    bool m_hasBefore = false; // an island was put away: it can come back
    bool m_widens = false;    // the island at home is of the first shape and all built on it stands on its meadow
    float m_sinceSave = 0.f;
    std::string m_notice;
    float m_noticeLeft = 0.f;
    bool m_showHint = false; // the first start: how to play, until something is built
    bool m_photo = false;    // the screen is hidden for a picture; a tap brings it back
    bool m_area = false;     // two taps name a box the tool fills
    bool m_hasCorner = false;
    glm::ivec3 m_corner{0};
    nl::Tool m_cornerTool = nl::Tool::Build; // the tool the first corner was named with
    bool m_sneaking = false; // Control is held (or the player sinks): a block is put against a door instead of opening it
    int m_areaHeight = 1;
    // The box of an area from its two corners: up from the higher one by the height.
    void areaBox(glm::ivec3 a, glm::ivec3 b, glm::ivec3 &lo, glm::ivec3 &hi) const;
};

REGISTER_SCRIPT(NeverlandGame)
