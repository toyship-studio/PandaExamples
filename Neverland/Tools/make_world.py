#!/usr/bin/env python3
"""Writes the materials of the blocks and the world Neverland starts in.

    python3 Tools/make_world.py

The island itself is not in the world file: the game generates it from its seed and keeps what
the players build in the save. The world holds what the game needs around it: the camera, the
sun, the sky with its light and its air, and the entity of the game script with its fields (the
materials of the blocks, the camera, the sun, the sky). What a frame may cost — the maps of the
shadows — is the project's (.Panda/project.json), and this file writes that too.

The ids of the atlas textures are the editor's (it writes the sidecars when it first sees the
files) and the ids of the script fields come from .Panda/scripts-manifest.json, written when the
scripts are loaded: open the project in the editor once after the textures and the scripts
change, then run this file. The looks of the blocks to choose from (the packs of
Tools/make_textures.py) are given to the game script here, their atlases in the order of the
packs, and every pack gets its emitter of chips.

The sounds and the music are no entities: the game script holds their clips in its fields (a
clip, a list of clips) and plays them itself. The music is the files of Assets/Music/Calm and
Assets/Music/Fast (ogg, mp3, flac, wav): put a piece there, open the project once, run this
file. Recordings are not equally loud — a quiet piano piece and a mastered dance track differ
four times —, so every piece gets the volume that brings it to one loudness (MUSIC_LOUDNESS), in
a list next to the list of the clips. The loudness of a file is measured once, with ffmpeg, and
kept in Tools/music_levels.json; without ffmpeg a new file plays at a careful guess.
"""
import json
import os
import re
import shutil
import subprocess
import zlib

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ASSETS = os.path.join(PROJECT, "Assets")
PBR_SHADER = 17
SHADER = 3
MATERIAL = 4
WORLD = 7


def stable_id(name):
    value = zlib.crc32(name.encode("utf-8")) & 0xFFFFFFFF
    return value if value != 0 else 1


def write_json(path, document):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, "w") as f:
        json.dump(document, f, indent=4)
        f.write("\n")


def sidecar(relative, asset_type, meta=None):
    path = os.path.join(ASSETS, relative + ".pmeta")
    if os.path.exists(path):
        with open(path) as f:
            document = json.load(f)
        if meta is not None and document.get("meta") != meta:
            document["meta"] = meta
            write_json(path, document)
        return document["id"]
    document = {"id": stable_id("asset:" + relative), "type": asset_type}
    if meta is not None:
        document["meta"] = meta
    write_json(path, document)
    return document["id"]


def texture_id(relative, srgb=True):
    path = os.path.join(ASSETS, relative + ".pmeta")
    if not os.path.exists(path):
        raise SystemExit("%s has no sidecar yet: open the project in the editor once" % relative)
    with open(path) as f:
        document = json.load(f)
    meta = document.get("meta", {})
    if meta.get("srgb", True) != srgb:
        # A data texture (the normals) is read as it is, not decoded from sRGB.
        meta["srgb"] = srgb
        document["meta"] = meta
        write_json(path, document)
    return document["id"]


def clip_id(relative):
    path = os.path.join(ASSETS, relative + ".pmeta")
    if not os.path.exists(path):
        raise SystemExit("%s has no sidecar yet: open the project in the editor once" % relative)
    with open(path) as f:
        return json.load(f)["id"]


def sound_clips():
    """The clips of the sounds, by the fields of the game script that hold them (Game/Sounds.cpp
    plays them, and says there how loud and how far each is heard)."""
    from make_sounds import BIRDS, CRICKETS

    def clip(file):
        return clip_id("Sounds/" + file)
    return {
        "soundPlace": clip("place.wav"), "soundErase": clip("erase.wav"), "soundPaint": clip("paint.wav"),
        "soundUse": clip("use.wav"),
        # The steps are recordings: the left foot, the right one.
        "soundSteps": [clip("step_left.wav"), clip("step_right.wav")],
        "soundClick": clip("click.wav"), "soundHeart": clip("heart.wav"), "soundHello": clip("hello.wav"),
        # Tomi's purr is a recording of him, not a sound of Tools/make_sounds.py.
        "soundPurr": clip("tomi_purr.flac"),
        "airDay": clip("breeze.wav"), "airNight": clip("night.wav"),
        # The phrases of the birds and the crickets: the game plays one now and then, around the player.
        "soundBirds": [clip("bird%d.wav" % k) for k in range(1, BIRDS + 1)],
        "soundCrickets": [clip("cricket%d.wav" % k) for k in range(1, CRICKETS + 1)],
    }


