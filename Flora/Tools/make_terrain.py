#!/usr/bin/env python3
"""Makes the land of the project: Assets/Terrain/land.terrain.

    python3 Tools/make_terrain.py
    python3 Tools/make_terrain.py --leaf-fall [species ...]  # fit only the leaf emitters

The land is not painted by hand, it follows from one seed: rolling hills, forest on the higher
ground and meadow in the hollows, stands of conifers and of broadleaved trees with birches along
the edges, lone trees and groves in the open, a cart road across the map. A second pass plants
shrubs and young trees in groups by the light and moisture of each site. The file is the
engine's `.terrain` (the heights, the ground layers, the settings of the grass and of the tree
layers, the points of the trees and of the grass), written whole: what was edited in the terrain
editor is replaced.

The meadow is a carpet of the engine's blades and, over it, the plants of Assets/Meadow in
patches: tufts of grasses and flowers as crossed cards, made by hand in VegetationLab (a folder
per plant: the model, its picture and the recipe). Ferns and bilberry grow on the forest floor. The table
PLANTS gives each plant its share of its soil and its tone, which this tool writes into its material.

The layers name the models of Assets/Vegetation and of Assets/Meadow by the ids the editor gave
them at import, so the order is: Tools/make_trees.py, let the editor import the folders (open
the project, or `reload`), then this tool. The camera of the world stands in the middle of the
map: the land is moved up or down so that the middle is at START_HEIGHT whatever the seed.
"""
import array
import glob
import json
import math
import os
import random
import struct
import sys
import zlib

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VEGETATION = os.path.join(PROJECT, "Assets", "Vegetation")
MEADOW_PLANTS = os.path.join(PROJECT, "Assets", "Meadow")
TERRAIN = os.path.join(PROJECT, "Assets", "Terrain", "land.terrain")
TERRAIN_ID = 3120265001  # what the world names; written to land.terrain.pmeta when it is not there
TERRAIN_KIND = 9  # the terrain in the asset kinds of the engine

SEED = 11
CELLS = 1024  # cells along a side
CELL = 2.0  # m
SIZE = CELLS * CELL
N = CELLS + 1  # vertices along a side
MIDDLE = CELLS // 2
START_HEIGHT = 20.0  # the height of the land in the middle of the map, m
LAYER_SHIFT = 0  # the ground layers on the vertex grid: the road is narrower than two of its steps
ROAD_HALF_WIDTH = 1.5  # m
ROAD_CLEARING = 5.0  # no tall trees this close to the middle line of the road, m
VERGE = 12.0  # shrubs are more frequent within this distance of the road, m
FLORA_SHIFT = 3  # the painted mask of the grass (not used here: the grass grows by rules)

# The ground layers of the terrain material (Assets/Terrain/land.mat).
MEADOW, FOREST_FLOOR, DIRT, GRAVEL = 1, 2, 3, 4

# The forest begins where the forest field is above this; 0.1 makes about 45% of the map forest.
FOREST = 0.1

# A species: the folder of Assets/Vegetation, how far a neighbor keeps away (m, the sum of the
# two), the size of a tree against its model, how much sky its crown takes (the Occlusion Volume).
CANOPY = {
    "Pine": {"room": 3.3, "scale": (1.15, 1.5), "canopy": 0.6},
    "Spruce": {"room": 2.7, "scale": (1.0, 1.45), "canopy": 0.9},
    "Birch": {"room": 2.7, "scale": (0.8, 1.1), "canopy": 0.5},
    "Oak": {"room": 4.6, "scale": (1.25, 1.65), "canopy": 0.75},
    "Maple": {"room": 4.6, "scale": (1.05, 1.45), "canopy": 0.75},
    "Linden": {"room": 4.2, "scale": (1.15, 1.55), "canopy": 0.8},
}
# Woody plants below the canopy. Their crowns can meet in a thicket. Like the trees, they
# have points, shadows, seasonal crowns and a silhouette beyond the end of the grass.
SHRUBS = {
    "Hazel": {"room": 1.15, "scale": (0.67, 1.19), "canopy": 0.43},
    "Hawthorn": {"room": 0.76, "scale": (0.64, 1.17), "canopy": 0.32},
    "Willow": {"room": 0.93, "scale": (0.65, 1.12), "canopy": 0.35},
    "Juniper": {"room": 0.76, "scale": (0.64, 1.17), "canopy": 0.42},
}
UNDERSTORY = {
    **SHRUBS,
    "Rowan": {"room": 1.95, "scale": (0.69, 1.18), "canopy": 0.52},
}
SPECIES = {
    **CANOPY, **UNDERSTORY,
    "FieldOak": {"room": 7.5, "scale": (0.87, 1.22), "canopy": 0.74},
}
# A landmark across the road from the camera, in world meters, yaw (radians), scale and seed index.
ROADSIDE_OAK = (7.0, 31.0, 0.7, 1.04, 1)
# The fall of the leaves of a broadleaved species (README, "The fall of the leaves"): a tree of its
# layers is a world of the model and an emitter in its crown, written next to the model
# (`<model>.world`), and the emitter draws with `fall.mat` of the species — the particle shader of
# Assets/LeafFall, the crown material of the species its parent. FALL_DENSITY: how many leaves are
# in the air over a square meter of the ground under a crown when it sheds fastest.
LEAF_FALL_SHADER = os.path.join(PROJECT, "Assets", "LeafFall", "leaf_fall.vert.hlsl")
FALL_DENSITY = 1.0
FALL_LOWEST = 1.0  # m above the ground: no leaf is born lower (the cards of a crown reach down to it)
FALL_SINK = 3.0  # m: a leaf goes on falling under the ground of a slope as long as this
FALL_SLOWEST = 0.9  # m/s, the slowest leaf (leaf_fall.vert: 0.9 .. 1.5)
FALL_DRIFT = 20.0  # m, the farthest the wind takes a leaf (DRIFT_REACH of leaf_fall.vert)
FALL_RANGE = 500.0  # how far a leaf is drawn, per meter of its length (RANGE_PER_METER)
WORLD_KIND = 7  # a world in the asset kinds of the engine
MATERIAL_KIND = 4

