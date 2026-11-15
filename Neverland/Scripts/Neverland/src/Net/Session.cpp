#include "Net/Session.hpp"

#include <Bamboo/ApplicationAPI.hpp>
#include <Bamboo/Logger.hpp>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>

namespace nl {

namespace {
    // The number is for what the tables do not tell — the way an island is made from its seed, the
    // messages themselves, where a body stands on it. 6: the ground is a skin over its cells
    // (World/Land.hpp).
    constexpr uint16_t PROTOCOL = 6;
    constexpr uint8_t BYE_VERSION = 1; // why a host closes a link: another version of the game
    constexpr float STATE_PERIOD = 1.f / 15.f;
    constexpr size_t MAX_FRAME = 8u * 1024u * 1024u;
    constexpr size_t EDITS_PER_MESSAGE = 4000;

    // What two games must have alike to share an island: the box of the world, the shapes, the
    // paints and every kind with what it is. Two builds that differ in these would each show
    // another island — a block of one is air to the other —, so a host lets in only a guest
    // with the same number: nobody has to remember to change the protocol for a new block.
    uint32_t tablesOfTheGame() {
        uint32_t hash = 2166136261u;
        const auto add = [&hash](uint32_t value) {
            for (int i = 0; i < 4; i++) { hash = (hash ^ ((value >> (8 * i)) & 255u)) * 16777619u; }
        };
        add(VoxelWorld::SIZE_X);
        add(VoxelWorld::SIZE_Y);
        add(VoxelWorld::SIZE_Z);
        add(static_cast<uint32_t>(Shape::Count));
        for (uint32_t shape = 0; shape < static_cast<uint32_t>(Shape::Count); shape++) {
            const ShapeInfo &info = Blocks::shape(static_cast<Shape>(shape));
            add(static_cast<uint32_t>(info.set) | (info.flips ? 1u << 8 : 0u) | (info.clear ? 1u << 9 : 0u) | (info.joins ? 1u << 10 : 0u) |
                (info.bulk ? 1u << 11 : 0u) | (info.onWall ? 1u << 12 : 0u) | (info.spans ? 1u << 13 : 0u) | (info.every ? 1u << 14 : 0u) |
                (info.engages ? 1u << 15 : 0u) | (static_cast<uint32_t>(info.figure) << 16));
        }
        add(static_cast<uint32_t>(Palette::COUNT));
        for (uint32_t kind = 1; kind < 256; kind++) {
            if (!Blocks::exists(static_cast<Kind>(kind))) { continue; }
            const BlockInfo &info = Blocks::info(static_cast<Kind>(kind));
            add(kind);
            add(static_cast<uint32_t>(info.shape) | (static_cast<uint32_t>(info.pass) << 8) | (static_cast<uint32_t>(info.model) << 16));
            add(static_cast<uint32_t>(info.partY) | (static_cast<uint32_t>(info.partZ) << 8) | (info.solid ? 1u << 16 : 0u) |
                (info.material ? 1u << 17 : 0u) | (info.wall ? 1u << 18 : 0u) | (info.across ? 1u << 19 : 0u) | (info.ornate ? 1u << 22 : 0u) |
                (info.climb ? 1u << 20 : 0u) | (info.hangs ? 1u << 21 : 0u) | (static_cast<uint32_t>(info.glow) << 24));
            add(static_cast<uint32_t>(info.opening) | (static_cast<uint32_t>(info.onSide) << 8));
        }
        return hash;
    }

