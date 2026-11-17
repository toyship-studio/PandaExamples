#include "World/Blocks.hpp"

#include <algorithm>
#include <array>

namespace nl {

namespace {

    BlockInfo material(const char *name, Category category, uint8_t all) {
        BlockInfo b;
        b.name = name;
        b.category = category;
        b.top = b.side = b.bottom = b.icon = all;
        b.material = true;
        b.paintable = Atlas::PAINT_TWIN[all] != all;
        return b;
    }

    BlockInfo natural(const char *name, uint8_t top, uint8_t side, uint8_t bottom) {
        BlockInfo b;
        b.name = name;
        b.category = Category::Nature;
        b.top = top;
        b.side = side;
        b.bottom = bottom;
        b.icon = side;
        b.material = true;
        return b;
    }

    BlockInfo leaves(const char *name, uint8_t tile) {
        BlockInfo b = natural(name, tile, tile, tile);
        b.pass = Pass::Cutout;
        b.category = Category::Plants;
        return b;
    }

    BlockInfo plant(const char *name, uint8_t tile) {
        BlockInfo b;
        b.name = name;
        b.category = Category::Plants;
        b.shape = Shape::Cross;
        b.top = b.side = b.bottom = b.icon = tile;
        b.pass = Pass::Cutout;
        b.solid = false;
        b.replaceable = true;
        return b;
    }

    BlockInfo model(const char *name, Category category, Model::Id id, bool solid = true) {
        BlockInfo b;
        b.name = name;
        b.category = category;
        b.shape = Shape::Model;
        b.model = id;
        b.solid = solid;
        b.clear = true;
        b.paintable = Model::PAINTED[id];
        return b;
    }

    BlockInfo lamp(BlockInfo b, uint8_t glow) {
        b.glow = glow;
        return b;
    }

    BlockInfo onWall(BlockInfo b) {
        b.wall = true;
        return b;
    }

    BlockInfo dense(BlockInfo b) {
        b.clear = false;
        return b;
    }

    // A cell of a model that another cell draws: the head of a bed, the upper half of a door, what
    // of an arch is over its foot.
    BlockInfo part(BlockInfo b, uint8_t y, uint8_t z) {
        b.partY = y;
        b.partZ = z;
        return b;
    }

