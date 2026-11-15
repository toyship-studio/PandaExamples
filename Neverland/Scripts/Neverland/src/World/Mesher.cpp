#include "World/Mesher.hpp"

#include "World/FaceKit.hpp"
#include "World/Land.hpp"
#include "World/Models.hpp"
#include "World/ShapeFaces.hpp"
#include "World/Shapes.hpp"

#include <glm/glm.hpp>
#include <glm/gtx/component_wise.hpp>

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace nl {

namespace {

    using glm::ivec3;
    using glm::vec2;
    using glm::vec3;

    constexpr float ATLAS_W = static_cast<float>(Atlas::COLUMNS * Atlas::CELL);
    constexpr float ATLAS_H = static_cast<float>(Atlas::ROWS * Atlas::CELL);

    // How a vertex is lit by the sky it sees: a room under a roof lies in the half light, a cave
    // in the dusk, never in black — the ambient of the world is what fills it.
    float skyCurve(float level) {
        const float t = std::clamp(level / 15.f, 0.f, 1.f);
        return 0.24f + 0.76f * std::pow(t, 1.35f);
    }

    // The light of the lamps at a level: bright next to a lamp, a glimmer at the edge of its reach.
    float lampCurve(float level) {
        const float t = std::clamp(level / 15.f, 0.f, 1.f);
        return std::pow(t, 1.7f);
    }

    // The corner of a face between walls: none, one, two of the cells around it are solid, or it
    // sits deep in the corner of three. It shades everything the corner gets — the sun too: the
    // joints of the blocks read as joints in full daylight.
    constexpr float AO[4] = {1.f, 0.78f, 0.6f, 0.45f};

    vec3 linear(const Palette::Color &c) {
        return vec3(std::pow(c.r, 2.2f), std::pow(c.g, 2.2f), std::pow(c.b, 2.2f));
    }

    uint32_t hash3(int x, int y, int z) {
        uint32_t h = static_cast<uint32_t>(x) * 73856093U ^ static_cast<uint32_t>(y) * 19349663U ^ static_cast<uint32_t>(z) * 83492791U;
        h ^= h >> 13;
        h *= 0x5bd1e995U;
        h ^= h >> 15;
        return h;
    }

    // The light levels of a cell as a thing in it gets them. A cell that does not let the light
    // through (a bookshelf, a stair) holds none of its own: it is lit like the brightest cell next
    // to it.
    void cellLevels(const VoxelWorld &world, ivec3 cell, int &sky, int &lamp) {
        const Cell own = world.get(cell.x, cell.y, cell.z);
        sky = own.sky;
        lamp = own.lamp;
        if (VoxelWorld::isSkyClear(own)) { return; }
        static const ivec3 around[6] = {ivec3(1, 0, 0), ivec3(-1, 0, 0), ivec3(0, 1, 0), ivec3(0, -1, 0), ivec3(0, 0, 1), ivec3(0, 0, -1)};
        for (const ivec3 &o : around) {
            const Cell n = world.get(cell.x + o.x, cell.y + o.y, cell.z + o.z);
            sky = std::max(sky, static_cast<int>(n.sky));
            lamp = std::max(lamp, static_cast<int>(n.lamp));
        }
    }

    // The skin of the ground around a chunk (World/Land.hpp): the heights of the corners of
    // the lattice and the way the skin faces at them, each worked out once.
    class Skin {
    public:
        Skin(const VoxelWorld &world, ivec3 chunk)
            : m_world(world)
            , m_origin(chunk - ivec3(MARGIN)) {}

        float height(ivec3 corner) {
            const ivec3 local = corner - m_origin;
            if (local.x < 0 || local.y < 0 || local.z < 0 || local.x >= SIZE || local.y >= SIZE || local.z >= SIZE) {
                return Land::corner(m_world, corner.x, corner.y, corner.z);
            }
            if (m_heights.empty()) { m_heights.assign(static_cast<size_t>(SIZE) * SIZE * SIZE, UNKNOWN); }
            float &known = m_heights[static_cast<size_t>((local.y * SIZE + local.z) * SIZE + local.x)];
            if (known == UNKNOWN) { known = Land::corner(m_world, corner.x, corner.y, corner.z); }
            return known;
        }

        // The top of a cell, as Land::top gives it.
        bool top(ivec3 cell, Land::Top &top) {
            if (!Land::is(m_world.get(cell.x, cell.y, cell.z)) || Land::is(m_world.get(cell.x, cell.y + 1, cell.z))) { return false; }
            const float floor = static_cast<float>(cell.y);
            top = {height(cell + ivec3(0, 1, 0)) - floor, height(cell + ivec3(1, 1, 0)) - floor, height(cell + ivec3(0, 1, 1)) - floor,
                   height(cell + ivec3(1, 1, 1)) - floor};
            return true;
        }

        // Where the skin faces at a corner: as the tops around the corner do together. The skin
        // goes on through a step it has closed — the corners over and under this one that have
        // come to the same height are the same point of it.
        vec3 normal(ivec3 corner) {
            vec3 sum(0.f);
            facing(corner, sum);
            const float own = height(corner);
            for (int way : {-1, 1}) {
                for (int step = 1; step <= Land::STACK; step++) {
                    const ivec3 other(corner.x, corner.y + way * step, corner.z);
                    if (std::abs(height(other) - own) >= 0.02f) { break; }
                    facing(other, sum);
                }
            }
            const float length = glm::length(sum);
            return length > 1e-4f ? sum / length : vec3(0.f, 1.f, 0.f);
        }

    private:
        void facing(ivec3 corner, vec3 &sum) {
            for (int dz = -1; dz <= 0; dz++) {
                for (int dx = -1; dx <= 0; dx++) {
                    Land::Top t;
                    if (!top(ivec3(corner.x + dx, corner.y - 1, corner.z + dz), t)) { continue; }
                    sum += glm::normalize(vec3(-((t[1] - t[0]) + (t[3] - t[2])) * 0.5f, 1.f, -((t[2] - t[0]) + (t[3] - t[1])) * 0.5f));
                }
            }
        }

        // The corners of the cells of the chunk, the ones around them that their slopes are taken
        // from, and one more around.
        static constexpr int MARGIN = 2;
        static constexpr int SIZE = VoxelWorld::CHUNK + 1 + 2 * MARGIN;
        static constexpr float UNKNOWN = -1e9f;
        const VoxelWorld &m_world;
        ivec3 m_origin;
        std::vector<float> m_heights;
    };

    class Builder {
    public:
        Builder(const VoxelWorld *world, Mesher::Meshes &out)
            : m_world(world)
            , m_out(out) {}

        void setCell(ivec3 cell, vec3 local) {
            m_cell = cell;
            m_local = local;
        }

        Cell neighbour(ivec3 offset) const {
            if (m_world == nullptr) { return Cell(); }
            return m_world->get(m_cell.x + offset.x, m_cell.y + offset.y, m_cell.z + offset.z);
        }

        // The face is emitted when it is not hidden: a face that lies on a side of the cell is
        // hidden by a full opaque cube there, or by the same see-through cube (glass to glass,
        // leaves to leaves).
        // `ground` — a face of the skin of the ground: a step of the ground beside it is a slope,
        // not a wall, and shades nothing.
        void face(const Face &f, const Cell &self, bool ground = false) {
            ivec3 boundary(0);
            const bool onBoundary = boundaryOf(f, boundary);
            if (onBoundary && m_world != nullptr) {
                const Cell n = neighbour(boundary);
                if (Blocks::isFullOpaque(n.kind, n.shape())) { return; }
                if (self.shape() == Shape::Cube && n.kind == self.kind && n.shape() == Shape::Cube) { return; }
            }
            Bamboo::MeshData &mesh = m_out[static_cast<size_t>(f.pass)];
            const uint32_t base = static_cast<uint32_t>(mesh.vertices.size());
            // A painted block has the color of its paint: it is drawn with the twin of its tile —
            // the light and dark of the material without its colors — times the paint.
            uint8_t tile = f.tile;
            vec3 color(1.f);
            const uint8_t paint = f.paintIndex >= 0 ? static_cast<uint8_t>(f.paintIndex) : Blocks::info(self.kind).paintable ? self.paint : 0;
            if (f.paint && paint != 0) {
                color = linear(Palette::color(paint));
                tile = Atlas::PAINT_TWIN[tile];
            }
            float u0, v0, u1, v1;
            Mesher::tileRect(tile, u0, v0, u1, v1);
            // Grass and leaves vary a little from cell to cell: a lawn is not one flat color.
            if (self.kind == Kinds::GRASS || Blocks::info(self.kind).pass == Pass::Cutout) {
                const float k = 0.92f + static_cast<float>(hash3(m_cell.x, m_cell.y, m_cell.z) % 100) / 100.f * 0.14f;
                color *= k;
            }
            const Front front = frontOf(dominant(f.normal), ground);
            // Soft cells: the corners of a crown, a hedge and a cloud move a little, by the place of
            // the corner in the world. The cells next to each other share their corners, so the
            // mass stays closed and its outline turns round — a tree is not a pile of cubes.
            const float soft = softness(self);
            float shade[4] = {1.f, 1.f, 1.f, 1.f};
            for (int i = 0; i < f.count; i++) {
                Bamboo::Vertex v;
                vec3 p = f.p[i] + m_local;
                if (soft > 0.f) { p += cornerOffset(m_cell + ivec3(glm::round(f.p[i])), soft); }
                v.pos = Bamboo::Vec3(p.x, p.y, p.z);
                float t = f.st[i].y;
                if (f.half == 1) { t = 0.5f + t * 0.5f; }
                if (f.half == 2) { t = t * 0.5f; }
                v.uv = Bamboo::Vec2(u0 + (u1 - u0) * std::clamp(f.st[i].x, 0.f, 1.f), v0 + (v1 - v0) * std::clamp(t, 0.f, 1.f));
                const vec3 normal = f.smooth ? f.n[i] : f.normal; // a round surface is lit smoothly around
                v.normal = Bamboo::Vec3(normal.x, normal.y, normal.z);
                const Lit lit = light(f, i, front, onBoundary, self);
                // The vertex of a block: the tint with the shade of its corner, how much of the
                // lamps reaches it (alpha) and how much of the sky (light). Assets/Shaders/blocks.
                v.color = Bamboo::Vec4(color.x * lit.shade, color.y * lit.shade, color.z * lit.shade, lit.lamp);
                v.light = lit.sky;
                v.id = 0;
                shade[i] = lit.shade * (lit.sky + lit.lamp);
                mesh.vertices.push_back(v);
            }
            if (f.count == 4) {
                // The quad is split along the diagonal whose corners are lit alike: the shading of
                // a corner does not run along the wrong diagonal. A face that says how it is
                // folded is split there.
                if (f.split >= 0 ? f.split == 0 : shade[0] + shade[2] >= shade[1] + shade[3]) {
                    mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                } else {
                    mesh.indices.insert(mesh.indices.end(), {base + 1, base + 2, base + 3, base + 1, base + 3, base});
                }
            } else {
                mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2});
            }
        }

        // The faces of a cell of the ground, its corners where the skin has them (World/Land.hpp):
        // a top that slopes, sides as high as the top leaves them. A side of the cell that the
        // ground or a full block lies against has no face.
        void groundFaces(const Cell &cell, Skin &skin, std::vector<Face> &faces) {
            const BlockInfo &b = Blocks::info(cell.kind);
            uint8_t tiles[6];
            kit::materialTiles(b, tiles);
            const uint8_t topTile = tiles[2];
            const bool open = !Land::is(neighbour(ivec3(0, 1, 0))); // the cell has a top of its own
            faces.clear();
            boxFaces(vec3(0), vec3(1), tiles, true, b.pass, 0, faces);
            size_t kept = 0;
            for (size_t index = 0; index < faces.size(); index++) {
                Face f = faces[index];
                const ivec3 toward(glm::round(f.normal));
                const Cell next = neighbour(toward);
                if (Land::is(next) || Blocks::isFullOpaque(next.kind, next.shape())) { continue; }
                ivec3 corners[4];
                for (int i = 0; i < 4; i++) {
                    corners[i] = m_cell + ivec3(glm::round(f.p[i]));
                    f.p[i].y = skin.height(corners[i]) - static_cast<float>(m_cell.y);
                }
                if (toward.y > 0) {
                    // The corners of the top of a box go (x, z), (x, z + 1), (x + 1, z + 1), (x + 1, z).
                    f.smooth = true;
                    for (int i = 0; i < 4; i++) { f.n[i] = skin.normal(corners[i]); }
                    f.split = Land::foldedAlongFirst(Land::Top{f.p[0].y, f.p[3].y, f.p[1].y, f.p[2].y}) ? 0 : 1;
                } else if (toward.y == 0) {
                    // A side is as high as the skin leaves it — nothing, where a step has become a
                    // slope. Its tile hangs from its top edge: the fringe of the grass stays at
                    // the top of a wall. (The corners of a side go around from the low one: the
                    // first and the last stand over each other, and the two between them.)
                    const float one = f.p[3].y - f.p[0].y, other = f.p[2].y - f.p[1].y;
                    if (one <= 1e-4f && other <= 1e-4f) { continue; }
                    f.st[3].y = f.st[2].y = 0.f;
                    f.st[0].y = std::clamp(one, 0.f, 1.f);
                    f.st[1].y = std::clamp(other, 0.f, 1.f);
                    // A bank — the side of a top that stands on the ground beside it: what is
                    // left of a step where something holds the ground — is a piece of the skin:
                    // grown over as the top is, and lit as the slope it lies in. A side over the
                    // open shows the earth.
                    if (open && Land::is(neighbour(toward - ivec3(0, 1, 0)))) {
                        f.tile = topTile;
                        f.smooth = true;
                        for (int i = 0; i < 4; i++) { f.n[i] = skin.normal(corners[i]); }
                    }
                }
                faces[kept++] = f;
            }
            faces.erase(faces.begin() + static_cast<std::ptrdiff_t>(kept), faces.end());
        }

        // A plant that grows on the ground stands on its skin: every corner of it as much higher
        // or lower as the ground under that corner is.
        void settle(Skin &skin, std::vector<Face> &faces) {
            Land::Top top;
            if (!skin.top(m_cell - ivec3(0, 1, 0), top)) { return; }
            for (Face &f : faces) {
                for (int i = 0; i < f.count; i++) {
                    f.p[i].y += Land::topAt(top, std::clamp(f.p[i].x, 0.f, 1.f), std::clamp(f.p[i].z, 0.f, 1.f)) - 1.f;
                }
            }
        }

        // A model of the furniture in its cell: the triangles of its file, turned to the facing
        // of the cell, in the light of the cell — one sky and one lamp level for the whole thing.
        void model(const Cell &cell) {
            const BlockInfo &info = Blocks::info(cell.kind);
            if (info.partY != 0 || info.partZ != 0) { return; } // drawn by the cell the model stands in
            const Models::Data &data = Models::get(info.model);
            if (data.vertices.empty()) { return; }
            const int turns = static_cast<int>(cell.facing());
            const ModelPose pose = modelPose(cell); // a door that is open, a lantern that hangs
            const bool lit = VoxelWorld::glowOf(cell) > 0;
            const bool painted = cell.paint != 0 && info.paintable;
            const vec3 paint = painted ? linear(Palette::color(cell.paint)) : vec3(1.f);
            float sky = 1.f, lamp = 0.f;
            if (m_world != nullptr) { cellLight(sky, lamp); }
            float wu0, wv0, wu1, wv1, gu0, gv0, gu1, gv1, lu0, lv0, lu1, lv1;
            Mesher::tileRect(Atlas::WHITE, wu0, wv0, wu1, wv1);
            Mesher::tileRect(Atlas::GLASS, gu0, gv0, gu1, gv1);
            Mesher::tileRect(Atlas::LAMP_GLOW, lu0, lv0, lu1, lv1);
            const Bamboo::Vec2 white((wu0 + wu1) * 0.5f, (wv0 + wv1) * 0.5f), glass((gu0 + gu1) * 0.5f, (gv0 + gv1) * 0.5f),
                glow((lu0 + lu1) * 0.5f, (lv0 + lv1) * 0.5f);
            // A triangle goes to the mesh of its part: the pane of a window to the glass.
            for (size_t i = 0; i + 2 < data.indices.size(); i += 3) {
                const Models::Part part = data.vertices[data.indices[i]].part;
                if (part == Models::Part::Fire && !lit) { continue; } // a flame that was put out is gone
                Bamboo::MeshData &mesh = m_out[static_cast<size_t>(part == Models::Part::Glass ? Pass::Glass : Pass::Models)];
                const uint32_t base = static_cast<uint32_t>(mesh.vertices.size());
                for (int k = 0; k < 3; k++) {
                    const Models::Vertex &source = data.vertices[data.indices[i + static_cast<size_t>(k)]];
                    const vec3 p = turn(pose.point(source.position), turns) + m_local;
                    const vec3 n = turnNormal(pose.normal(source.normal), turns);
                    Bamboo::Vertex v;
                    v.pos = Bamboo::Vec3(p.x, p.y, p.z);
                    v.normal = Bamboo::Vec3(n.x, n.y, n.z);
                    vec3 color = source.color;
                    float lampShare = lamp;
                    v.uv = white;
                    // A face that shows a tile: the canvas of a painting, the front of a door.
                    uint8_t picture = source.tile;
                    switch (part) {
                        case Models::Part::Paint:
                            // A painted thing has the color of the paint, as light or dark as the
                            // face is among its painted faces; a picture takes its twin for the paint.
                            if (painted) {
                                color = paint * source.tone;
                                picture = Atlas::PAINT_TWIN[picture];
                            }
                            break;
                        case Models::Part::Glass: v.uv = glass; break;
                        case Models::Part::Glow:
                            // The shade of a lamp that is on shines by itself; off, it is cloth. A
                            // fire that is a picture shines as the picture and, put out, is the
                            // dark color of its face.
                            if (lit) {
                                lampShare = 1.f;
                                if (picture == Atlas::WHITE) {
                                    v.uv = glow;
                                } else {
                                    color = vec3(1.f);
                                }
                            } else {
                                color *= 0.8f;
                                picture = Atlas::WHITE;
                            }
                            break;
                        case Models::Part::Fire:
                            // A flame shines by itself, in its own color.
                            lampShare = 1.f;
                            v.uv = glow;
                            break;
                        case Models::Part::Fixed: break;
                    }
                    if (picture != Atlas::WHITE) {
                        float pu0, pv0, pu1, pv1;
                        Mesher::tileRect(picture, pu0, pv0, pu1, pv1);
                        v.uv = Bamboo::Vec2(pu0 + (pu1 - pu0) * source.uv.x, pv0 + (pv1 - pv0) * source.uv.y);
                    }
                    v.color = Bamboo::Vec4(color.x, color.y, color.z, lampShare);
                    v.light = sky;
                    v.id = 0;
                    mesh.vertices.push_back(v);
                }
                mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2});
            }
        }

    private:
        static float softness(const Cell &cell) {
            if (cell.shape() != Shape::Cube) { return 0.f; }
            switch (cell.kind) {
                case Kinds::LEAVES:
                case Kinds::LEAVES_BLOSSOM:
                case Kinds::LEAVES_AUTUMN:
                case Kinds::HEDGE: return 0.2f;
                case Kinds::CLOUD: return 0.32f;
                default: return 0.f;
            }
        }

        static vec3 cornerOffset(ivec3 corner, float amount) {
            const uint32_t h = hash3(corner.x, corner.y, corner.z);
            const float x = static_cast<float>(h & 255) / 255.f - 0.5f;
            const float y = static_cast<float>((h >> 8) & 255) / 255.f - 0.5f;
            const float z = static_cast<float>((h >> 16) & 255) / 255.f - 0.5f;
            return vec3(x, y * 0.6f, z) * (2.f * amount);
        }

        static ivec3 dominant(vec3 n) {
            const vec3 a = glm::abs(n);
            if (a.y >= a.x - 1e-3f && a.y >= a.z - 1e-3f) { return ivec3(0, n.y > 0 ? 1 : -1, 0); }
            if (a.x >= a.z) { return ivec3(n.x > 0 ? 1 : -1, 0, 0); }
            return ivec3(0, 0, n.z > 0 ? 1 : -1);
        }

        static bool boundaryOf(const Face &f, ivec3 &dir) {
            const vec3 a = glm::abs(f.normal);
            if (a.x < 0.99f && a.y < 0.99f && a.z < 0.99f) { return false; }
            const int axis = a.x > 0.99f ? 0 : a.y > 0.99f ? 1 : 2;
            const float plane = f.normal[axis] > 0 ? 1.f : 0.f;
            for (int i = 0; i < f.count; i++) {
                if (std::abs(f.p[i][axis] - plane) > 1e-4f) { return false; }
            }
            dir = ivec3(0);
            dir[axis] = f.normal[axis] > 0 ? 1 : -1;
            return true;
        }

        struct Lit {
            float sky = 1.f;   // the share of the sky, 0..1
            float lamp = 0.f;  // the share of the lamps, 0..1
            float shade = 1.f; // the corner: 1 in the open
        };

        // The light of the cell a model or a plant stands in.
        void cellLight(float &sky, float &lamp) const {
            int s = 0, l = 0;
            cellLevels(*m_world, m_cell, s, l);
            sky = skyCurve(static_cast<float>(s));
            lamp = lampCurve(static_cast<float>(l));
        }

        // The cells of the layer before a face — the one its cell looks into along the axis its
        // normal leans to — around its cell: what lights the face and shades its corners.
        struct Front {
            int a1 = 1, a2 = 2;   // the two axes of the layer
            Cell cells[3][3];     // by the offsets along them, −1..1
            bool clear[3][3] = {}; // lets the light of the sky through: its light is light for the face
            float shade[2][2] = {{1.f, 1.f}, {1.f, 1.f}}; // of the corners of the side of the cell: the low and the high one along each axis
        };

        Front frontOf(ivec3 sampleDir, bool ground = false) const {
            Front front;
            if (m_world == nullptr) { return front; }
            const int axis = sampleDir.x != 0 ? 0 : sampleDir.y != 0 ? 1 : 2;
            front.a1 = (axis + 1) % 3;
            front.a2 = (axis + 2) % 3;
            const ivec3 middle = m_cell + sampleDir;
            bool bulk[3][3];
            for (int i = 0; i < 3; i++) {
                for (int j = 0; j < 3; j++) {
                    ivec3 at = middle;
                    at[front.a1] += i - 1;
                    at[front.a2] += j - 1;
                    const Cell cell = m_world->get(at.x, at.y, at.z);
                    front.cells[i][j] = cell;
                    front.clear[i][j] = VoxelWorld::isSkyClear(cell);
                    bulk[i][j] = Blocks::isBulk(cell.kind, cell.shape());
                    // For the ground only its walls are walls: a cell of it with nothing of it
                    // above is a step of a slope.
                    if (ground && bulk[i][j] && Land::is(cell)) { bulk[i][j] = Land::is(m_world->get(at.x, at.y + 1, at.z)); }
                }
            }
            // A corner between walls: one, two of the cells beside it are solid, or it sits deep
            // in the corner of three.
            for (int i = 0; i < 2; i++) {
                for (int j = 0; j < 2; j++) {
                    const bool side1 = bulk[i * 2][1], side2 = bulk[1][j * 2], corner = bulk[i * 2][j * 2];
                    front.shade[i][j] = AO[side1 && side2 ? 3 : static_cast<int>(side1) + static_cast<int>(side2) + static_cast<int>(corner)];
                }
            }
            return front;
        }

        // The light of the air at a point: of the clear cells around it, each by how near its
        // middle is. false — none of them is clear.
        bool airLight(vec3 point, float &sky, float &lamp) const {
            const vec3 at = point - vec3(0.5f);
            const ivec3 base(glm::floor(at));
            const vec3 t = at - vec3(base);
            float weight = 0.f;
            sky = lamp = 0.f;
            for (int k = 0; k < 8; k++) {
                const ivec3 o(k & 1, (k >> 1) & 1, (k >> 2) & 1);
                const Cell c = m_world->get(base.x + o.x, base.y + o.y, base.z + o.z);
                if (!VoxelWorld::isSkyClear(c)) { continue; }
                const float w = (o.x != 0 ? t.x : 1.f - t.x) * (o.y != 0 ? t.y : 1.f - t.y) * (o.z != 0 ? t.z : 1.f - t.z);
                sky += w * static_cast<float>(c.sky);
                lamp += w * static_cast<float>(c.lamp);
                weight += w;
            }
            if (weight <= 1e-3f) { return false; }
            sky /= weight;
            lamp /= weight;
            return true;
        }

        Lit light(const Face &f, int i, const Front &front, bool onBoundary, const Cell &self) const {
            Lit lit;
            if (m_world == nullptr) { return lit; }
            if (self.shape() == Shape::Cross) {
                cellLight(lit.sky, lit.lamp);
                return lit;
            }
            // The skin of a round body — a dome, a round wall, the underside of a vault — where it
            // is not a side of its cell: lit by the air its corner looks into, a little way out
            // along its normal. (The cells around such a cell are pieces of the same skin and the
            // room behind it: the light of the room must not come through.)
            const FigureKind figure = Blocks::shape(self.shape()).figure;
            const vec3 looks = f.smooth ? f.n[i] : f.normal;
            if ((figure == FigureKind::Ring || figure == FigureKind::Dome || figure == FigureKind::Vault) && glm::compMax(glm::abs(f.normal)) < 0.99f) {
                // Where the cells there hold pieces of the body and no light of their own — the
                // riser of a round step looks into the cell of the step under it —, the air a
                // step farther lights the corner.
                float sky = 0.f, lamp = 0.f;
                bool found = false;
                for (int step = 1; step <= 3 && !found; step++) { found = airLight(vec3(m_cell) + f.p[i] + looks * (0.75f * static_cast<float>(step)), sky, lamp); }
                if (!found) {
                    int s = 0, l = 0;
                    cellLevels(*m_world, m_cell, s, l);
                    sky = static_cast<float>(s);
                    lamp = static_cast<float>(l);
                }
                lit.sky = skyCurve(sky);
                lit.lamp = lampCurve(std::max(lamp, static_cast<float>(VoxelWorld::glowOf(self))));
                return lit;
            }
            // Smooth light: the light of the clear cells of the layer before the face, each by
            // how near its middle is to the corner — at a corner of the cell the four cells around
            // that corner alike, as the corner of a block is lit; anywhere else what lies between
            // them. So a piece of a face that ends in the middle of its cell — a step of a round
            // stair, the top of a round block — is lit as a whole face would be there, and two
            // pieces that meet are lit alike where they meet.
            const float u = std::clamp(f.p[i][front.a1], 0.f, 1.f), v = std::clamp(f.p[i][front.a2], 0.f, 1.f);
            const int iu = u < 0.5f ? 0 : 1, iv = v < 0.5f ? 0 : 1;
            const float tu = u + 0.5f - static_cast<float>(iu), tv = v + 0.5f - static_cast<float>(iv);
            float sky = 0.f, lamp = 0.f, weight = 0.f;
            for (int du = 0; du < 2; du++) {
                for (int dv = 0; dv < 2; dv++) {
                    if (!front.clear[iu + du][iv + dv]) { continue; }
                    const float w = (du != 0 ? tu : 1.f - tu) * (dv != 0 ? tv : 1.f - tv);
                    sky += w * static_cast<float>(front.cells[iu + du][iv + dv].sky);
                    lamp += w * static_cast<float>(front.cells[iu + du][iv + dv].lamp);
                    weight += w;
                }
            }
            if (weight > 1e-4f) {
                sky /= weight;
                lamp /= weight;
            } else {
                // None of them lets the light through: the clear cells a little farther light it.
                int count = 0;
                for (int k = 0; k < 9; k++) {
                    if (!front.clear[k / 3][k % 3]) { continue; }
                    sky += static_cast<float>(front.cells[k / 3][k % 3].sky);
                    lamp += static_cast<float>(front.cells[k / 3][k % 3].lamp);
                    count++;
                }
                // Or the air over the middle of the face, a cell farther: what stands right before
                // it is a piece of something that holds no light of its own.
                vec3 farther = vec3(m_cell) + vec3(0.5f);
                farther[3 - front.a1 - front.a2] += f.normal[3 - front.a1 - front.a2] > 0.f ? 2.f : -2.f;
                farther[front.a1] += u - 0.5f;
                farther[front.a2] += v - 0.5f;
                if (count > 0) {
                    sky /= static_cast<float>(count);
                    lamp /= static_cast<float>(count);
                } else if (airLight(farther, sky, lamp)) {
                } else if (!onBoundary) {
                    // A face inside its cell with a wall right before it (the riser of a stair that
                    // looks into a wall): it has the light of its own cell, like a thing standing there.
                    int s = 0, l = 0;
                    cellLevels(*m_world, m_cell, s, l);
                    sky = static_cast<float>(s);
                    lamp = static_cast<float>(l);
                } else {
                    sky = static_cast<float>(front.cells[1][1].sky);
                    lamp = static_cast<float>(front.cells[1][1].lamp);
                }
            }
            // A block that glows is as bright as its own light, whatever stands around it.
            lamp = std::max(lamp, static_cast<float>(VoxelWorld::glowOf(self)));
            lit.sky = skyCurve(sky);
            lit.lamp = lampCurve(lamp);
            // The shade of the corners of the side, by where the corner of the face lies between them.
            lit.shade = (front.shade[0][0] * (1.f - u) + front.shade[1][0] * u) * (1.f - v) + (front.shade[0][1] * (1.f - u) + front.shade[1][1] * u) * v;
            return lit;
        }

        const VoxelWorld *m_world;
        Mesher::Meshes &m_out;
        ivec3 m_cell{0};
        vec3 m_local{0.f};
    };

} // namespace

