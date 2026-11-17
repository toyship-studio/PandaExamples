# Neverland: a game on the Panda engine

A PandaEditor project. The entire project state is text files: worlds, materials and settings
are JSON, gameplay is C++. Any editor and any coding agent can read and edit them directly; the
running editor picks up the changes on one explicit command, Reload, and shows an agent the
result through its MCP server.

## The game

A cozy co-op builder for two (or a few) over the local network, made for phones held sideways and
playable with a mouse and keys too. Every device has a floating island of its own above a sea of
clouds, kept in its save; a player builds a dream house on it from blocks in many shapes and
paints, furniture and lamps, and visits the island of another device in the same Wi-Fi. Creative
only: no survival, no monsters, no water.

The code (`Scripts/Neverland/src/`), one script on one entity — `NeverlandGame` — owning the parts:

- `World/` — the cells (`VoxelWorld`: 224×80×224, kind × shape × paint, and the light of the
  cell), the block table (`Blocks`), the island from a seed and a shape (`IslandGenerator`), what
  a new island begins with — nothing, or a little house in the meadow (`Starters`: edits like a
  player's) —, the meshes of a chunk (`Mesher`), the boxes of the shapes, what the neighbours
  make of a cell — the corners of stairs and roofs, the joints of thin walls — and the ray
  (`Shapes`), the triangles of the furniture (`Models`).
- `Game/` — the player and its body, sitting on seats too (`Player`), the hands with undo and the
  area of two corners (`Builder`), the gestures of fingers, mouse and keys (`Controls`), the
  chunks on screen (`WorldView`), the four times of day (`Sky`), the other players as little
  animals with hearts (`Avatars`), Tomi — the cat of the island, whom the host runs and the
  guests see (`Pet`) —, butterflies and fireflies (`Critters`), the chips of a block that is taken away
  (`Chips`: bursts of the engine's particles — the Particles module is on in the project, the
  emitter is the entity "Chips" of the world; a chip shows a bit of a tile of the block and is
  tinted with the light of its place, for particles are not lit), the sounds (`Sounds`: the
  hands, the steps — a left foot and a right one —, two quiet loops of air, and a bird by day
  and a cricket by night that sing a phrase now and then from somewhere around the player; how
  loud each is and how far it carries is written there), the music (`Music`: recordings, a calm
  piece and a lively one by turns, each taken by chance among those not played yet; a piece goes
  into the next over its last four seconds; switched off, nothing is started), the save
  (`IslandSave`: the seed, the shape and the edits, never the cells — and next to it the island
  before: the one left for a new island, so that starting anew is never the loss of a house;
  only an island somebody built on is kept).
- `Net/` — `Session`: the host listens on port 47017 (or any free one) and announces
  `_neverland._tcp` by Bonjour; the host orders every edit and sends it to all guests, the author
  too; a guest builds the island from the host's seed, shape and edits. A host lets in only a
  guest of the same version of the game — the same protocol and the same tables of kinds, shapes
  and paints (`tablesOfTheGame`: a new block changes the number by itself) — and the guest is
  told why it stays out; what goes wrong on a link is said in the log.
- `UI/` — the HUD (`Hud`), the menu (`Menu`: the card of the game and two pages that open from
  it — a new island with what it begins with and the way back to the island before, and the
  credits: whose music plays, under what license), the look of both (`Style`: signs without
  plates over the island — white, honey when chosen —, trays and cards of smoky glass where
  things are chosen from; a window over the game is a `Surface` on a `Veil`, and a tap on the
  veil closes it), the pictures (`IconRenderer`: a block is drawn on the CPU from the geometry
  and the atlas of the world, a sign is a cell of the sheet of icons). A button says what it does
  by its sign, not by a word; words are left for names — a block, an island, a player.

How the game is built, where it differs from the obvious:

- **Tomi is the cat of the family the game is made for**: black, with long soft fur and amber
  eyes. He lives on every island — follows its player, sits about, sleeps in a pet bed at night —
  and purrs when he is petted (a tap on him) and softly in his sleep. His purr is a recording of
  him, `Assets/Sounds/tomi_purr.flac`: it is not a sound of `Tools/make_sounds.py` and is not to
  be made anew or replaced. His figure is `Avatars::buildPet`; his name is his (`Animals::name`).
  He is only ever on the ground (`Pet`): a player who flies has him on the island below, one who
  went far finds him put down on the ground near — never in the air, on a tree or off the island
  —, and he keeps up with a walk and a run at their pace, turning as a cat turns, not at once.
- **The sun and the moon are in the sky, and the sky shows the time changing**
  (`Game/Sky.cpp`, `Assets/Shaders/sky`). The sky is a material of the game: the map of the time
  of day (`Tools/make_sky.py` paints the four maps, without a sun) and a disc drawn where the
  game says the sun or the moon is — where the light of the world comes from. Another time comes
  over a few seconds: the map of the sky turns into the next one, and the sun goes to its new
  place — from the morning to the day over the top of the sky, to the night down under the
  horizon while the moon comes up, and from an evening to a morning a night passes (the sun sets
  in the west and rises in the east). The light the sky gives is baked by the engine from one
  map, which changes in the middle of the way; the game carries the brightness over that change
  (`Look::skyLight`, printed by `Tools/make_sky.py`), so the island does not go dark between
  two times of the day. `NEVERLAND_SKY_SECONDS=30` makes a change take that long, to look at it.
- **A sound is a clip in a field of the game script, not an entity.** `NeverlandGame` holds the
  clips (`AudioClipHandle`: `soundPlace`, `soundSteps` — a list —, `musicCalm`, …; next to a list
  of music the list of the volumes that make its pieces equally loud) and `Sounds` and `Music`
  play them with `Bamboo::AudioAPI::play`, keeping the voice of what they drive on — the loops
  of the air, the piece of music that plays and the one that goes out. The world file has no
  entity per sound. The steps are recordings (`Assets/Sounds/step_left.wav`, `step_right.wav`),
  the other sounds are made by `Tools/make_sounds.py`.
- **An island has a shape** (`IslandGenerator::SHAPE_FIRST`, `SHAPE_WIDE`): how wide it is laid
  out. The first islands were 52 cells from the middle to the edge with a meadow of 16, in a
  world 160 cells wide; an island of today is 72 cells with a meadow of 26, in a world of 224.
  The seed and the shape name an island: both are in the save and in the welcome of the
  network. An island of a save made before is the same island cell for cell in the middle of
  the wider world (`IslandSave` moves its cells and its player there when it reads the file): a
  layout is never changed — a new look is a new shape. The island stays an island: it has an
  edge, and the world around it is air. An island of the first shape whose buildings all stand
  on its meadow can grow: the page of a new island offers "This island, wider"
  (`NeverlandGame::widenIsland`) — the same seed in the wide shape with the same edits, for the
  meadow is the same flat ground in both; the island as it was is put away like any island left.
- **A thing of several cells is a kind per cell** (`Blocks::parts`): a bed is two cells long, a
  door two cells high, an arch of roses three — one walks under it. The first kind is what a
  player places and what draws the model; `partY` / `partZ` of the others say where they stand
  from it. `Builder` places, takes away, paints and picks the whole thing through any of its
  cells. An arch of an island built when it was one cell high takes the two cells over it when
  the island is loaded, where they are free (`Builder::completeThings`).
- **A thin wall joins like a fence, at its full height** (`Shape::Panel`, `World/Shapes.hpp`): a
  pillar in the middle of the cell and a wall from it toward every neighbour it joins — another
  thin wall, a fence, a post, a full block, a window or a door in its line. A row is a wall, two
  rows meet in a clean corner or cross, a wall alone is a pillar. Like the corners of stairs it
  follows from the cells around and is not kept in the cell; the mesh, the ray and the body of
  the player use the same boxes (`wallBoxes`).
- **The light is the world's own.** A cell holds how much of the sky reaches it and how much of
  the lamps around (0..15 each): the sky comes down the open columns and creeps a cell a level
  into the rooms, a lamp fills the cells around it a level less a cell — around corners, not
  through walls. The mesher writes it into the vertices (`color.a` — the lamps, `light` — the
  sky, `color.rgb` — the paint times the shade of the corner between blocks), and the shader of
  the blocks (`Assets/Shaders/blocks`) adds the sun with its shadows, the sky light times the
  share of the sky, and the lamps. So the island has any number of lamps and the frame pays for
  none of them: the project runs without the `lamps` shader feature, and without `ssao` — the
  corners are shaded in the vertices. An edit computes the light again only in the box it can
  reach, and only the chunks whose light did change are meshed again; the chunks the edit itself
  touched are meshed in the same frame.
- **The furniture is models.** `Tools/make_models.py` writes them (`Assets/Models/*.gltf`, low
  poly, colored by their vertices; the alpha of a vertex color says what the face is: fixed,
  takes the paint of the cell, glows when the lamp is on, glass) with the kit of
  `Tools/modelkit.py`, and `Generated/ModelList.hpp` with their order. A face may show a tile of
  the block atlas instead of a flat color — the canvas of the painting, the sides of the door,
  the fire of the hearth, the rug, the picnic blanket (the bookshelf is modeled, book by book): the texture
  coordinates of its vertices name the tile (`Model::PICTURES`) and the place in it. The game
  gets the models as the `models` field (a list of meshes), reads their triangles once
  (`MeshAPI::read`) and the mesher puts them into a mesh of the chunk they stand in, lit like
  the cell: a house full of furniture is still a few draws. The boxes a model is picked and
  bumped into by are its bounds.
- **A paint is the color of the thing, not a tint over it.** A painted block is drawn with the
  twin of its tile — the light and dark of the material without its colors, near white
  (`Atlas::PAINT_TWIN`, made by `Tools/make_textures.py` for the tiles of its `PAINTED` list) —
  times the paint; a painted face of a model has the paint times how light the face is among the
  painted faces of its model. So sky blue is sky blue on walnut planks, on brick and on a door,
  and an unpainted thing is its picture as it is. What takes paint is told by the data: a
  material whose tile has a twin, a model with painted faces (`Model::PAINTED`) —
  `BlockInfo::paintable`. Nature, plants and things that are pictures of many colors take none,
  and the screen offers no paints for them.
- **Stairs and roofs turn their corners themselves** (`World/Shapes.hpp`, `stairFormOf`): the
  form of a cell follows from its four neighbours every time it is asked for — by the mesher, the
  body of the player and the ray — and is never kept in the cell, so a corner changes when a
  neighbour comes or goes. The rule is the one of the block games players know.
- **A block is turned by where the player stands**, as in those games (`Builder::placement`):
  stairs and roofs rise away from the player, a slab hangs from above when put on the upper half
  of a side, a slab onto a slab makes the block, furniture looks at the player, what hangs on a
  wall takes the side it was put on. There is no button that turns a block.
- **The hands**: nine slots on one tray. A block chosen among all the blocks, or picked from the
  island, takes the slot that holds it already, else the first place — the others move over and
  the last one leaves. A slot holds a block with its shape and its paint and shows it so. What
  is in hand, tapped again (or Q), opens its choices next to it, and one tap makes a choice: the
  slot in hand — the shapes of its block in a row and the paints under them (a block that takes
  no paint has no paints, a flower has no choices at all); the brush — the paints it paints
  with, the one on it shown as a drop. The brush repaints what stands; a block is placed in the
  paint of its slot.
- **Controls** (`Game/Controls.hpp` tells them in full). With a mouse the cursor is locked and
  looks around; the left button breaks, the right one places or uses, held they repeat; the
  cursor is let go for the blocks (E), the choices of what is in hand (Q), the menu (Esc) and
  while Alt is held; P takes the brush. With
  fingers the left thumb walks, a drag looks, a tap uses the tool and a held finger breaks — and
  while it stays, goes on breaking what comes under it, a block every 0.3 s; a block broken is a
  light tap of the phone in the hand (`Bamboo::Haptics`). A jump pressed twice starts and ends the
  flight — Space, or the button of the screen; in the flight Space rises and Control (or the
  second button) sinks — his choice: the block games sink with Shift. A run is twice a walk, on
  the ground and in the air: Shift with the keys, the stick pushed to its rim with a thumb
  (`MoveIntent::move` carries the pace as its length).

Generated content — run after changing the generator, then open or Reload the project:
`Tools/make_textures.py` (the block atlas with the twins for the paint, and
`Generated/AtlasTiles.hpp`), `Tools/make_models.py` (the furniture and `Generated/ModelList.hpp`),
`Tools/make_sky.py` (the four skies), `Tools/make_sounds.py` (every sound but the steps and the
music, which are recordings),
`Tools/make_icons.py` (the sheet of the signs of the screen, `Assets/Textures/icons.png`, and
`Generated/Icons.hpp`), `Tools/make_world.py` (the materials and `Assets/world.world` with the
script fields — the clips of the sounds and the pieces of the music among them; it reads the ids
of the sidecars and of `.Panda/scripts-manifest.json`, so new models, sounds, music and textures
are opened in the editor once before it), `Tools/make_icon.py` (the app icons of `Export/native`).

The music is recordings: the files of `Assets/Music/Calm` and `Assets/Music/Fast` (ogg, mp3,
flac, wav). A piece put there (or taken away) is in the game after the project was opened once
and `Tools/make_world.py` ran: the tool writes the clips of a folder into a list field of the
game script and, into the list next to it, the volume that brings each to one loudness —
recordings differ up to four times, and a quiet piece after a loud one is no soft change. The
tool measures a file once with `ffmpeg` and keeps the loudness in
`Tools/music_levels.json`. Whose music it is and under what license is written in `CREDITS.md`
of the project, and what a license asks to be shown to the player — on the Credits page of the
menu (`UI/Menu.cpp`, `MUSIC_CREDITS`): a piece that asks for credit goes into both.

An icon of the screen may be a picture too, as a tile may (below): `Tools/icons/<name>.png` (the
name as in `Generated/Icons.hpp`, in lower case; square, on a transparent background; a sign —
anything but the heart and the faces of the animals — white, the game tints it) takes its place
at the next run of `Tools/make_icons.py`, which gives it the dark rim and the shadow of the
drawn ones.

A tile of the block atlas may be a picture instead of what the code paints — painted by hand or
by an image model: `Tools/tiles/<tile>.png` (the name of the tile as in
`Generated/AtlasTiles.hpp`, in lower case; square, 512 px is plenty for a tile of 112) takes its
place at the next run of `Tools/make_textures.py`, and taking the picture away brings the painted
tile back. Then Reload; a build for a phone is cooked again. The tool scales the picture, takes
the slight step of tone between its opposite edges out of a tiling material, and for leaves and
plants (a png with transparency) keeps the colors of what is there only, so the background of the
picture is no halo around a leaf. What it does not mend: a shape — a board, a brick, a stone —
that does not go on across the edge. A material may be of any color: its twin for the paint is
made from the picture. The tiles of the furniture (`door`, `painting`, `fire`, `rug`,
`quilt`) are pictures of a whole thing, not materials: they do not repeat. `white` and
`lamp_glow` are not replaced: the colors of the models and the glow of the lamps stand on them.
Notes on how a picture was made may lie next to it (`<tile>.prompt.txt`).

The project is tuned for phones: no SSAO and no lamps in the frame (see the light above), two
shadow cascades over 60 m with the fixed filter of four taps (`softness` 0 in
`Tools/make_world.py`: the soft edge of a sun that is a disc costs twenty-eight taps a lit
pixel), and the shader of the blocks asks for the shadow only on the sides that show the sun. A build for an iPhone needs the team and a bundle
identifier of its owner: chosen in Xcode (Signing & Capabilities of the exported project — they
stay through the exports that follow and are in no file of the game), or written at the top of
`Export/CMakeLists.txt` (`GAME_DEVELOPMENT_TEAM`, `GAME_BUNDLE_IDENTIFIER`).

Two games on one Mac find each other only after macOS allows them the local network (System
Settings → Privacy & Security → Local Network, for PandaEditor and for the built game); a test
names the other island by hand instead: `NEVERLAND_ISLANDS=127.0.0.1:47017` in the environment of
the second editor adds it to the menu. A game that is only looked at — a test, a picture — keeps
to itself with `NEVERLAND_ALONE=1`: its island is not opened and not announced. How the pieces of
the music go into each other is heard without waiting for their ends with
`NEVERLAND_MUSIC_TAIL=12`: every piece starts twelve seconds before its end (the log names the
piece that begins). The save of a game in the editor is `.Panda/SaveData/island.nlsave`, and the
island before lies next to it (`island.before.nlsave`).

## Structure

- `Assets/` — worlds (`.world`, JSON), materials (`.mat`, JSON), textures, meshes (glTF). Next
  to each asset file the editor keeps a `<file>.pmeta` sidecar (asset id and import settings):
  together they are the asset registry.
- `Scripts/Neverland/src/` — the game's C++ scripts, built into a library the editor
  loads.
- `Scripts/Neverland/scripts/` — shell scripts for the builds (see "Building scripts").
- `.Panda/` — `project.json` (the project settings: text, edit it like any other file) and
  service data the editor writes (`scripts-manifest.json`, the caches, cooked data).
- `.mcp.json` — where an MCP client finds the editor of this project (see "The running editor").
- `Export/` — the build setup of the standalone game.
- `.zed/tasks.json` — tasks for the Zed editor (configure, build, open the export projects,
  format). `.clangd` points at the debug build's compile database.

## The running editor

While the project is open in PandaEditor, the editor answers an agent through its MCP server
(`.mcp.json`; the `"mcp"` section of `.Panda/project.json` switches it and names the port). The
files stay the way to change the project; the tools are for what a file cannot do:

| Tool | What it does |
| --- | --- |
| `status` | the project, Edit or Play, the open worlds, unsaved documents, the viewports, the frame statistics |
| `reload` | the editor takes what changed on disk: worlds, assets, shaders, settings, the script build |
| `screenshot` | a picture of the `world` view (the editor camera), of the `game` view (the main camera, the game UI) or of the whole editor `window` |
| `logs` | the log of the editor: shader, import and script errors |
| `play`, `stop` | runs the game inside the editor, returns to editing |
| `build` | builds the C++ scripts (or `target: "export"`) the way the CMake panel does and answers with what cmake said, the compiler errors included; the editor loads scripts that were built |
| `camera` | places the editor camera of the `world` view |
| `save` | writes what the user changed in the editor to the files |
| `open_world`, `restart`, `quit` | another world, a new start of the editor |

## Working rules

- **Check your own work.** After editing files call `reload`, read its answer and `logs` for
  errors, and look at a `screenshot` before saying that something works. `play` and a
  `screenshot` of the `game` view show the game itself.
- **What a still picture cannot show is the user's to check**: motion, input, sound, the feel of
  the game. Say what to try.
- **Without the tools, ask.** If the editor's tools are not there (the editor is not running, or
  `"mcp"` is off in `.Panda/project.json`), do not launch the editor yourself: ask the user to
  press Reload (Cmd/Ctrl+R) and to report what they see.
