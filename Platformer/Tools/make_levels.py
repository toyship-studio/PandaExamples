#!/usr/bin/env python3
"""The worlds of the game: the menu and the chapters.

    python3 -I Tools/make_levels.py

writes Assets/menu.world and Assets/Levels/level<N>.world from the tables below. A chapter is told
as what stands on what: platforms by their left end, their top and their width; coins, creatures
and fires by where they are on a platform. The tool gives every entity what its script needs —
the stretch a creature keeps to is the platform it stands on — so a chapter cannot be laid out
wrong in the ways that matter: nothing stands in the air and nothing walks off a ledge.

It reads the ids of the textures and the font from their sidecars and the ids of the script
fields from .Panda/scripts-manifest.json: the scripts are built (and the project opened) before it
runs. After it, Reload.

How far the knight jumps (Scripts/Platformer/src/Player.cpp): 3.7 up and about 6.5 along. A
chapter keeps a step up under 2.6 and a gap under 4.5, so every jump has room for a mistake.
"""
import json
import os
import zlib

HERE = os.path.dirname(os.path.abspath(__file__))
PROJECT = os.path.join(HERE, "..")
ASSETS = os.path.join(PROJECT, "Assets")

VIEW_HEIGHT = 15.0  # what the camera shows, top to bottom
KNIGHT_HALF = (0.35, 1.25)  # the box of the knight: Player::HALF_WIDTH, HALF_HEIGHT
NIGHT = (0.60, 0.63, 0.84, 1.0)  # the far wood is drawn through the dusk
DUSK = (0.44, 0.46, 0.68, 1.0)   # and the sky over it is darker still

# The layers of the far wood: the picture, the middle of it, how deep it lies, its size and the
# share of the way of the camera it goes along (1 — with the camera).
LAYERS = [
    ("Background/layer2.png", 9.1, -10.0, (40.0, 22.0), 0.2),
    ("Background/layer3.png", 8.6, -15.0, (40.0, 22.0), 0.5),
    ("Background/layer4.png", 7.3, -17.0, (40.0, 22.0), 0.6),
    ("Background/layer5.png", 6.2, -20.0, (40.0, 22.0), 0.7),
    ("Background/layer6.png", 3.0, -30.0, (40.0, 12.0), 0.8),
    ("Background/layer7.png", 3.0, -40.0, (40.0, 19.0), 0.9),
]
SKY = ("Background/layer8.png", (0.0, 5.0, -60.0), (56.0, 22.0))  # goes with the camera: its child
# The dark of the forest floor under the layers: plain color.
FLOORS = [((0.07, 0.15, 0.10, 1.0), -7.2, -15.0, 0.5), ((0.09, 0.22, 0.13, 1.0), -6.1, -9.0, 0.2)]

# kind: the picture, the size of the sprite, the box of the sensor (half sizes), then the fields of Mob.
CREATURES = {
    "treant": dict(sprite="Sprites/treant.png", size=(2.4, 2.4), box=(0.75, 1.0), kind=0, speed=1.5, chaseSpeed=2.7, sight=7.0, health=2),
    "scarecrow": dict(sprite="Sprites/scarecrow.png", size=(1.6, 2.2), box=(0.5, 0.95), kind=1, speed=0.0, chaseSpeed=5.6, sight=5.0, health=1),
}