# What grows where, as shares.
STANDS = {
    "conifer": {"Pine": 55, "Spruce": 37, "Birch": 8},
    "mixed": {"Pine": 20, "Spruce": 20, "Birch": 25, "Oak": 15, "Linden": 10, "Maple": 10},
    "broadleaved": {"Oak": 30, "Linden": 25, "Maple": 20, "Birch": 25},
    "edge": {"Birch": 40, "Oak": 20, "Maple": 15, "Linden": 15, "Pine": 10},
    "open": {"Oak": 40, "Linden": 30, "Birch": 20, "Maple": 10},
}

# The grass layers. `grain` is the look of a layer: the colors of its blades, and of the ground
# under it past the distance the grass is drawn to — `coverage` is how much of the ground the
# layer hides there, `extraShare` the share of blades (and of far grains) of the extra color.
#
# The carpets are blades of the engine (a layer with `density`). The meadow over its carpet is
# the plants of Assets/Meadow, a layer each (a layer with `plant`: the folder, and `spacing` —
# the step it is sown at, m): the grasses in wide patches, the flowers in drifts. `noiseCoverage`
# is the share of the meadow a layer takes, in patches of its own; the extra color of a flower
# layer is its flowers, seen as far as the ground is.

CARPET = [
    {
        "name": "Meadow", "soilLayer": MEADOW, "density": 0.3, "scaleMin": 0.16, "scaleMax": 0.44, "brownian": 1.7, "noiseCoverage": 1.0,
        "grain": {
            "root": (0.07, 0.16, 0.04), "tip": (0.36, 0.5, 0.17), "extra": (0.6, 0.55, 0.3),
            "extraShare": 0.15, "coverage": 0.85, "brightness": 0.7,
        },
    },
    {
        "name": "Forest grass", "soilLayer": FOREST_FLOOR, "density": 0.43, "scaleMin": 0.15, "scaleMax": 0.36, "noiseCoverage": 0.7, "brownian": 2.2,
        "grain": {
            "root": (0.05, 0.12, 0.04), "tip": (0.24, 0.38, 0.13), "extra": (0.4, 0.38, 0.2),
            "extraShare": 0.1, "coverage": 0.6, "brightness": 0.6,
        },
    },
]

