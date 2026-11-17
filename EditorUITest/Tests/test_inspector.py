"""The form of an entity: what it shows, and that an edit made in it reaches the world file."""


def test_selecting_an_entity_shows_its_form(editor):
    editor.tap("hierarchy/Player")
    editor.expect("hierarchy/Player", selected=True)
    editor.expect("inspector/name", value="Player")
    assert editor.value("inspector/Transform/Position/Y") == "-1.50"
    assert editor.value("inspector/Sprite Renderer/Color/colorWell") == "#4080FFFF"
    # A file clicked in the Content Browser is selected there and leaves the form in its world tab.
    editor.tap("contentBrowser/list/world.world")
    editor.expect("contentBrowser/list/world.world", selected=True)
    editor.expect("inspector/name", value="Player")


def test_position_reaches_the_world_file(editor):
    editor.tap("hierarchy/Crate")
    editor.type_text("inspector/Transform/Position/X", "2.5")
    editor.expect("inspector/Transform/Position/X", value="2.50")
    # The world has an edit its file does not: the dot on its tab says so until it is saved.
    editor.expect("centerDock/tab:world.world", value="unsaved")
    assert editor.status()["worlds"][0]["unsaved"]
    editor.save()
    editor.expect("centerDock/tab:world.world", value="")
    assert editor.status()["unsaved"] == []
    assert editor.world().position("Crate") == (2.5, 0.0, 0.0)


def test_undo_and_redo_of_an_edit(editor):
    editor.tap("hierarchy/Crate")
    editor.type_text("inspector/Transform/Position/X", "4")
    editor.expect("inspector/Transform/Position/X", value="4.00")
    editor.tap("toolbar/undo")
    editor.expect("inspector/Transform/Position/X", value="0.00")
    editor.tap("toolbar/redo")
    editor.expect("inspector/Transform/Position/X", value="4.00")
    editor.command("edit.undo")
    editor.expect("inspector/Transform/Position/X", value="0.00")


def test_rename(editor):
    editor.tap("hierarchy/Crate")
    editor.type_text("inspector/name", "Box")
    editor.expect("hierarchy/Box")
    editor.expect("hierarchy/Crate", gone=True)
    editor.save()
    names = editor.world().names()
    assert "Box" in names and "Crate" not in names


def test_static_flag(editor):
    editor.tap("hierarchy/Crate")
    editor.expect("inspector/static", value="off")
    editor.tap("inspector/static")
    editor.expect("inspector/static", value="on")
    editor.save()
    assert editor.world().entity("Crate").get("isStatic") is True


def test_a_section_folds(editor):
    editor.tap("hierarchy/Crate")
    editor.expect("inspector/Transform", value="expanded")
    editor.tap("inspector/Transform/header")
    editor.expect("inspector/Transform", value="collapsed")
    editor.tap("inspector/Transform/header")
    editor.expect("inspector/Transform", value="expanded")


def test_coming_back_to_a_tab_is_coming_back_to_the_place(editor):
    editor.tap("hierarchy/Player")
    field = "inspector/Probe/numbers.2/numberField"
    assert editor.find(field).out_of_sight
    editor.tap(field)  # far down the form: the form scrolls to it, and the caret is in it
    there = editor.find(field)
    assert there.focused and not there.out_of_sight
    # Another document takes the place of the world in the center, and the world tab is chosen again.
    editor.show(asset="Assets/Materials/red.mat")
    editor.expect("tab:red.mat", selected=True)
    editor.tap("tab:world.world")
    back = editor.find(field)
    assert back.frame == there.frame, "the form lost the place it was scrolled to"
    assert back.focused, "the focus did not come back to the field that had it"
