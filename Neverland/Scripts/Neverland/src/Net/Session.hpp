#pragma once

#include "Game/Builder.hpp"
#include "Net/Wire.hpp"
#include "World/VoxelWorld.hpp"

#include <Bamboo/Net.hpp>

#include <glm/glm.hpp>

#include <string>
#include <vector>

namespace nl {

// Who a player is: a name and the animal of the avatar.
struct Profile {
    std::string name = "Bunny";
    uint8_t avatar = 0;
};

// A player on another device, as the network last told and smoothed for the screen.
struct RemotePlayer {
    uint8_t id = 0;
    std::string name;
    uint8_t avatar = 0;
    glm::vec3 position{0.f};
    glm::vec3 target{0.f};
    float yaw = 0.f, targetYaw = 0.f;
    // Where it was shown when the last message came: it goes from there to the target.
    glm::vec3 from{0.f};
    float fromYaw = 0.f;
    bool seen = false; // a message came: before it, the figure has no place
    float pitch = 0.f;
    bool flying = false;
    bool resting = false; // lying down (the pet asleep)
    float seat = 0.f;     // sitting: the height of the seat over the floor; 0 — not sitting
    Kind held = Kinds::AIR;
    float sinceUpdate = 0.f;
    float walked = 0.f; // for the steps of the avatar
};

// What this player is doing, for the others.
struct LocalPlayerState {
    glm::vec3 position{0.f};
    float yaw = 0.f, pitch = 0.f;
    bool flying = false;
    float seat = 0.f; // sitting: the height of the seat, 0 — standing
    Kind held = Kinds::AIR;
};

class SessionListener {
public:
    virtual ~SessionListener() = default;
    // A guest got the island of the host: its seed and shape (IslandGenerator), the time of its
    // day (Sky::Time) and everything built on it.
    virtual void sessionJoined(uint32_t seed, uint8_t shape, uint8_t time, const std::vector<CellEdit> &edits) = 0;
    // Edits made on another device, in the order of the host: they are applied as they are.
    virtual void sessionEdits(const std::vector<CellEdit> &edits) = 0;
    virtual void sessionEmote(uint8_t player, uint8_t emote) = 0;
    virtual void sessionTime(uint8_t time) = 0;
    // A guest is no longer on the island of the host (it left, or the host went away).
    virtual void sessionEnded(const std::string &why) = 0;
    virtual void sessionPeer(const RemotePlayer &player, bool joined) = 0;
    // The host is asked for its island when a guest comes.
    virtual void sessionIsland(uint32_t &seed, uint8_t &shape) = 0;
    virtual uint8_t sessionTimeOfDay() = 0;
    virtual std::vector<CellEdit> sessionSnapshot() = 0;
};

// Two (or a few) devices on one island. The device whose island it is hosts: it listens, announces
// itself in the local network and is the order of everything — an edit of a guest goes to the
// host, the host applies it and sends it to every guest, the author included, so that two edits
// of one cell at once end the same everywhere. A guest makes the island from the seed of the host
// and takes only the edits; the positions of the players go every frame of 15 a second.
class Session final {
public:
    enum class Role { Offline, Hosting, Connecting, Guest };
    static constexpr const char *SERVICE = "_neverland._tcp";
    static constexpr uint16_t PORT = 47017;
    // The pet of the host's island goes to the guests as a player of its own.
    static constexpr uint8_t PET_ID = 255;
    static constexpr uint8_t PET_AVATAR = 6;

    void initialize(SessionListener *listener, Profile profile);
    void shutdown();
    // Another animal or name: the others see it at once.
    void setProfile(Profile profile);
    const Profile &profile() const {
        return m_profile;
    }

    void host();
    void join(const Bamboo::Net::LocalService &island);
    void leave(); // a guest goes home (and hosts its own island again)

    void update(float deltaTime, const LocalPlayerState &me);
    void localEdit(int x, int y, int z, const Cell &cell);
    // The pet the host runs (nullptr — none): sent with the player, 15 times a second.
    void setPet(const RemotePlayer *pet) {
        m_pet = pet;
    }
    void emote(uint8_t emote);
    void timeChanged(uint8_t time);

    Role role() const {
        return m_role;
    }
    const std::vector<RemotePlayer> &players() const {
        return m_players;
    }
    // The islands of the local network, without this device's own.
    std::vector<Bamboo::Net::LocalService> islands() const;
    const std::string &hostName() const {
        return m_hostName;
    }
    uint8_t myId() const {
        return m_myId;
    }

private:
    enum class Message : uint8_t { Hello = 1, Welcome = 2, Edits = 3, Player = 4, Emote = 5, Time = 6, Peer = 7, Bye = 8, Profile = 9 };
    struct Link {
        Bamboo::Net::TcpConnection connection;
        std::vector<uint8_t> inbox;
        uint8_t player = 0;
        bool greeted = false;
        bool built = false;  // its first edits were said in the log
        bool warned = false; // it spoke as another player: said in the log once
    };

    void send(Bamboo::Net::TcpConnection &to, Message type, const std::vector<uint8_t> &payload);
    void broadcast(Message type, const std::vector<uint8_t> &payload, uint64_t except = 0);
    void received(Link &link, std::vector<uint8_t> &&bytes);
    void handle(Link &link, Message type, const uint8_t *data, size_t size);
    static void writeEdits(std::vector<uint8_t> &out, const std::vector<CellEdit> &edits);
    static bool readEdits(Wire::Reader &in, std::vector<CellEdit> &edits);
    RemotePlayer *player(uint8_t id);
    void dropPlayer(uint8_t id);
    void stopAll();

    SessionListener *m_listener = nullptr;
    Profile m_profile;
    Role m_role = Role::Offline;
    std::string m_deviceId;
    std::string m_hostName;
    uint8_t m_myId = 0;
    uint8_t m_nextId = 1;
    Bamboo::Net::TcpServer m_server;
    Bamboo::Net::LocalAdvertisement m_announcement;
    Bamboo::Net::LocalBrowser m_browser;
    std::vector<Bamboo::Net::LocalService> m_named; // NEVERLAND_ISLANDS
    std::vector<Link> m_guests;      // the host: one link per guest
    Link m_toHost;                   // a guest: the link to the host
    std::vector<RemotePlayer> m_players;
    std::vector<CellEdit> m_outbox;  // local edits of this frame
    float m_sinceState = 0.f;
    const RemotePlayer *m_pet = nullptr;
    bool m_announcementLost = false;
    bool m_refusedForVersion = false; // the host of the island being joined said it has another version

};

} // namespace nl
