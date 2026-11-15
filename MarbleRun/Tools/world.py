"""A world in the making: its entities, and the .world file they are written to.

The ids of the assets come from their sidecars (.pmeta) and those of the script fields from
.Panda/scripts-manifest.json, so both are there before a world is made: the project is opened in the
editor once and its scripts are built."""
import json
import math
import pathlib
import zlib

PROJECT = pathlib.Path(__file__).parent.parent
ASSETS = PROJECT / "Assets"
FIELD_TYPES = {"integer": 0, "float": 1, "entity": 2, "texture": 3, "material": 4, "world": 5, "font": 6, "mesh": 7, "asset": 8}


def asset(path):
    """The id of an asset. A world that is new gets its sidecar here, so that others can name it."""
    sidecar = ASSETS / (path + ".pmeta")
    if not sidecar.exists():
        if not path.endswith(".world"):
            raise SystemExit("%s is not registered: open the project in the editor (or reload it) first." % path)
        sidecar.parent.mkdir(parents=True, exist_ok=True)
        sidecar.write_text(json.dumps({"id": number(path), "type": 7}, indent=4) + "\n")
    return json.loads(sidecar.read_text())["id"]


def number(text):
    """An id that is the same every time the tool runs."""
    return zlib.crc32(("MarbleRun/" + text).encode()) or 1


def vector(x, y, z, w=None):
    return {"x": x, "y": y, "z": z} if w is None else {"x": x, "y": y, "z": z, "w": w}


def turned(heading=0, pitch=0):
    """The rotation of a thing that looks along `heading` (0 is -z, 90 to the left), its nose up by `pitch`."""
    h, p = math.radians(heading) / 2, math.radians(pitch) / 2
    return vector(math.cos(h) * math.sin(p), math.sin(h) * math.cos(p), -math.sin(h) * math.sin(p), math.cos(h) * math.cos(p))


def color(r, g, b, a=1.0):
    return vector(r, g, b, a)


class World:
    def __init__(self, file):
        self.file = file
        self.fields = {script["name"]: script["scriptFields"]
                       for script in json.loads((PROJECT / ".Panda" / "scripts-manifest.json").read_text())["scripts"]}
        self.entities = []
        self.root = self.entity("World")

    def entity(self, name, parent=None, position=(0, 0, 0), rotation=None, scale=(1, 1, 1), scripts=None, **components):
        """An entity under `parent` (the root when nothing is said); `scripts`: {"Gem": {"turns": 90}}."""
        entity = {
            "id": number("%s/%d/%s" % (self.file, len(self.entities), name)),
            "tagComponent": {"tag": name},
            "relationshipComponent": {"parent": 0, "children": []},
            "transformComponent": {"position": vector(*position), "rotation": rotation or turned(), "scale": vector(*scale)},
            "scriptListComponent": {"scripts": [self._script(*script) for script in (scripts or {}).items()]},
            **components,
        }
        return self._under(parent, entity)

    def place(self, part, name, parent=None, position=(0, 0, 0), rotation=None, scripts=None):
        """A world placed in this one; `scripts` are the fields this copy has other than the part."""
        entry = {
            "id": number("%s/%d/%s" % (self.file, len(self.entities), name)),
            "world": asset(part),
            "tagComponent": {"tag": name},
            "relationshipComponent": {"parent": 0, "children": []},
            "transformComponent": {"position": vector(*position), "rotation": rotation or turned()},
        }
        if scripts:
            entry["scriptListComponent"] = {"scripts": {
                script: {"scriptFields": {field: {"value": value} for field, value in values.items()}}
                for script, values in scripts.items()}}
        return self._under(parent, entry)

    def _under(self, parent, entity):
        if self.entities:
            parent = parent or self.root
            entity["relationshipComponent"]["parent"] = parent["id"]
            parent["relationshipComponent"]["children"].append(entity["id"])
        self.entities.append(entity)
        return entity

    def _script(self, name, values):
        known = {field["name"]: field for field in self.fields[name]}
        if set(known) != set(values):
            raise SystemExit("%s: the fields of %s are %s, not %s" % (self.file, name, sorted(known), sorted(values)))
        return {"name": name, "scriptFields": [
            {"name": field, "fieldId": known[field]["fieldId"], "type": FIELD_TYPES[known[field]["type"]], "value": values[field]}
            for field in known]}

    def write(self):
        asset(self.file)
        (ASSETS / self.file).write_text(json.dumps({"entities": self.entities}, indent=4) + "\n")
        print("%-28s %4d entities" % (self.file, len(self.entities)))


def model(path, primitive=0, material=0):
    """A primitive of a model: one for a material of it, in the order the model names them."""
    return {"importedMesh": asset(path), "overrideMaterial": material, "submeshIndex": 0, "primitiveIndex": primitive}
