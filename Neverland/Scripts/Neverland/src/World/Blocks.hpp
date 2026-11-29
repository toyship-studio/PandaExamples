#pragma once

#include "Generated/AtlasTiles.hpp"
#include "Generated/ModelList.hpp"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace nl {

// What a cell of the world holds. A cell is a KIND — a material (grass, planks, roof tiles, …), a
// plant or a model (a chair, a lamp) — in a SHAPE, turned to a FACING and painted.
//
// A material takes many shapes: a plaster wall, a plaster slab, plaster stairs, a plaster roof, a
// column and an arch of marble. That is what makes a house look like a house: walls are panels,
// roofs are slopes, a porch is slabs. A plant is always a cross; a model is its own geometry and
// only turns.
//
// The numbers are written into save files and sent over the network: they never change.
enum class Shape : uint8_t {
    Cube = 0,
    Slab = 1,   // the lower half; flipped — the upper half
    Stair = 2,  // a slab with the back half full: steps up away from its facing
    Slope = 3,  // a roof: low at the front, high at the back
    Panel = 4,  // a thin wall: a pillar with a wall toward the neighbours it joins, like a fence at its full height
    Post = 5,   // a thin pillar
    Fence = 6,  // a post with rails toward the neighbours that are fences or walls
    Carpet = 7, // a thin layer on the floor
    Beam = 8,   // a thin horizontal bar along the facing
    Corner = 9, // not placed any more: stairs and roofs turn their corners themselves (World/Shapes.hpp)
    Cross = 10, // two crossed sprites: plants
    Model = 11, // a model of Assets/Models: furniture
    // A molding in steps with a row of teeth. As it stands it is the foot of a wall, wide below;
    // upside down — put on the upper half of a wall, like a stair — it is the cornice under a
    // roof. It turns its corners itself, the way stairs do.
    Cornice = 12,
    Column = 13,     // a round column: a base where it stands on something else, a capital where it ends
    Balustrade = 14, // a rail on little pillars: joins its neighbours like a fence, with a post where a row ends or turns
    // A thin grid of slats that joins its neighbours like a thin wall: of wood it is the trellis
    // of a garden, of metal the grille of a window.
    Lattice = 15,

    // ---- the shapes of architecture. Many of them are figures of several cells: a column grows
    // by the cells it is stacked of, an arch, a gable, a dome by the group of their cells — none
    // is squeezed into one cell (World/Shapes.hpp, World/Figures.hpp).

    // A piece of an arch. The cells of its group make one arch: its span is their width, and
    // legs — the cells under its two ends — let it rise to a half circle. What is solid is over
    // the curve; ArchInverted is the same upside down: the lower half of a round window.
    Arch = 16,
    ArchInverted = 17,
    // A piece of a gable: the cells of its group make one triangle, as high as they are built.
    // Gable is the plain one — a roof of tiles, the gable wall of a house —, Pediment has the
    // frame and the sunk field of the front of a temple.
    Gable = 18,
    Pediment = 19,
    // The orders. Like Column — the plain, Tuscan one — each has its capital where the column
    // ends and its foot where it begins: the Doric one has the plainest foot — a plinth and a
    // roll — and a fluted shaft; the Ionic has scrolls, the Corinthian a bell of leaves.
    ColumnDoric = 20,
    ColumnIonic = 21,
    ColumnCorinthian = 22,
    Pilaster = 23, // a flat column on a wall: its back goes to the wall, a base below and a capital above
    Pier = 24,     // a square pillar with a base and an impost: what the arches of an arcade spring from
    Pedestal = 25, // a block with a plinth below and a cap above: under a column, a vase, the post of a balustrade
    // The beam on the columns: three bands, each a little out over the one below, on the sides
    // where nothing carries it on.
    Architrave = 26,
    Frieze = 27, // the band over the architrave: a triglyph — three bars — in the middle of each free side
    // A small molding along the foot of a wall; upside down — put high, like a slab — a belt
    // between two floors. It turns its corners itself, the way a cornice does.
    Belt = 28,
    Rustic = 29, // a block of rusticated masonry: its faces stand out, deep joints run around them
    // The ornaments. A bracket comes out of the wall behind it and carries what lies on it: a
    // balcony, a shelf, a cornice. An urn and a ball stand on a pedestal, a gate post, the corner
    // of a balustrade. An obelisk tapers over all the cells it is stacked of, to a point.
    Bracket = 30,
    Urn = 31,
    Ball = 32,
    Obelisk = 33,