# A chapter: platforms as (left, top, width); the rest stands on a platform by its number (from 0)
# and by how far from its left end. Coins: (platform, from, to, count) lies them in a row over it,
# ("arc", platformA, platformB, count) hangs them over the gap between two.
CHAPTERS = [
    dict(  # I. The Edge of the Wood: what a jump is, what a coin, a creature and a fire are.
        platforms=[(-3, 0.0, 10), (10.5, 0.8, 5), (19, 0.0, 9), (31, 1.6, 6), (40.5, 0.4, 9), (53, 2.2, 4), (60, 3.6, 4), (67, 1.4, 11)],
        start=(0, 2.0),
        coins=[(0, 5.5, 8.5, 3), ("arc", 0, 1, 3), (2, 2.0, 7.0, 4), ("arc", 2, 3, 3), (4, 1.5, 3.5, 2), ("arc", 5, 6, 2), (7, 2.0, 5.0, 3)],
        creatures=[("treant", 2, 5.0), ("scarecrow", 4, 7.2), ("treant", 7, 5.5)],
        fires=[(3, 3.0)],
        gate=(7, 9.6),
    ),
    dict(  # II. The Old Trail: up and down, and creatures where the way is narrow.
        platforms=[(-3, 0.0, 8), (8.5, 1.8, 4), (15.5, 3.6, 4), (22.5, 2.0, 8), (33.5, 0.2, 5), (41.5, 1.8, 4), (48.5, 3.6, 7),
                   (58.5, 5.2, 4), (65.5, 3.2, 8), (76.5, 1.4, 5), (84.5, 2.8, 10)],
        start=(0, 2.0),
        coins=[("arc", 0, 1, 2), ("arc", 1, 2, 2), (3, 1.0, 7.0, 5), ("arc", 3, 4, 3), (4, 0.6, 1.4, 2), ("arc", 5, 6, 2), (6, 1.0, 6.0, 4),
               ("arc", 6, 7, 2), ("arc", 8, 9, 3), (10, 2.0, 6.0, 4)],
        creatures=[("treant", 3, 4.0), ("scarecrow", 6, 5.6), ("treant", 8, 4.0), ("scarecrow", 10, 6.5)],
        fires=[(4, 2.5), (7, 2.0)],
        gate=(10, 8.6),
    ),
    dict(  # III. The Heart of the Wood: short footholds, long rows of creatures.
        platforms=[(-3, 0.0, 7), (7.5, 1.6, 3), (14, 3.2, 3), (20.5, 4.8, 6), (30, 3.0, 3), (36.5, 1.2, 9), (49, 2.8, 3), (55.5, 4.4, 3),
                   (62, 6.0, 8), (73.5, 4.0, 3), (80, 2.0, 10), (93.5, 3.6, 3), (100, 5.2, 3), (106.5, 3.4, 12)],
        start=(0, 2.0),
        coins=[("arc", 0, 1, 2), ("arc", 1, 2, 2), (3, 1.0, 5.0, 4), ("arc", 3, 4, 2), (5, 1.5, 7.5, 5), ("arc", 6, 7, 2), (8, 1.0, 7.0, 5),
               ("arc", 8, 9, 2), (10, 1.5, 8.5, 5), ("arc", 11, 12, 2), (13, 2.0, 7.0, 4)],
        creatures=[("scarecrow", 3, 4.8), ("treant", 5, 3.0), ("scarecrow", 5, 7.6), ("treant", 8, 4.5), ("treant", 10, 3.0),
                   ("scarecrow", 10, 7.5), ("treant", 13, 6.0)],
        fires=[(4, 1.5), (7, 1.5), (9, 1.5), (12, 1.5)],
        gate=(13, 10.6),
    ),
]

FIELD_TYPES = {"integer": 0, "float": 1, "entity": 2, "texture": 3, "material": 4, "world": 5, "font": 6, "mesh": 7, "asset": 8}


def asset_id(relative):
    with open(os.path.join(ASSETS, relative + ".pmeta")) as f:
        return json.load(f)["id"]


def world_id(relative):
    """The id of a world file; a world that is new gets its sidecar here, so the others can name it."""
    path = os.path.join(ASSETS, relative + ".pmeta")
    if not os.path.isfile(path):
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w") as f:
            json.dump({"id": zlib.crc32(("Platformer/" + relative).encode()) or 1, "type": 7}, f, indent=4)
            f.write("\n")
    return asset_id(relative)