    std::string randomId() {
        std::random_device device;
        std::mt19937 rng(device() ^ static_cast<uint32_t>(std::chrono::steady_clock::now().time_since_epoch().count()));
        char text[17];
        std::snprintf(text, sizeof(text), "%08x%08x", static_cast<unsigned>(rng()), static_cast<unsigned>(rng()));
        return text;
    }
} // namespace

void Session::initialize(SessionListener *listener, Profile profile) {
    m_listener = listener;
    m_profile = std::move(profile);
    m_deviceId = randomId();
    m_browser = Bamboo::Net::LocalBrowser::start(SERVICE);
    // Islands named by hand, "host:port,host:port": a test of two games on one machine goes over
    // 127.0.0.1, which the system does not keep from a game it has not allowed the local network.
    if (const char *list = std::getenv("NEVERLAND_ISLANDS")) {
        std::string rest = list;
        while (!rest.empty()) {
            const size_t comma = rest.find(',');
            const std::string item = rest.substr(0, comma);
            rest = comma == std::string::npos ? std::string() : rest.substr(comma + 1);
            const size_t colon = item.rfind(':');
            if (colon == std::string::npos) { continue; }
            Bamboo::Net::LocalService island;
            island.host = item.substr(0, colon);
            island.port = static_cast<uint16_t>(std::atoi(item.c_str() + colon + 1));
            island.name = "The island at " + item;
            island.id = "address:" + item;
            m_named.push_back(island);
        }
    }
}

void Session::shutdown() {
    stopAll();
    m_browser.stop();
}

void Session::setProfile(Profile profile) {
    const bool renamed = profile.name != m_profile.name;
    m_profile = std::move(profile);
    if (m_role == Role::Hosting) {
        // The announcement carries the name: it is made again.
        if (renamed) {
            m_announcement = Bamboo::Net::LocalAdvertisement::start(SERVICE, m_profile.name + "'s island", m_server.port(), m_deviceId);
            m_hostName = m_profile.name;
        }
        Wire::Writer w;
        w.u8(0);
        w.u8(1);
        w.u8(m_profile.avatar);
        w.str(m_profile.name);
        broadcast(Message::Peer, w.bytes);
    } else if (m_role == Role::Guest) {
        Wire::Writer w;
        w.u8(m_profile.avatar);
        w.str(m_profile.name);
        send(m_toHost.connection, Message::Profile, w.bytes);
    }
}

void Session::stopAll() {
    for (Link &guest : m_guests) { guest.connection.close(); }
    m_guests.clear();
    m_server.close();
    m_announcement.stop();
    m_toHost.connection.close();
    m_toHost = Link();
    m_players.clear();
    m_outbox.clear();
    m_role = Role::Offline;
}

std::vector<Bamboo::Net::LocalService> Session::islands() const {
    std::vector<Bamboo::Net::LocalService> out;
    for (const Bamboo::Net::LocalService &s : m_browser.services()) {
        if (s.id != m_deviceId) { out.push_back(s); }
    }
    out.insert(out.end(), m_named.begin(), m_named.end());
    return out;
}

/* ------------------------------ the host ------------------------------ */

void Session::host() {
    stopAll();
    // A game that is only looked at — a test, a picture for the page of the game — keeps to
    // itself: its island is not open and the network does not hear of it.
    if (std::getenv("NEVERLAND_ALONE")) { return; }
    Bamboo::Net::Error error = Bamboo::Net::Error::None;
    Bamboo::Net::TcpServerCallbacks callbacks;
    callbacks.connected = [this](Bamboo::Net::TcpConnection client) {
        Link link;
        link.connection = client;
        m_guests.push_back(std::move(link));
    };
    callbacks.received = [this](Bamboo::Net::TcpConnection client, std::vector<uint8_t> &&bytes) {
        for (Link &guest : m_guests) {
            if (guest.connection == client) {
                received(guest, std::move(bytes));
                return;
            }
        }
    };
    callbacks.disconnected = [this](Bamboo::Net::TcpConnection client, Bamboo::Net::Error) {
        for (auto it = m_guests.begin(); it != m_guests.end(); ++it) {
            if (it->connection != client) { continue; }
            const uint8_t id = it->player;
            m_guests.erase(it);
            if (id != 0) {
                Wire::Writer w;
                w.u8(id);
                w.u8(0);
                w.u8(0);
                w.str("");
                broadcast(Message::Peer, w.bytes);
                dropPlayer(id);
            }
            return;
        }
    };
    // The port of the game, or any free one when another game of this machine has it: the
    // announcement names the port either way.
    m_server = Bamboo::Net::TcpServer::listen(PORT, callbacks, &error);
    if (!m_server) { m_server = Bamboo::Net::TcpServer::listen(0, callbacks, &error); }
    if (!m_server) {
        LOG_WARN("Neverland: the island cannot be opened to others (%s)", Bamboo::Net::errorName(error));
        m_role = Role::Offline;
        return;
    }
    m_announcement = Bamboo::Net::LocalAdvertisement::start(SERVICE, m_profile.name + "'s island", m_server.port(), m_deviceId, &error);
    if (!m_announcement.isRunning()) {
        LOG_WARN("Neverland: the island is open, but the network does not hear of it (%s)", Bamboo::Net::errorName(error));
    }
    m_role = Role::Hosting;
    m_announcementLost = false;
    m_myId = 0;
    m_nextId = 1;
    m_hostName = m_profile.name;
    LOG_INFO("Neverland: %s's island is open on port %u", m_profile.name.c_str(), static_cast<unsigned>(m_server.port()));
}

/* ------------------------------ the guest ------------------------------ */

void Session::join(const Bamboo::Net::LocalService &island) {
    stopAll();
    m_role = Role::Connecting;
    m_hostName = island.name;
    const size_t suffix = m_hostName.rfind("'s island");
    if (suffix != std::string::npos) { m_hostName = m_hostName.substr(0, suffix); }
    Bamboo::Net::TcpCallbacks callbacks;
    callbacks.connected = [this] {
        Wire::Writer w;
        w.u16(PROTOCOL);
        w.u32(tablesOfTheGame());
        w.u8(m_profile.avatar);
        w.str(m_profile.name);
        send(m_toHost.connection, Message::Hello, w.bytes);
    };
    callbacks.received = [this](std::vector<uint8_t> &&bytes) { received(m_toHost, std::move(bytes)); };
    callbacks.closed = [this](Bamboo::Net::Error error) {
        const bool wasGuest = m_role == Role::Guest || m_role == Role::Connecting;
        // A host that closes the link of a guest it did not welcome has another version of the
        // game: it says so (a game of before only closes).
        const bool refused = m_role == Role::Connecting && error == Bamboo::Net::Error::None;
        m_role = Role::Offline;
        m_players.clear();
        if (wasGuest && m_listener) {
            m_listener->sessionEnded(m_refusedForVersion || refused ? m_hostName + " has another version of the game: both need the same"
                                     : error == Bamboo::Net::Error::None ? m_hostName + " closed the island"
                                                                         : std::string("The island is out of reach (") + Bamboo::Net::errorName(error) + ")");
        }
    };
    m_refusedForVersion = false;
    LOG_INFO("Neverland: joining %s at %s:%u", island.name.c_str(), island.host.c_str(), static_cast<unsigned>(island.port));
    m_toHost.connection = Bamboo::Net::TcpConnection::connect(island.host, island.port, callbacks);
}

void Session::leave() {
    if (m_role != Role::Guest && m_role != Role::Connecting) { return; }
    m_toHost.connection.close();
    m_role = Role::Offline;
    m_players.clear();
    if (m_listener) { m_listener->sessionEnded("You came home"); }
}

/* ------------------------------ messages ------------------------------ */

void Session::send(Bamboo::Net::TcpConnection &to, Message type, const std::vector<uint8_t> &payload) {
    Wire::Writer frame;
    frame.u32(static_cast<uint32_t>(payload.size() + 1));
    frame.u8(static_cast<uint8_t>(type));
    frame.bytes.insert(frame.bytes.end(), payload.begin(), payload.end());
    to.send(Bamboo::Net::Bytes(frame.bytes.data(), frame.bytes.size()));
}

void Session::broadcast(Message type, const std::vector<uint8_t> &payload, uint64_t except) {
    for (Link &guest : m_guests) {
        if (guest.greeted && guest.connection.id() != except) { send(guest.connection, type, payload); }
    }
}

void Session::received(Link &link, std::vector<uint8_t> &&bytes) {
    link.inbox.insert(link.inbox.end(), bytes.begin(), bytes.end());
    size_t at = 0;
    while (link.inbox.size() - at >= 5) {
        Wire::Reader header(link.inbox.data() + at, 4);
        const uint32_t length = header.u32();
        if (length == 0 || length > MAX_FRAME) {
            LOG_WARN("Neverland: a message of %u bytes cannot be right: the link is closed", static_cast<unsigned>(length));
            link.connection.close();
            link.inbox.clear();
            return;
        }
        if (link.inbox.size() - at < 4 + length) { break; }
        const uint8_t *body = link.inbox.data() + at + 4;
        handle(link, static_cast<Message>(body[0]), body + 1, length - 1);
        at += 4 + length;
        // A message may have closed the link (a wrong hello): nothing more is read from it.
        if (!link.connection.isOpen()) { break; }
    }
    link.inbox.erase(link.inbox.begin(), link.inbox.begin() + static_cast<std::ptrdiff_t>(std::min(at, link.inbox.size())));
}

void Session::writeEdits(std::vector<uint8_t> &out, const std::vector<CellEdit> &edits) {
    Wire::Writer w;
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
    out.insert(out.end(), w.bytes.begin(), w.bytes.end());
}

bool Session::readEdits(Wire::Reader &in, std::vector<CellEdit> &edits) {
    const uint32_t count = in.u32();
    if (count > in.left() / 10 + 1) { return false; }
    edits.resize(count);
    unsigned unknown = 0;
    for (CellEdit &e : edits) {
        e.x = in.i16();
        e.y = in.i16();
        e.z = in.i16();
        e.cell.kind = in.u8();
        e.cell.shapeId = in.u8();
        e.cell.stance = in.u8();
        e.cell.paint = in.u8();
        // A kind this version does not know is air. (A host lets in only a guest with its own
        // kinds — tablesOfTheGame —, so this is for a message that is wrong in itself.)
        if (!Blocks::exists(e.cell.kind) || Blocks::shape(e.cell.shape()).name[0] == '\0') {
            e.cell = Cell();
            unknown++;
        }
    }
    if (unknown > 0) { LOG_WARN("Neverland: %u edits of kinds this game does not know were taken for air", unknown); }
    return in.ok();
}

RemotePlayer *Session::player(uint8_t id) {
    for (RemotePlayer &p : m_players) {
        if (p.id == id) { return &p; }
    }
    return nullptr;
}

void Session::dropPlayer(uint8_t id) {
    for (auto it = m_players.begin(); it != m_players.end(); ++it) {
        if (it->id != id) { continue; }
        const RemotePlayer gone = *it;
        m_players.erase(it);
        if (m_listener) { m_listener->sessionPeer(gone, false); }
        return;
    }
}

void Session::handle(Link &link, Message type, const uint8_t *data, size_t size) {
    Wire::Reader in(data, size);
    const bool hosting = m_role == Role::Hosting;
    switch (type) {
        case Message::Hello: {
            if (!hosting || link.greeted) { return; }
            const uint16_t protocol = in.u16();
            const uint32_t tables = in.u32();
            const uint8_t avatar = in.u8();
            const std::string name = in.str();
            if (!in.ok() || protocol != PROTOCOL || tables != tablesOfTheGame()) {
                // Another version of the game would show another island: the guest is told why
                // it is not let in.
                LOG_WARN("Neverland: a guest with another version of the game was not let in (protocol %u, tables %08x; here %u, %08x)",
                         static_cast<unsigned>(protocol), static_cast<unsigned>(tables), static_cast<unsigned>(PROTOCOL),
                         static_cast<unsigned>(tablesOfTheGame()));
                Wire::Writer bye;
                bye.u8(BYE_VERSION);
                send(link.connection, Message::Bye, bye.bytes);
                link.connection.close();
                return;
            }
            link.player = m_nextId++;
            link.greeted = true;
            // The island as it is now: the seed, the time and every edit.
            const uint32_t seed = m_listener ? m_listener->sessionIsland() : 0;
            Wire::Writer w;
            w.u8(link.player);
            w.u32(seed);
            w.u8(m_listener ? m_listener->sessionTimeOfDay() : 1);
            w.u8(m_profile.avatar);
            w.str(m_profile.name);
            writeEdits(w.bytes, m_listener ? m_listener->sessionSnapshot() : std::vector<CellEdit>());
            send(link.connection, Message::Welcome, w.bytes);
            // The newcomer learns who else is here, and the others learn of it.
            for (const RemotePlayer &p : m_players) {
                Wire::Writer peer;
                peer.u8(p.id);
                peer.u8(1);
                peer.u8(p.avatar);
                peer.str(p.name);
                send(link.connection, Message::Peer, peer.bytes);
            }
            Wire::Writer joined;
            joined.u8(link.player);
            joined.u8(1);
            joined.u8(avatar);
            joined.str(name);
            broadcast(Message::Peer, joined.bytes, link.connection.id());
            RemotePlayer p;
            p.id = link.player;
            p.name = name;
            p.avatar = avatar;
            m_players.push_back(p);
            if (m_listener) { m_listener->sessionPeer(p, true); }
            LOG_INFO("Neverland: %s came to the island", name.c_str());
            return;
        }
        case Message::Welcome: {
            if (m_role != Role::Connecting) { return; }
            m_myId = in.u8();
            const uint32_t seed = in.u32();
            const uint8_t time = in.u8();
            RemotePlayer hostPlayer;
            hostPlayer.id = 0;
            hostPlayer.avatar = in.u8();
            hostPlayer.name = in.str();
            std::vector<CellEdit> edits;
            if (!readEdits(in, edits)) {
                link.connection.close();
                return;
            }
            m_role = Role::Guest;
            m_hostName = hostPlayer.name;
            m_players.clear();
            m_players.push_back(hostPlayer);
            if (m_listener) {
                m_listener->sessionJoined(seed, time, edits);
                m_listener->sessionPeer(hostPlayer, true);
            }
            LOG_INFO("Neverland: on %s's island, %zu edits", hostPlayer.name.c_str(), edits.size());
            return;
        }
        case Message::Edits: {
            std::vector<CellEdit> edits;
            if (!readEdits(in, edits)) {
                LOG_WARN("Neverland: edits that cannot be read were left out");
                return;
            }
            if (hosting) {
                if (!link.greeted) { return; }
                if (!link.built) {
                    link.built = true;
                    LOG_INFO("Neverland: the guest %u builds: its first %zu edits came", static_cast<unsigned>(link.player), edits.size());
                }
                // The order of the host: applied here, then sent to every guest, the author too.
                if (m_listener) { m_listener->sessionEdits(edits); }
                std::vector<uint8_t> payload;
                writeEdits(payload, edits);
                broadcast(Message::Edits, payload);
            } else if (m_role == Role::Guest && m_listener) {
                m_listener->sessionEdits(edits);
            }
            return;
        }
        case Message::Player: {
            const uint8_t id = in.u8();
            // One by one: the order in which the arguments of a call are read is the compiler's.
            const float x = in.f32(), y = in.f32(), z = in.f32();
            const glm::vec3 position(x, y, z);
            const float yaw = in.f32(), pitch = in.f32();
            const uint8_t flags = in.u8();
            const Kind held = in.u8();
            if (hosting && in.ok() && id != link.player && !link.warned) {
                link.warned = true;
                LOG_WARN("Neverland: a guest speaks as the player %u and is the player %u: it is not heard", static_cast<unsigned>(id),
                         static_cast<unsigned>(link.player));
            }
            if (!in.ok() || (hosting && id != link.player) || id == m_myId) { return; }
            // The host's pet needs no greeting: it is there when it is first heard of.
            if (id == PET_ID && !hosting && player(id) == nullptr) {
                RemotePlayer pet;
                pet.id = PET_ID;
                pet.avatar = PET_AVATAR;
                pet.position = position;
                m_players.push_back(pet);
            }
            if (RemotePlayer *p = player(id)) {
                // The first message, or back after a pause: there at once, no walk across the island.
                if (!p->seen || p->sinceUpdate > 2.f) {
                    p->position = position;
                    p->yaw = yaw;
                    p->seen = true;
                }
                p->from = p->position;
                p->fromYaw = p->yaw;
                p->target = position;
                p->targetYaw = yaw;
                p->pitch = pitch;
                p->flying = (flags & 1) != 0;
                p->resting = (flags & 2) != 0;
                // The seat in sixteenths of a cell in the upper bits.
                p->seat = static_cast<float>(flags >> 3) / 16.f;
                p->held = held;
                p->sinceUpdate = 0.f;
            }
            if (hosting) {
                std::vector<uint8_t> relay(data, data + size);
                broadcast(Message::Player, relay, link.connection.id());
            }
            return;
        }
        case Message::Emote: {
            const uint8_t id = in.u8();
            const uint8_t emote = in.u8();
            if (!in.ok() || (hosting && id != link.player)) { return; }
            if (m_listener) { m_listener->sessionEmote(id, emote); }
            if (hosting) {
                std::vector<uint8_t> relay(data, data + size);
                broadcast(Message::Emote, relay, link.connection.id());
            }
            return;
        }
        case Message::Time: {
            const uint8_t time = in.u8();
            if (in.ok() && m_role == Role::Guest && m_listener) { m_listener->sessionTime(time); }
            return;
        }
        case Message::Peer: {
            if (m_role != Role::Guest) { return; }
            const uint8_t id = in.u8();
            const bool joined = in.u8() != 0;
            const uint8_t avatar = in.u8();
            const std::string name = in.str();
            if (!in.ok() || id == m_myId) { return; }
            if (!joined) {
                dropPlayer(id);
                return;
            }
            if (RemotePlayer *known = player(id)) {
                // Another animal or name of a player who is here.
                known->name = name;
                known->avatar = avatar;
                if (id == 0) { m_hostName = name; }
                return;
            }
            RemotePlayer p;
            p.id = id;
            p.name = name;
            p.avatar = avatar;
            m_players.push_back(p);
            if (m_listener) { m_listener->sessionPeer(p, true); }
            return;
        }
        case Message::Profile: {
            if (!hosting || !link.greeted) { return; }
            const uint8_t avatar = in.u8();
            const std::string name = in.str();
            if (!in.ok()) { return; }
            if (RemotePlayer *p = player(link.player)) {
                p->name = name;
                p->avatar = avatar;
            }
            Wire::Writer w;
            w.u8(link.player);
            w.u8(1);
            w.u8(avatar);
            w.str(name);
            broadcast(Message::Peer, w.bytes, link.connection.id());
            return;
        }
        case Message::Bye: {
            // A host says why it closes the link; the words come with the close.
            const uint8_t why = in.u8();
            if (in.ok() && why == BYE_VERSION && m_role == Role::Connecting) { m_refusedForVersion = true; }
            return;
        }
    }
}

/* ------------------------------ the frame ------------------------------ */

void Session::localEdit(int x, int y, int z, const Cell &cell) {
    if (m_role != Role::Hosting && m_role != Role::Guest) { return; }
    CellEdit e;
    e.x = static_cast<int16_t>(x);
    e.y = static_cast<int16_t>(y);
    e.z = static_cast<int16_t>(z);
    e.cell = cell;
    m_outbox.push_back(e);
}

void Session::emote(uint8_t emote) {
    Wire::Writer w;
    w.u8(m_myId);
    w.u8(emote);
    if (m_role == Role::Hosting) {
        broadcast(Message::Emote, w.bytes);
    } else if (m_role == Role::Guest) {
        send(m_toHost.connection, Message::Emote, w.bytes);
    }
}

void Session::timeChanged(uint8_t time) {
    if (m_role != Role::Hosting) { return; }
    Wire::Writer w;
    w.u8(time);
    broadcast(Message::Time, w.bytes);
}

void Session::update(float deltaTime, const LocalPlayerState &me) {
    // The system may refuse the announcement after it was made (no permission for the local
    // network): said once.
    if (m_role == Role::Hosting && !m_announcement.isRunning() && !m_announcementLost) {
        m_announcementLost = true;
        LOG_WARN("Neverland: the system does not announce the island in the local network");
    }
    // The edits of this frame, in messages of a few thousand.
    if (!m_outbox.empty()) {
        for (size_t start = 0; start < m_outbox.size(); start += EDITS_PER_MESSAGE) {
            const size_t end = std::min(m_outbox.size(), start + EDITS_PER_MESSAGE);
            std::vector<uint8_t> payload;
            writeEdits(payload, std::vector<CellEdit>(m_outbox.begin() + static_cast<std::ptrdiff_t>(start),
                                                      m_outbox.begin() + static_cast<std::ptrdiff_t>(end)));
            if (m_role == Role::Hosting) {
                broadcast(Message::Edits, payload);
            } else if (m_role == Role::Guest) {
                send(m_toHost.connection, Message::Edits, payload);
            }
        }
        m_outbox.clear();
    }
    m_sinceState += deltaTime;
    if (m_sinceState >= STATE_PERIOD && (m_role == Role::Hosting || m_role == Role::Guest)) {
        m_sinceState = 0.f;
        Wire::Writer w;
        w.u8(m_myId);
        w.f32(me.position.x);
        w.f32(me.position.y);
        w.f32(me.position.z);
        w.f32(me.yaw);
        w.f32(me.pitch);
        const uint8_t seat = static_cast<uint8_t>(std::clamp(static_cast<int>(std::lround(me.seat * 16.f)), 0, 31));
        w.u8(static_cast<uint8_t>((me.flying ? 1 : 0) | (seat << 3)));
        w.u8(me.held);
        if (m_role == Role::Hosting) {
            broadcast(Message::Player, w.bytes);
            if (m_pet) {
                Wire::Writer pet;
                pet.u8(PET_ID);
                pet.f32(m_pet->position.x);
                pet.f32(m_pet->position.y);
                pet.f32(m_pet->position.z);
                pet.f32(m_pet->yaw);
                pet.f32(0.f);
                pet.u8(m_pet->resting ? 2 : 0);
                pet.u8(0);
                broadcast(Message::Player, pet.bytes);
            }
        } else {
            send(m_toHost.connection, Message::Player, w.bytes);
        }
    }
    // The others go to where they were last seen at an even pace, over a little more than the time
    // between two messages: a figure walks on, it does not jump at every message and slow down
    // after it, and a message a little late finds it still on the way.
    for (RemotePlayer &p : m_players) {
        p.sinceUpdate += deltaTime;
        const glm::vec3 before = p.position;
        const float t = std::min(1.f, p.sinceUpdate / (STATE_PERIOD * 1.25f));
        p.position = p.from + (p.target - p.from) * t;
        float d = p.targetYaw - p.fromYaw;
        while (d > 3.14159265f) { d -= 6.2831853f; }
        while (d < -3.14159265f) { d += 6.2831853f; }
        p.yaw = p.fromYaw + d * t;
        const glm::vec3 moved = p.position - before;
        p.walked += std::sqrt(moved.x * moved.x + moved.z * moved.z);
    }
}

} // namespace nl