# A mesh layer per folder of Assets/Meadow, each in patches of its own.
#   share    the share of the soil the patches of the plant take (they overlap as they fall);
#   spacing  between the plants inside a patch, m;
#   tone     what the picture of the plant is multiplied by — the cards of plants drawn apart
#            are brought to one meadow here. It goes to the material of the plant and into the
#            colors of the far look, so the two cannot part;
#   root, tip, extra, extraShare
#            the picture of the plant in numbers: the mean color of its lower third, of its upper
#            part, of what stands out of that (flowers, panicles) and the share of it — the look
#            of the ground where the plant grows, past the distance its cards are drawn to;
#   cover    how much of that ground the plant hides from afar;
#   cutoff   the alpha a texel of the picture is drawn from, when not the one of the recipe. The
#            panicles of the hairgrass were exported at 0.08 to keep their thinnest strokes: the
#            share of the picture over so low a cutoff grows with every smaller level of it (0.18
#            of the picture at full size, 0.46 at 27 px), and a patch of hairgrass forty meters
#            away closed into a solid sheet. At 0.3 the share holds (0.14 .. 0.16).
PLANTS = [
    {
        "name": "Tufts", "plant": "Tufts", "share": 0.45, "spacing": 1.08, "scale": (0.61, 1.23), "tone": (0.82, 0.8, 0.75),
        "root": (0.37, 0.4, 0.12), "tip": (0.39, 0.46, 0.12), "extra": (0.51, 0.5, 0.21), "extraShare": 0.24, "cover": 0.8,
    },
    {
        "name": "Meadow grass", "plant": "MeadowGrass", "share": 0.42, "spacing": 0.87, "scale": (0.62, 1.35), "tone": (0.68, 0.76, 1.1),
        "root": (0.45, 0.53, 0.14), "tip": (0.47, 0.57, 0.14), "extra": (0.56, 0.65, 0.31), "extraShare": 0.3, "cover": 0.75,
    },
    {
        "name": "Vernal grass", "plant": "Vernal", "share": 0.23, "spacing": 0.88, "scale": (1.05, 1.53), "tone": (0.8, 0.8, 0.8),
        "root": (0.5, 0.54, 0.22), "tip": (0.54, 0.59, 0.27), "extra": (0.68, 0.62, 0.42), "extraShare": 0.3, "cover": 0.45,
    },
    {
        "name": "Hairgrass", "plant": "Hairgrass", "share": 0.16, "spacing": 1.15, "scale": (1.1, 1.65), "tone": (0.86, 0.86, 0.86),
        "cutoff": 0.3,
        "root": (0.53, 0.55, 0.27), "tip": (0.54, 0.57, 0.29), "extra": (0.68, 0.58, 0.44), "extraShare": 0.5, "cover": 0.35,
    },
    {
        "name": "Daisies", "plant": "Daisy", "share": 0.08, "spacing": 1.3, "scale": (0.7, 1.0), "tone": (0.85, 0.85, 0.85),
        "root": (0.35, 0.38, 0.15), "tip": (0.45, 0.5, 0.29), "extra": (0.93, 0.93, 0.88), "extraShare": 0.08, "cover": 0.8,
    },
    {
        "name": "Buttercups", "plant": "Buttercup", "share": 0.08, "spacing": 1.0, "scale": (0.9, 1.3), "tone": (0.85, 0.85, 0.85),
        "root": (0.48, 0.52, 0.19), "tip": (0.47, 0.51, 0.23), "extra": (0.85, 0.71, 0.1), "extraShare": 0.3, "cover": 0.45,
    },
    {
        "name": "Clover", "plant": "Clover", "share": 0.1, "spacing": 1.0, "scale": (0.8, 1.15), "tone": (0.85, 0.85, 0.85),
        "root": (0.51, 0.55, 0.2), "tip": (0.5, 0.54, 0.24), "extra": (0.7, 0.48, 0.51), "extraShare": 0.25, "cover": 0.5,
    },
    {
        "name": "Bellflowers", "plant": "Bellflower", "share": 0.05, "spacing": 1.1, "scale": (0.9, 1.35), "tone": (0.85, 0.85, 0.85),
        "root": (0.42, 0.47, 0.18), "tip": (0.43, 0.47, 0.22), "extra": (0.64, 0.57, 0.77), "extraShare": 0.3, "cover": 0.3,
    },
    {
        "name": "Clary", "plant": "Clary", "share": 0.06, "spacing": 1.2, "scale": (0.9, 1.4), "tone": (0.85, 0.85, 0.85),
        "root": (0.47, 0.52, 0.25), "tip": (0.47, 0.48, 0.3), "extra": (0.46, 0.4, 0.62), "extraShare": 0.3, "cover": 0.45,
    },
    {
        "name": "Yarrow", "plant": "Yarrow", "share": 0.06, "spacing": 1.2, "scale": (0.9, 1.4), "tone": (0.85, 0.85, 0.85),
        "root": (0.54, 0.56, 0.25), "tip": (0.51, 0.53, 0.25), "extra": (0.82, 0.78, 0.67), "extraShare": 0.3, "cover": 0.4,
    },
    {
        "name": "Ferns", "plant": "Fern", "soilLayer": FOREST_FLOOR,
        "share": 0.36, "spacing": 1.06, "scale": (0.57, 1.37), "tone": (0.59, 0.62, 0.86), "castShadows": True,
        "root": (0.14, 0.22, 0.065), "tip": (0.32, 0.41, 0.14), "extra": (0.44, 0.53, 0.21), "extraShare": 0.16, "cover": 0.43,
    },
    {
        "name": "Bilberry", "plant": "Bilberry", "soilLayer": FOREST_FLOOR,
        "share": 0.5, "spacing": 0.76, "scale": (0.63, 1.34), "tone": (0.77, 0.78, 0.78), "castShadows": True,
        "root": (0.16, 0.23, 0.06), "tip": (0.32, 0.4, 0.14), "extra": (0.43, 0.47, 0.21), "extraShare": 0.14, "cover": 0.58,
    },
]


def toned(color, tone):
    """A color of a picture (sRGB) under a tone, which multiplies light."""
    def to_linear(value):
        return value / 12.92 if value <= 0.04045 else ((value + 0.055) / 1.055) ** 2.4
    def to_srgb(value):
        value = min(max(value, 0.0), 1.0)
        return value * 12.92 if value <= 0.0031308 else 1.055 * value ** (1.0 / 2.4) - 0.055
    return tuple(round(to_srgb(to_linear(channel) * share), 3) for channel, share in zip(color, tone))


def plant_layer(plant):
    """The grass layer of a plant. A plant without a soil grows in the meadow."""
    return {
        "name": plant["name"], "plant": plant["plant"], "soilLayer": plant.get("soilLayer", MEADOW), "spacing": plant["spacing"],
        "castShadows": plant.get("castShadows", False),
        "scaleMin": plant["scale"][0], "scaleMax": plant["scale"][1], "noiseCoverage": plant["share"],
        "grain": {
            "root": toned(plant["root"], plant["tone"]), "tip": toned(plant["tip"], plant["tone"]),
            "extra": toned(plant["extra"], plant["tone"]), "extraShare": plant["extraShare"],
            "coverage": plant["cover"], "brightness": 1.0,
        },
    }


def tone_material(plant):
    """Writes the tone of a plant (and its cutoff, when the table has one) into its material —
    the one the editor made at import."""
    path = os.path.join(MEADOW_PLANTS, plant["plant"], "grass.mat")
    with open(path) as source:
        material = json.load(source)
    wanted = {"baseColorFactor": {"x": plant["tone"][0], "y": plant["tone"][1], "z": plant["tone"][2], "w": 1.0}}
    if "cutoff" in plant:
        wanted["alphaCutoff"] = plant["cutoff"]
    changed = False
    for value in material["inputs"]:
        if value["name"] in wanted and value["value"] != wanted[value["name"]]:
            value["value"] = wanted[value["name"]]
            changed = True
    if changed:
        with open(path, "w") as out:
            json.dump(material, out, indent=4)


