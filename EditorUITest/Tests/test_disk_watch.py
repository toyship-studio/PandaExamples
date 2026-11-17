"""The disk, followed: what changes in the files of the project while the editor runs — an edit in
another program, an agent, git — the editor takes by itself when it is the application in front,
and never over an unsaved edit."""

import json
import shutil
import time

import pandatest

WORLD = "Assets/world.world"


def rename_on_disk(editor, old, new):
    """An edit of the world file made outside the editor, as a text editor or an agent makes it."""
    path = editor.path(WORLD)
    document = json.loads(path.read_text())
    for entity in document["entities"]:
        if entity["tagComponent"]["tag"] == old:
            entity["tagComponent"]["tag"] = new
    path.write_text(json.dumps(document, indent=4) + "\n")


def wait_for(what, condition, timeout=5.0):
    deadline = time.time() + timeout
    while not condition():
        if time.time() > deadline:
            raise AssertionError("It did not happen in %.0f s: %s" % (timeout, what))
        time.sleep(0.05)


def test_a_change_on_disk_is_taken_when_the_editor_is_in_front(editor):
    # Behind (the user is in another program): the change is seen and waits.
    rename_on_disk(editor, "Crate", "Barrel")
    wait_for("the editor notices the change", lambda: editor.status()["disk"]["waiting"])
    editor.expect("hierarchy/Crate")
    # The user comes back: the world on screen is the one of the file, without Reload.
    editor.focus()
    editor.expect("hierarchy/Barrel", wait=5)
    editor.expect("hierarchy/Crate", gone=True)
    # In front, a change is taken as it comes.
    rename_on_disk(editor, "Barrel", "Chest")
    editor.expect("hierarchy/Chest", wait=5)
    assert editor.status()["unsaved"] == []


def test_an_unsaved_edit_is_not_replaced_by_the_file(editor):
    editor.focus()
    editor.tap("hierarchy/Player")
    editor.type_text("inspector/name", "Hero")
    editor.expect("hierarchy/Hero")
    rename_on_disk(editor, "Crate", "Barrel")
    # The editor saw the change and left the world alone: it holds the edit of the user, and
    # says the file is another one now.
    wait_for(
        "the world is known to have changed on disk",
        lambda: editor.status()["worlds"][0]["changedOnDisk"] and not editor.status()["disk"]["waiting"],
    )
    editor.expect("hierarchy/Hero")
    editor.expect("hierarchy/Crate")
    # Save does not write over the file in silence, as before.
    try:
        editor.save()
        raise AssertionError("Save wrote over a file that had changed on disk")
    except pandatest.ToolError as conflict:
        assert "changed on disk and has unsaved changes" in str(conflict)
    assert editor.world().has("Barrel") and not editor.world().has("Hero")


def test_a_file_put_into_the_project_becomes_an_asset(editor):
    editor.focus()
    shutil.copyfile(editor.path("Assets/Textures/checker.png"), editor.path("Assets/Textures/brought.png"))
    # The registry took it: the file has a sidecar with an id, as after a drop into the editor.
    sidecar = editor.path("Assets/Textures/brought.png.pmeta")
    wait_for("the new file gets its sidecar", sidecar.exists)
    assert json.loads(sidecar.read_text())["id"] != 0
    # And a file taken away leaves it: its sidecar goes with it.
    editor.path("Assets/Textures/brought.png").unlink()
    wait_for("the sidecar of the removed file goes", lambda: not sidecar.exists())


@pandatest.scripts
def test_what_changes_while_the_game_plays_is_taken_at_stop(editor):
    editor.focus()
    editor.play()
    rename_on_disk(editor, "Crate", "Barrel")
    wait_for("the editor notices the change", lambda: editor.status()["disk"]["waiting"])
    time.sleep(1.0)
    status = editor.status()
    assert status["state"] == "play" and status["disk"]["waiting"], "the game was interrupted by a change on disk"
    editor.stop_game()
    editor.expect("hierarchy/Barrel", wait=5)


def test_the_files_of_the_editor_are_followed_too(editor):
    editor.focus()
    # The keymap, written by hand next to the settings of the editor: the command has the new key.
    (editor.user_data / "keymap.json").write_text('{ "world.play": ["f6"] }\n')

    def keys_of_play():
        return [c["keys"] for c in json.loads(editor.call("command")) if c["id"] == "world.play"][0]

    wait_for("the keymap file is taken", lambda: keys_of_play() == ["f6"])
    (editor.user_data / "keymap.json").unlink()
    wait_for("the default key comes back with the file gone", lambda: keys_of_play() == ["f5"])


def test_a_module_switched_on_in_the_file_opens_the_project_again(editor):
    editor.focus()
    # An unsaved edit in the editor, and project.json switches a module on: the project has to
    # be opened again for the module, and that would drop the edit — so it waits for the save.
    editor.tap("hierarchy/Player")
    editor.type_text("inspector/name", "Hero")
    # (The project of the tests keeps the Terrain module off: here it is switched on.)
    settings = editor.json(".Panda/project.json")
    assert settings["disabledModules"] == ["dev.pandaengine.terrain"]
    settings["disabledModules"] = []
    editor.path(".Panda/project.json").write_text(json.dumps(settings, indent=4) + "\n")
    editor.wait_log("the project opens again when everything is saved")
    editor.expect("hierarchy/Hero")
    assert editor.status()["unsaved"] != []
    editor.save()
    # Saved: the project opens again by itself, with the module and with the edit.
    editor.wait_log("PACKAGES: dev.pandaengine.terrain")
    editor.wait_log("Opened the project")
    editor.expect("hierarchy/Hero", wait=10)
    assert editor.world().has("Hero")