MUSIC_KINDS = ("ogg", "mp3", "flac", "wav")
MUSIC_LOUDNESS = -27.0  # LUFS: how loud every piece plays — under the birds and the hands, not over them
MUSIC_GUESS = -14.0     # the loudness taken for a file that could not be measured: most recordings are near it
MUSIC_LEVELS = os.path.join(PROJECT, "Tools", "music_levels.json")


def loudness(relative, levels):
    """The loudness of a piece (EBU R 128, LUFS), measured once and kept by the name and the size of
    its file; None — it is not known and ffmpeg is not there to measure it."""
    path = os.path.join(ASSETS, "Music", relative)
    size = os.path.getsize(path)
    known = levels.get(relative)
    if known and known.get("size") == size:
        return known["lufs"]
    if not shutil.which("ffmpeg"):
        return None
    done = subprocess.run(["ffmpeg", "-hide_banner", "-nostats", "-i", path, "-af", "ebur128", "-f", "null", "-"],
                          stdout=subprocess.DEVNULL, stderr=subprocess.PIPE)
    found = re.findall(r"I:\s+(-?[0-9.]+) LUFS", done.stderr.decode(errors="replace"))
    if done.returncode != 0 or not found:
        return None
    levels[relative] = {"size": size, "lufs": float(found[-1])}
    return levels[relative]["lufs"]


def music():
    """The pieces of the music, by the fields of the game script (Game/Music.cpp plays them): the
    clips of a folder and, next to each, the volume that brings it to MUSIC_LOUDNESS."""
    levels = {}
    if os.path.exists(MUSIC_LEVELS):
        with open(MUSIC_LEVELS) as f:
            levels = json.load(f)
    out, kept, guessed = {}, {}, []
    for folder, field in (("Calm", "musicCalm"), ("Fast", "musicLively")):
        directory = os.path.join(ASSETS, "Music", folder)
        files = sorted(f for f in (os.listdir(directory) if os.path.isdir(directory) else [])
                       if f.rsplit(".", 1)[-1].lower() in MUSIC_KINDS)
        clips, volumes = [], []
        for file in files:
            relative = folder + "/" + file
            lufs = loudness(relative, levels)
            if lufs is None:
                guessed.append(relative)
                lufs = MUSIC_GUESS
            else:
                kept[relative] = levels[relative]
            clips.append(clip_id("Music/" + relative))
            volumes.append(round(min(1.0, 10.0 ** ((MUSIC_LOUDNESS - lufs) / 20.0)), 3))
        out[field] = clips
        out[field + "Volumes"] = volumes
    # The file keeps the pieces that are there: one that was taken away leaves it.
    write_json(MUSIC_LEVELS, dict(sorted(kept.items())))
    if guessed:
        print("the loudness of these pieces is a guess (ffmpeg measures it):", ", ".join(guessed))
    return out


def vec4(x, y, z, w):
    return {"x": float(x), "y": float(y), "z": float(z), "w": float(w)}


def vec3(x, y, z):
    return {"x": float(x), "y": float(y), "z": float(z)}


def material(relative, shader, inputs):
    """A .mat: the shader it is drawn with and the values of the fields of that shader."""
    write_json(os.path.join(ASSETS, relative), {"shader": shader, "inputs": inputs})
    return sidecar(relative, MATERIAL)