def load_manifest():
    path = os.path.join(PROJECT, ".Panda", "scripts-manifest.json")
    if not os.path.isfile(path):
        raise SystemExit("No .Panda/scripts-manifest.json: build the scripts of the project first.")
    with open(path) as f:
        return {script["name"]: script["scriptFields"] for script in json.load(f)["scripts"]}


MANIFEST = load_manifest()


def script(name, **values):
    """A script with every field of its class, in the order of the manifest."""
    fields = []
    for field in MANIFEST[name]:
        if field["name"] not in values:
            raise SystemExit("%s.%s has no value" % (name, field["name"]))
        fields.append({"name": field["name"], "fieldId": field["fieldId"], "type": FIELD_TYPES[field["type"]], "value": values[field["name"]]})
    unknown = set(values) - {field["name"] for field in MANIFEST[name]}
    if unknown:
        raise SystemExit("%s has no fields %s" % (name, sorted(unknown)))
    return {"name": name, "scriptFields": fields}


def root_entity(relative):
    """The root of a world file: a world has one, and under it any number of entities. Named after
    the file, at the origin; its id is made of the name, the others' ids do not count it."""
    stem = os.path.splitext(os.path.basename(relative))[0]
    name = stem[:1].upper() + stem[1:]
    number = 2166136261
    for byte in ("root:" + name).encode("utf-8"):
        number = ((number ^ byte) * 16777619) & 0xFFFFFFFF
    return {
        "id": number or 1,
        "relationshipComponent": {"parent": 0, "children": []},
        "tagComponent": {"tag": name},
        "transformComponent": {
            "position": {"x": 0.0, "y": 0.0, "z": 0.0},
            "rotation": {"x": 0.0, "y": 0.0, "z": 0.0, "w": 1.0},
            "scale": {"x": 1.0, "y": 1.0, "z": 1.0},
        },
        "scriptListComponent": {"scripts": []},
    }


class World:
    def __init__(self, name):
        self.name = name
        self.entities = []
        self.taken = set()
        self.root = None  # made by write: its file names it

    def entity(self, tag, position, scale=(1.0, 1.0), parent=None, turn=None, **components):
        number = zlib.crc32(("%s/%s/%d" % (self.name, tag, len(self.entities))).encode()) or 1
        while number in self.taken:
            number = (number * 1664525 + 1013904223) & 0xFFFFFFFF or 1
        self.taken.add(number)
        scripts = components.pop("scripts", [])
        entity = {
            "id": number,
            "relationshipComponent": {"parent": parent["id"] if parent else None, "children": []},
            "tagComponent": {"tag": tag},
            "transformComponent": {
                "position": {"x": float(position[0]), "y": float(position[1]), "z": float(position[2])},
                "rotation": turn or {"x": 0.0, "y": 0.0, "z": 0.0, "w": 1.0},
                "scale": {"x": float(scale[0]), "y": float(scale[1]), "z": 1.0},
            },
        }
        entity.update(components)
        entity["scriptListComponent"] = {"scripts": scripts}
        if parent:
            parent["relationshipComponent"]["children"].append(number)
        self.entities.append(entity)
        return entity

    def write(self, relative):
        # What stands at the top stands under the root of the world.
        root = root_entity(relative)
        for entity in self.entities:
            if entity["relationshipComponent"]["parent"] is None:
                entity["relationshipComponent"]["parent"] = root["id"]
                root["relationshipComponent"]["children"].append(entity["id"])
        path = os.path.join(ASSETS, relative)
        os.makedirs(os.path.dirname(path), exist_ok=True)
        with open(path, "w", encoding="utf-8") as f:
            json.dump({"entities": [root] + self.entities}, f, indent=4)
        world_id(relative)
        print("%s: %d entities" % (relative, len(self.entities) + 1))


