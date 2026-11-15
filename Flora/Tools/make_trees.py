#!/usr/bin/env python3
"""Grows the trees of the project with VegetationLab and exports them into Assets/Vegetation.

    python3 Tools/make_trees.py            # every species of the table
    python3 Tools/make_trees.py Oak Pine   # these species

Every recipe lives next to its models in Assets/Vegetation. Open the local .veg in the Lab to
change a species. The Lab runs unattended with its own settings and exports consecutive seeds
starting at the one in that recipe. Each variation has its own branch atlas and inherits the
season and shading of the species from crown.mat.

VegetationLab is looked for in $VEGETATIONLAB_PATH, else next to the repository of the examples
(../../VegetationLab from the project). Let the editor import the models, then run
Tools/make_terrain.py --leaf-fall to fit the emitters without replacing the terrain.
"""
import http.client
import json
import os
import subprocess
import sys
import tempfile
import time

PROJECT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VEGETATION = os.path.join(PROJECT, "Assets", "Vegetation")
LAB = os.environ.get("VEGETATIONLAB_PATH") or os.path.normpath(os.path.join(PROJECT, "..", "..", "VegetationLab"))
PORT = 8794
START_SECONDS = 60.0

# Number of consecutive seeds in each folder. The terrain refers to these models by asset id.
VARIATIONS = {
    "Pine": 3, "Spruce": 2, "Birch": 3, "Oak": 2, "Maple": 2, "Linden": 2,
    "Hazel": 2, "Hawthorn": 2, "Willow": 2, "Rowan": 2, "Juniper": 2, "FieldOak": 2,
}


def executable():
    candidates = [
        os.path.join(LAB, "bin", "VegetationLab.app", "Contents", "MacOS", "VegetationLab"),
        os.path.join(LAB, "bin", "VegetationLab.exe"),
        os.path.join(LAB, "bin", "VegetationLab"),
    ]
    for candidate in candidates:
        if os.path.isfile(candidate):
            return candidate
    sys.exit("VegetationLab is not built in %s (set VEGETATIONLAB_PATH)" % LAB)


def call(tool, arguments=None, timeout=600.0):
    body = json.dumps({"jsonrpc": "2.0", "id": 1, "method": "tools/call", "params": {"name": tool, "arguments": arguments or {}}})
    connection = http.client.HTTPConnection("127.0.0.1", PORT, timeout=timeout)
    try:
        connection.request("POST", "/mcp", body=body, headers={"Content-Type": "application/json", "Accept": "application/json, text/event-stream"})
        answer = json.loads(connection.getresponse().read())
    finally:
        connection.close()
    if "error" in answer:
        raise RuntimeError("%s: %s" % (tool, answer["error"]))
    result = answer["result"]
    text = "".join(block["text"] for block in result["content"] if block["type"] == "text")
    if result.get("isError"):
        raise RuntimeError("%s: %s" % (tool, text))
    return text


def main():
    wanted = sys.argv[1:] or list(VARIATIONS)
    for folder in wanted:
        if folder not in VARIATIONS:
            sys.exit("no species %s; there are: %s" % (folder, ", ".join(VARIATIONS)))
        path = os.path.join(VEGETATION, folder, folder.lower() + ".veg")
        with open(path) as source:
            recipe = json.load(source)
        if recipe["name"] != folder.lower() or recipe["model"] != 1 or not recipe["bake"]["enabled"]:
            sys.exit("expected %s with Growth and Bake branches enabled in %s" % (folder.lower(), path))
    with tempfile.TemporaryDirectory(prefix="flora-lab-") as scratch:
        lab = subprocess.Popen(
            [executable(), "--unattended", "--mcp", str(PORT), "--user-data", os.path.join(scratch, "user")],
            stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
        )
        try:
            deadline = time.time() + START_SECONDS
            while True:
                if lab.poll() is not None:
                    sys.exit("VegetationLab ended before opening its server")
                try:
                    call("status", timeout=2.0)
                    break
                except (OSError, ValueError):
                    if time.time() > deadline:
                        sys.exit("the Lab did not start")
                    time.sleep(0.3)
            for folder in wanted:
                count = VARIATIONS[folder]
                target = os.path.join(VEGETATION, folder)
                call("open", {"file": os.path.join(target, folder.lower() + ".veg")})
                answer = json.loads(call("export", {"folder": target, "variations": count}))
                size = sum(entry["bytes"] for entry in answer["files"])
                print("%-8s %d variations, %d files, %.1f MB" % (folder, count, len(answer["files"]), size / 1.0e6))
            call("quit")
            lab.wait(timeout=20)
        finally:
            if lab.poll() is None:
                lab.kill()


main()
