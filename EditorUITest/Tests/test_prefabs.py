"""Prefabs: an instance in a world follows its prefab, except in what it was given of its own."""


def instances(editor) -> list[dict]:
    return editor.world().instances()


def derived_id(instance: int, source: int) -> int:
    """The id of an entity of an instance, as the world format gives it."""
    x = (instance << 32) | source
    x ^= x >> 33
    x = (x * 0xFF51AFD7ED558CCD) & 0xFFFFFFFFFFFFFFFF
    x ^= x >> 33
    x = (x * 0xC4CEB9FE1A85EC53) & 0xFFFFFFFFFFFFFFFF
    x ^= x >> 33
    return (x & 0xFFFFFFFF) or 1


def test_an_instance_follows_its_prefab_except_in_what_is_its_own(editor):
    # A group of the world becomes a prefab: a file of its own, and one entry of the world file.
    editor.tap("hierarchy/Group")
    editor.command("prefab.create")
    editor.save()
    prefab = editor.json("Assets/Group.prefab")
    ids = {entity["tagComponent"]["tag"]: entity["id"] for entity in prefab["entities"]}
    assert sorted(ids) == ["Coin A", "Coin B", "Group"]
    assert "Coin A" not in editor.world().names()  # the world names the prefab, not its entities
    assert len(instances(editor)) == 1 and "overrides" not in instances(editor)[0]

    # A second instance with a coin moved: the file holds the one thing it has of its own.
    editor.command("entity.duplicate")
    editor.type_text("inspector/name", "Twin")
    editor.key("Right", target="hierarchy/Twin")  # the tree of the instance opens
    editor.tap("hierarchy/Coin A")
    editor.expect("inspector/Transform/Position", value="")
    editor.type_text("inspector/Transform/Position/X", "5")
    editor.expect("inspector/Transform/Position", value="overridden")
    editor.save()
    twin = next(entry for entry in instances(editor) if entry.get("tagComponent") == {"tag": "Twin"})
    assert twin["overrides"] == [
        {"entity": ids["Coin A"], "transformComponent": {"position": {"x": 5.0, "y": 0.0, "z": 0.0}}}
    ]

    # The prefab is edited in a tab of its own, with a tree of its own.
    editor.command("prefab.open")
    editor.expect("centerDock/tab:Group.prefab", selected=True)
    editor.expect("hierarchy/Group")  # the one tree of a prefab: its root
    editor.expect("toolbar/play", disabled=True)  # a prefab is not played
    editor.tap("hierarchy/Coin B")
    editor.type_text("inspector/Transform/Position/Y", "3")
    editor.save()
    coin = next(entity for entity in editor.json("Assets/Group.prefab")["entities"] if entity["id"] == ids["Coin B"])
    assert coin["transformComponent"]["position"] == {"x": 2.0, "y": 3.0, "z": 0.0}

    # Back in the world both instances have the coin where the prefab now has it — nothing of it
    # was written into the world — and the twin still has its own. The tree of the world tab is
    # as it was left: the twin open, the group closed.
    editor.tap("centerDock/tab:world.world")
    editor.expect("hierarchy/Coin B", count=1)
    editor.key("Right", target="hierarchy/Group")
    editor.expect("hierarchy/Coin B", count=2)  # the trees of both instances are open: Group first, then Twin
    for coin in ("hierarchy/Coin B[0]", "hierarchy/Coin B[1]"):
        editor.tap(coin)
        editor.expect("inspector/Transform/Position/Y", value="3.00")
        editor.expect("inspector/Transform/Position", value="")
    editor.tap("hierarchy/Coin A[1]")
    editor.expect("inspector/Transform/Position/X", value="5.00")
    editor.expect("inspector/Transform/Position", value="overridden")
    assert len(instances(editor)) == 2 and twin in instances(editor)

    # Revert gives the coin of the twin back to the prefab, and the file forgets it.
    editor.tap("inspector/prefab/revert")
    editor.expect("inspector/Transform/Position/X", value="-2.00")
    editor.save()
    twin = next(entry for entry in instances(editor) if entry.get("tagComponent") == {"tag": "Twin"})
    assert "overrides" not in twin


def test_an_addition_is_the_instance_own_until_apply_gives_it_to_every_instance(editor):
    # Two instances of a prefab made of the group.
    editor.tap("hierarchy/Group")
    editor.command("prefab.create")
    editor.command("entity.duplicate")
    editor.type_text("inspector/name", "Twin")
    editor.expect("hierarchy/Twin")  # the tree follows the name

    # A cube put under a coin of the first instance is an addition: the world file keeps it,
    # under the coin of that instance, and the instance differs from its prefab by it.
    editor.key("Right", target="hierarchy/Group")
    editor.right_tap("hierarchy/Coin A")
    editor.tap("menu/Add Child")
    editor.tap("popup/Cube")
    editor.expect("inspector/prefab/addition")
    editor.tap("hierarchy/Group")
    editor.expect("inspector/prefab/differs", label="1 entity differs from the prefab")
    editor.save()
    group = next(entry for entry in instances(editor) if entry["tagComponent"] == {"tag": "Group"})
    coin = next(entity["id"] for entity in editor.json("Assets/Group.prefab")["entities"] if entity["tagComponent"]["tag"] == "Coin A")
    assert editor.world().entity("Cube 1")["relationshipComponent"]["parent"] == derived_id(group["id"], coin)
    assert "Cube 1" not in [entity["tagComponent"]["tag"] for entity in editor.json("Assets/Group.prefab")["entities"]]

    # Apply from the cube: the prefab has it, the twin has it under its coin too, and the world
    # file has no cube of its own any more.
    editor.tap("hierarchy/Cube 1")
    editor.tap("inspector/prefab/addition/apply")
    assert "Cube 1" in [entity["tagComponent"]["tag"] for entity in editor.json("Assets/Group.prefab")["entities"]]
    editor.key("Right", target="hierarchy/Twin")
    editor.key("Right", target="hierarchy/Coin A[1]")
    editor.expect("hierarchy/Cube 1", count=2)
    editor.tap("hierarchy/Group")
    editor.expect("inspector/prefab/differs", gone=True)
    editor.save()
    assert not editor.world().has("Cube 1")