    // ---- more arches. Each is the curve of its group of cells, like Arch: a pointed one (two
    // arcs that meet in a point), a keel (a half circle drawn up into a point), a half arch (a
    // quarter of a circle: low at its front, high at its back — a buttress, the brace under a
    // balcony), an arch with a raised band along its curve and a keystone, and a thin one that
    // lies on a wall.
    ArchPointed = 34,
    ArchKeel = 35,
    ArchHalf = 36,
    ArchMolded = 37,
    ArchBlind = 38,
    // More gables: what is under a round line (the end of a barrel roof, a round pediment) and
    // under a keel.
    GableRound = 39,
    PedimentRound = 40,
    GableKeel = 41,
    // A vault over a bay: two tunnels that cross — what is solid is over them, up to the flat top
    // of its group of cells. It stands on its four corners. The ribbed one is pointed.
    VaultCross = 42,
    VaultRib = 43,
    // What is round in plan: the cells of a group in one layer are cut by the circle that fits
    // into the box of the group (World/Figures.hpp). A block is the whole disc, a wall its rim a
    // cell thick; the stairs are a ring of two steps.
    RoundBlock = 44,
    RoundWall = 45,
    RoundSlab = 46,
    RoundStair = 47,
    RoundCornice = 48,
    RoundBelt = 49,
    // What is turned around an upright and fills the box of its group: a dome (as high as the
    // box: flat, half a ball or drawn up), an onion, a round spire and one of eight sides.
    Dome = 50,
    DomeOnion = 51,
    Spire = 52,
    Tent = 53,
    // The dress of a wall. A frame shows, on its free sides, bands that step back toward the
    // opening next to it: the surround of a window, of a door. A panelled block has a sunk field
    // on each free side — the coffer of a ceiling —, a medallion a round one. A niche is hollowed
    // out of its front, round, with a shell over the highest of its pile.
    Frame = 54,
    Panelled = 55,
    Medallion = 56,
    Niche = 57,
    // The top of a wall: teeth with gaps between them, and the kind whose teeth end in two points.
    Battlement = 58,
    Swallowtail = 59,
    Quatrefoil = 60, // a thin slab with a hole of four leaves: the rail of a balcony
    ColumnBulb = 61, // a short column with a belly: the porch of a wooden palace
    Pinnacle = 62,   // a thin square spire that tapers over its pile
    Acroterion = 63, // a fan of leaves on the corner or the top of a pediment
    Finial = 64,     // a ball and a spike: what a spire and a dome end in
    CrossFinial = 65,
    Count
};

// The sets the shapes are offered in (UI/Hud.hpp): the plain ones, next to the block in hand; the
// thin ones — walls and fences —; and the shapes of architecture. Every material takes the plain
// and the thin ones, the roofs and what is round (ShapeInfo::every); the rest only when it suits
// it (BlockInfo::ornate): a column of marble or of oak, not of roof tiles or of grass.
enum class ShapeSet : uint8_t { Basic, Fences, Columns, Moldings, Arches, Roofs, Round, Ornaments, None };

// A figure of many cells and how its cells find each other (World/Figures.hpp): in the upright
// plane of a row (an arch, a gable), in a layer (what is round in plan), in space (a vault, a dome).
enum class FigureKind : uint8_t { None, Arch, Gable, Vault, Ring, Dome };