DRY_GRASS = {
    "name": "Dry grass", "soilLayer": MEADOW, "density": 0.16, "noiseCoverage": 0.19,
    "scaleMin": 0.34, "scaleMax": 0.70, "brownian": 1.65,
    "grain": {
        "root": (0.17, 0.19, 0.055), "tip": (0.64, 0.57, 0.27), "extra": (0.76, 0.67, 0.39),
        "extraShare": 0.32, "coverage": 0.54, "brightness": 0.8,
    },
}
# Shorter and closer together under the canopy. Both layers use the same model and material.
WOODLAND_TUFTS = dict(
    next(plant for plant in PLANTS if plant["plant"] == "Tufts"),
    name="Woodland tufts", soilLayer=FOREST_FLOOR, share=0.73, spacing=0.78, scale=(0.48, 0.94), cover=0.37,
)
# Layer ids seed the patches. Append new layers to keep the established plants in place.
GRASS = CARPET + [plant_layer(plant) for plant in PLANTS] + [DRY_GRASS, plant_layer(WOODLAND_TUFTS)]


def field(seed, wavelength, octaves, gain=0.5):
    """Value noise summed over octaves on the vertex grid: N rows of N numbers with the mean 0
    and the deviation 1. `wavelength` is the size of the largest features, m."""
    rows = [[0.0] * N for _ in range(N)]
    amplitude = 1.0
    for octave in range(octaves):
        step = wavelength / (2 ** octave)
        count = int(SIZE / step) + 3
        rng = random.Random(seed * 1009 + octave)
        lattice = [[rng.random() * 2.0 - 1.0 for _ in range(count)] for _ in range(count)]
        index = []
        weight = []
        for i in range(N):
            position = i * CELL / step
            cell = int(position)
            t = position - cell
            index.append(cell)
            weight.append(t * t * (3.0 - 2.0 * t))
        pairs = list(zip(index, weight))
        for z in range(N):
            near = lattice[index[z]]
            far = lattice[index[z] + 1]
            tz = weight[z]
            line = [a + (b - a) * tz for a, b in zip(near, far)]
            rows[z] = [
                value + amplitude * (line[ix] + (line[ix + 1] - line[ix]) * tx)
                for value, (ix, tx) in zip(rows[z], pairs)
            ]
        amplitude *= gain
    count = N * N
    mean = sum(sum(row) for row in rows) / count
    deviation = math.sqrt(sum(sum((value - mean) ** 2 for value in row) for row in rows) / count)
    return [[(value - mean) / deviation for value in row] for row in rows]


def smoothstep(low, high, value):
    t = min(max((value - low) / (high - low), 0.0), 1.0)
    return t * t * (3.0 - 2.0 * t)


def road_points():
    """The middle line of the road, every half a meter, in the meters of the terrain."""
    def across(along):
        return 150.0 * math.sin(along / 260.0 + 0.6) + 60.0 * math.sin(along / 97.0 + 2.0)
    shift = across(0.0) - 9.0  # the road passes nine meters from the middle of the map
    points = []
    along = -SIZE / 2
    while along <= SIZE / 2:
        points.append((along + SIZE / 2, across(along) - shift + SIZE / 2))
        along += 0.5
    return points


def distances(points, reach):
    """How far each vertex is from the nearest of the points, m; `reach` and more is `reach`."""
    grid = [[reach] * N for _ in range(N)]
    span = int(reach / CELL) + 1
    for x, z in points:
        cx = int(x / CELL + 0.5)
        cz = int(z / CELL + 0.5)
        for iz in range(max(cz - span, 0), min(cz + span, CELLS) + 1):
            row = grid[iz]
            for ix in range(max(cx - span, 0), min(cx + span, CELLS) + 1):
                distance = math.hypot(ix * CELL - x, iz * CELL - z)
                if distance < row[ix]:
                    row[ix] = distance
    return grid


def tree_models():
    """Species → the files of its models."""
    models = {}
    for species in SPECIES:
        paths = sorted(glob.glob(os.path.join(VEGETATION, species, "*.gltf")))
        if not paths:
            sys.exit("no models of %s in Assets/Vegetation: run Tools/make_trees.py" % species)
        models[species] = paths
    return models


def imported_id(path):
    """The asset id the editor gave a file at import."""
    meta = path + ".pmeta"
    if not os.path.isfile(meta):
        sys.exit("%s is not imported yet: open the project in the editor first" % os.path.relpath(path, PROJECT))
    with open(meta) as source:
        return json.load(source)["id"]


def meadow_model(plant):
    """The asset id of the model of a plant of Assets/Meadow."""
    found = sorted(glob.glob(os.path.join(MEADOW_PLANTS, plant, "*.gltf")))
    if not found:
        sys.exit("no model in Assets/Meadow/%s" % plant)
    return imported_id(found[0])


def write_json(path, value):
    with open(path, "w") as out:
        json.dump(value, out, indent=4)


def own_id(path, kind):
    """The id of a file this tool writes: the one its `.pmeta` has, or a new one written there —
    before the file, so that an editor that sees the file finds its id."""
    meta = path + ".pmeta"
    if os.path.isfile(meta):
        with open(meta) as source:
            return json.load(source)["id"]
    asset_id = zlib.crc32(os.path.relpath(path, PROJECT).encode()) or 1
    write_json(meta, {"id": asset_id, "type": kind})
    return asset_id