def pbr(relative, albedo, normal, glow, alpha_mode=0, double_sided=0, roughness=0.85, transmission=0.0,
        glow_intensity=2.2, normal_scale=0.7, emissive=(1, 1, 1), base=(1, 1, 1)):
    inputs = [
        {"name": "baseColorTexture", "type": 3, "value": albedo},
        {"name": "baseColorFactor", "type": 4, "value": vec4(base[0], base[1], base[2], 1)},
        {"name": "metallicRoughnessTexture", "type": 3, "value": 0},
        {"name": "metallicFactor", "type": 0, "value": 0.0},
        {"name": "roughnessFactor", "type": 0, "value": roughness},
        {"name": "normalTexture", "type": 3, "value": normal},
        {"name": "normalScale", "type": 0, "value": normal_scale},
        {"name": "occlusionTexture", "type": 3, "value": 0},
        {"name": "occlusionStrength", "type": 0, "value": 0.0},
        {"name": "emissiveTexture", "type": 3, "value": glow},
        {"name": "emissiveFactor", "type": 4, "value": vec4(emissive[0], emissive[1], emissive[2], 1)},
        {"name": "alphaMode", "type": 1, "value": alpha_mode},
        {"name": "alphaCutoff", "type": 0, "value": 0.5},
        {"name": "doubleSided", "type": 1, "value": double_sided},
        {"name": "emissiveIntensity", "type": 0, "value": glow_intensity},
        {"name": "transmissionFactor", "type": 0, "value": transmission},
    ]
    return material(relative, PBR_SHADER, inputs)


def blocks(relative, shader, albedo, glow, alpha_mode=0, double_sided=0, glow_intensity=2.2):
    """A material of the blocks (Assets/Shaders/blocks): the atlas, what of it glows, the lamps."""
    inputs = [
        {"name": "baseColorTexture", "type": 3, "value": albedo},
        {"name": "emissiveTexture", "type": 3, "value": glow},
        {"name": "baseColorFactor", "type": 4, "value": vec4(1, 1, 1, 1)},
        {"name": "lampColor", "type": 4, "value": vec4(1.0, 0.86, 0.66, 1)},
        {"name": "emissiveFactor", "type": 4, "value": vec4(1, 1, 1, 1)},
        {"name": "alphaMode", "type": 1, "value": alpha_mode},
        {"name": "alphaCutoff", "type": 0, "value": 0.5},
        {"name": "doubleSided", "type": 1, "value": double_sided},
        {"name": "emissiveIntensity", "type": 0, "value": glow_intensity},
        {"name": "lampIntensity", "type": 0, "value": 1.0},
    ]
    return material(relative, shader, inputs)


def sky_material(relative, shader, day):
    """The material of the sky (Assets/Shaders/sky): the maps of the time of day and the disc of the
    sun. The game gives it the maps and turns the sun as the time changes (Game/Sky.cpp); what is
    written here is the day, as the editor shows the world."""
    inputs = [
        {"name": "skyTexture", "type": 3, "value": day},
        {"name": "nextTexture", "type": 3, "value": day},
        {"name": "bodyColor", "type": 4, "value": vec4(1.0, 0.95, 0.82, 1)},
        {"name": "bodyDirection", "type": 2, "value": vec4(-0.78, 0.47, -0.41, 0)},
        {"name": "blend", "type": 0, "value": 0.0},
        {"name": "exposure", "type": 0, "value": 1.0},
        {"name": "bodySize", "type": 0, "value": 4.6},
        {"name": "bodyIntensity", "type": 0, "value": 9.0},
    ]
    return material(relative, shader, inputs)


def packs():
    """The atlases of the looks of the blocks, in the order of Tools/make_textures.py (PACKS): the
    first is the atlas of the game, another is Textures/Packs/<pack>_albedo.png and — when the pack
    has one, glowing in its own way — <pack>_glow.png; else the glow atlas of the first."""
    source = open(os.path.join(PROJECT, "Tools", "make_textures.py")).read()
    names = re.findall(r'^    \("([a-z0-9_]+)", "[^"]+", ', source[source.index("PACKS = ("):], re.M)
    if not names:
        raise SystemExit("Tools/make_textures.py names no packs")
    albedo = [texture_id("Textures/blocks_albedo.png")] + [texture_id("Textures/Packs/%s_albedo.png" % name) for name in names[1:]]
    glow = [texture_id("Textures/blocks_glow.png")]
    for name in names[1:]:
        own = "Textures/Packs/%s_glow.png" % name
        glow.append(texture_id(own) if os.path.isfile(os.path.join(ASSETS, own)) else glow[0])
    return albedo, glow


