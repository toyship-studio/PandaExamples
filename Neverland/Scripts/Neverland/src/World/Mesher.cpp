#include "World/Mesher.hpp"

#include "World/Models.hpp"
#include "World/Shapes.hpp"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>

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

    // One face of the canonical geometry of a shape (facing north, not flipped).
    struct Face {
        int count; // 3 — a triangle, 4 — a quad
        vec3 p[4];
        vec2 st[4];
        vec3 normal;
        uint8_t tile;
        bool paint;
        Pass pass;
        int half;
    };

    // Points turned around the middle of the cell: 90° clockwise seen from above, `turns` times.
    vec3 turn(vec3 p, int turns) {
        for (int i = 0; i < turns; i++) { p = vec3(1.f - p.z, p.y, p.x); }
        return p;
    }
    vec3 turnNormal(vec3 n, int turns) {
        for (int i = 0; i < turns; i++) { n = vec3(-n.z, n.y, n.x); }
        return n;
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
        // false — one cell by itself: the picture of a block on a button.
        bool hasWorld() const {
            return m_world != nullptr;
        }

        // The face is emitted when it is not hidden: a face that lies on a side of the cell is
        // hidden by a full opaque cube there, or by the same see-through cube (glass to glass,
        // leaves to leaves).
        void face(const Face &f, const Cell &self) {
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
            if (f.paint && self.paint != 0 && Blocks::info(self.kind).paintable) {
                color = linear(Palette::color(self.paint));
                tile = Atlas::PAINT_TWIN[tile];
            }
            float u0, v0, u1, v1;
            Mesher::tileRect(tile, u0, v0, u1, v1);
            // Grass and leaves vary a little from cell to cell: a lawn is not one flat color.
            if (self.kind == Kinds::GRASS || Blocks::info(self.kind).pass == Pass::Cutout) {
                const float k = 0.92f + static_cast<float>(hash3(m_cell.x, m_cell.y, m_cell.z) % 100) / 100.f * 0.14f;
                color *= k;
            }
            const ivec3 sample = dominant(f.normal);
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
                v.normal = Bamboo::Vec3(f.normal.x, f.normal.y, f.normal.z);
                const Lit lit = light(f, i, sample, onBoundary, self);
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
                // a corner does not run along the wrong diagonal.
                if (shade[0] + shade[2] >= shade[1] + shade[3]) {
                    mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
                } else {
                    mesh.indices.insert(mesh.indices.end(), {base + 1, base + 2, base + 3, base + 1, base + 3, base});
                }
            } else {
                mesh.indices.insert(mesh.indices.end(), {base, base + 1, base + 2});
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
            const bool open = cell.kind == Kinds::DOOR_LOW && cell.toggled();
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
                Bamboo::MeshData &mesh = m_out[static_cast<size_t>(part == Models::Part::Glass ? Pass::Glass : Pass::Models)];
                const uint32_t base = static_cast<uint32_t>(mesh.vertices.size());
                for (int k = 0; k < 3; k++) {
                    const Models::Vertex &source = data.vertices[data.indices[i + static_cast<size_t>(k)]];
                    vec3 p = source.position, n = source.normal;
                    if (open) {
                        p = doorOpened(p);
                        n = doorOpenedNormal(n);
                    }
                    p = turn(p, turns) + m_local;
                    n = turnNormal(n, turns);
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

        Lit light(const Face &f, int i, ivec3 sampleDir, bool onBoundary, const Cell &self) const {
            Lit lit;
            if (m_world == nullptr) { return lit; }
            if (self.shape() == Shape::Cross) {
                cellLight(lit.sky, lit.lamp);
                return lit;
            }
            // The cells of the layer in front of the face, around this corner.
            const int axis = sampleDir.x != 0 ? 0 : sampleDir.y != 0 ? 1 : 2;
            const int a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
            vec3 center(0.f);
            for (int k = 0; k < f.count; k++) { center += f.p[k]; }
            center /= static_cast<float>(f.count);
            ivec3 t1(0), t2(0);
            t1[a1] = f.p[i][a1] >= center[a1] ? 1 : -1;
            t2[a2] = f.p[i][a2] >= center[a2] ? 1 : -1;
            const ivec3 s = m_cell + sampleDir;
            const Cell c0 = m_world->get(s.x, s.y, s.z);
            const Cell c1 = m_world->get(s.x + t1.x, s.y + t1.y, s.z + t1.z);
            const Cell c2 = m_world->get(s.x + t2.x, s.y + t2.y, s.z + t2.z);
            const Cell c3 = m_world->get(s.x + t1.x + t2.x, s.y + t1.y + t2.y, s.z + t1.z + t2.z);
            // Smooth light: the light of the clear cells around the corner, averaged.
            float sky = 0.f, lamp = 0.f;
            int count = 0;
            for (const Cell *c : {&c0, &c1, &c2, &c3}) {
                if (VoxelWorld::isSkyClear(*c)) {
                    sky += static_cast<float>(c->sky);
                    lamp += static_cast<float>(c->lamp);
                    count++;
                }
            }
            if (count > 0) {
                sky /= static_cast<float>(count);
                lamp /= static_cast<float>(count);
            } else if (!onBoundary) {
                // A face inside its cell with a wall right before it (the riser of a stair that
                // looks into a wall): it has the light of its own cell, like a thing standing there.
                int s = 0, l = 0;
                cellLevels(*m_world, m_cell, s, l);
                sky = static_cast<float>(s);
                lamp = static_cast<float>(l);
            } else {
                sky = static_cast<float>(c0.sky);
                lamp = static_cast<float>(c0.lamp);
            }
            // A block that glows is as bright as its own light, whatever stands around it.
            lamp = std::max(lamp, static_cast<float>(VoxelWorld::glowOf(self)));
            lit.sky = skyCurve(sky);
            lit.lamp = lampCurve(lamp);
            const bool side1 = Blocks::isFullOpaque(c1.kind, c1.shape());
            const bool side2 = Blocks::isFullOpaque(c2.kind, c2.shape());
            const bool corner = Blocks::isFullOpaque(c3.kind, c3.shape());
            const int occluders = side1 && side2 ? 3 : static_cast<int>(side1) + static_cast<int>(side2) + static_cast<int>(corner);
            lit.shade = AO[occluders];
            return lit;
        }

        const VoxelWorld *m_world;
        Mesher::Meshes &m_out;
        ivec3 m_cell{0};
        vec3 m_local{0.f};
    };

    // ---- canonical geometry

    // The six faces of a box (cell units, 0..1). tiles: +X, −X, +Y, −Y, +Z, −Z.
    void boxFaces(vec3 mn, vec3 mx, const uint8_t tiles[6], bool paint, Pass pass, int half, std::vector<Face> &faces) {
        const float x0 = mn.x, y0 = mn.y, z0 = mn.z, x1 = mx.x, y1 = mx.y, z1 = mx.z;
        // +X
        faces.push_back({4, {vec3(x1, y0, z1), vec3(x1, y0, z0), vec3(x1, y1, z0), vec3(x1, y1, z1)},
                         {vec2(1 - z1, 1 - y0), vec2(1 - z0, 1 - y0), vec2(1 - z0, 1 - y1), vec2(1 - z1, 1 - y1)},
                         vec3(1, 0, 0), tiles[0], paint, pass, half});
        // −X
        faces.push_back({4, {vec3(x0, y0, z0), vec3(x0, y0, z1), vec3(x0, y1, z1), vec3(x0, y1, z0)},
                         {vec2(z0, 1 - y0), vec2(z1, 1 - y0), vec2(z1, 1 - y1), vec2(z0, 1 - y1)}, vec3(-1, 0, 0), tiles[1], paint,
                         pass, half});
        // +Y
        faces.push_back({4, {vec3(x0, y1, z0), vec3(x0, y1, z1), vec3(x1, y1, z1), vec3(x1, y1, z0)},
                         {vec2(x0, z0), vec2(x0, z1), vec2(x1, z1), vec2(x1, z0)}, vec3(0, 1, 0), tiles[2], paint, pass, 0});
        // −Y
        faces.push_back({4, {vec3(x0, y0, z1), vec3(x0, y0, z0), vec3(x1, y0, z0), vec3(x1, y0, z1)},
                         {vec2(x0, 1 - z1), vec2(x0, 1 - z0), vec2(x1, 1 - z0), vec2(x1, 1 - z1)}, vec3(0, -1, 0), tiles[3], paint,
                         pass, 0});
        // +Z
        faces.push_back({4, {vec3(x0, y0, z1), vec3(x1, y0, z1), vec3(x1, y1, z1), vec3(x0, y1, z1)},
                         {vec2(x0, 1 - y0), vec2(x1, 1 - y0), vec2(x1, 1 - y1), vec2(x0, 1 - y1)}, vec3(0, 0, 1), tiles[4], paint, pass,
                         half});
        // −Z
        faces.push_back({4, {vec3(x1, y0, z0), vec3(x0, y0, z0), vec3(x0, y1, z0), vec3(x1, y1, z0)},
                         {vec2(1 - x1, 1 - y0), vec2(1 - x0, 1 - y0), vec2(1 - x0, 1 - y1), vec2(1 - x1, 1 - y1)}, vec3(0, 0, -1),
                         tiles[5], paint, pass, half});
    }

    void materialTiles(const BlockInfo &b, uint8_t tiles[6]) {
        tiles[0] = tiles[1] = tiles[4] = tiles[5] = b.side;
        tiles[2] = b.top;
        tiles[3] = b.bottom;
    }

    // A face mirrored across the middle of the cell (x → 1 − x): the right-hand corner from the
    // left-hand one.
    Face mirrored(Face f) {
        for (int i = 0; i < f.count; i++) { f.p[i].x = 1.f - f.p[i].x; }
        f.normal.x = -f.normal.x;
        if (f.count == 4) {
            std::swap(f.p[1], f.p[3]);
            std::swap(f.st[1], f.st[3]);
        } else {
            std::swap(f.p[1], f.p[2]);
            std::swap(f.st[1], f.st[2]);
        }
        return f;
    }

    // A roof in the cell facing north: low at its front (z = 0), high at its back. In a corner two
    // slopes meet: an outer corner is high at one point only (a hip), an inner one is low at one
    // point only (a valley). The left-hand corners are written out; the right-hand ones mirror them.
    void slopeFaces(const BlockInfo &b, StairForm form, std::vector<Face> &faces) {
        const vec3 a(0, 0, 0), bb(1, 0, 0), c(1, 0, 1), d(0, 0, 1), e(0, 1, 1), f(1, 1, 1), g(1, 1, 0);
        const float r = 0.70710678f;
        const Pass pass = b.pass;
        std::vector<Face> out;
        out.push_back({4, {d, a, bb, c}, {vec2(0, 0), vec2(0, 1), vec2(1, 1), vec2(1, 0)}, vec3(0, -1, 0), b.bottom, true, pass, 0});
        switch (form) {
            case StairForm::Straight:
                out.push_back({4, {d, c, f, e}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, vec3(0, 0, 1), b.side, true, pass, 0});
                out.push_back({4, {a, e, f, bb}, {vec2(0, 1), vec2(0, 0), vec2(1, 0), vec2(1, 1)}, vec3(0, r, -r), b.top, true, pass, 0});
                out.push_back({3, {a, d, e, e}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(1, 0)}, vec3(-1, 0, 0), b.side, true, pass, 0});
                out.push_back({3, {c, bb, f, f}, {vec2(0, 1), vec2(1, 1), vec2(0, 0), vec2(0, 0)}, vec3(1, 0, 0), b.side, true, pass, 0});
                break;
            case StairForm::OuterLeft:
            case StairForm::OuterRight:
                // High at the corner (1, 1): one slope falls to the north, the other to the west.
                out.push_back({3, {a, f, bb, bb}, {vec2(0, 1), vec2(1, 0), vec2(1, 1), vec2(1, 1)}, vec3(0, r, -r), b.top, true, pass, 0});
                out.push_back({3, {a, d, f, f}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(1, 0)}, vec3(-r, r, 0), b.top, true, pass, 0});
                out.push_back({3, {c, bb, f, f}, {vec2(0, 1), vec2(1, 1), vec2(0, 0), vec2(0, 0)}, vec3(1, 0, 0), b.side, true, pass, 0});
                out.push_back({3, {d, c, f, f}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(1, 0)}, vec3(0, 0, 1), b.side, true, pass, 0});
                break;
            case StairForm::InnerLeft:
            case StairForm::InnerRight:
                // Low at the corner (0, 0) only: the two slopes make a valley from there.
                out.push_back({3, {a, e, f, f}, {vec2(0, 1), vec2(0, 0), vec2(1, 0), vec2(1, 0)}, vec3(0, r, -r), b.top, true, pass, 0});
                out.push_back({3, {a, f, g, g}, {vec2(0, 1), vec2(1, 0), vec2(0, 0), vec2(0, 0)}, vec3(-r, r, 0), b.top, true, pass, 0});
                out.push_back({4, {d, c, f, e}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, vec3(0, 0, 1), b.side, true, pass, 0});
                out.push_back({4, {c, bb, g, f}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, vec3(1, 0, 0), b.side, true, pass, 0});
                out.push_back({3, {bb, a, g, g}, {vec2(0, 1), vec2(1, 1), vec2(0, 0), vec2(0, 0)}, vec3(0, 0, -1), b.side, true, pass, 0});
                out.push_back({3, {a, d, e, e}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(1, 0)}, vec3(-1, 0, 0), b.side, true, pass, 0});
                break;
        }
        const bool right = form == StairForm::OuterRight || form == StairForm::InnerRight;
        for (const Face &face : out) { faces.push_back(right ? mirrored(face) : face); }
    }

    void plantFaces(const BlockInfo &b, uint32_t jitter, std::vector<Face> &faces) {
        const float ox = (static_cast<float>(jitter % 7) / 6.f - 0.5f) * 0.25f;
        const float oz = (static_cast<float>((jitter / 7) % 7) / 6.f - 0.5f) * 0.25f;
        const float h = 0.85f + static_cast<float>((jitter / 49) % 5) / 4.f * 0.3f;
        const float lo = 0.12f, hi = 0.88f;
        const vec3 up(0, 1, 0);
        faces.push_back({4, {vec3(lo + ox, 0, lo + oz), vec3(hi + ox, 0, hi + oz), vec3(hi + ox, h, hi + oz), vec3(lo + ox, h, lo + oz)},
                         {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, up, b.side, false, Pass::Cutout, 0});
        faces.push_back({4, {vec3(lo + ox, 0, hi + oz), vec3(hi + ox, 0, lo + oz), vec3(hi + ox, h, lo + oz), vec3(lo + ox, h, hi + oz)},
                         {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, up, b.side, false, Pass::Cutout, 0});
    }

    bool connectsFence(const Cell &n) {
        if (n.isAir()) { return false; }
        const Shape s = n.shape();
        return s == Shape::Fence || s == Shape::Post || s == Shape::Panel || Blocks::isFullOpaque(n.kind, s);
    }

    // The faces of a cell in its own space (0..1), turned and flipped already.
    void cellFaces(const Builder &builder, const Cell &cell, std::vector<Face> &faces, uint32_t jitter) {
        const BlockInfo &b = Blocks::info(cell.kind);
        const Shape shape = cell.shape();
        const int turns = static_cast<int>(cell.facing());
        uint8_t tiles[6];
        materialTiles(b, tiles);
        const Pass pass = b.pass;
        // A stair and a roof take the form their neighbours give them.
        const StairForm form = stairFormOf(cell, [&](ivec3 offset) { return builder.neighbour(offset); });
        std::vector<Face> canonical;
        switch (shape) {
            case Shape::Cube: boxFaces(vec3(0), vec3(1), tiles, true, pass, 0, canonical); break;
            case Shape::Slab: boxFaces(vec3(0), vec3(1, 0.5f, 1), tiles, true, pass, 0, canonical); break;
            case Shape::Stair:
                // The low half, and what of the upper half the form leaves high (World/Shapes.hpp).
                boxFaces(vec3(0), vec3(1, 0.5f, 1), tiles, true, pass, 0, canonical);
                switch (form) {
                    case StairForm::Straight: boxFaces(vec3(0, 0.5f, 0.5f), vec3(1, 1, 1), tiles, true, pass, 0, canonical); break;
                    case StairForm::OuterLeft: boxFaces(vec3(0.5f, 0.5f, 0.5f), vec3(1, 1, 1), tiles, true, pass, 0, canonical); break;
                    case StairForm::OuterRight: boxFaces(vec3(0, 0.5f, 0.5f), vec3(0.5f, 1, 1), tiles, true, pass, 0, canonical); break;
                    case StairForm::InnerLeft:
                        boxFaces(vec3(0, 0.5f, 0.5f), vec3(1, 1, 1), tiles, true, pass, 0, canonical);
                        boxFaces(vec3(0.5f, 0.5f, 0), vec3(1, 1, 0.5f), tiles, true, pass, 0, canonical);
                        break;
                    case StairForm::InnerRight:
                        boxFaces(vec3(0, 0.5f, 0.5f), vec3(1, 1, 1), tiles, true, pass, 0, canonical);
                        boxFaces(vec3(0, 0.5f, 0), vec3(0.5f, 1, 0.5f), tiles, true, pass, 0, canonical);
                        break;
                }
                break;
            case Shape::Slope: slopeFaces(b, form, canonical); break;
            case Shape::Corner: slopeFaces(b, StairForm::OuterRight, canonical); break;
            case Shape::Panel: {
                // A thin wall joins its neighbours like a fence, at its full height, in the
                // directions of the world (World/Shapes.hpp). With no world around it — the
                // picture of the shape on a button — it is a piece of a row.
                std::vector<Box> boxes;
                wallBoxes(builder.hasWorld() ? wallJoinsOf([&](ivec3 offset) { return builder.neighbour(offset); }) : WallJoin::ROW, boxes);
                for (const Box &box : boxes) { boxFaces(box.min, box.max, tiles, true, pass, 0, faces); }
                break;
            }
            case Shape::Post: boxFaces(vec3(0.3125f, 0, 0.3125f), vec3(0.6875f, 1, 0.6875f), tiles, true, pass, 0, canonical); break;
            case Shape::Beam: boxFaces(vec3(0.3125f, 0.3125f, 0), vec3(0.6875f, 0.6875f, 1), tiles, true, pass, 0, canonical); break;
            case Shape::Carpet: boxFaces(vec3(0), vec3(1, 0.0625f, 1), tiles, true, pass, 0, canonical); break;
            case Shape::Fence: {
                boxFaces(vec3(0.375f, 0, 0.375f), vec3(0.625f, 1, 0.625f), tiles, true, pass, 0, canonical);
                // Rails to the neighbours, in world directions: the fence does not turn.
                const ivec3 dirs[4] = {ivec3(0, 0, -1), ivec3(1, 0, 0), ivec3(0, 0, 1), ivec3(-1, 0, 0)};
                for (int d = 0; d < 4; d++) {
                    if (!connectsFence(builder.neighbour(dirs[d]))) { continue; }
                    for (float y : {0.3f, 0.7f}) {
                        vec3 mn(0.4375f, y, 0.f), mx(0.5625f, y + 0.15f, 0.375f);
                        if (d == 1) { mn = vec3(0.625f, y, 0.4375f), mx = vec3(1.f, y + 0.15f, 0.5625f); }
                        if (d == 2) { mn = vec3(0.4375f, y, 0.625f), mx = vec3(0.5625f, y + 0.15f, 1.f); }
                        if (d == 3) { mn = vec3(0.f, y, 0.4375f), mx = vec3(0.375f, y + 0.15f, 0.5625f); }
                        boxFaces(mn, mx, tiles, true, pass, 0, faces);
                    }
                }
                break;
            }
            case Shape::Cross: plantFaces(b, jitter, faces); return;
            case Shape::Model: return; // a model is not faces of the atlas: Builder::model
            case Shape::Count: break;
        }
        // Flip (upside down) mirrors the height and the winding; the facing turns the rest.
        const bool flip = cell.flipped() && (shape == Shape::Slab || shape == Shape::Stair || shape == Shape::Slope || shape == Shape::Corner);
        for (Face f : canonical) {
            if (flip) {
                for (int i = 0; i < f.count; i++) { f.p[i].y = 1.f - f.p[i].y; }
                f.normal.y = -f.normal.y;
                if (f.count == 4) {
                    std::swap(f.p[1], f.p[3]);
                    std::swap(f.st[1], f.st[3]);
                } else {
                    std::swap(f.p[1], f.p[2]);
                    std::swap(f.st[1], f.st[2]);
                }
            }
            if (shape != Shape::Fence) {
                for (int i = 0; i < f.count; i++) { f.p[i] = turn(f.p[i], turns); }
                f.normal = turnNormal(f.normal, turns);
            }
            if (f.count == 3) { f.p[3] = f.p[2]; }
            faces.push_back(f);
        }
    }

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
                cellFaces(builder, cell, faces, hash3(x, y, z));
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
    cellFaces(builder, cell, faces, 0);
    for (const Face &f : faces) { builder.face(f, cell); }
}

void Mesher::meshOutline(float x0, float y0, float z0, float x1, float y1, float z1, float thickness, Bamboo::MeshData &out) {
    out.vertices.clear();
    out.indices.clear();
    Meshes scratch;
    Builder builder(nullptr, scratch);
    const uint8_t tiles[6] = {Atlas::WHITE, Atlas::WHITE, Atlas::WHITE, Atlas::WHITE, Atlas::WHITE, Atlas::WHITE};
    const float t = thickness;
    std::vector<Face> faces;
    const auto bar = [&](vec3 mn, vec3 mx) { boxFaces(mn, mx, tiles, false, Pass::Opaque, 0, faces); };
    for (float y : {y0, y1}) {
        for (float z : {z0, z1}) { bar(vec3(x0 - t, y - t, z - t), vec3(x1 + t, y + t, z + t)); }
        for (float x : {x0, x1}) { bar(vec3(x - t, y - t, z0 - t), vec3(x + t, y + t, z1 + t)); }
    }
    for (float x : {x0, x1}) {
        for (float z : {z0, z1}) { bar(vec3(x - t, y0 - t, z - t), vec3(x + t, y1 + t, z + t)); }
    }
    Cell white;
    white.kind = Kinds::PLASTER;
    for (const Face &f : faces) { builder.face(f, white); }
    out = std::move(scratch[0]);
}

} // namespace nl