def recipe(species):
    """The recipe of a species: `<species>.veg` of VegetationLab."""
    found = glob.glob(os.path.join(VEGETATION, species, "*.veg"))
    if not found:
        sys.exit("no recipe of %s in Assets/Vegetation: run Tools/make_trees.py" % species)
    with open(found[0]) as source:
        return json.load(source)


def falling_leaf(shoot):
    """The length of a falling leaf, m: the mean of the leaf over the twig of the shoot, as
    VegetationLab sizes the leaves of the model."""
    return max(shoot["leafSize"] * (1.0 + shoot["leafTipScale"]) * 0.5, 0.005)


def crown_ball(gltf, model):
    """The ball the leaves leave a crown in: the box of the crown cards of the model, from
    FALL_LOWEST up — its middle, its horizontal and its vertical radius (the space of the model)."""
    low, high = None, None
    for primitive in gltf["meshes"][0]["primitives"]:
        if not gltf["materials"][primitive["material"]]["name"].startswith("crown"):
            continue
        accessor = gltf["accessors"][primitive["attributes"]["POSITION"]]
        low = accessor["min"] if low is None else [min(a, b) for a, b in zip(low, accessor["min"])]
        high = accessor["max"] if high is None else [max(a, b) for a, b in zip(high, accessor["max"])]
    if low is None:
        sys.exit("%s has no crown" % os.path.relpath(model, PROJECT))
    bottom = max(low[1], FALL_LOWEST)
    middle = ((low[0] + high[0]) * 0.5, (bottom + high[1]) * 0.5, (low[2] + high[2]) * 0.5)
    return middle, max(high[0] - low[0], high[2] - low[2]) * 0.5, max(high[1] - bottom, 0.2) * 0.5


def fall_material(species, leaf):
    """`fall.mat` of a species: the particle shader of the fall, the crown material of the species
    its parent — the year of the leaves is the crown's —, the length of a leaf its own."""
    path = os.path.join(VEGETATION, species, "fall.mat")
    asset_id = own_id(path, MATERIAL_KIND)
    write_json(path, {
        "shader": imported_id(LEAF_FALL_SHADER),
        "parent": imported_id(os.path.join(VEGETATION, species, "crown.mat")),
        "inputs": [{"name": "leafSize", "type": 0, "value": round(leaf, 4)}],
    })
    return asset_id


def tree_world(model, material, leaf, scale_max):
    """`<model>.world`: the model, and an emitter of falling leaves in the middle of its crown,
    stretched along its Y to the shape of the crown, its `emitRadius` the horizontal radius
    (leaf_fall.vert). The numbers follow from the crown: at the peak FALL_DENSITY leaves are in the
    air over its ground, and a leaf lives long enough to fall from the top of the largest tree of
    the layer to under the ground."""
    path = os.path.splitext(model)[0] + ".world"
    asset_id = own_id(path, WORLD_KIND)
    stem = os.path.splitext(os.path.basename(model))[0]
    with open(model) as source:
        gltf = json.load(source)
    primitives = gltf["meshes"][0]["primitives"]
    (x, y, z), radius, half = crown_ball(gltf, model)
    top = (y + half) * scale_max
    lifetime = math.ceil((top + FALL_SINK) / FALL_SLOWEST * 2.0) / 2.0
    rate = FALL_DENSITY * math.pi * radius * radius * 1.2 / (y + FALL_SINK)  # at the mean speed, 1.2 m/s
    cap = int(math.ceil(rate * lifetime * 1.05))
    reach = math.hypot(top + FALL_SINK, (radius + 1.0) * scale_max + FALL_DRIFT)
    draw_distance = FALL_RANGE * leaf * 1.25 * scale_max + radius * scale_max + FALL_DRIFT

    def entity_id(name):
        return zlib.crc32(("%s/%s" % (stem, name)).encode()) or 1

    def transform(position=(0.0, 0.0, 0.0), scale=(1.0, 1.0, 1.0)):
        return {
            "position": {"x": position[0], "y": position[1], "z": position[2]},
            "rotation": {"x": 0.0, "y": 0.0, "z": 0.0, "w": 1.0},
            "scale": {"x": scale[0], "y": scale[1], "z": scale[2]},
        }

    root, node, fall = entity_id("root"), entity_id("model"), entity_id("fall")
    parts = [entity_id("part %d" % index) for index in range(len(primitives))]
    entities = [
        {"id": root, "relationshipComponent": {"parent": 0, "children": [node, fall]},
         "tagComponent": {"tag": stem}, "transformComponent": transform()},
        {"id": node, "relationshipComponent": {"parent": root, "children": parts},
         "tagComponent": {"tag": stem}, "transformComponent": transform()},
    ]
    for index, part in enumerate(parts):
        entities.append({
            "id": part, "relationshipComponent": {"parent": node, "children": []},
            "tagComponent": {"tag": gltf["materials"][primitives[index]["material"]]["name"]},
            "transformComponent": transform(),
            "importedSubmeshComponent": {
                "importedMesh": imported_id(model), "overrideMaterial": 0, "submeshIndex": 0, "primitiveIndex": index,
            },
        })
    entities.append({
        "id": fall, "relationshipComponent": {"parent": root, "children": []},
        "tagComponent": {"tag": "Leaf Fall"},
        "transformComponent": transform((x, y, z), (1.0, half / radius, 1.0)),
        "particleEmitterComponent": {
            "playing": True, "rate": round(rate, 3), "lifetime": lifetime, "lifetimeVariation": 0.0,
            "speed": 0.0, "speedVariation": 0.0, "spreadDegrees": 0.0, "gravity": [0.0, 0.0, 0.0],
            "startSize": round(leaf, 4), "endSize": round(leaf, 4),
            "startColor": {"x": 1.0, "y": 1.0, "z": 1.0, "w": 1.0}, "endColor": {"x": 1.0, "y": 1.0, "z": 1.0, "w": 1.0},
            "maxParticles": cap, "material": material, "worldSpace": True, "emitRadius": round(radius, 3),
            "turbulence": 0.0, "world": 0, "orientation": 2, "spinDegrees": 0.0,
            "reach": round(reach, 2), "drawDistance": round(draw_distance, 1),
        },
    })
    write_json(path, {"entities": entities})
    return asset_id