void Mesher::lightAt(const VoxelWorld &world, glm::vec3 point, float &sky, float &lamp) {
    int s = 0, l = 0;
    cellLevels(world, ivec3(glm::floor(point)), s, l);
    sky = skyCurve(static_cast<float>(s));
    lamp = lampCurve(static_cast<float>(l));
}

void Mesher::tileRect(uint8_t tile, float &u0, float &v0, float &u1, float &v1) {
    const int col = tile % Atlas::COLUMNS, row = tile / Atlas::COLUMNS;
    const float inner = static_cast<float>(Atlas::CELL - 2 * Atlas::GUTTER);
    u0 = (static_cast<float>(col * Atlas::CELL + Atlas::GUTTER) + 0.5f) / ATLAS_W;
    v0 = (static_cast<float>(row * Atlas::CELL + Atlas::GUTTER) + 0.5f) / ATLAS_H;
    u1 = u0 + (inner - 1.f) / ATLAS_W;
    v1 = v0 + (inner - 1.f) / ATLAS_H;
}

void Mesher::meshChunk(const VoxelWorld &world, int cx, int cy, int cz, Meshes &out) {
    for (auto &mesh : out) {
        mesh.vertices.clear();
        mesh.indices.clear();
    }
    Builder builder(&world, out);
    std::vector<Face> faces;
    const int x0 = cx * VoxelWorld::CHUNK, y0 = cy * VoxelWorld::CHUNK, z0 = cz * VoxelWorld::CHUNK;
    Skin skin(world, ivec3(x0, y0, z0));
    for (int y = y0; y < std::min(y0 + VoxelWorld::CHUNK, VoxelWorld::SIZE_Y); y++) {
        for (int z = z0; z < z0 + VoxelWorld::CHUNK; z++) {
            for (int x = x0; x < x0 + VoxelWorld::CHUNK; x++) {
                const Cell &cell = world.at(x, y, z);
                if (cell.isAir() || !Blocks::exists(cell.kind)) { continue; }
                faces.clear();
                builder.setCell(ivec3(x, y, z), vec3(static_cast<float>(x - x0), static_cast<float>(y - y0), static_cast<float>(z - z0)));
                if (cell.shape() == Shape::Model) {
                    builder.model(cell);
                    continue;
                }
                if (Land::is(cell)) {
                    builder.groundFaces(cell, skin, faces);
                    for (const Face &f : faces) { builder.face(f, cell, true); }
                    continue;
                }
                cellFaces(Around(world, ivec3(x, y, z)), cell, faces, hash3(x, y, z));
                if (cell.shape() == Shape::Cross) { builder.settle(skin, faces); }
                for (const Face &f : faces) { builder.face(f, cell); }
            }
        }
    }
}

