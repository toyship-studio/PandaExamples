"""Writes the levels: Assets/Levels/<Name>/level.world and the mesh of the track beside it.

    python3 -I Tools/make_levels.py

The levels are told in levels.py. After a change of it run this and reload the project. A level that
is new takes it twice: its track has to be an asset before a world can name it."""
import pathlib
import sys

sys.path.insert(0, str(pathlib.Path(__file__).parent))
import levels
from course import Course
from mesh import plus
from world import World, asset, color, turned

NAMES = ["Morning", "Sunset", "Night"]

# The light of a level: where the sun (or the moon) stands and how bright it is, the air, the music.
SUN = {
    "Morning": dict(heading=-35, height=48, color=(1.0, 0.96, 0.88), intensity=2.6),
    "Sunset": dict(heading=60, height=20, color=(1.0, 0.68, 0.42), intensity=2.6),
    "Night": dict(heading=-50, height=42, color=(0.62, 0.72, 1.0), intensity=0.9),
}
MUSIC = {"Morning": dict(beat=0.27, key=0), "Sunset": dict(beat=0.31, key=-3), "Night": dict(beat=0.36, key=-7)}


def begin(number, name):
    """The world of a level with its light and its music, and the track with what stands on it."""
    world = World("Levels/%s/level.world" % name)
    world.entity(name, scripts={"Level": {
        "levels": [asset("Levels/%s/level.world" % one) for one in NAMES], "number": number, "depth": 9.0}})
    world.place("Parts/Stage.world", "Stage")
    world.place("Parts/Marble.world", "Marble", position=(0, 0.5, -4))
    light(world, name)
    world.entity("Music", scripts={"Music": {"note": asset("Sounds/note.wav"), "volume": 0.22, **MUSIC[name]}})
    course = Course(world, "Levels/" + name)
    getattr(levels, name.lower())(course)
    course.write_track()
    return course


def light(world, name):
    sun = SUN[name]
    # The light looks from the sun down.
    world.entity("Sun", rotation=turned(sun["heading"] + 180, -sun["height"]), directionalLightComponent={
        "isMain": True, "color": color(*sun["color"]), "intensity": sun["intensity"], "isEnabled": True, "castShadows": True,
        "shadowStrength": 1.0, "shadowSoftness": 1.2})
    world.entity("Sky", skyComponent={
        "isMain": True, "material": asset("Sky/%s.mat" % name.lower()), "ambientColor": color(1, 1, 1), "ambientIntensity": 0.0,
        "fog": {"enabled": True, "density": 0.03, "heightFalloff": 9.0, "baseHeight": -30.0, "startDistance": 0.0, "maxOpacity": 1.0,
                "tint": color(1, 1, 1), "sunScatter": 0.2, "affectSky": False}})


def clouds(course):
    """Clouds on both sides of the track, lower than it."""
    group = course.world.entity("Clouds")
    for index, point in enumerate(course.pen.path(every=22)):
        right = point.frame()[0]
        side = (18 + 7 * (index % 3)) * (1 if index % 2 else -1)
        position = plus(point.position, (right[0] * side, -7 - 3 * (index % 4), right[2] * side))
        course.world.place("Parts/Cloud.world", "Cloud %d" % (index + 1), group, position, turned(47 * index))


# The tracks first, all of them: a world can name a track only when the editor has registered it.
courses = [begin(number, name) for number, name in enumerate(NAMES)]
for course in courses:
    course.add_track()
    clouds(course)
    course.world.write()