def choose(rng, shares):
    pick = rng.random() * sum(shares.values())
    for name, share in shares.items():
        pick -= share
        if pick < 0.0:
            return name
    return name


def reserve(occupied, x, z, radius):
    """Keep room for a plant in the local grid. A second grid lets shrubs grow under trees."""
    bx, bz = int(x / 10.0), int(z / 10.0)
    for nz in (bz - 1, bz, bz + 1):
        for nx in (bx - 1, bx, bx + 1):
            for ox, oz, other in occupied.get((nx, nz), ()):
                if (x - ox) ** 2 + (z - oz) ** 2 < (radius + other) ** 2:
                    return False
    occupied.setdefault((bx, bz), []).append((x, z, radius))
    return True


def plant_understory(trees, models, layer_ids, forest, folds, bumps, road):
    """A separate pass and random stream so the mature forest keeps its places.
    Seed a patch at its tallest plant, then scatter smaller companions around it."""
    rng = random.Random(SEED + 6)
    occupied = {}

    for x, z, _, scale, _ in trees:
        reserve(occupied, x, z, 1.2 * scale)  # leave the trunk free, grow under the crown

    for _ in range(int(SIZE * SIZE / (11.0 * 11.0))):
        x, z = rng.uniform(12, SIZE - 12), rng.uniform(12, SIZE - 12)
        ix, iz = round(x / CELL), round(z / CELL)
        wood = forest[iz][ix] - FOREST
        edge = 1.0 - smoothstep(0.04, 0.26, abs(wood))
        verge = 1.0 - smoothstep(ROAD_CLEARING, VERGE, road[iz][ix])
        hollow = -0.65 * folds[iz][ix] - 0.35 * bumps[iz][ix]
        chance = 0.04 + 0.63 * edge + 0.66 * verge + 0.12 * smoothstep(0.55, 1.4, hollow)
        if rng.random() >= chance:
            continue
        # Willows in low folds, hazel in the shade. Juniper takes over from hawthorn on dry ridges.
        wet = smoothstep(0.3, 1.25, hollow)
        shade = smoothstep(-0.35, 0.2, wood)
        dry = smoothstep(0.25, 1.25, -hollow)
        shrubs = {
            "Hazel": 0.16 + 2.0 * shade,
            "Hawthorn": (1.0 - dry) * (1.0 - shade),
            "Juniper": dry * (1.0 - shade),
            "Willow": 1.9 * wet * (1.0 - shade),
        }
        shrub = choose(rng, shrubs)
        rowan = rng.random() < 0.04 + 0.33 * edge + 0.31 * verge
        spread = rng.uniform(1.6, 4.2)
        for index in range(rng.randint(2, 10)):
            px = x if index == 0 else rng.gauss(x, spread)
            pz = z if index == 0 else rng.gauss(z, spread)
            if not (4.0 < px < SIZE - 4.0 and 4.0 < pz < SIZE - 4.0):
                continue
            if math.hypot(px - SIZE / 2, pz - SIZE / 2) < 6.0:
                continue
            species = "Rowan" if index == 0 and rowan else shrub
            if index and rng.random() < 0.35:
                species = choose(rng, shrubs)
            low, high = UNDERSTORY[species]["scale"]
            scale = rng.uniform(low, high) if index else rng.uniform((low + high) / 2, high)
            radius = scale * UNDERSTORY[species]["room"]
            if road[round(pz / CELL)][round(px / CELL)] < ROAD_HALF_WIDTH + CELL + radius:
                continue
            if not reserve(occupied, px, pz, radius):
                continue
            layer = layer_ids[(species, rng.randrange(len(models[species])))]
            trees.append((px, pz, rng.random() * 2.0 * math.pi, scale, layer))


def plant_field_oaks(trees, models, layer_ids, forest, road):
    """A wide, low crown needs a clearing of its own. Try the roadside landmark first."""
    rng = random.Random(SEED + 7)
    oak = SPECIES["FieldOak"]
    first = len(trees)
    for attempt in range(1 + int(SIZE * SIZE / (130.0 * 130.0))):
        if attempt == 0:
            x, z, yaw, scale, number = ROADSIDE_OAK
            x, z = x + SIZE / 2, z + SIZE / 2
        else:
            x, z = rng.uniform(15, SIZE - 15), rng.uniform(15, SIZE - 15)
            if math.hypot(x - SIZE / 2, z - SIZE / 2) < 100.0:
                continue
            yaw = rng.random() * 2.0 * math.pi
            scale = rng.uniform(*oak["scale"])
            number = rng.randrange(len(models["FieldOak"]))
        ix, iz = round(x / CELL), round(z / CELL)
        if forest[iz][ix] > FOREST - 0.25 or road[iz][ix] < VERGE:
            continue
        if any(math.hypot(x - ox, z - oz) < 75.0 for ox, oz, *_ in trees[first:]):
            continue
        room = oak["room"] * scale
        if any(math.hypot(x - ox, z - oz) < room + 2.0 * s for ox, oz, _, s, _ in trees):
            continue
        trees.append((x, z, yaw, scale, layer_ids[("FieldOak", number)]))