void Mesher::meshCell(const Cell &cell, Meshes &out) {
    for (auto &mesh : out) {
        mesh.vertices.clear();
        mesh.indices.clear();
    }
    if (cell.isAir()) { return; }
    Builder builder(nullptr, out);
    std::vector<Face> faces;
    builder.setCell(ivec3(0), vec3(0.f));
    if (cell.shape() == Shape::Model) {
        builder.model(cell);
        return;
    }
    cellFaces(Around(), cell, faces, 0);
    for (const Face &f : faces) { builder.face(f, cell); }
}

void Mesher::meshScene(const std::vector<CellEdit> &cells, Meshes &out) {
    for (auto &mesh : out) {
        mesh.vertices.clear();
        mesh.indices.clear();
    }
    Builder builder(nullptr, out);
    std::vector<Face> faces;
    // Many cells — the buildings of an island — are found by their place, not by a walk through all of them.
    constexpr size_t FEW = 48;
    CellMap map;
    if (cells.size() > FEW) {
        map.reserve(cells.size());
        for (const CellEdit &edit : cells) { map[cellKey(ivec3(edit.x, edit.y, edit.z))] = edit.cell; }
    }
    for (const CellEdit &edit : cells) {
        if (edit.cell.isAir()) { continue; }
        const ivec3 at(edit.x, edit.y, edit.z);
        builder.setCell(at, vec3(at));
        if (edit.cell.shape() == Shape::Model) {
            builder.model(edit.cell);
            continue;
        }
        faces.clear();
        cellFaces(cells.size() > FEW ? Around(map, at) : Around(cells, at), edit.cell, faces, 0);
        for (const Face &f : faces) { builder.face(f, edit.cell); }
    }
}