    std::array<BlockInfo, 256> makeTable() {
        std::array<BlockInfo, 256> t{};
        using namespace Atlas;
        t[Kinds::AIR].name = "Air";
        t[Kinds::AIR].solid = false;

        t[Kinds::GRASS] = natural("Grass", GRASS_TOP, GRASS_SIDE, DIRT);
        t[Kinds::DIRT] = natural("Dirt", Atlas::DIRT, Atlas::DIRT, Atlas::DIRT);
        t[Kinds::STONE] = natural("Stone", Atlas::STONE, Atlas::STONE, Atlas::STONE);
        t[Kinds::ISLAND_ROCK] = natural("Island Rock", Atlas::ISLAND_ROCK, Atlas::ISLAND_ROCK, Atlas::ISLAND_ROCK);
        t[Kinds::SAND] = natural("Sand", Atlas::SAND, Atlas::SAND, Atlas::SAND);
        t[Kinds::PATH] = natural("Path Stones", Atlas::PATH, Atlas::PATH, Atlas::PATH);
        t[Kinds::COBBLE] = natural("Cobblestone", Atlas::COBBLE, Atlas::COBBLE, Atlas::COBBLE);
        t[Kinds::COBBLE].category = Category::Walls;
        t[Kinds::LEAVES] = leaves("Leaves", Atlas::LEAVES);
        t[Kinds::LEAVES_BLOSSOM] = leaves("Blossom", Atlas::LEAVES_BLOSSOM);
        t[Kinds::LEAVES_AUTUMN] = leaves("Autumn Leaves", Atlas::LEAVES_AUTUMN);
        t[Kinds::HEDGE] = leaves("Hedge", Atlas::HEDGE);
        t[Kinds::LOG] = natural("Log", LOG_TOP, LOG_SIDE, LOG_TOP);
        t[Kinds::LOG].category = Category::Walls;
        t[Kinds::TALL_GRASS] = plant("Tall Grass", Atlas::TALL_GRASS);
        t[Kinds::FLOWER_DAISY] = plant("Daisies", Atlas::FLOWER_DAISY);
        t[Kinds::FLOWER_TULIP] = plant("Tulips", Atlas::FLOWER_TULIP);
        t[Kinds::FLOWER_SUNNY] = plant("Buttercups", Atlas::FLOWER_SUNNY);
        t[Kinds::FLOWER_LAVENDER] = plant("Lavender", Atlas::FLOWER_LAVENDER);
        t[Kinds::FLOWER_ROSE] = plant("Roses", Atlas::FLOWER_ROSE);
        t[Kinds::FLOWER_BLUEBELL] = plant("Bluebells", Atlas::FLOWER_BLUEBELL);

        t[Kinds::PLANKS_LIGHT] = material("Light Planks", Category::Walls, Atlas::PLANKS_LIGHT);
        t[Kinds::PLANKS_WARM] = material("Oak Planks", Category::Walls, Atlas::PLANKS_WARM);
        t[Kinds::PLANKS_DARK] = material("Walnut Planks", Category::Walls, Atlas::PLANKS_DARK);
        t[Kinds::PLANKS_WHITE] = material("White Boards", Category::Walls, Atlas::PLANKS_WHITE);
        t[Kinds::PANEL_BOARDS] = material("Panelling", Category::Walls, Atlas::PANEL_VERTICAL);
        t[Kinds::PLASTER] = material("Plaster", Category::Walls, Atlas::PLASTER);
        t[Kinds::BRICK] = material("Brick", Category::Walls, Atlas::BRICK);
        t[Kinds::BRICK_WHITE] = material("White Brick", Category::Walls, Atlas::BRICK_WHITE);
        t[Kinds::STONE_BRICK] = material("Stone Brick", Category::Walls, Atlas::STONE_BRICK);
        t[Kinds::ROOF_TILES] = material("Roof Tiles", Category::Roofs, Atlas::ROOF_TILES);
        t[Kinds::ROOF_TILES].shape = Shape::Slope;
        t[Kinds::ROOF_LIGHT] = material("Pale Roof Tiles", Category::Roofs, Atlas::ROOF_LIGHT);
        t[Kinds::ROOF_LIGHT].shape = Shape::Slope;
        t[Kinds::SHINGLES] = material("Slate", Category::Roofs, Atlas::SHINGLES);
        t[Kinds::SHINGLES].shape = Shape::Slope;
        t[Kinds::THATCH] = material("Thatch", Category::Roofs, Atlas::THATCH);
        t[Kinds::THATCH].shape = Shape::Slope;
        t[Kinds::FLOOR_TILES] = material("Tiles", Category::Floors, Atlas::FLOOR_TILES);
        t[Kinds::CHECKER_TILES] = material("Big Tiles", Category::Floors, Atlas::CHECKER_TILES);
        t[Kinds::MARBLE] = material("Marble", Category::Floors, Atlas::MARBLE);
        t[Kinds::SMOOTH_STONE] = material("Smooth Stone", Category::Floors, Atlas::SMOOTH_STONE);
        t[Kinds::GLASS] = material("Glass", Category::Walls, Atlas::GLASS);
        t[Kinds::GLASS].pass = Pass::Glass;
        t[Kinds::GLASS].shape = Shape::Panel;
        t[Kinds::CLOUD] = material("Cloud", Category::Decor, Atlas::CLOUD);
        t[Kinds::CRYSTAL] = material("Crystal", Category::Lights, Atlas::CRYSTAL);
        t[Kinds::CRYSTAL].glow = 10;
        t[Kinds::FABRIC] = material("Linen", Category::Decor, Atlas::FABRIC);
        t[Kinds::KNIT] = material("Knit", Category::Decor, Atlas::KNIT);
        t[Kinds::TERRACOTTA] = material("Terracotta", Category::Floors, Atlas::TERRACOTTA);
        t[Kinds::PUMPKIN] = natural("Pumpkin", Atlas::PUMPKIN, Atlas::PUMPKIN, Atlas::PUMPKIN);
        t[Kinds::PUMPKIN].category = Category::Decor;
        t[Kinds::PUMPKIN].material = false;
        t[Kinds::QUILT] = material("Quilt", Category::Decor, Atlas::QUILT);
        t[Kinds::METAL] = material("Metal", Category::Decor, Atlas::METAL);
        t[Kinds::BRASS] = material("Brass", Category::Decor, Atlas::BRASS);
        // Ivy is leaves that are not seen through: a green wall, a carpet of leaves.
        t[Kinds::IVY] = natural("Ivy", Atlas::LEAF_DARK, Atlas::LEAF_DARK, Atlas::LEAF_DARK);
        t[Kinds::IVY].category = Category::Plants;

        // ---- furniture, lamps and decor: a model of Assets/Models each (Tools/make_models.py). A
        // model looks at −Z (its front); the placement turns it to the player.
        const Category F = Category::Furniture, L = Category::Lights, D = Category::Decor;
        t[Kinds::TABLE] = model("Table", F, Model::TABLE);
        t[Kinds::CHAIR] = model("Chair", F, Model::CHAIR);
        t[Kinds::STOOL] = model("Stool", F, Model::STOOL);
        t[Kinds::ARMCHAIR] = model("Armchair", F, Model::ARMCHAIR);
        t[Kinds::SOFA] = model("Sofa", F, Model::SOFA);
        // A bed is two cells: the foot (where it was placed, toward the player) and the head behind it.
        t[Kinds::BED_FOOT] = model("Bed", F, Model::BED);
        t[Kinds::BED_HEAD] = part(model("Bed", F, Model::BED), 0, 1);
        t[Kinds::NIGHTSTAND] = model("Nightstand", F, Model::NIGHTSTAND);
        t[Kinds::WARDROBE] = dense(model("Wardrobe", F, Model::WARDROBE));
        t[Kinds::BOOKSHELF] = dense(model("Bookshelf", F, Model::BOOKSHELF));
        t[Kinds::DESK] = model("Desk", F, Model::DESK);
        t[Kinds::PIANO] = model("Piano", F, Model::PIANO);
        t[Kinds::COUNTER] = model("Kitchen Counter", F, Model::COUNTER);
        t[Kinds::STOVE] = model("Stove", F, Model::STOVE);
        t[Kinds::SINK] = model("Sink", F, Model::SINK);
        t[Kinds::FRIDGE] = dense(model("Fridge", F, Model::FRIDGE));
        t[Kinds::BATHTUB] = model("Bathtub", F, Model::BATHTUB);
        t[Kinds::FIREPLACE] = lamp(dense(model("Fireplace", F, Model::FIREPLACE)), 15);
        t[Kinds::BENCH] = model("Bench", F, Model::BENCH);
        t[Kinds::POUF] = model("Pouf", F, Model::POUF);
        t[Kinds::PET_BED] = model("Pet Bed", F, Model::PET_BED, false);

        t[Kinds::FLOOR_LAMP] = lamp(model("Floor Lamp", L, Model::FLOOR_LAMP), 14);
        t[Kinds::TABLE_LAMP] = lamp(model("Table Lamp", L, Model::TABLE_LAMP, false), 12);
        t[Kinds::LANTERN] = lamp(model("Lantern", L, Model::LANTERN, false), 13);
        t[Kinds::GARDEN_LAMP] = lamp(model("Garden Lamp", L, Model::GARDEN_LAMP), 13);
        t[Kinds::FAIRY_LIGHTS] = lamp(onWall(model("Fairy Lights", L, Model::FAIRY_LIGHTS, false)), 11);

        t[Kinds::FLOWER_POT] = model("Flower Pot", D, Model::FLOWER_POT, false);
        t[Kinds::POTTED_FERN] = model("Potted Fern", D, Model::POTTED_FERN, false);
        t[Kinds::BIG_PLANT] = model("Big Plant", D, Model::BIG_PLANT, false);
        t[Kinds::VASE] = model("Vase", D, Model::VASE, false);
        t[Kinds::PAINTING] = onWall(model("Painting", D, Model::PAINTING, false));
        t[Kinds::WALL_CLOCK] = onWall(model("Wall Clock", D, Model::WALL_CLOCK, false));
        t[Kinds::CURTAINS] = onWall(model("Curtains", D, Model::CURTAINS, false));
        t[Kinds::RUG] = model("Rug", D, Model::RUG, false);
        t[Kinds::WALL_SHELF] = onWall(model("Wall Shelf", D, Model::WALL_SHELF, false));
        t[Kinds::TEDDY] = model("Teddy Bear", D, Model::TEDDY, false);
        t[Kinds::CAKE] = lamp(model("Cake", D, Model::CAKE, false), 7);
        t[Kinds::MAILBOX] = model("Mailbox", D, Model::MAILBOX, false);
        t[Kinds::BIRDHOUSE] = model("Birdhouse", D, Model::BIRDHOUSE, false);
        t[Kinds::SWING] = model("Swing", D, Model::SWING);
        t[Kinds::PICNIC] = model("Picnic Blanket", D, Model::PICNIC, false);
        // An arch of roses is three cells high: one walks under it.
        t[Kinds::ROSE_ARCH] = model("Rose Arch", Category::Plants, Model::ROSE_ARCH, false);
        t[Kinds::ROSE_ARCH_MIDDLE] = part(model("Rose Arch", Category::Plants, Model::ROSE_ARCH, false), 1, 0);
        t[Kinds::ROSE_ARCH_TOP] = part(model("Rose Arch", Category::Plants, Model::ROSE_ARCH, false), 2, 0);

        t[Kinds::WINDOW] = model("Window", Category::Walls, Model::WINDOW);
        // A door is two cells high: the lower one is the door, the upper one its other half.
        t[Kinds::DOOR_LOW] = model("Door", Category::Walls, Model::DOOR);
        t[Kinds::DOOR_HIGH] = part(model("Door", Category::Walls, Model::DOOR), 1, 0);
        return t;
    }

