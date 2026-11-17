"""The Content Browser: the folders and the files of Assets, and what a click on one does. These
tests use its icons (the grid of a folder, under the path that leads to it); the editor shows the
files as a list by default. The tree of the folders stands beside the grid where the browser has
room for both — not in the column at the left of the window."""

FILES = "contentBrowser/files"
FOLDERS = "contentBrowser/folders"
PATH = "contentBrowser/path"


def icons(editor):
    editor.tap("contentBrowser/viewIcons")
    editor.expect(FILES)


def names(editor):
    return editor.find(FILES).labels(role="cell")


def test_it_lists_assets_folders_first(editor):
    icons(editor)
    assert names(editor) == ["Frames", "Levels", "Materials", "Textures", "world.world"]
    assert editor.value(FILES) == "5"


def test_names_are_in_natural_order(editor):
    icons(editor)
    # level2 before level10: a number in a name is a number.
    editor.double_tap(FILES + "/Levels")
    editor.expect(FILES + "/level1.world")
    assert names(editor) == ["level1.world", "level2.world", "level10.world", "spare.world"]


def test_a_folder_opens_from_the_grid_the_path_and_the_tree(editor):
    icons(editor)
    # The column at the left is too narrow for the tree of the folders beside the grid: the tree
    # is not there, a folder opens from the grid and the path above the grid leads back.
    assert editor.find_all(FOLDERS + "/Textures") == []
    editor.double_tap(FILES + "/Materials")
    editor.expect(PATH + "/Materials", selected=True)
    assert names(editor) == ["blue.mat", "red.mat"]
    editor.tap(PATH + "/Assets")
    editor.expect(FILES + "/Materials")
    # With the room of the window the tree stands beside the grid, and shows the same folder.
    editor.tap("leftDock/Toggle Fullscreen")
    editor.tap(FOLDERS + "/Textures")
    editor.expect(FOLDERS + "/Textures", selected=True)
    assert names(editor) == ["checker.png", "dots.png", "stripes.png"]
    editor.tap(FOLDERS + "/Assets")
    editor.double_tap(FILES + "/Materials")
    editor.expect(FOLDERS + "/Materials", selected=True)
    assert names(editor) == ["blue.mat", "red.mat"]


def test_a_double_click_on_an_asset_opens_its_form(editor):
    # A click selects the file, and the world stays in front; a double click opens the document
    # of the file in a tab of its own in the center.
    icons(editor)
    editor.double_tap(FILES + "/Materials")
    editor.tap(FILES + "/red.mat")
    editor.expect(FILES + "/red.mat", selected=True)
    editor.expect("centerDock/tab:world.world", selected=True)
    editor.double_tap(FILES + "/red.mat")
    editor.expect("centerDock/tab:red.mat", selected=True)
    editor.expect("assetEditor")


def test_a_new_folder_and_a_new_material_are_files(editor):
    icons(editor)
    editor.right_tap(FILES, at=(0.9, 0.9))
    editor.tap("menu/New Material")
    editor.expect(FILES, value="6")
    created = [name for name in names(editor) if name.endswith(".mat")]
    assert len(created) == 1
    path = editor.path("Assets/" + created[0])
    assert path.is_file() and path.with_name(path.name + ".pmeta").is_file()


def test_files_of_the_file_manager_dropped_on_a_folder_become_its_assets(editor):
    icons(editor)
    # What the Finder or the Explorer drops onto a folder of the Content Browser is copied into it
    # and imported: a sidecar of its own (the one a dropped folder brought is of another project —
    # its id is not taken), the new asset selected; dropped on a file, it goes to the folder of the
    # file, and a name the folder has already gets a number.
    source = editor.scratch / "drop"
    (source / "Pack").mkdir(parents=True)
    picture = editor.path("Assets/Textures/dots.png").read_bytes()
    (source / "bark.png").write_bytes(picture)
    (source / "Pack" / "leaf.png").write_bytes(picture)
    (source / "Pack" / "leaf.png.pmeta").write_text('{"id": 4000000001, "type": 1}')
    editor.call("pointer", action="drop", target=FILES + "/Textures", files=[str(source / "bark.png"), str(source / "Pack")])
    editor.expect(FILES + "/bark.png", selected=True)
    assert editor.path("Assets/Textures/bark.png.pmeta").is_file()
    assert editor.json("Assets/Textures/Pack/leaf.png.pmeta")["id"] != 4000000001
    editor.call("pointer", action="drop", target=FILES + "/bark.png", files=[str(source / "bark.png")])
    editor.expect(FILES + "/bark 2.png", selected=True)


def test_renaming_and_moving_keep_what_references_the_files(editor):
    # A texture renamed keeps its id — whatever uses it still does; the start world dragged into
    # a folder takes project.json and its open tab along.
    texture = editor.json("Assets/Textures/checker.png.pmeta")["id"]
    icons(editor)
    editor.double_tap(FILES + "/Textures")
    editor.tap(FILES + "/checker.png")
    editor.key("F2")
    editor.type_text("popup/textField", "board")
    editor.expect(FILES + "/board.png")
    assert editor.json("Assets/Textures/board.png.pmeta")["id"] == texture
    assert not editor.path("Assets/Textures/checker.png").exists()
    editor.tap(PATH + "/Assets")
    editor.drag(FILES + "/world.world", FILES + "/Levels")
    editor.expect(FILES + "/world.world", gone=True)
    assert editor.path("Assets/Levels/world.world").is_file()
    assert editor.json(".Panda/project.json")["startWorld"] == "Assets/Levels/world.world"
    assert editor.status()["worlds"][0]["file"] == "Assets/Levels/world.world"
    editor.expect("centerDock/tab:world.world")