// What a shape is, whatever it is made of.
struct ShapeInfo {
    const char *name = "";
    ShapeSet set = ShapeSet::None; // None — not chosen by a player: a plant, a model
    // Put against a ceiling, or on the upper half of a side, it is upside down (Game/Builder.hpp):
    // a slab under a ceiling, a cornice under a roof.
    bool flips = false;
    bool clear = false; // lets the light through its cell: a thin thing
    // Something a thin wall, a fence and a rail run into: a pillar, a column, a thing as wide as its cell.
    bool joins = false;
    bool bulk = false;   // as good as a whole cube: the corners beside it are shaded as beside a wall
    bool onWall = false; // put on the side of a block, its back goes to that side: a pilaster
    // A figure of many cells — an arch, a gable, a dome: a cell put or taken changes cells far from it.
    bool spans = false;
    FigureKind figure = FigureKind::None; // how the cells of such a figure find each other
    bool every = false;   // every material takes it; the others only one they suit (BlockInfo::ornate)
    // Put with a wall behind it, it lies on that wall (Cell::ENGAGED): a half column, the pediment
    // over a window, a blind arch.
    bool engages = false;
};
// How large a figure may be: cells across and cells high (World/Figures.hpp). A larger group of
// its cells stands as plain blocks.
inline constexpr int FIGURE_RUN = 24;
inline constexpr int FIGURE_ROWS = 16;

// How a thing that a tap opens and shuts moves (World/Shapes.hpp, ModelPose): a door and a gate
// swing around the hinge at the side of their cell, a shutter around its back edge.
enum class Opening : uint8_t { None, Door, Gate, Shutter };

// The meshes of a chunk: the blocks (opaque, cutout — leaves and flowers —, glass) and the models
// that stand in its cells, a mesh of their own.
enum class Pass : uint8_t { Opaque = 0, Cutout = 1, Glass = 2, Models = 3, Count };

enum class Category : uint8_t { Nature, Walls, Floors, Roofs, Plants, Furniture, Lights, Decor, Count };

struct BlockInfo {
    const char *name = "";
    Category category = Category::Nature;
    Shape shape = Shape::Cube; // the default shape: a material may take any other, a plant or a model may not
    uint8_t top = Atlas::WHITE;
    uint8_t side = Atlas::WHITE;
    uint8_t bottom = Atlas::WHITE;
    Pass pass = Pass::Opaque;
    bool material = false;  // takes the shapes: the plain and the thin ones (ShapeSet)
    bool ornate = false;    // a material that takes the shapes of architecture too
    bool solid = true;      // the player stands on it
    // A paint gives it the color of the paint: a material whose tile has a twin for the paint
    // (Atlas::PAINT_TWIN), a model with painted faces (Model::PAINTED). The screen offers the
    // paints only for these.
    bool paintable = false;
    bool replaceable = false; // grass and flowers give way to a block placed there
    bool wall = false;      // hangs on a wall: put on the side of a block, its back goes to that side
    bool clear = false;     // a model that lets the light through its cell (most do)
    // Stands across its facing from side to side of its cell — a window, a door, a gate: a thin
    // wall joins the one in its line.
    bool across = false;
    bool climb = false; // a player in its cell climbs it: a ladder, a vine (Game/Player.hpp)
    bool hangs = false; // put against a ceiling it hangs from it: a lantern
    // A tap opens and shuts it; open, a player walks through its cell.
    Opening opening = Opening::None;
    // The kind it is when put on the side of a block — a torch on a wall —, 0 for a thing that is
    // the same there. A player holds the first of the two (Blocks::held).
    uint8_t onSide = 0;
    uint8_t glow = 0;       // the light it gives, 0..15 (a lamp: 13, the fire: 15)
    // Shape::Model: the model (Generated/ModelList.hpp) and which of its cells this kind is — a
    // bed is two cells long, a door two cells high, an arch of roses three; the cell (0, 0)
    // draws the whole model. partY — cells up from that cell, partZ — cells behind it
    // (Blocks::parts gives the kinds of the whole thing).
    Model::Id model = Model::NONE;
    uint8_t partY = 0;
    uint8_t partZ = 0;
    uint8_t icon = Atlas::WHITE; // the tile of its button in the catalog
};

