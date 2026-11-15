"""A track with what stands on it: the pen goes, and a thing is put where it went."""
import math

from mesh import plus
from track import Pen, build
from world import ASSETS, model, turned


class Course:
    def __init__(self, world, folder, **start):
        self.world = world
        self.folder = folder  # of the level, in Assets
        self.pen = Pen(**start)
        self.things = world.entity("Things")
        self.counts = {}

    def go(self, metres, **changes):
        self.pen.go(metres, **changes)
        return self

    def jump(self, metres, **changes):
        self.pen.jump(metres, **changes)
        return self

    def put(self, part, share=1.0, side=0.0, up=0.0, turn=0.0, scripts=None):
        """A part on the last piece: at a share of its length, metres to the right of its middle."""
        section = self.pen.at(share)
        position = section.surface(side, up)[0]
        pitch = math.degrees(math.atan(section.slope))
        self.counts[part] = self.counts.get(part, 0) + 1
        name = part if part == "Gem" else "%s %d" % (part, self.counts[part])
        self.world.place("Parts/%s.world" % part, name, self.things, position, turned(section.heading + turn, pitch), scripts)
        return self

    def nudge(self, ahead):
        """Moves the last thing on along the way it looks."""
        entity = self.world.entities[-1]
        place = entity["transformComponent"]["position"]
        way = self.pen.at(0).frame()[2]
        for axis, value in zip("xyz", way):
            place[axis] += value * ahead
        return self

    def gems(self, count, side=0.0, first=0.15, last=0.85, up=0.75, arc=0.0):
        """A row of gems along the last piece; `arc` lifts its middle: a row over a jump."""
        for index in range(count):
            share = index / (count - 1) if count > 1 else 0.5
            self.put("Gem", first + (last - first) * share, side, up + arc * 4 * share * (1 - share))
        return self

    def write_track(self):
        """The mesh of the track beside the world of the level."""
        self.mesh = build(self.pen)
        self.mesh.write(ASSETS / self.folder / "track")

    def add_track(self):
        """The entities of the track, solid but for what is under it, and the points of its path."""
        track = self.world.entity("Track")
        # The floor grips the marble; along the curb it slides, or it would climb over it.
        friction = {"floor": 1.0, "rim": 0.0}
        for index, name in enumerate(self.mesh.parts):
            solid = {"rigidbody3dComponent": {"type": 0, "fixedRotation": False},
                     "meshCollider3dComponent": {"isSensor": False, "mesh": 0, "convex": False, "density": 1.0,
                                                 "friction": friction.get(name), "restitution": 0.0}}
            self.world.entity(name.capitalize(), track, importedSubmeshComponent=model(self.folder + "/track.gltf", index),
                              **(solid if name in friction else {}))
        path = self.world.entity("Path", scripts={"Path": {"points": []}})
        points = [self.world.entity("Point %d" % (index + 1), path, plus(section.position, (0, 0.5, 0)))["id"]
                  for index, section in enumerate(self.pen.path())]
        path["scriptListComponent"]["scripts"][0]["scriptFields"][0]["value"] = points
