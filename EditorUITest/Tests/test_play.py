"""Play: the game runs in a copy of the world, Stop returns to the world being edited."""

import os
import time

SCRIPTS = True


def test_play_and_stop_from_the_toolbar(editor):
    editor.expect("toolbar/stop", disabled=True)
    editor.tap("toolbar/play")
    editor.wait_log("PROBE ")
    assert editor.status()["state"] == "play"
    editor.expect("toolbar/stop", disabled=False)
    editor.tap("toolbar/stop")
    editor.expect("toolbar/stop", disabled=True)
    assert editor.status()["state"] == "edit"


def test_play_runs_a_script_as_it_is_written(editor):
    # A script edited on disk after its build: Play builds it first, and the game runs the new code,
    # not the library of the last build.
    source = editor.path("Scripts/EditorUITest/src/Probe.cpp")
    original = source.read_text()
    assert '"PROBE count="' in original
    try:
        source.write_text(original.replace('"PROBE count="', '"PROBE edited count="'))
        editor.tap("toolbar/play")
        editor.wait_log("PROBE edited", timeout=60)
        assert editor.status()["state"] == "play"
    finally:
        if editor.status()["state"] == "play":
            editor.stop_game()
        # The copy keeps its build for the tests after this one: a build of the sources as they are.
        # make counts whole seconds, and the edit was built in this one: the build waits for the
        # next — an object made in the second the library was linked in is taken for linked
        # already, and the library of the edit would stay — and the time of the file is put ahead
        # of the object it was compiled into.
        source.write_text(original)
        time.sleep(1.0)
        ahead = time.time() + 2
        os.utime(source, (ahead, ahead))
        editor.build("scripts")


def test_what_happens_in_play_stays_in_play(editor):
    editor.play()
    editor.tap("hierarchy/Crate")
    editor.type_text("inspector/Transform/Position/X", "3")
    editor.expect("inspector/Transform/Position/X", value="3.00")
    editor.stop_game()
    # The inspector of the world tab shows the entity of the world being edited again: the copy
    # the game ran in is gone, and so is what was done to it.
    editor.expect("inspector/name", value="Crate")
    editor.expect("inspector/Transform/Position/X", value="0.00")
    assert editor.status()["unsaved"] == []
    editor.save()
    assert editor.world().position("Crate") == (0.0, 0.0, 0.0)


def panels(editor):
    """What is open around the middle of the world tab: its tree, its inspector, the files."""
    def shown(path):
        found = editor.find_all(path)
        return bool(found) and not found[0].out_of_sight and found[0].frame[2] > 0

    return {name: shown(name) for name in ("hierarchy", "inspector", "contentBrowser")}


def test_the_game_keeps_the_panels_it_was_left_with(editor):
    # A world is edited with its tree, its inspector and the files around it; its game is watched
    # without them. What is hidden around the Game comes back at Stop and is hidden again at the
    # next Play — after the editor was started again too: the layout of the session keeps both.
    everything = {"hierarchy": True, "inspector": True, "contentBrowser": True}
    nothing = {"hierarchy": False, "inspector": False, "contentBrowser": False}
    assert panels(editor) == everything
    editor.play()
    assert panels(editor) == everything  # the Game shows with what is open until that is changed
    for command in ("window.toggleHierarchy", "window.toggleInspector", "window.toggleFiles"):
        editor.command(command)
    assert panels(editor) == nothing
    editor.stop_game()
    assert panels(editor) == everything
    editor.play()
    assert panels(editor) == nothing
    editor.stop_game()
    editor.stop()
    editor.start()
    assert panels(editor) == everything
    editor.play()
    assert panels(editor) == nothing
    editor.stop_game()
    assert panels(editor) == everything


def test_an_open_form_follows_the_game(editor):
    # The game plays in the tab of its world: the inspector shows the entity of the playing copy
    # during Play, and of the world being edited after Stop.
    editor.tap("hierarchy/Player")
    editor.type_text("inspector/Probe/count/numberField", "8")
    editor.play()
    line = editor.wait_log("PROBE ")
    assert " count=8 " in line
    editor.expect("inspector/Probe/count/numberField", value="8")
    editor.stop_game()
    editor.expect("inspector/Probe/count/numberField", value="8")