def sprite(texture=None, color=(1.0, 1.0, 1.0, 1.0), cols=1):
    return {"color": {"x": color[0], "y": color[1], "z": color[2], "w": color[3]}, "cols": cols, "rows": 1, "index": 0, "material": 0,
            "texture": asset_id(texture) if texture else 0}


def body(kind):
    return {"type": {"static": 0, "dynamic": 1, "kinematic": 2}[kind], "fixedRotation": True}


def box(half_width, half_height, sensor=False, friction=0.5):
    return {"isSensor": sensor, "offset": {"x": 0.0, "y": 0.0}, "size": {"x": half_width, "y": half_height},
            "density": 1.0, "friction": friction, "restitution": 0.0}


def camera(world, position):
    entity = world.entity("Camera", (position[0], position[1], 10.0), cameraComponent={
        "isMain": True, "camera": {"projectionType": 1, "fieldOfView": 70.0, "orthoSize": VIEW_HEIGHT, "zNear": 0.1, "zFar": 1000.0}})
    picture, place, size = SKY
    world.entity("Sky", place, size, parent=entity, spriteRendererComponent=sprite(picture, DUSK))
    return entity


def far_wood(world, eye, left, right):
    """The layers of the wood behind a stretch of the world, and the dark under them."""
    group = world.entity("Background", (0.0, 0.0, 0.0))
    for picture, y, z, size, speed in LAYERS:
        x = left - 45.0
        while x < right + 45.0 + size[0]:
            world.entity("Wood", (x, y, z), size, parent=group, spriteRendererComponent=sprite(picture, NIGHT),
                         scripts=[script("Parallax", target=eye["id"], speed=speed)])
            x += size[0] - 0.2  # a hair of overlap: no seam between two pictures
    for color, y, z, speed in FLOORS:
        world.entity("Floor", ((left + right) / 2, y, z), (right - left + 260.0, 10.0), parent=group,
                     spriteRendererComponent=sprite(None, color), scripts=[script("Parallax", target=eye["id"], speed=speed)])


GROUND_THICK = 1.6  # a platform is this thick: the piece of turf it is drawn with is 4.5 by 1.6
GROUND_PIECE = 4.5


def platform(world, group, left, top, width):
    """A box to stand on, as wide and as thick as the scale of its entity (Player::onTheGround reads
    it), drawn with pieces of turf side by side: the picture is not stretched over a long one."""
    entity = world.entity("Ground", (left + width / 2.0, top - GROUND_THICK / 2.0, 0.0), (width, GROUND_THICK), parent=group,
                          rigidbody2dComponent=body("static"), boxCollider2dComponent=box(0.5, 0.5))
    pieces = max(1, round(width / GROUND_PIECE))
    for i in range(pieces):
        # In the space of the platform, which is one unit wide; a hair of overlap closes the seams.
        world.entity("Turf", ((i + 0.5) / pieces - 0.5, 0.0, 0.01 * (i % 2)), (1.05 / pieces, 1.0), parent=entity,
                     spriteRendererComponent=sprite("Sprites/ground.png"))
    return entity


def fire(world, x, top, lit):
    entity = world.entity("Bonfire", (x, top + 1.5, 0.25), rigidbody2dComponent=body("static"), boxCollider2dComponent=box(0.8, 1.5, sensor=True))
    flames = world.entity("Sprite", (0.0, 0.0, 0.0), (1.6, 3.2), parent=entity, spriteRendererComponent=sprite("Sprites/bonfire.png", cols=6))
    entity["scriptListComponent"]["scripts"].append(script("Bonfire", sprite=flames["id"], flames=asset_id("Sprites/bonfire.png"), lit=1 if lit else 0))
    return entity


def knight_sprite(world, parent):
    return world.entity("Sprite", (0.0, 0.0, 0.0), (7.0, 2.5), parent=parent, spriteRendererComponent=sprite("Sprites/knight_rest.png", cols=3))