- Reload synchronizes the editor with the disk in a single command: it rereads changed assets,
  the fresh script bundle and the world (by mtime). Broken world JSON is safe — the editor
  reports the error and keeps the current world. A file that changed on disk and also has
  unsaved edits in the editor is a conflict: `reload` fails and names it, and the user decides
  which version stays (do not pass `discard` without asking).
- Build the C++ scripts yourself (see "Building scripts") — Reload picks up the fresh library.
- New asset files are registered by the editor; do not edit `.pmeta` sidecars by hand.
- Detailed formats: `docs/` in the PandaSDK package (`world-format.md`, `assets.md`,
  `scripting.md`, `zed-and-agents.md`).

## Editing a world (`.world`)

A world is one JSON file under `Assets/`. Minimal entity:

```json
{
    "id": 2847561930,
    "tagComponent": { "tag": "MyEntity" },
    "relationshipComponent": { "parent": 0, "children": [] },
    "transformComponent": {
        "position": {"x":0,"y":0,"z":0},
        "rotation": {"x":0,"y":0,"z":0,"w":1},
        "scale": {"x":1,"y":1,"z":1}
    },
    "scriptListComponent": { "scripts": [] }
}
```

- `id` — a random uint32, unique within the file, not 0. Generate it and check with grep.
- `rotation` — a quaternion (identity = 0,0,0,1), not Euler angles.
- The hierarchy is two-sided: the parent's `children` AND the child's `parent`. `parent: 0` is a
  root. The positions of children are in the parent's local space.
