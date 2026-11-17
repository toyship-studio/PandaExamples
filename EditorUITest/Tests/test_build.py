"""The build of the scripts: what the CMake panel shows of it, and the way from an error to its place."""

import json
import time

import pandatest


@pandatest.scripts
def test_a_build_error_is_one_click_from_its_place(editor):
    # The external editor of this test writes down what it is started with. It goes by the name of
    # an editor the Panda editor knows, so the place comes the way Zed takes it: file:line:column.
    calls = editor.scratch / "calls.txt"
    stand_in = editor.scratch / "zed"
    stand_in.write_text('#!/bin/sh\nprintf "%%s\\n" "$@" >> "%s"\n' % calls)
    stand_in.chmod(0o755)
    settings = editor.user_data / "settings.json"
    document = json.loads(settings.read_text()) if settings.exists() else {}
    document.setdefault("externalTools", {})["editor"] = str(stand_in)
    settings.write_text(json.dumps(document, indent=4) + "\n")
    editor.focus(wait=1.0)  # in front, the editor takes its settings file by itself

    # A script that does not compile: the last line of its source.
    source = editor.path("Scripts/EditorUITest/src/Probe.cpp")
    source.write_text(source.read_text() + "\nint broken() { return undeclaredName; }\n")
    line = len(source.read_text().splitlines())
    editor.expects_errors = True
    try:
        editor.build("scripts")
        raise AssertionError("the broken script was built")
    except pandatest.ToolError:
        pass

    # The line of the error names the file and the line, and that part of it is a link.
    editor.show(panel="cmake")
    place = editor.find("cmake/lines/place")
    assert place.label.split(":")[-3].endswith("Probe.cpp") and place.label.split(":")[-2] == str(line), place.label
    editor.tap("cmake/lines/place")
    deadline = time.time() + 5.0
    while not calls.exists():
        assert time.time() < deadline, "the external editor was not started"
        time.sleep(0.05)
    assert calls.read_text().splitlines() == [place.label]