void Mesher::meshOutline(const glm::vec3 corners[8], float thickness, Bamboo::MeshData &out) {
    out.vertices.clear();
    out.indices.clear();
    Meshes scratch;
    Builder builder(nullptr, scratch);
    std::vector<Face> faces;
    // A side of a bar, wound for the way it looks.
    const auto side = [&](vec3 a, vec3 b, vec3 c, vec3 d, vec3 outward) {
        if (glm::dot(glm::cross(b - a, c - b), outward) < 0.f) { std::swap(b, d); }
        faces.push_back({4, {a, b, c, d}, {vec2(0, 0), vec2(1, 0), vec2(1, 1), vec2(0, 1)}, outward, Atlas::WHITE, false, Pass::Opaque, 0});
    };
    // A bar from one corner to another, a little past both: the bars of a corner close it.
    const auto bar = [&](vec3 from, vec3 to) {
        vec3 along = to - from;
        const float length = glm::length(along);
        if (length < 1e-5f) { return; }
        along /= length;
        const vec3 across = std::abs(along.y) > 0.99f ? vec3(1.f, 0.f, 0.f) : glm::normalize(glm::cross(along, vec3(0.f, 1.f, 0.f)));
        const vec3 s = across * thickness, u = glm::cross(across, along) * thickness;
        const vec3 a = from - along * thickness, b = to + along * thickness;
        side(a - s - u, a + s - u, a + s + u, a - s + u, -along);
        side(b - s - u, b + s - u, b + s + u, b - s + u, along);
        side(a - s - u, b - s - u, b - s + u, a - s + u, -across);
        side(a + s - u, b + s - u, b + s + u, a + s + u, across);
        side(a - s - u, b - s - u, b + s - u, a + s - u, -glm::normalize(u));
        side(a - s + u, b - s + u, b + s + u, a + s + u, glm::normalize(u));
    };
    for (int level = 0; level < 8; level += 4) {
        bar(corners[level], corners[level + 1]);
        bar(corners[level + 2], corners[level + 3]);
        bar(corners[level], corners[level + 2]);
        bar(corners[level + 1], corners[level + 3]);
    }
    for (int i = 0; i < 4; i++) { bar(corners[i], corners[i + 4]); }
    Cell white;
    white.kind = Kinds::PLASTER;
    for (const Face &f : faces) { builder.face(f, white); }
    out = std::move(scratch[0]);
}

} // namespace nl