using Kind = uint8_t;

namespace Kinds {
    inline constexpr Kind AIR = 0;
    inline constexpr Kind GRASS = 1;
    inline constexpr Kind DIRT = 2;
    inline constexpr Kind STONE = 3;
    inline constexpr Kind ISLAND_ROCK = 4;
    inline constexpr Kind SAND = 5;
    inline constexpr Kind PATH = 6;
    inline constexpr Kind COBBLE = 7;
    inline constexpr Kind LEAVES = 8;
    inline constexpr Kind LEAVES_BLOSSOM = 9;
    inline constexpr Kind LEAVES_AUTUMN = 10;
    inline constexpr Kind HEDGE = 11;
    inline constexpr Kind LOG = 12;
    inline constexpr Kind TALL_GRASS = 13;
    inline constexpr Kind FLOWER_DAISY = 14;
    inline constexpr Kind FLOWER_TULIP = 15;
    inline constexpr Kind FLOWER_SUNNY = 16;
    inline constexpr Kind FLOWER_LAVENDER = 17;
    inline constexpr Kind FLOWER_ROSE = 18;
    inline constexpr Kind FLOWER_BLUEBELL = 19;
    inline constexpr Kind PLANKS_LIGHT = 20;
    inline constexpr Kind PLANKS_WARM = 21;
    inline constexpr Kind PLANKS_DARK = 22;
    inline constexpr Kind PLANKS_WHITE = 23;
    inline constexpr Kind PANEL_BOARDS = 24;
    inline constexpr Kind PLASTER = 25;
    inline constexpr Kind BRICK = 26;
    inline constexpr Kind BRICK_WHITE = 27;
    inline constexpr Kind STONE_BRICK = 28;
    inline constexpr Kind ROOF_TILES = 29;
    inline constexpr Kind ROOF_LIGHT = 30;
    inline constexpr Kind SHINGLES = 31;
    inline constexpr Kind THATCH = 32;
    inline constexpr Kind FLOOR_TILES = 33;
    inline constexpr Kind CHECKER_TILES = 34;
    inline constexpr Kind MARBLE = 35;
    inline constexpr Kind SMOOTH_STONE = 36;
    inline constexpr Kind GLASS = 37;
    inline constexpr Kind CLOUD = 38;
    inline constexpr Kind CRYSTAL = 39;
    inline constexpr Kind FABRIC = 40;
    inline constexpr Kind KNIT = 41;
    inline constexpr Kind TERRACOTTA = 42;
    inline constexpr Kind PUMPKIN = 43;
    inline constexpr Kind QUILT = 44;
    inline constexpr Kind METAL = 45;
    inline constexpr Kind BRASS = 46;
    inline constexpr Kind IVY = 47;