def leaf_fall_worlds(species, paths):
    """Keep the emitters in step with the exported crowns. Shrubs shed on their cards alone."""
    plant = recipe(species)
    if species in SHRUBS or not plant["season"].get("deciduous"):
        return {}
    leaf = falling_leaf(plant["shoot"])
    material = fall_material(species, leaf)
    return {path: tree_world(path, material, leaf, SPECIES[species]["scale"][1]) for path in paths}


def main():
    if len(sys.argv) > 1:
        if sys.argv[1] != "--leaf-fall" or any(name not in SPECIES for name in sys.argv[2:]):
            sys.exit("usage: make_terrain.py [--leaf-fall [species ...]]")
        models = tree_models()
        for species in sys.argv[2:] or models:
            worlds = leaf_fall_worlds(species, models[species])
            if worlds:
                print("%s: fitted %d leaf emitters" % (species, len(worlds)))
        return

    models = tree_models()

    # The relief: large hills, the folds on them, the unevenness of a meadow.
    hills = field(SEED, 820.0, 3)
    folds = field(SEED + 1, 210.0, 3)
    bumps = field(SEED + 2, 46.0, 3)
    heights = [
        [15.0 * a + 3.0 * b + 0.3 * c for a, b, c in zip(row_a, row_b, row_c)]
        for row_a, row_b, row_c in zip(hills, folds, bumps)
    ]
    lift = START_HEIGHT - heights[MIDDLE][MIDDLE]
    heights = [[value + lift for value in row] for row in heights]

    # Where the forest is: its own field, more of it on the hills, none around the middle of the
    # map — the place of the camera is a meadow whatever the seed.
    forest = field(SEED + 3, 420.0, 3)
    for z in range(N):
        dz = (z - MIDDLE) * CELL
        hill_row = hills[z]
        row = forest[z]
        forest[z] = [
            0.8 * value + 0.35 * hill - 2.0 * (1.0 - smoothstep(70.0, 170.0, math.hypot((x - MIDDLE) * CELL, dz)))
            for x, (value, hill) in enumerate(zip(row, hill_row))
        ]
    stands = field(SEED + 4, 300.0, 2)  # conifers where it is high, broadleaved trees where it is low
    groves = field(SEED + 5, 70.0, 2)  # the groups of trees in the open

    road = distances(road_points(), VERGE)

    # The ground layers: at a vertex the shares of the four, 255 in sum. A share between 0 and 1
    # is what puts an edge between two vertices: the road gets the share of a vertex's square it
    # covers, so its sides are straight lines and not the steps of the grid; the engine draws
    # the edge itself sharp.
    layers = bytearray(N * N * 4)
    gentle = math.tan(math.radians(22.0)) * 2.0 * CELL
    steep = math.tan(math.radians(30.0)) * 2.0 * CELL
    forest_ground = 0.0
    for z in range(N):
        above = heights[min(z + 1, CELLS)]
        below = heights[max(z - 1, 0)]
        here = heights[z]
        forest_row = forest[z]
        road_row = road[z]
        base = z * N * 4
        for x in range(N):
            gravel = min(max((ROAD_HALF_WIDTH - road_row[x]) / CELL + 0.5, 0.0), 1.0)
            rest = 1.0 - gravel
            slope = math.hypot(here[min(x + 1, CELLS)] - here[max(x - 1, 0)], above[x] - below[x])
            dirt = rest * smoothstep(gentle, steep, slope)
            rest -= dirt
            floor = rest * smoothstep(FOREST - 0.03, FOREST + 0.07, forest_row[x])
            forest_ground += floor
            shares = [0, 0, 0, 0]
            shares[FOREST_FLOOR - 1] = int(floor * 255.0 + 0.5)
            shares[DIRT - 1] = int(dirt * 255.0 + 0.5)
            shares[GRAVEL - 1] = int(gravel * 255.0 + 0.5)
            shares[MEADOW - 1] = max(255 - sum(shares), 0)
            shares[shares.index(max(shares))] += 255 - sum(shares)  # the rounding, when the meadow has nothing to give
            layers[base + x * 4:base + x * 4 + 4] = bytes(shares)

    # The trees: candidates on a jittered grid, each takes its place when nothing stands too close.
    rng = random.Random(SEED)
    layer_ids = {}
    tree_layers = []
    for species, paths in models.items():
        worlds = leaf_fall_worlds(species, paths)
        for number, path in enumerate(paths):
            layer_ids[(species, number)] = len(tree_layers) + 1
            world = worlds.get(path, 0)
            tree_layers.append({
                "id": len(tree_layers) + 1, "name": "%s %d" % (species, number + 1), "enabled": True,
                "mesh": 0 if world else imported_id(path), "meshMaterial": 0, "world": world, "imposter": True,
                "canopyDensity": SPECIES[species]["canopy"],
                "scaleMin": SPECIES[species]["scale"][0], "scaleMax": SPECIES[species]["scale"][1],
            })
    trees = []
    counts = dict.fromkeys(CANOPY, 0)
    taken = {}
    step = 3.2
    for gz in range(int(SIZE / step)):
        for gx in range(int(SIZE / step)):
            x = (gx + rng.random()) * step
            z = (gz + rng.random()) * step
            if not (8.0 < x < SIZE - 8.0 and 8.0 < z < SIZE - 8.0):
                continue
            ix = int(x / CELL + 0.5)
            iz = int(z / CELL + 0.5)
            if road[iz][ix] < ROAD_CLEARING:
                continue
            wood = forest[iz][ix]
            size = 1.0
            spread = 1.0
            if wood > FOREST - 0.02:
                chance = smoothstep(FOREST - 0.02, FOREST + 0.12, wood)
                if wood < FOREST + 0.06:
                    stand = "edge"
                    size = 0.85
                else:
                    kind = 0.8 * stands[iz][ix] + 0.45 * hills[iz][ix]
                    stand = "conifer" if kind > 0.3 else "broadleaved" if kind < -0.3 else "mixed"
            elif wood < FOREST - 0.2 and groves[iz][ix] > 1.7:
                chance, stand, spread = 0.45, "open", 1.25
            else:
                chance, stand, spread = 0.0012, "open", 1.25
            if rng.random() > chance:
                continue
            species = choose(rng, STANDS[stand])
            room = SPECIES[species]["room"] * spread
            if not reserve(taken, x, z, room):
                continue
            low, high = SPECIES[species]["scale"]
            scale = (low + (high - low) * rng.random()) * size
            number = rng.randrange(len(models[species]))
            trees.append((x, z, rng.random() * 2.0 * math.pi, scale, layer_ids[(species, number)]))
            counts[species] += 1

    mature = len(trees)
    plant_understory(trees, models, layer_ids, forest, folds, bumps, road)
    understory = len(trees) - mature
    plant_field_oaks(trees, models, layer_ids, forest, road)

    def color(value):
        return {"x": value[0], "y": value[1], "z": value[2], "w": 1.0}

    def grain(value):
        return {
            "root": color(value["root"]), "tip": color(value["tip"]), "extra": color(value["extra"]),
            "extraShare": value["extraShare"], "coverage": value["coverage"], "brightness": value["brightness"],
        }

    for plant in PLANTS:
        tone_material(plant)

    flora = {
        "grass": [
            {
                "id": number + 1, "name": layer["name"], "enabled": True, "kind": 1 if "plant" in layer else 0,
                "placement": 0, "maskChannel": 0,
                "density": layer.get("density", 1.0), "spacing": layer.get("spacing", 0.3), "soilLayer": layer["soilLayer"],
                "minHeight": -1000.0, "maxHeight": 1000.0, "maxSlopeDeg": 40.0,
                "noiseCoverage": layer["noiseCoverage"], "scaleMin": layer["scaleMin"],
                "scaleMax": layer["scaleMax"], "windInfluence": 1.0, "brownian": layer.get("brownian", 1.0),
                "mesh": meadow_model(layer["plant"]) if "plant" in layer else 0, "meshMaterial": 0,
                "castShadows": layer.get("castShadows", False), "grain": grain(layer["grain"]),
            }
            for number, layer in enumerate(GRASS)
        ],
        "trees": tree_layers,
    }
    grass_points = []  # (x, z, yaw, scale, the id of a grass layer placed by points)

    os.makedirs(os.path.dirname(TERRAIN), exist_ok=True)
    raw = array.array("H", (
        min(max(int(round((value + 64.0) * 64.0)), 0), 65535) for row in heights for value in row
    ))
    if sys.byteorder != "little":
        raw.byteswap()
    flora_nodes = (CELLS >> FLORA_SHIFT) + 1
    blob = json.dumps(flora).encode()
    with open(TERRAIN, "wb") as out:
        out.write(struct.pack("<II", 0x4E525450, 8))  # 'PTRN', the version
        out.write(struct.pack("<IIfBB", CELLS, CELLS, CELL, LAYER_SHIFT, FLORA_SHIFT))
        out.write(raw.tobytes())
        out.write(bytes(layers))
        out.write(bytes(flora_nodes * flora_nodes * 4))
        out.write(struct.pack("<I", len(blob)))
        out.write(blob)
        for points in (trees, grass_points):
            out.write(struct.pack("<I", len(points)))
            for point in points:
                out.write(struct.pack("<ffffI", *point))
    meta = TERRAIN + ".pmeta"
    if not os.path.isfile(meta):
        with open(meta, "w") as out:
            json.dump({"id": TERRAIN_ID, "type": TERRAIN_KIND}, out, indent=4)

    lowest = min(min(row) for row in heights)
    highest = max(max(row) for row in heights)
    share = forest_ground / (N * N)
    print("land %.0f x %.0f m, heights %.1f .. %.1f m, forest %.0f%%" % (SIZE, SIZE, lowest, highest, share * 100.0))
    print("%d trees: %s" % (mature, ", ".join("%s %d" % item for item in counts.items())))
    print("%d understory plants and %d field oaks" % (understory, len(trees) - mature - understory))
    print("%s, %.1f MB" % (os.path.relpath(TERRAIN, PROJECT), os.path.getsize(TERRAIN) / 1.0e6))


if __name__ == "__main__":
    main()