- Optional components (camera, light, meshes, physics...) are just keys next to the others; the
  full list and the exact fields are in `world-format.md`. For an unfamiliar component, build it
  once in the editor, save the world and use the JSON as a sample.
- References to assets (mesh, texture, world) are ids from the assets' `.pmeta` sidecars
  (`<file>.pmeta` next to the asset file, key `id`).

## Script fields in a world

A script is attached to an entity in `scriptListComponent`; field values are set in the same
place:

```json
"scriptListComponent": {
    "scripts": [
        {
            "name": "MoveScript",
            "scriptFields": [
                { "name": "speed", "fieldId": 123456789, "type": 1, "value": 3.5 }
            ]
        }
    ]
}
```

- `.Panda/scripts-manifest.json` is the source of truth: the editor writes it on every script
  load with the class names, the fields, their `fieldId` and types. **Always take `fieldId` from
  there**, do not compute it. If the file is missing, build the scripts and reload.
- `name` — the name of the C++ class (`REGISTER_SCRIPT`).
- `type` as a number: 0 integer, 1 float, 2 entity, 3 texture, 4 material, 5 world, 6 font, 7 mesh, 8 asset (the
  manifest has the same types as words).
- `value`: integer/float — a number; entity — the id of an entity of THIS world; texture/
  material/world/font/mesh/asset — the asset id from the asset's `.pmeta` sidecar. A list field
  (`"list": true` in the manifest, a `std::vector` in the class) has an array of such values:
  `"value": [3100002001, 3100002002]`, `[]` when empty.
