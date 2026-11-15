#pragma once

#include "World/Shapes.hpp"

#include <glm/glm.hpp>

#include <vector>

namespace nl {

// A figure of many cells: an arch, a gable, a vault, a round wall, a dome. It is not kept in its
// cells. The cells of one shape that touch are a group, and each of them finds, every time it is
// asked, the box of its group and its own place in it — so an arch widens when a cell is put
// beside it and a tower gets round when its ring closes, by itself. A figure is built the way
// anything is built of blocks — in steps — and comes out smooth; the area tool puts the cells of
// the figure that fits a box at once (figureCells).
//
// What a cell shows is the piece of the figure that lies inside it. A cell of the group that the
// figure does not reach — the corner of a square meant as a circle, a block under the crown of an
// arch — stands as a plain block: it is seen and can be taken away. So does every cell of a group
// that is larger than a figure may be (FIGURE_RUN, FIGURE_ROWS).
//
// A figure depends on the cells of its own shape only: an edit of a cell meshes again the box of
// its group, as it was and as it is (figureBoxAt), and nothing farther.

// How a piece of a figure is turned in its cell (World/ShapeFaces.hpp, turn): the row of an arch
// and of a gable runs along the +X of the cell as it is drawn. An arch looks the same from both
// sides — a quarter turn at most —; a half arch and a piece that lies on a wall turn all the way.
int figureTurns(const Cell &cell);
// Where that +X is in the world: the direction the pieces of a row are counted in.
glm::ivec3 figureAlong(const Cell &cell);
// A figure that is drawn upside down: an inverted arch, a half arch put under a ceiling.
bool figureHangs(const Cell &cell);
// Two cells of one figure, where they touch.
bool sameFigure(const Cell &a, const Cell &b);

// ---- figures in the upright plane of a row: arches and gables

// The line of such a figure over its span.
enum class Curve : uint8_t {
    Round,    // a half circle; flatter — half an oval — where its rows are too few
    Pointed,  // two arcs, each as wide as the span, that meet in a point
    Keel,     // a half circle drawn up into a point
    Quarter,  // a quarter of a circle: from the foot at its first cell to the crown at its last
    Triangle, // two slopes
    Segment,  // a piece of a circle that meets its foot at an angle; a half circle at its highest
};

struct Figure {
    bool part = false;  // false — the cell is outside the figure: it is a plain block
    int count = 1;      // the cells across: its span
    int index = 0;      // which of them this cell is, or stands under or over
    int rows = 1;       // the rows the figure takes
    int level = 0;      // the floor of this cell over the foot of the figure, in rows
    Curve curve = Curve::Round;
    float rise = 0.f;   // how high the line gets over the foot
    bool over = true;   // what is solid lies over the line — an arch —, or under it — a gable
    bool operator==(const Figure &other) const = default;
};

// An arch (Shape::Arch and its kin; Shape::ArchInverted is drawn upside down). Its span is the
// width of its group, its crown the highest row of the group. It springs from the lower of the
// feet of its two ends — legs let it rise: a round arch to a half circle, half its span in rows —
// and what is left over the line in its rows is solid, a crown of an eighth of a cell at least.
// A cell under the line — in the opening — and a leg longer than the arch needs are outside it.
Figure archOf(const Around &around, const Cell &self);
// A gable (Shape::Gable and its kin). Its foot is the lowest row of its group, its span the
// width of the group; the line rises as high as the group is built — a triangle to any slope, a
// round one to a half circle. What is solid is under the line.
Figure gableOf(const Around &around, const Cell &self);

// How wide the band along the line of an arch that has one — a framed arch, a blind one — is: the
// wider the arch, the wider its band.
float figureBandWidth(const Figure &figure);
// The height of the outside of that band over the foot of the figure at a place of its span.
float figureBand(const Figure &figure, float x);

// The line of the figure in the cell, from its west side (x = 0) to its east one, as points
// (x, y), the heights kept inside the cell.
// `drop` — the same line this much lower: the underside of the frame of a pediment.
void figureLine(const Figure &figure, std::vector<glm::vec2> &line, float drop = 0.f);
// The height of the line over the foot of the figure at a place of its span (0..count).
float figureHeight(const Figure &figure, float x);
// Where the line has a corner, in the cell (its x), or −1: the point of a pointed arch.
float figureCorner(const Figure &figure);

// ---- a vault: two tunnels that cross over a bay

struct Vault {
    bool part = false;
    Figure x, z; // the arch across X and the arch across Z, with the place of the cell in each
};
// A vault (Shape::VaultCross, Shape::VaultRib) fills the box of its group: its two tunnels span
// the box each way and rise alike. What is solid is over both, up to the top of the box — so the
// vault stands on the four corners of its bay, and its sides are arches.
Vault vaultOf(const Around &around, const Cell &self);

// ---- what is turned around an upright

// The upright of a round figure and how its round surfaces are cut into flat pieces: the same
// for every cell of the figure, so the pieces of two cells meet edge to edge.
struct Wheel {
    glm::vec2 middle{0.f}; // the upright in the space of the cell (x, z): mostly far outside it
    int sides = 12;        // pieces around the whole circle
    int perTile = 3;       // of them to one width of a tile
    bool faceted = false;  // flat sides that are meant to be seen: a roof of eight sides
};

// A round body is drawn this far inside the circle that names its cells: a cell the circle
// reaches less far into holds no piece of it, and the body, cut into flat pieces, needs none there.
inline constexpr float FIGURE_SKIN = 0.02f;

// A round figure in one layer (Shape::RoundBlock and its kin): its group is cut by the circle
// that fits into the box of the group. A group twice as long as wide is half a circle, its
// straight side where its two ends are. A block and a slab are the whole disc, a wall, a cornice
// and a belt its rim a cell wide; the stairs are a ring of two steps that rise toward the middle
// — or away from it, where the ring over them is the wider one: the seats of a theatre. A molding
// runs around a wall a cell narrower: its back lies on the skin of that wall.
struct RoundFigure {
    bool part = false;
    Wheel wheel;
    float outer = 0.f, inner = 0.f; // the circles its mass lies between
    int open = -1;                  // half a circle: the side of the world its straight side is at (a Facing), −1 — a whole one
    bool outward = false;           // stairs that rise away from the middle
    // The cell is cut round on its side away from the middle, and on the one toward it. It is
    // not where it stands against something solid there — a block, a ring of another shape: the
    // floor of a tower inside its wall, the core of a podium inside its steps. There it goes on
    // to the sides of its cell, and the two meet without a gap.
    bool cutOuter = true, cutInner = true;
    bool operator==(const RoundFigure &other) const {
        return part == other.part && outer == other.outer && inner == other.inner && open == other.open && outward == other.outward &&
               cutOuter == other.cutOuter && cutInner == other.cutInner;
    }
};
RoundFigure roundOf(const Around &around, const Cell &self);
// The heights the figure takes in its cell at a distance from its upright; false — none.
bool roundExtent(const Cell &cell, const RoundFigure &figure, float distance, float &low, float &high);

// A figure that fills the box of its group in space (Shape::Dome and its kin): as wide as the
// box and as high. A dome is a shell a cell thick — one walks under it —, an onion is full.
struct DomeFigure {
    bool part = false;
    Wheel wheel;
    float radius = 0.f, height = 0.f;
    float floor = 0.f; // the floor of this cell over the foot of the figure
    int open = -1;     // half of it, as for a round figure
};
DomeFigure domeOf(const Around &around, const Cell &self);
// How far from the upright the outside of such a figure is at a height over its foot, and its
// inside (0 — it is full there).
float domeOuter(Shape shape, float radius, float height, float y);
float domeInner(Shape shape, float radius, float height, float y);
// The distance of a point of the layer from the upright as the figure measures it: to a circle,
// or to the eight sides of a tent.
float wheelDistance(const Wheel &wheel, glm::vec2 point);
// The nearest and the farthest the cell (0..1) gets to the upright.
void wheelReach(const Wheel &wheel, float &nearest, float &farthest);

// ---- putting and showing figures

// The cells of the figure of the shape of `content` that fits the box from `lo` to `hi`
// (inclusive), for a player whose blocks would face `look`: an arch across the longer side of
// the box, a dome as wide and as high as the box. The legs an arch needs to stand in a box
// higher than itself are plain blocks.
void figureCells(const Cell &content, glm::ivec3 lo, glm::ivec3 hi, Facing look, std::vector<CellEdit> &out);
// The box of the group a cell of the world belongs to; false — the cell is no piece of a figure.
bool figureBoxAt(const VoxelWorld &world, int x, int y, int z, glm::ivec3 &lo, glm::ivec3 &hi);

// The cells that show a shape on a button: one for most of them; a small figure and not a piece
// of it for a shape that is made by several.
void pictureOf(const Cell &cell, std::vector<CellEdit> &scene);

} // namespace nl