def chapter(index, layout, worlds, font):
    world = World("level%d" % (index + 1))
    platforms = layout["platforms"]
    left = min(p[0] for p in platforms)
    right = max(p[0] + p[2] for p in platforms)
    low = min(p[1] for p in platforms)

    def on(number, along):
        p = platforms[number]
        if not 0.0 <= along <= p[2]:
            raise SystemExit("chapter %d: %.1f is off the platform %d" % (index + 1, along, number))
        return p[0] + along, p[1]

    # To look at a place of a chapter without walking to it: PLATFORMER_START="2:7:8.5" puts the
    # knight of chapter 2 on its platform 7, 8.5 from its left end ("2:7:8.5:4" — four units above
    # it: he comes down on what stands there). Run the tool again without it.
    at = os.environ.get("PLATFORMER_START", "").split(":")
    drop = 0.0
    if len(at) >= 3 and int(at[0]) == index + 1:
        layout = dict(layout, start=(int(at[1]), float(at[2])))
        drop = float(at[3]) if len(at) > 3 else 0.0
    start_x, start_top = on(layout["start"][0], layout["start"][1])
    # Where the knight comes back to, nothing waits for him: a creature has its platform to itself.
    haunted = {number for _, number, _ in layout["creatures"]}
    for number in [layout["start"][0]] + [f[0] for f in layout["fires"]]:
        if number in haunted and len(at) < 3:
            raise SystemExit("chapter %d: the platform %d has a creature and a place to come back to" % (index + 1, number))
    start = (start_x, start_top + KNIGHT_HALF[1] + 0.05 + drop, 0.4)
    eye = camera(world, (max(start[0], left + 13.0), max(start[1] + VIEW_HEIGHT * 0.12, low + 4.5)))

    knight = world.entity("Player", start, rigidbody2dComponent=body("dynamic"), boxCollider2dComponent=box(*KNIGHT_HALF, friction=0.0))
    figure = knight_sprite(world, knight)
    knight["scriptListComponent"]["scripts"].append(script(
        "Player", sprite=figure["id"], run=asset_id("Sprites/knight_run.png"), rest=asset_id("Sprites/knight_rest.png"),
        jump=asset_id("Sprites/knight_jump.png"), speed=7.0, jumpSpeed=14.0))
    eye["scriptListComponent"]["scripts"].append(script(
        "FollowCamera", target=knight["id"], minX=left - 6.0, maxX=right + 6.0, minY=low + 4.5, viewHeight=VIEW_HEIGHT))

    world.entity("Director", (0.0, 0.0, 0.0), scripts=[script(
        "LevelDirector", level=index, player=knight["id"], thisWorld=worlds[index], nextWorld=worlds[index + 1] if index + 1 < len(worlds) else 0,
        menuWorld=world_id("menu.world"), titleFont=font)])

    far_wood(world, eye, left, right)
    ground = world.entity("Platforms", (0.0, 0.0, 0.0))
    for p in platforms:
        platform(world, ground, *p)

    coins = world.entity("Coins", (0.0, 0.0, 0.0))

    def coin(x, y):
        entity = world.entity("Coin", (x, y, 0.2), parent=coins, rigidbody2dComponent=body("static"), boxCollider2dComponent=box(0.4, 0.4, sensor=True))
        picture = world.entity("Sprite", (0.0, 0.0, 0.0), (0.8, 0.8), parent=entity, spriteRendererComponent=sprite("Sprites/coin.png"))
        entity["scriptListComponent"]["scripts"].append(script("Coin", sprite=picture["id"]))

    for row in layout["coins"]:
        if row[0] == "arc":  # over the gap from the end of one platform to the start of the next
            _, a, b, count = row
            x0, y0 = platforms[a][0] + platforms[a][2], platforms[a][1]
            x1, y1 = platforms[b][0], platforms[b][1]
            for i in range(count):
                t = (i + 1) / (count + 1.0)
                coin(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t + 2.0 + 1.6 * 4.0 * t * (1.0 - t))
        else:
            number, a, b, count = row
            for i in range(count):
                x, top = on(number, a + (b - a) * (i / (count - 1.0) if count > 1 else 0.5))
                coin(x, top + 1.3)

    for kind, number, along in layout["creatures"]:
        look = CREATURES[kind]
        x, top = on(number, along)
        p = platforms[number]
        reach = look["box"][0] + 0.25  # it turns before its side is over the ledge
        entity = world.entity(kind.capitalize(), (x, top + look["size"][1] / 2.0 - 0.06, 0.3), rigidbody2dComponent=body("kinematic"),
                              boxCollider2dComponent=box(look["box"][0], look["box"][1], sensor=True))
        picture = world.entity("Sprite", (0.0, 0.0, 0.0), look["size"], parent=entity, spriteRendererComponent=sprite(look["sprite"]))
        entity["scriptListComponent"]["scripts"].append(script(
            "Mob", sprite=picture["id"], kind=look["kind"], patrolMin=p[0] + reach, patrolMax=p[0] + p[2] - reach,
            speed=look["speed"], chaseSpeed=look["chaseSpeed"], sight=look["sight"], health=look["health"]))

    for number, along in layout["fires"]:
        x, top = on(number, along)
        fire(world, x, top, lit=False)

    # The way out: two posts and a lintel of dark stone, and the light between them.
    gx, gtop = on(*layout["gate"])
    gate = world.entity("Gate", (gx, gtop + 1.7, 0.15), rigidbody2dComponent=body("static"), boxCollider2dComponent=box(0.7, 1.7, sensor=True))
    light = world.entity("Light", (0.0, 0.0, 0.0), (1.5, 3.3), parent=gate, spriteRendererComponent=sprite(None, (1.0, 0.7, 0.3, 0.6)))
    stone = (0.11, 0.10, 0.13, 1.0)
    for name, place, size in (("Post", (-0.95, 0.0, 0.02), (0.4, 3.4)), ("Post", (0.95, 0.0, 0.02), (0.4, 3.4)), ("Lintel", (0.0, 1.9, 0.02), (2.7, 0.45))):
        world.entity(name, place, size, parent=gate, spriteRendererComponent=sprite(None, stone))
    gate["scriptListComponent"]["scripts"].append(script("ExitGate", sprite=light["id"]))

    # Under everything: who falls here, fell.
    world.entity("Abyss", ((left + right) / 2.0, low - 5.0, 0.0), (right - left + 80.0, 1.0),
                 rigidbody2dComponent=body("static"), boxCollider2dComponent=box(0.5, 0.5, sensor=True))
    world.write("Levels/level%d.world" % (index + 1))


def menu(worlds, font):
    world = World("menu")
    eye = camera(world, (0.0, 4.6))
    eye["scriptListComponent"]["scripts"].append(script("MainMenu", level1=worlds[0], level2=worlds[1], level3=worlds[2], titleFont=font))
    far_wood(world, eye, -10.0, 10.0)
    ground = world.entity("Platforms", (0.0, 0.0, 0.0))
    platform(world, ground, -30.0, 0.0, 60.0)
    # The knight rests by the fire, at the side of the picture the words leave free.
    fire(world, 5.6, 0.0, lit=True)
    knight = world.entity("Knight", (3.2, KNIGHT_HALF[1], 0.4))
    figure = knight_sprite(world, knight)
    figure["scriptListComponent"]["scripts"].append(script("SpriteLoop", sheet=asset_id("Sprites/knight_rest.png"), frames=3, frameTime=0.55))
    world.write("menu.world")


def main():
    worlds = [world_id("Levels/level%d.world" % (i + 1)) for i in range(len(CHAPTERS))]
    font = asset_id("Fonts/Cinzel.ttf")
    for index, layout in enumerate(CHAPTERS):
        chapter(index, layout, worlds, font)
    menu(worlds, font)


if __name__ == "__main__":
    main()
