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
// A material may take any shape: a plaster wall, a plaster slab, plaster stairs, a plaster roof.
// That is what makes a house look like a house: walls are panels, roofs are slopes, a porch is
// slabs. A plant is always a cross; a model is its own geometry and only turns.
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
    Count
};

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
    bool material = false;  // takes any shape
    bool solid = true;      // the player stands on it
    // A paint gives it the color of the paint: a material whose tile has a twin for the paint
    // (Atlas::PAINT_TWIN), a model with painted faces (Model::PAINTED). The screen offers the
    // paints only for these.
    bool paintable = false;
    bool replaceable = false; // grass and flowers give way to a block placed there
    bool wall = false;      // hangs on a wall: put on the side of a block, its back goes to that side
    bool clear = false;     // a model that lets the light through its cell (most do)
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
    // A cell of the kind in this shape is a full opaque cube: it hides the faces next to it and
    // darkens the corners around it.
    static bool isFullOpaque(Kind kind, Shape shape);
    static const char *shapeName(Shape shape);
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