    const std::array<BlockInfo, 256> &table() {
        static const std::array<BlockInfo, 256> t = makeTable();
        return t;
    }

    std::vector<Kind> makeCatalog() {
        using namespace Kinds;
        return {
            // building
            PLASTER, PLANKS_LIGHT, PLANKS_WARM, PLANKS_DARK, PLANKS_WHITE, PANEL_BOARDS, BRICK, BRICK_WHITE,
            STONE_BRICK, COBBLE, LOG, GLASS, WINDOW, DOOR_LOW,
            // floors
            FLOOR_TILES, CHECKER_TILES, MARBLE, SMOOTH_STONE, TERRACOTTA,
            // roofs
            ROOF_TILES, ROOF_LIGHT, SHINGLES, THATCH,
            // nature
            GRASS, DIRT, STONE, SAND, PATH, ISLAND_ROCK, CLOUD,
            // plants
            LEAVES, LEAVES_BLOSSOM, LEAVES_AUTUMN, HEDGE, IVY, TALL_GRASS, FLOWER_DAISY, FLOWER_TULIP, FLOWER_SUNNY,
            FLOWER_LAVENDER, FLOWER_ROSE, FLOWER_BLUEBELL,
            // furniture
            TABLE, CHAIR, STOOL, ARMCHAIR, SOFA, BED_FOOT, NIGHTSTAND, WARDROBE, BOOKSHELF, DESK, PIANO, COUNTER, STOVE, SINK,
            FRIDGE, BATHTUB, FIREPLACE, BENCH, POUF, PET_BED,
            // lights
            FLOOR_LAMP, TABLE_LAMP, LANTERN, GARDEN_LAMP, FAIRY_LIGHTS, CRYSTAL,
            // decor
            FLOWER_POT, POTTED_FERN, BIG_PLANT, VASE, PAINTING, WALL_CLOCK, CURTAINS, RUG, WALL_SHELF, TEDDY, CAKE, MAILBOX,
            BIRDHOUSE, SWING, PICNIC, PUMPKIN, FABRIC, KNIT, QUILT, METAL, BRASS,
            // the garden
            ROSE_ARCH,
        };
    }

} // namespace

const BlockInfo &Blocks::info(Kind kind) {
    return table()[kind];
}

bool Blocks::exists(Kind kind) {
    return kind == Kinds::AIR || table()[kind].name[0] != '\0';
}

const std::vector<Kind> &Blocks::catalog() {
    static const std::vector<Kind> list = makeCatalog();
    return list;
}

const std::vector<Kind> &Blocks::parts(Kind kind) {
    // The kinds that share a model are the cells of one thing; the cell (0, 0) comes first.
    static const std::array<std::vector<Kind>, 256> things = [] {
        std::array<std::vector<Kind>, 256> out;
        for (int k = 0; k < 256; k++) {
            const BlockInfo &self = table()[static_cast<size_t>(k)];
            if (self.shape == Shape::Model && self.model != Model::NONE) {
                for (int o = 0; o < 256; o++) {
                    const BlockInfo &other = table()[static_cast<size_t>(o)];
                    if (other.shape == Shape::Model && other.model == self.model) { out[static_cast<size_t>(k)].push_back(static_cast<Kind>(o)); }
                }
                std::stable_sort(out[static_cast<size_t>(k)].begin(), out[static_cast<size_t>(k)].end(), [](Kind l, Kind r) {
                    const BlockInfo &a = table()[l], &b = table()[r];
                    return a.partY * 16 + a.partZ < b.partY * 16 + b.partZ;
                });
            } else {
                out[static_cast<size_t>(k)].push_back(static_cast<Kind>(k));
            }
        }
        return out;
    }();
    return things[kind];
}

bool Blocks::isFullOpaque(Kind kind, Shape shape) {
    if (kind == Kinds::AIR || shape != Shape::Cube) { return false; }
    const BlockInfo &b = info(kind);
    return b.pass == Pass::Opaque && (b.shape == Shape::Cube || b.material);
}

const char *Blocks::shapeName(Shape shape) {
    switch (shape) {
        case Shape::Cube: return "Block";
        case Shape::Slab: return "Slab";
        case Shape::Stair: return "Stairs";
        case Shape::Slope: return "Roof";
        case Shape::Panel: return "Wall";
        case Shape::Post: return "Post";
        case Shape::Fence: return "Fence";
        case Shape::Carpet: return "Layer";
        case Shape::Beam: return "Beam";
        case Shape::Corner: return "Roof Corner";
        case Shape::Cross: return "Plant";
        case Shape::Model: return "Item";
        case Shape::Count: break;
    }
    return "";
}

namespace Palette {