def model_ids():
    """The meshes of the furniture in the order the game knows them by (Tools/make_models.py)."""
    from make_models import MODELS
    ids = []
    for name, _ in MODELS:
        path = os.path.join(ASSETS, "Models", name + ".gltf.pmeta")
        if not os.path.exists(path):
            raise SystemExit("Models/%s.gltf has no sidecar yet: open the project in the editor once" % name)
        with open(path) as f:
            ids.append(json.load(f)["id"])
    return ids


def script_fields():
    path = os.path.join(PROJECT, ".Panda", "scripts-manifest.json")
    if not os.path.exists(path):
        raise SystemExit("no .Panda/scripts-manifest.json: build the scripts and open the project in the editor")
    with open(path) as f:
        scripts = {entry["name"]: entry for entry in json.load(f)["scripts"]}
    return {field["name"]: field for field in scripts["NeverlandGame"]["scriptFields"]}


TYPES = {"integer": 0, "float": 1, "entity": 2, "texture": 3, "material": 4, "world": 5, "font": 6, "mesh": 7, "asset": 8}


def script(values):
    fields = script_fields()
    missing = sorted(set(fields) - set(values))
    unknown = sorted(set(values) - set(fields))
    if missing or unknown:
        raise SystemExit("NeverlandGame: fields without a value %s, values without a field %s" % (missing, unknown))
    out = []
    for name, field in fields.items():
        out.append({"name": name, "fieldId": field["fieldId"], "type": TYPES[field["type"]], "value": values[name]})
    return {"name": "NeverlandGame", "scriptFields": out}


def entity(identifier, name, position=(0, 0, 0), rotation=(0, 0, 0, 1), scripts=(), **components):
    e = {
        "id": identifier,
        "tagComponent": {"tag": name},
        "relationshipComponent": {"parent": 0, "children": []},
        "transformComponent": {"position": vec3(*position), "rotation": vec4(*rotation), "scale": vec3(1, 1, 1)},
    }
    e.update(components)
    e["scriptListComponent"] = {"scripts": list(scripts)}
    return e