- List EVERY field of the script: a field that is not listed is written as zero when Play
  starts — the initializer in the C++ class is not used.
- A script without parameters: `{ "name": "MyScript", "scriptFields": [] }`.

## Assets and materials

- Put the file into `Assets/` and call `reload`: the editor registers new files (Reload, the
  Refresh button of the Content Browser, opening the project) and assigns their ids in the
  `.pmeta` sidecars — read the id of a new asset from its sidecar afterwards.
- Textures: `.png/.jpg`. sRGB (color) by default; DATA maps (normal, roughness, noise) need
  sRGB switched off — ask the user to toggle it in the texture inspector.
- Meshes: `.gltf` (+ `.bin` and textures next to it). For every glTF material the editor creates
  `<name>.mat` next to the mesh; meshes of one folder share materials by name.
- A material (`.mat`) is JSON `{"inputs": [{"name","type","value"}]}`; `type`: 0 float, 1 uint,
  2 vec4, 3 texture (value — asset id, 0 = empty), 4 color (value — {x,y,z,w}). Edit the values
  freely; the SET and the ORDER of the fields are the shader's contract, do not change them.
  Create a new material in the editor (choosing a shader fills in the field template). The
  material's shader is stored in the `.pmeta` sidecar, not in the `.mat`.

## Building scripts

1. Edit the code (the script skeleton and fields — `scripting.md`: the `Script` class,
   `PANDA_FIELDS_*`, `REGISTER_SCRIPT`).
2. Build. With the editor running, call its `build` tool: it answers with the output of cmake —
   the compiler errors are there — and the editor loads the library when the build succeeded
   and updates `.Panda/scripts-manifest.json`. After a source file was added, `build` with
   `action: "configure"` first. Fix compilation errors yourself, using the output.
3. Without the editor, build from a terminal:
   `Scripts/Neverland/scripts/configure_scripts.sh debug` (once),
   then `Scripts/Neverland/scripts/build_scripts.sh debug`.
   The scripts need `PANDA_SDK_DIR` set to `<PandaSDK>/lib/cmake/PandaSDK`. The same commands
   are the Zed tasks "Configure Neverland Debug" and "Build Neverland Debug".
   When the editor is started, `reload` (or Reload, Cmd/Ctrl+R) picks up the fresh library (by
   mtime).
