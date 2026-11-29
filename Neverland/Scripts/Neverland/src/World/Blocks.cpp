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

    // A material that suits a column, a cornice and an arch: wood, stone, brick, plaster, metal.
    BlockInfo ornate(BlockInfo b) {
        b.ornate = true;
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

    BlockInfo across(BlockInfo b) {
        b.across = true;
        return b;
    }

    BlockInfo opens(BlockInfo b, Opening how) {
        b.opening = how;
        return b;
    }

    BlockInfo climbed(BlockInfo b) {
        b.climb = true;
        return b;
    }

    // What a thing is when it was put on the side of a block: a kind of its own.
    BlockInfo onSideOf(BlockInfo b, Kind kind) {
        b.onSide = kind;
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
        t[Kinds::STONE] = ornate(natural("Stone", Atlas::STONE, Atlas::STONE, Atlas::STONE));
        t[Kinds::ISLAND_ROCK] = natural("Island Rock", Atlas::ISLAND_ROCK, Atlas::ISLAND_ROCK, Atlas::ISLAND_ROCK);
        t[Kinds::SAND] = natural("Sand", Atlas::SAND, Atlas::SAND, Atlas::SAND);
        t[Kinds::PATH] = natural("Path Stones", Atlas::PATH, Atlas::PATH, Atlas::PATH);
        t[Kinds::COBBLE] = ornate(natural("Cobblestone", Atlas::COBBLE, Atlas::COBBLE, Atlas::COBBLE));
        t[Kinds::COBBLE].category = Category::Walls;
        t[Kinds::LEAVES] = leaves("Leaves", Atlas::LEAVES);
        t[Kinds::LEAVES_BLOSSOM] = leaves("Blossom", Atlas::LEAVES_BLOSSOM);
        t[Kinds::LEAVES_AUTUMN] = leaves("Autumn Leaves", Atlas::LEAVES_AUTUMN);
        t[Kinds::HEDGE] = leaves("Hedge", Atlas::HEDGE);
        t[Kinds::LOG] = ornate(natural("Log", LOG_TOP, LOG_SIDE, LOG_TOP));
        t[Kinds::LOG].category = Category::Walls;
        t[Kinds::TALL_GRASS] = plant("Tall Grass", Atlas::TALL_GRASS);
        t[Kinds::FLOWER_DAISY] = plant("Daisies", Atlas::FLOWER_DAISY);
        t[Kinds::FLOWER_TULIP] = plant("Tulips", Atlas::FLOWER_TULIP);
        t[Kinds::FLOWER_SUNNY] = plant("Buttercups", Atlas::FLOWER_SUNNY);
        t[Kinds::FLOWER_LAVENDER] = plant("Lavender", Atlas::FLOWER_LAVENDER);
        t[Kinds::FLOWER_ROSE] = plant("Roses", Atlas::FLOWER_ROSE);
        t[Kinds::FLOWER_BLUEBELL] = plant("Bluebells", Atlas::FLOWER_BLUEBELL);

        t[Kinds::PLANKS_LIGHT] = ornate(material("Light Planks", Category::Walls, Atlas::PLANKS_LIGHT));
        t[Kinds::PLANKS_WARM] = ornate(material("Oak Planks", Category::Walls, Atlas::PLANKS_WARM));
        t[Kinds::PLANKS_DARK] = ornate(material("Walnut Planks", Category::Walls, Atlas::PLANKS_DARK));
        t[Kinds::PLANKS_WHITE] = ornate(material("White Boards", Category::Walls, Atlas::PLANKS_WHITE));
        t[Kinds::PANEL_BOARDS] = ornate(material("Panelling", Category::Walls, Atlas::PANEL_VERTICAL));
        t[Kinds::PLASTER] = ornate(material("Plaster", Category::Walls, Atlas::PLASTER));
        t[Kinds::BRICK] = ornate(material("Brick", Category::Walls, Atlas::BRICK));
        t[Kinds::BRICK_WHITE] = ornate(material("White Brick", Category::Walls, Atlas::BRICK_WHITE));
        t[Kinds::STONE_BRICK] = ornate(material("Stone Brick", Category::Walls, Atlas::STONE_BRICK));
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
        t[Kinds::MARBLE] = ornate(material("Marble", Category::Floors, Atlas::MARBLE));
        t[Kinds::SMOOTH_STONE] = ornate(material("Smooth Stone", Category::Floors, Atlas::SMOOTH_STONE));
        t[Kinds::GLASS] = material("Glass", Category::Walls, Atlas::GLASS);
        t[Kinds::GLASS].pass = Pass::Glass;
        t[Kinds::GLASS].shape = Shape::Panel;
        t[Kinds::CLOUD] = material("Cloud", Category::Decor, Atlas::CLOUD);
        t[Kinds::CRYSTAL] = ornate(material("Crystal", Category::Lights, Atlas::CRYSTAL));
        t[Kinds::CRYSTAL].glow = 10;
        t[Kinds::FABRIC] = material("Linen", Category::Decor, Atlas::FABRIC);
        t[Kinds::KNIT] = material("Knit", Category::Decor, Atlas::KNIT);
        t[Kinds::TERRACOTTA] = ornate(material("Terracotta", Category::Floors, Atlas::TERRACOTTA));
        t[Kinds::PUMPKIN] = natural("Pumpkin", Atlas::PUMPKIN, Atlas::PUMPKIN, Atlas::PUMPKIN);
        t[Kinds::PUMPKIN].category = Category::Decor;
        t[Kinds::PUMPKIN].material = false;
        t[Kinds::QUILT] = material("Quilt", Category::Decor, Atlas::QUILT);
        t[Kinds::METAL] = ornate(material("Metal", Category::Decor, Atlas::METAL));
        t[Kinds::BRASS] = ornate(material("Brass", Category::Decor, Atlas::BRASS));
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
        t[Kinds::LANTERN].hangs = true;
        // A flame: a tap puts it out and lights it, like a lamp. A torch put on a wall leans out of it.
        t[Kinds::TORCH] = onSideOf(lamp(model("Torch", L, Model::TORCH, false), 13), Kinds::TORCH_WALL);
        t[Kinds::TORCH_WALL] = lamp(onWall(model("Torch", L, Model::TORCH_WALL, false)), 13);
        t[Kinds::CANDLE] = lamp(model("Candle", L, Model::CANDLE, false), 9);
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
        // A chain hangs through its cell; put on the side of a block it runs out of that side.
        t[Kinds::CHAIN] = onSideOf(model("Chain", D, Model::CHAIN, false), Kinds::CHAIN_ACROSS);
        t[Kinds::CHAIN_ACROSS] = onWall(model("Chain", D, Model::CHAIN_ACROSS, false));
        t[Kinds::VINE] = climbed(onWall(model("Vine", Category::Plants, Model::VINE, false)));
        // An arch of roses is three cells high: one walks under it.
        t[Kinds::ROSE_ARCH] = model("Rose Arch", Category::Plants, Model::ROSE_ARCH, false);
        t[Kinds::ROSE_ARCH_MIDDLE] = part(model("Rose Arch", Category::Plants, Model::ROSE_ARCH, false), 1, 0);
        t[Kinds::ROSE_ARCH_TOP] = part(model("Rose Arch", Category::Plants, Model::ROSE_ARCH, false), 2, 0);

        // Figures of stone, marble until they are painted. A statue and a caryatid are two cells
        // high; the caryatid ends in a slab, like a column: a beam lies on it. A gargoyle leans
        // out of the wall it was put on.
        t[Kinds::STATUE] = model("Statue", D, Model::STATUE);
        t[Kinds::STATUE_TOP] = part(model("Statue", D, Model::STATUE), 1, 0);
        t[Kinds::CARYATID] = model("Caryatid", D, Model::CARYATID);
        t[Kinds::CARYATID_TOP] = part(model("Caryatid", D, Model::CARYATID), 1, 0);
        t[Kinds::BUST] = model("Bust", D, Model::BUST, false);
        t[Kinds::GARGOYLE] = onWall(model("Gargoyle", D, Model::GARGOYLE, false));

        t[Kinds::WINDOW] = across(model("Window", Category::Walls, Model::WINDOW));
        // A door is two cells high: the lower one is the door, the upper one its other half.
        t[Kinds::DOOR_LOW] = opens(across(model("Door", Category::Walls, Model::DOOR)), Opening::Door);
        t[Kinds::DOOR_HIGH] = part(t[Kinds::DOOR_LOW], 1, 0);
        // A gate stands in a fence the way a door stands in a wall, and opens like one.
        t[Kinds::GATE] = opens(across(model("Gate", Category::Walls, Model::GATE)), Opening::Gate);
        // A shutter is put like a slab — low or high in its cell — and a tap stands it up against
        // the back of the cell: on the floor it is a hatch, on the side of a wall it begins open,
        // the shutter beside a window.
        t[Kinds::SHUTTER] = opens(onWall(model("Shutter", Category::Walls, Model::SHUTTER)), Opening::Shutter);
        t[Kinds::LADDER] = climbed(onWall(model("Ladder", Category::Walls, Model::LADDER, false)));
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
            STONE_BRICK, COBBLE, LOG, GLASS, WINDOW, DOOR_LOW, GATE, SHUTTER, LADDER,
            // floors
            FLOOR_TILES, CHECKER_TILES, MARBLE, SMOOTH_STONE, TERRACOTTA,
            // roofs
            ROOF_TILES, ROOF_LIGHT, SHINGLES, THATCH,
            // nature
            GRASS, DIRT, STONE, SAND, PATH, ISLAND_ROCK, CLOUD,
            // plants
            LEAVES, LEAVES_BLOSSOM, LEAVES_AUTUMN, HEDGE, IVY, TALL_GRASS, FLOWER_DAISY, FLOWER_TULIP, FLOWER_SUNNY,
            FLOWER_LAVENDER, FLOWER_ROSE, FLOWER_BLUEBELL, VINE,
            // furniture
            TABLE, CHAIR, STOOL, ARMCHAIR, SOFA, BED_FOOT, NIGHTSTAND, WARDROBE, BOOKSHELF, DESK, PIANO, COUNTER, STOVE, SINK,
            FRIDGE, BATHTUB, FIREPLACE, BENCH, POUF, PET_BED,
            // lights
            FLOOR_LAMP, TABLE_LAMP, LANTERN, GARDEN_LAMP, FAIRY_LIGHTS, TORCH, CANDLE, CRYSTAL,
            // decor
            FLOWER_POT, POTTED_FERN, BIG_PLANT, VASE, PAINTING, WALL_CLOCK, CURTAINS, RUG, WALL_SHELF, TEDDY, CAKE, MAILBOX,
            BIRDHOUSE, SWING, PICNIC, CHAIN, PUMPKIN, FABRIC, KNIT, QUILT, METAL, BRASS, STATUE, CARYATID, BUST, GARGOYLE,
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

Kind Blocks::held(Kind kind) {
    // What was put on the side of a block is, in a hand, the thing itself.
    static const std::array<Kind, 256> standing = [] {
        std::array<Kind, 256> out{};
        for (int k = 0; k < 256; k++) { out[static_cast<size_t>(k)] = static_cast<Kind>(k); }
        for (int k = 0; k < 256; k++) {
            const uint8_t side = table()[static_cast<size_t>(k)].onSide;
            if (side != 0) { out[side] = static_cast<Kind>(k); }
        }
        return out;
    }();
    return parts(standing[kind]).front();
}

bool Blocks::isFullOpaque(Kind kind, Shape shape) {
    if (kind == Kinds::AIR || shape != Shape::Cube) { return false; }
    const BlockInfo &b = info(kind);
    return b.pass == Pass::Opaque && (b.shape == Shape::Cube || b.material);
}

namespace {

    std::array<ShapeInfo, 256> makeShapes() {
        std::array<ShapeInfo, 256> t{};
        const auto set = [&t](Shape shape, const char *name, ShapeSet of) -> ShapeInfo & {
            ShapeInfo &info = t[static_cast<size_t>(shape)];
            info.name = name;
            info.set = of;
            return info;
        };
        // A figure of many cells: its cells find each other this way.
        const auto figure = [&](Shape shape, const char *name, ShapeSet of, FigureKind kind) -> ShapeInfo & {
            ShapeInfo &info = set(shape, name, of);
            info.figure = kind;
            info.spans = true;
            return info;
        };

        // ---- the plain shapes
        set(Shape::Cube, "Block", ShapeSet::Basic).joins = true;
        set(Shape::Slab, "Slab", ShapeSet::Basic).flips = true;
        set(Shape::Carpet, "Layer", ShapeSet::Basic).clear = true;
        set(Shape::Stair, "Stairs", ShapeSet::Basic).flips = true;
        set(Shape::Slope, "Roof", ShapeSet::Basic).flips = true;
        for (Shape plain : {Shape::Cube, Shape::Slab, Shape::Carpet, Shape::Stair, Shape::Slope}) { t[static_cast<size_t>(plain)].every = true; }
        set(Shape::Corner, "Roof Corner", ShapeSet::None).flips = true;
        set(Shape::Cross, "Plant", ShapeSet::None).clear = true;
        set(Shape::Model, "Item", ShapeSet::None);

        // ---- walls and fences
        ShapeInfo &wall = set(Shape::Panel, "Wall", ShapeSet::Fences);
        wall.joins = wall.every = true;
        for (Shape thin : {Shape::Post, Shape::Fence, Shape::Lattice}) {
            ShapeInfo &info = set(thin, thin == Shape::Post ? "Post" : thin == Shape::Fence ? "Fence" : "Lattice", ShapeSet::Fences);
            info.clear = info.joins = info.every = true;
        }
        ShapeInfo &beam = set(Shape::Beam, "Beam", ShapeSet::Fences);
        beam.clear = beam.every = true;
        ShapeInfo &foils = set(Shape::Quatrefoil, "Quatrefoil", ShapeSet::Fences);
        foils.clear = foils.joins = true;
        set(Shape::Battlement, "Battlement", ShapeSet::Fences).joins = true;
        set(Shape::Swallowtail, "Swallowtail", ShapeSet::Fences).joins = true;

        // ---- columns
        for (Shape column : {Shape::Column, Shape::ColumnDoric, Shape::ColumnIonic, Shape::ColumnCorinthian, Shape::ColumnBulb}) {
            const char *name = column == Shape::Column            ? "Column"
                               : column == Shape::ColumnDoric     ? "Doric Column"
                               : column == Shape::ColumnIonic     ? "Ionic Column"
                               : column == Shape::ColumnCorinthian ? "Corinthian Column"
                                                                    : "Bulb Column";
            ShapeInfo &info = set(column, name, ShapeSet::Columns);
            info.clear = info.joins = info.engages = true;
        }
        ShapeInfo &rail = set(Shape::Balustrade, "Balustrade", ShapeSet::Columns);
        rail.clear = rail.joins = true;
        ShapeInfo &pilaster = set(Shape::Pilaster, "Pilaster", ShapeSet::Columns);
        pilaster.clear = pilaster.onWall = true;
        ShapeInfo &pier = set(Shape::Pier, "Pier", ShapeSet::Columns);
        pier.clear = pier.joins = true;
        ShapeInfo &pedestal = set(Shape::Pedestal, "Pedestal", ShapeSet::Columns);
        pedestal.joins = pedestal.bulk = true;

        // ---- moldings and the dress of a wall
        set(Shape::Cornice, "Cornice", ShapeSet::Moldings).flips = true;
        ShapeInfo &belt = set(Shape::Belt, "Belt", ShapeSet::Moldings);
        belt.flips = belt.clear = true;
        for (Shape dressed : {Shape::Architrave, Shape::Frieze, Shape::Rustic, Shape::Frame, Shape::Panelled, Shape::Medallion, Shape::Niche}) {
            const char *name = dressed == Shape::Architrave  ? "Architrave"
                               : dressed == Shape::Frieze    ? "Frieze"
                               : dressed == Shape::Rustic    ? "Rustic Block"
                               : dressed == Shape::Frame     ? "Frame"
                               : dressed == Shape::Panelled  ? "Panel Block"
                               : dressed == Shape::Medallion ? "Medallion"
                                                             : "Niche";
            ShapeInfo &info = set(dressed, name, ShapeSet::Moldings);
            info.joins = info.bulk = true;
        }

        // ---- arches and vaults
        for (Shape arch : {Shape::Arch, Shape::ArchInverted, Shape::ArchPointed, Shape::ArchKeel, Shape::ArchHalf, Shape::ArchMolded, Shape::ArchBlind}) {
            const char *name = arch == Shape::Arch            ? "Arch"
                               : arch == Shape::ArchInverted  ? "Inverted Arch"
                               : arch == Shape::ArchPointed   ? "Pointed Arch"
                               : arch == Shape::ArchKeel      ? "Keel Arch"
                               : arch == Shape::ArchHalf      ? "Half Arch"
                               : arch == Shape::ArchMolded    ? "Keystone Arch"
                                                              : "Blind Arch";
            figure(arch, name, ShapeSet::Arches, FigureKind::Arch).joins = true;
        }
        t[static_cast<size_t>(Shape::ArchHalf)].flips = true;
        ShapeInfo &blind = t[static_cast<size_t>(Shape::ArchBlind)];
        blind.joins = false;
        blind.clear = blind.engages = true;
        figure(Shape::VaultCross, "Cross Vault", ShapeSet::Arches, FigureKind::Vault).joins = true;
        figure(Shape::VaultRib, "Rib Vault", ShapeSet::Arches, FigureKind::Vault).joins = true;

        // ---- gables, domes and spires: every material takes the plain ones — a roof of tiles
        figure(Shape::Gable, "Gable", ShapeSet::Roofs, FigureKind::Gable).every = true;
        figure(Shape::GableRound, "Round Gable", ShapeSet::Roofs, FigureKind::Gable).every = true;
        figure(Shape::GableKeel, "Keel Gable", ShapeSet::Roofs, FigureKind::Gable).every = true;
        figure(Shape::Pediment, "Pediment", ShapeSet::Roofs, FigureKind::Gable).engages = true;
        figure(Shape::PedimentRound, "Round Pediment", ShapeSet::Roofs, FigureKind::Gable).engages = true;
        figure(Shape::Dome, "Dome", ShapeSet::Roofs, FigureKind::Dome).every = true;
        figure(Shape::DomeOnion, "Onion Dome", ShapeSet::Roofs, FigureKind::Dome).every = true;
        figure(Shape::Spire, "Spire", ShapeSet::Roofs, FigureKind::Dome).every = true;
        figure(Shape::Tent, "Tent Roof", ShapeSet::Roofs, FigureKind::Dome).every = true;

        // ---- what is round in plan
        figure(Shape::RoundBlock, "Round Block", ShapeSet::Round, FigureKind::Ring).every = true;
        figure(Shape::RoundWall, "Round Wall", ShapeSet::Round, FigureKind::Ring).every = true;
        ShapeInfo &roundSlab = figure(Shape::RoundSlab, "Round Slab", ShapeSet::Round, FigureKind::Ring);
        roundSlab.every = roundSlab.flips = true;
        figure(Shape::RoundStair, "Round Stairs", ShapeSet::Round, FigureKind::Ring).every = true;
        figure(Shape::RoundCornice, "Round Cornice", ShapeSet::Round, FigureKind::Ring).flips = true;
        ShapeInfo &roundBelt = figure(Shape::RoundBelt, "Round Belt", ShapeSet::Round, FigureKind::Ring);
        roundBelt.flips = roundBelt.clear = true;

        // ---- ornaments
        ShapeInfo &bracket = set(Shape::Bracket, "Bracket", ShapeSet::Ornaments);
        bracket.clear = bracket.onWall = true;
        set(Shape::Urn, "Urn", ShapeSet::Ornaments).clear = true;
        set(Shape::Ball, "Ball", ShapeSet::Ornaments).clear = true;
        // What tapers over the pile of its cells: a cell more or less changes every piece.
        for (Shape piled : {Shape::Obelisk, Shape::Pinnacle}) {
            ShapeInfo &info = set(piled, piled == Shape::Obelisk ? "Obelisk" : "Pinnacle", ShapeSet::Ornaments);
            info.clear = info.joins = info.spans = true;
        }
        set(Shape::Acroterion, "Acroterion", ShapeSet::Ornaments).clear = true;
        set(Shape::Finial, "Finial", ShapeSet::Ornaments).clear = true;
        set(Shape::CrossFinial, "Cross", ShapeSet::Ornaments).clear = true;
        return t;
    }

    const std::array<ShapeInfo, 256> &shapeTable() {
        static const std::array<ShapeInfo, 256> t = makeShapes();
        return t;
    }

} // namespace

bool Blocks::isBulk(Kind kind, Shape shape) {
    if (isFullOpaque(kind, shape)) { return true; }
    return kind != Kinds::AIR && shapeTable()[static_cast<size_t>(shape)].bulk && info(kind).pass == Pass::Opaque;
}

const ShapeInfo &Blocks::shape(Shape shape) {
    return shapeTable()[static_cast<size_t>(shape)];
}

const std::vector<Shape> &Blocks::shapes() {
    // The plain ones in the order a hand reaches for them, then set by set.
    static const std::vector<Shape> list = {
        Shape::Cube,          Shape::Slab,          Shape::Carpet,           Shape::Stair,            Shape::Slope,
        Shape::Panel,         Shape::Post,          Shape::Beam,             Shape::Fence,            Shape::Lattice,     Shape::Quatrefoil,
        Shape::Battlement,    Shape::Swallowtail,
        Shape::Column,        Shape::ColumnDoric,   Shape::ColumnIonic,      Shape::ColumnCorinthian, Shape::ColumnBulb,  Shape::Pilaster,
        Shape::Pier,          Shape::Pedestal,      Shape::Balustrade,
        Shape::Cornice,       Shape::Belt,          Shape::Architrave,       Shape::Frieze,           Shape::Rustic,      Shape::Frame,
        Shape::Panelled,      Shape::Medallion,     Shape::Niche,
        Shape::Arch,          Shape::ArchInverted,  Shape::ArchPointed,      Shape::ArchKeel,         Shape::ArchHalf,    Shape::ArchMolded,
        Shape::ArchBlind,     Shape::VaultCross,    Shape::VaultRib,
        Shape::Gable,         Shape::GableRound,    Shape::GableKeel,        Shape::Pediment,         Shape::PedimentRound,
        Shape::Dome,          Shape::DomeOnion,     Shape::Spire,            Shape::Tent,
        Shape::RoundBlock,    Shape::RoundWall,     Shape::RoundSlab,        Shape::RoundStair,       Shape::RoundCornice, Shape::RoundBelt,
        Shape::Bracket,       Shape::Urn,           Shape::Ball,             Shape::Obelisk,          Shape::Pinnacle,    Shape::Acroterion,
        Shape::Finial,        Shape::CrossFinial,
    };
    return list;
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