    inline constexpr Kind TABLE = 128;
    inline constexpr Kind CHAIR = 129;
    inline constexpr Kind STOOL = 130;
    inline constexpr Kind ARMCHAIR = 131;
    inline constexpr Kind BED_HEAD = 132;
    inline constexpr Kind BED_FOOT = 133;
    inline constexpr Kind BOOKSHELF = 134;
    inline constexpr Kind FLOOR_LAMP = 135;
    inline constexpr Kind TABLE_LAMP = 136;
    inline constexpr Kind LANTERN = 137;
    inline constexpr Kind FLOWER_POT = 138;
    inline constexpr Kind POTTED_FERN = 139;
    inline constexpr Kind WINDOW = 140;
    inline constexpr Kind DOOR_LOW = 141;
    inline constexpr Kind DOOR_HIGH = 142;
    inline constexpr Kind FIREPLACE = 143;
    inline constexpr Kind PAINTING = 144;
    inline constexpr Kind RUG = 145;
    inline constexpr Kind COUNTER = 146;
    inline constexpr Kind BENCH = 147;
    inline constexpr Kind GARDEN_LAMP = 148;
    inline constexpr Kind MAILBOX = 149;
    inline constexpr Kind POUF = 150;
    inline constexpr Kind VASE = 151;
    inline constexpr Kind WALL_SHELF = 152;
    inline constexpr Kind PET_BED = 153;
    inline constexpr Kind SOFA = 154;
    inline constexpr Kind DESK = 155;
    inline constexpr Kind STOVE = 156;
    inline constexpr Kind FRIDGE = 157;
    inline constexpr Kind SINK = 158;
    inline constexpr Kind BATHTUB = 159;
    inline constexpr Kind WARDROBE = 160;
    inline constexpr Kind NIGHTSTAND = 161;
    inline constexpr Kind PIANO = 162;
    inline constexpr Kind BIG_PLANT = 163;
    inline constexpr Kind WALL_CLOCK = 164;
    inline constexpr Kind CURTAINS = 165;
    inline constexpr Kind SWING = 166;
    inline constexpr Kind BIRDHOUSE = 167;
    inline constexpr Kind PICNIC = 168;
    inline constexpr Kind TEDDY = 169;
    inline constexpr Kind CAKE = 170;
    inline constexpr Kind FAIRY_LIGHTS = 171;
    inline constexpr Kind ROSE_ARCH = 172; // three cells high: its foot, and the two cells over it
    inline constexpr Kind ROSE_ARCH_MIDDLE = 173;
    inline constexpr Kind ROSE_ARCH_TOP = 174;
    inline constexpr Kind GATE = 175;
    inline constexpr Kind SHUTTER = 176; // lying, it is a hatch
    inline constexpr Kind LADDER = 177;
    inline constexpr Kind CHAIN = 178;
    inline constexpr Kind CHAIN_ACROSS = 179; // the chain put on the side of a block
    inline constexpr Kind CANDLE = 180;
    inline constexpr Kind TORCH = 181;
    inline constexpr Kind TORCH_WALL = 182; // the torch put on the side of a block
    inline constexpr Kind VINE = 183;
    inline constexpr Kind STATUE = 184; // two cells high: its foot, and the cell over it
    inline constexpr Kind STATUE_TOP = 185;
    inline constexpr Kind CARYATID = 186; // two cells high, to the top of the second: it carries a beam
    inline constexpr Kind CARYATID_TOP = 187;
    inline constexpr Kind BUST = 188;
    inline constexpr Kind GARGOYLE = 189;
} // namespace Kinds

class Blocks final {
public:
    static const BlockInfo &info(Kind kind);
    static bool exists(Kind kind);
    // The kinds a player can place, in the order of the catalog.
    static const std::vector<Kind> &catalog();
    // The kinds of the cells of the thing a kind belongs to — a bed, a door, an arch are several
    // cells, a kind each —, the one a player places first; a thing of one cell gives itself.
    static const std::vector<Kind> &parts(Kind kind);
    // The kind a player holds for a cell of this kind: the foot of a bed for its head, the torch
    // for a torch on a wall.
    static Kind held(Kind kind);
    // A cell of the kind in this shape is a full opaque cube: it hides the faces next to it and
    // darkens the corners around it.
    static bool isFullOpaque(Kind kind, Shape shape);
    // As good as a full opaque cube for what stands beside it: the corners next to it are shaded
    // as next to a wall. (Its own faces lie a little inside its cell: it hides none of a neighbour.)
    static bool isBulk(Kind kind, Shape shape);
    static const ShapeInfo &shape(Shape shape);
    static const char *shapeName(Shape shape) {
        return Blocks::shape(shape).name;
    }
    // The shapes a player chooses among, in the order they are offered.
    static const std::vector<Shape> &shapes();
};

// The paint of a cell: an index into one palette shared by both players. 0 is no paint — the
// material as it is.
namespace Palette {
    inline constexpr int COUNT = 24;
    struct Color {
        float r, g, b;
        const char *name;
    };
    const Color &color(uint8_t index);
} // namespace Palette

} // namespace nl