def main():
    albedo = texture_id("Textures/blocks_albedo.png")
    glow = texture_id("Textures/blocks_glow.png")
    # The blocks have a shader of their own: the light of the voxel world is in their vertices.
    shader = sidecar("Shaders/blocks.vert.hlsl", SHADER)
    opaque = blocks("Materials/blocks.mat", shader, albedo, glow)
    cutout = blocks("Materials/blocks_cutout.mat", shader, albedo, glow, alpha_mode=1, double_sided=1)
    glass = pbr("Materials/blocks_glass.mat", albedo, 0, 0, alpha_mode=2, double_sided=1, roughness=0.08, transmission=0.9,
                glow_intensity=0.0)
    # The frame around the block a hand points at is dark, as players know it: it shows on a white
    # wall, which a house is mostly made of.
    outline = pbr("Materials/outline.mat", albedo, 0, 0, roughness=1.0, glow_intensity=0.0, emissive=(0, 0, 0), base=(0.03, 0.03, 0.04))
    glow = pbr("Materials/glow.mat", albedo, 0, 0, roughness=1.0, glow_intensity=5.0, emissive=(0.75, 1.0, 0.35))
    sky = texture_id("Textures/sky_day.png")
    skies = {"skyMorning": texture_id("Textures/sky_morning.png"), "skyDay": sky,
             "skyEvening": texture_id("Textures/sky_sunset.png"), "skyNight": texture_id("Textures/sky_night.png")}
    # The sky has a shader of its own too: it shows the sun where the light comes from.
    sky_shader = sidecar("Shaders/sky.vert.hlsl", SHADER)
    sky_look = sky_material("Materials/sky.mat", sky_shader, sky)

    pack_albedo, pack_glow = packs()
    camera_id, sun_id, sky_id, game_id, chips_id = 1001, 1002, 1003, 1004, 1005
    camera = entity(camera_id, "Camera", position=(80, 34, 86), cameraComponent={
        "isMain": True,
        "camera": {"projectionType": 0, "fieldOfView": 70.0, "orthoSize": 1.0, "zNear": 0.08, "zFar": 600.0},
        "postprocessing": 0, "postprocessingEnabled": True,
        "bloomEnabled": True, "bloomIntensity": 0.45, "bloomRadius": 1.0,
        "autoExposureEnabled": False, "autoExposureKey": 0.18, "autoExposureSpeed": 2.0,
        "autoExposureMin": 0.25, "autoExposureMax": 4.0,
        "tonemap": "aces", "exposure": -0.25, "antialiasing": True,
    })
    # The softness of the shadows is 0: the edge of a shadow is the fixed filter of four taps; a
    # softness above 0 (the sun as a disc, 1.5 is the look of a desktop game) searches for the
    # casters around every lit pixel — twenty-eight taps, a fifth of the frame of a phone for an
    # edge a phone hardly shows.
    sun = entity(sun_id, "Sun", position=(80, 60, 80), directionalLightComponent={
        "isMain": True, "color": vec4(1.0, 0.86, 0.7, 1.0), "intensity": 2.4, "isEnabled": True, "castShadows": True,
        "shadowSoftness": 0.0,
    })
    sky_entity = entity(sky_id, "Sky", skyComponent={
        "isMain": True, "material": sky_look, "environmentMap": sky, "ambientColor": vec4(0.72, 0.8, 1.0, 1.0),
        "fog": {"enabled": True, "density": 0.0018, "heightFalloff": 30.0, "startDistance": 30.0, "maxOpacity": 0.8,
                "tint": vec4(1.0, 0.95, 0.92, 1.0), "sunScatter": 0.35},
    })
    game = entity(game_id, "Neverland", scripts=[script({
        "opaqueMaterial": opaque,
        "cutoutMaterial": cutout,
        "glassMaterial": glass,
        "outlineMaterial": outline,
        "glowMaterial": glow,
        "skyMaterial": sky_look,
        "atlas": albedo,
        "packAlbedo": pack_albedo,
        "packGlow": pack_glow,
        "icons": texture_id("Textures/icons.png"),
        "models": model_ids(),
        **sound_clips(),
        **music(),
        **skies,
        "camera": camera_id,
        "sun": sun_id,
        "sky": sky_id,
        "seed": 0,
        "fieldOfView": 70.0,
    })])
    # The chips of a block that is taken away (Game/Chips.cpp): an emitter of the Particles
    # module that gives nothing by itself — the game asks it for a burst —, with the atlas of the
    # blocks for its texture. The chips fly apart, fall and grow small. An emitter shows one
    # texture, so every look of the blocks has its own: "Chips", then "Chips 1", "Chips 2", ...
    chips = [entity(chips_id + number, "Chips" if number == 0 else "Chips %d" % number, particleEmitterComponent={
        "playing": False, "rate": 0.0, "lifetime": 0.65, "lifetimeVariation": 0.3, "speed": 2.3, "speedVariation": 0.6,
        "spreadDegrees": 80.0, "gravity": [0.0, -12.0, 0.0], "startSize": 0.18, "endSize": 0.05,
        "startColor": vec4(1, 1, 1, 1), "endColor": vec4(1, 1, 1, 1), "maxParticles": 480, "texture": atlas,
        "worldSpace": True,
    }) for number, atlas in enumerate(pack_albedo)]
    write_json(os.path.join(ASSETS, "world.world"), {"entities": [camera, sun, sky_entity, game] + chips})
    sidecar("world.world", WORLD)
    # What a frame of a phone pays for: two cascades of 2048 over 60 m. No screen-space occlusion
    # and no lamps of the engine: the project has neither feature — the joints of the blocks and
    # the light of the lamps are in the vertices.
    settings_path = os.path.join(PROJECT, ".Panda", "project.json")
    with open(settings_path) as f:
        settings = json.load(f)
    settings["shadows"] = {"cascadeCount": 2, "tileSize": 2048, "distance": 60.0}
    write_json(settings_path, settings)
    print("Neverland: the materials and the world are written")


if __name__ == "__main__":
    main()