    const Color &color(uint8_t index) {
        static const Color colors[COUNT] = {
            {1.00f, 1.00f, 1.00f, "Natural"},   {0.98f, 0.97f, 0.95f, "Snow"},     {0.98f, 0.93f, 0.82f, "Cream"},
            {0.93f, 0.85f, 0.68f, "Sand"},      {0.99f, 0.80f, 0.68f, "Peach"},    {0.96f, 0.58f, 0.52f, "Coral"},
            {0.95f, 0.70f, 0.78f, "Rose"},      {0.98f, 0.83f, 0.87f, "Blush"},    {0.78f, 0.72f, 0.93f, "Lavender"},
            {0.70f, 0.60f, 0.86f, "Lilac"},     {0.68f, 0.83f, 0.97f, "Sky"},      {0.42f, 0.60f, 0.86f, "Ocean"},
            {0.26f, 0.33f, 0.52f, "Navy"},      {0.72f, 0.92f, 0.82f, "Mint"},     {0.62f, 0.75f, 0.58f, "Sage"},
            {0.33f, 0.52f, 0.36f, "Forest"},    {0.99f, 0.93f, 0.58f, "Lemon"},    {0.95f, 0.76f, 0.38f, "Honey"},
            {0.82f, 0.48f, 0.34f, "Terracotta"}, {0.70f, 0.30f, 0.26f, "Brick"},   {0.45f, 0.30f, 0.22f, "Chocolate"},
            {0.62f, 0.62f, 0.62f, "Stone"},     {0.28f, 0.28f, 0.30f, "Charcoal"}, {0.36f, 0.66f, 0.66f, "Teal"},
        };
        return colors[index < COUNT ? index : 0];
    }

} // namespace Palette

} // namespace nl
