# Neverland: a game on the Panda engine

A PandaEditor project. The entire project state is text files: worlds, materials and settings
are JSON, gameplay is native code. Any editor and any coding agent can read and edit them
directly; the running editor picks up the changes by itself while the user has it in front, takes
them at once when an agent asks (`reload`), and shows an agent the result through its MCP server.

## The game

A cozy co-op builder for friends over the local network, made for phones and tablets held
sideways and playable with a mouse and keys too. Every device has a floating island of its own
above a sea of clouds, kept in its save; a player builds a dream house on it from blocks in many
shapes and paints, furniture and lamps, and visits the islands of the other devices in the same
Wi-Fi — as many friends on one island as come. Creative only: no survival, no monsters, no
water.

The code (`Scripts/Neverland/src/`), one script on one entity — `NeverlandGame` — owning the parts:

- `World/` — the cells (`VoxelWorld`: 352×80×352; a cell is its kind, its shape, how it stands
  and its paint, a byte each, and the light of the cell), the tables of the kinds and of the
  shapes (`Blocks`), the island from a seed and a shape (`IslandGenerator`), what a new island
  begins with — a meadow, a little house in it, an acropolis, a chapel, a church of five domes,
  a villa (`Starters`: edits like a player's, the name an island that begins so is given, and
  where its player appears) —,
  the rules of the shapes: what the neighbours make of a cell — the corners of stairs and roofs,
  the joints of thin walls —, the boxes of the shapes, how a thing that opens or hangs stands
  in its cell, and the ray (`Shapes`), the figures of many cells — an arch, a gable, a vault, a
  round wall, a dome: the group of a cell, the figure it makes, the cells an area takes for one
  (`Figures`) —, the faces of a cell in its shape (`ShapeFaces`; of a figure — `FigureFaces`; of
  what dresses a wall and of the ornaments — `FacadeFaces`; what all of them are drawn with —
  `FaceKit`), the skin of the ground — how high the top of the earth lies over its cells
  (`Land`) —, the meshes of a chunk in the light of the cells (`Mesher`), the triangles of the
  furniture (`Models`).
- `Game/` — the player and its body, sitting on seats and climbing ladders too (`Player`), the hands with undo and the
  area of two corners (`Builder`), the gestures of fingers, mouse and keys (`Controls`), the
  chunks on screen (`WorldView`), the four times of day (`Sky`), the other players as little
  animals, and what rises over a head — the star a player sends to the others, the hearts of the
  cat who is stroked (`Avatars`) —, Tomi — the cat of the island, whom the host runs and the
  guests see (`Pet`) —, butterflies and fireflies (`Critters`), the chips of a block that is taken away
  (`Chips`: bursts of the engine's particles — the Particles module is on in the project, the
  emitter is the entity "Chips" of the world, and "Chips 1", … for the other looks of the blocks,
  for an emitter shows one texture; a chip shows a bit of a tile of the block and is tinted with
  the light of its place, for particles are not lit), the sounds (`Sounds`: the
  hands, the steps — a left foot and a right one —, two quiet loops of air, and a bird by day
  and a cricket by night that sing a phrase now and then from somewhere around the player; how
  loud each is and how far it carries is written there), the music (`Music`: recordings, a calm
  piece and a lively one by turns, each taken by chance among those not played yet; a piece goes
  into the next over its last four seconds; switched off, nothing is started), the save
  (`IslandSave`: the seed and the edits, never the cells, the name of the island and
  what it began with — and next to the island at home the islands kept: every island left for
  another one, so that starting anew is never the loss of a house).
- `Net/` — `Session`: the host listens on port 47017 (or any free one) and announces
  `_neverland._tcp` by Bonjour; the host orders every edit and sends it to all guests, the author
  too; a guest builds the island from the host's seed and edits. A host lets in only a
  guest of the same version of the game — the same protocol and the same tables of kinds, shapes
  and paints (`tablesOfTheGame`: a new block changes the number by itself) — and the guest is
  told why it stays out; what goes wrong on a link is said in the log.
- `UI/` — the HUD (`Hud`), the first screen (`Title`: what the game opens on and what is chosen
  outside an island — the ways into the game on a panel, and a card for each of the rest: the
  islands of this device with what a new one begins with, the islands of the friends in this
  Wi-Fi, the animal of the player with the look of the blocks, and the credits: whose music
  plays, under what license), the menu of an island (`Menu`: what belongs to standing on one —
  its name, the time of day, the music, a photo, the way home for a guest and the way back to
  the first screen), what the cards of both are put together from (`Cards`), the look of all of
  them (`Style`: signs without
  plates over the island — white, honey when chosen —, trays and cards of smoky glass where
  things are chosen from; a window over the game is a `Surface` on a `Veil`, and a tap on the
  veil closes it), the pictures (`IconRenderer`: a block is drawn on the CPU from the geometry
  and the atlas of the world, an island — what is built on it, on a piece of lawn — the same
  way, a sign is a cell of the sheet of icons). A button says what it does
  by its sign, not by a word; words are left for names — a block, an island, a player. Nothing
  of the screens takes the keyboard (`Tappable`, what every control of the game is): the keys
  are the island's — a control of PandaUI that was pressed keeps the focus, and Space would
  press it again instead of jumping.

How the game is built, where it differs from the obvious:

- **The game opens on a screen outside the island** (`UI/Title`; the game's side is
  `NeverlandGame::toTitle`, `enterIsland`, `titleView`, `titleState`). The island at home is
  there already — loaded, lit, open to the friends in the Wi-Fi — and is seen from the air: the
  view turns slowly around the place of the player, rises over what is built in its way and
  comes down behind it, and the player stands there as the animal chosen (the figure the others
  see, `Avatars`). What is chosen before playing lives on this screen, not in the menu of an
  island: which island to play, whose island to visit, who the player is, how the blocks look.
  A way into the game that is still to come — another world, another kind of play — is one more
  line of the panel of this screen (`Title::buildMain`, `way`) with a card of its own when it
  has something to choose; the menu of an island stays what one hand reaches while building.
  The layer of the HUD the island is played with is hidden meanwhile (`Hud::setPlaying`), the
  keys and fingers of the island do nothing (`m_onTitle` is a screen that is open), and the
  cursor is free. A visit begun here keeps the screen until the island of the friend has come
  (`sessionJoined`), and says why when it does not. "Main menu" of the menu of an island comes
  back here: a guest goes home first, and an island that changed is saved.
- **The player sends a star** (the sign of the HUD, the key H; `NeverlandGame::cheer`): three
  little stars rise over its head on every device of the island, with a chime. On the wire it
  is the emote 1 — the number it always was. The hearts are Tomi's alone: they rise over him
  when he is stroked.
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
- **An island is one layout** (`World/IslandGenerator.cpp`, `LAYOUT`): 112 cells from the middle
  to where it reaches farthest (`IslandGenerator::RADIUS`), a flat meadow of 64 in its middle
  (`MEADOW`) — room for a temple hill, not only for a house —, hills with trees around it,
  islets and clouds beyond, in a world of 352 cells. The seed names an island: it is in the
  save and in the welcome of the network. There is no way from an older layout to this one and
  no code that reads an older island: a number changed in the layout, or in the size of the
  world, is another island under everything built before, so it comes with a new number of the
  save and of the protocol, and the islands of before are left behind. The island stays an
  island: it has an edge, and the world around it is air. The paths of stepping stones begin
  at the rim of the meadow and lead outward: the meadow itself is left clear for what is built
  on it. The price of the size: an empty island is 640 000 vertices (the island of 72 cells
  was 300 000) and is made in about two seconds by the debug scripts of the editor.
- **The ground is a skin over its cells** (`World/Land.hpp`). The cells of the ground — grass,
  earth, sand, a path, the rock of the island, as whole blocks (`Land::is`) — stay cells: a
  block is put into one and taken out of one, and the light, the save and the network know
  nothing else. Where the ground lies in the open, what is drawn, walked on and pointed at is
  its skin: the tops of its cells with their corners moved up and down, never aside. A corner
  asks to be as high as the tops of the four by four columns around it say together (weights 1,
  3, 3, 1 each way, in whole numbers: every device comes to the same height). The corners over
  one another — the foot of a step and its top — are one point of the skin, so a step of one
  cell is a slope; a corner rises half a cell at most (`RISE`), and only where the tops around
  it lie under three clear cells — a body that stood there still does —, and comes down a cell
  at most (`FALL`). A step of two cells is a wall, as it was, and so are the flanks and the
  underside of the island. **What is built holds the ground** (`Land::holds`: anything but the
  air, the ground and a plant): a corner it touches stays where the lattice has it, so a house,
  a trunk and a boulder stand on flat ground and meet it in the faces of their cells; what is
  left of a step beside them is a bank, grown over as the top is. The earth is therefore not a
  material for sharp things: one block of it on a lawn is a low mound, one cell dug out a
  shallow pit with the earth showing, and only what is two cells high stands as a wall. The
  pictures of blocks and of islands show cubes (`Mesher::meshCell`, `meshScene`: there is no
  world around them). A game with the skin and one without it would stand a body at different
  heights on the same island: the number of the protocol went up with it.
  Who knows the skin: the mesher (`Skin` in `World/Mesher.cpp` — the heights and the normals of
  a chunk; the sides of a cell are as high as the skin leaves them, a plant is settled onto
  it); the body (`Player::collides`: a cell of the ground is as high as the highest of its skin
  under the feet; a step up is as high as the ceiling lets it be, so a slope is walked up under
  a low roof; the ground that falls away no faster than `SLOPE` is followed down, the body does
  not hop); the ray (`raycast`: the skin of a cell, also where it rises into the cell over it,
  and a plant where it is drawn — `cellBoxesAt` stands its box on the skin); the cat
  (`Land::standing`); the frame of the cell the hand points at. An edit that changes what its
  cell is to the skin (`Land::part`: ground, something that holds it, something in the way of a
  body) asks which corners it moved (`Land::patch` before and after, `Land::moved`) and meshes
  the chunks that draw them in the same frame — a chunk that knows beside one that does not
  would show the sky between them. The patch is as wide as what a corner reads (two columns
  each way, `Land::STACK` corners under it and over it): a rule that reads farther must widen
  it, and a new thing the skin asks of a cell is a new bit of `Land::part`.
- **A device has one island at home and any number kept** (`IslandSave`: `kept`, `putAway`,
  `bringBack`, `drop`; the files `island.nlsave` and `island.kept.<n>.nlsave` of the save
  folder). Leaving an island — for a kept one, for a new one — keeps it when somebody built on
  it and drops it otherwise, so the list holds only what is worth a way back; an island is
  deleted by its bin alone, with a second tap that says yes. A file is never written over by
  another island: the one at home becomes a kept file before anything takes its place, and a
  file the game cannot read — an island of another version of the game — is parked under a
  name the game does not look under (`IslandSave::park`: `island.unread.<n>.nlsave`), not
  deleted and not read again. An island has a name (`IslandSave::title`): what it began as,
  with a number where two are alike (`NeverlandGame::freeTitle`).
  The page of the islands (`Title::buildIslands`; the game's side is `NeverlandGame::listIslands`)
  shows each by a picture of what stands on it — `IconRenderer::scene`: the busiest spot of the
  island and what is built as densely next to it (a house, not a dot on a long lawn; the whole
  of a temple hill, not a corner of it), on a piece of lawn, drawn by the CPU like a block —
  over its name, and under them what a new island begins with, drawn the same way from the
  edits of the starter. A picture of a big island is a long piece of work — most of a second
  in a debug build —, so it is drawn on a thread of its own, one at a time, while the first
  screen is open (`NeverlandGame::drawIslandPicture`): `scene` reads only what it is given — the cells
  and the atlas as it was when the picture was asked for —, the card shows the sign of an
  island until its picture is there, and the game waits for the thread when it shuts down.
  The code that makes meshes keeps what it works with per thread (`thread_local`), and must
  stay so. A picture is kept by what it shows (the file, the seed, the number of edits, the
  look of the blocks), so opening the page again draws nothing. A card is
  as big as the screen lets it be (`Title::islandWide`): four in a row, and two rows with the
  heading between them on a phone held sideways; more islands are scrolled to. A new ready-made
  island is one more `Starter` (`World/Starters`: `COUNT`, `name`, `edits`, `spawn`) — the page
  shows it by itself.
- **A ready-made island is a plan in code** (`World/Starters.cpp` names them; each has a file,
  `World/StarterAcropolis.cpp`, …): edits put the way a player would put them, on the meadow,
  which is flat on every island — so the same plan stands on any seed, and a save and a guest
  take it like everything built. `Plan` (`World/StarterPlan.hpp`) has the hands for it: a cell
  (`put`), a box (`fill`), the cells around a rectangle each looking away from it (`rim`: steps
  around a platform, a cornice around a roof — their corners turn by themselves), the figure
  that fits a box as the area of two corners puts it (`figure`), a model with its other cells
  (`model`); and the pieces more than one island is built of: `hall` — a colonnade under a
  gable roof —, `ceiling`, `flight` — a stair up to a floor —, `statue`, `olive`, `cypress`,
  `theatre` — rings of seats. The acropolis is a terrace four cells high (65 by 71) with a
  stair and a gate of columns, a temple of eight columns by seventeen with a room of two rows
  of columns and a statue, an altar, a round temple of twelve columns under a dome, a shrine
  with a porch of six caryatids, a long hall along the west edge, a court with a round bench,
  busts, olive trees and a garden of cypresses, and a theatre of five rings against the foot
  of the terrace; its player appears on the path before the stair, between cypresses
  (`Starters::spawn`). It is asymmetric on purpose: a gate on the axis of the temple hides it.
  What building it taught, for the next plan: a cornice lies against a course of plain blocks,
  a cell out from the wall under it; a low roof is the gable figure put row by row between two
  pediments (`figureCells` lays the row along the longer side of its box: give it boxes one
  cell deep); two round figures that would share cells are put in the order that leaves the
  shared cells to the one that goes on to the other — the floor first and the steps around it
  after, the cornice first and the wall it runs around after: columns under a ring must carry
  the wall, not a cornice with nothing behind it —, and rings of seats stand against a body
  that reaches a cell past the widest of them, or hairline gaps show between the rings; a
  ceiling of coffers gets plain blocks over it, and a terrace is solid all through: what is
  hollow is drawn from inside, by nobody seen. The acropolis is 27 700 edits (a save of
  280 KB) and adds 510 000 vertices to the 640 000 of an empty island — capitals, coffers,
  cornices and round things are what costs.
  The three islands of the other styles are small beside it (4 500 to 7 400 edits, 110 000 to
  190 000 vertices each). The chapel (`World/StarterChapel.cpp`): a nave of four bays under
  ribbed vaults — a pointed arch on piers stands between two bays, for vaults that touch would
  be one vault —, pointed windows, buttresses with pinnacles, a round end under half a dome,
  and a tower with open arches for the bells, teeth, beasts of stone and a spire of eight
  sides. The church of five domes, "Golden Domes" (`World/StarterCathedral.cpp`): a white cube
  whose every side ends in three gables — a keel, a round one, a keel: gables of one shape side
  by side would be one gable —, flat columns on its walls, a great onion on a drum with windows
  and four small ones on thin necks — onions that touch are one figure, and five heads grown
  together are a heap of blocks —, round ends behind a screen of pictures, a porch on bellied
  columns under a tent, a bell tower under a tent of stone. The villa
  (`World/StarterVilla.cpp`): a house over a basement of rough stone, tall windows under
  pediments that lie on the wall (`Cell::ENGAGED`), a porch of six columns before each door,
  a flat roof behind a balustrade, a dome over a ring of columns in the hall, rooms to live
  in, and a garden of four beds inside hedges around a round bed with a statue.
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
- **The shapes come in sets** (`ShapeSet`, `ShapeInfo` — the table of the shapes in
  `World/Blocks.cpp`): the plain ones — a block, a slab, a layer, stairs, a roof —, the thin
  ones — walls and fences, with the tops of a wall: battlements —, and the sets of
  architecture: columns, moldings and the dress of a wall, arches and vaults, gables and domes,
  what is round in plan, ornaments. Every material takes the plain and the thin shapes, the
  gables, the domes and the round ones (`ShapeInfo::every`) — a dome of roof tiles, a round
  tower of logs —; the rest of architecture only a material it suits (`BlockInfo::ornate`):
  wood, stone, brick, plaster, marble, metal do; roof tiles, earth, leaves, cloth and glass do
  not (`Builder::shapesOf`). What a shape is to the game is a row of that table and not a list
  of shapes in the code: whether it is upside down when put high (`flips`), lets the light
  through (`clear`), is something a wall and a rail run into (`joins`), shades the corners
  beside it like a cube (`bulk`), goes with its back to the wall it was put on (`onWall`), lies
  on a wall that stands behind it (`engages`), is a figure of many cells and of which kind
  (`spans`, `figure`). A new shape is: a number at the end of `Shape` (the numbers are in the
  saves), its row and its place in `Blocks::shapes()`, its faces — in `cellFaces`
  (`World/ShapeFaces.cpp`), or in `World/FigureFaces.cpp` and `World/FacadeFaces.cpp` — and its
  boxes in `cellBoxes` (`World/Shapes.cpp`), and — when its neighbours make it — its rule in
  `World/Shapes.hpp` or `World/Figures.hpp`.
- **A cell keeps its shape in a byte and how it stands in another** (`Cell::shapeId`,
  `Cell::stance`: the facing, the flip, the toggle, and whether it lies on the wall behind it —
  a half column, the pediment over a window). The save keeps a cell so (version 9: only a file
  of this number is read), and the network sends it the same way (protocol 6).
- **The shapes of architecture are not squeezed into one cell: they grow from the cells they are
  made of**, each cell finding its part every time it is asked for (`World/Shapes.hpp`) — as the
  corner of a stair does, so a thing changes by itself when a cell comes or goes.
  A column of any order, a pilaster, a pier, a pedestal are the cells stacked: a base where the
  pile begins, a capital where it ends (`stackedOn`). The orders are `Column` (the plain, Tuscan
  one), `ColumnDoric` (a plinth and one roll for a foot, a fluted shaft), `ColumnIonic` (scrolls that look where the cell
  faces), `ColumnCorinthian` (a bell of leaves). An obelisk tapers over its whole pile
  (`pileOf`).
  An architrave, a frieze, a pedestal and a rusticated block are dressed blocks: their bands and
  joints show on the sides that are free, and where a full block or a block of their shape
  stands beside them they go on flush (`dressedJoinsOf`) — a row is one beam, a wall one wall,
  a corner turns by itself.
  A belt, like a cornice, lies along a wall and turns its corners the way stairs do
  (`stairFormOf`); it is a real outline (`molding` in `FaceKit.cpp`), and the two runs of a
  corner meet on the diagonal of the cell.
  The faces of all of them come from one small kit, `World/FaceKit.hpp` — `flat` (a face
  wound for its normal), `lathe` (a line turned around an upright: shafts, rolls, bells, urns),
  `molding`, `banded`, `relief` (a side of a block as fields at different depths), `slice`
  (what lies between two lines across a cell: arches, gables), and, for a body larger than a
  cell, `revolve`, `washer` and `section`: the piece of a surface around an upright that falls
  into the cell, cut to it —; a round surface carries a normal for each corner (`Face::smooth`)
  and is lit smoothly.
- **A figure of many cells is the group of its cells** (`World/Figures.hpp`). The cells of one
  shape that touch are a group; each of them finds, every time it is asked, the box of its
  group and its own place in it, and shows the piece of the figure that lies inside it. So a
  figure is built the way anything is built of blocks — in steps — and comes out smooth, and it
  changes by itself when a cell comes or goes. A cell of the group the figure does not reach —
  the corner of a square meant as a circle, a block in the opening of an arch — stands as a
  plain block: it is seen and can be taken away; so does every cell of a group larger than a
  figure may be (`FIGURE_RUN`, `FIGURE_ROWS`). A figure depends on the cells of its own shape
  only, so an edit meshes again the box of its group as it was and as it is, at once
  (`figureBoxAt`, `VoxelWorld::markUrgentBox`); the groups found are remembered until a cell of
  the world changes (`VoxelWorld::revision`).
  An arch (`archOf`): its span is the width of its group, its crown the highest row, and it
  springs from the lower of the feet of its two ends — legs let it rise: a round arch to a half
  circle, half its span in rows. What is left of its rows over the line is solid. The line is
  round (`Arch`; `ArchInverted` is the same upside down — two rows make a round window),
  pointed, a keel, or a quarter of a circle (`ArchHalf`: a buttress, the brace under a
  balcony); `ArchMolded` has a band along the line and a keystone, `ArchBlind` is that band
  alone, thin, on a wall. Rows of arches one behind another are a tunnel. A gable (`gableOf`)
  is what is under its line: its foot is the lowest row of its group, and it rises as high as
  the group is built — a triangle to any slope, a round one to a half circle, a keel —; of
  roof tiles it is a roof, of plaster the gable wall of a house, and a pediment is the same
  with a frame and a sunk field.
  A vault (`vaultOf`) fills the box of its group: two tunnels that cross, solid over them up
  to the flat top of the box — it stands on the four corners of its bay, its sides are arches
  (`VaultRib` is pointed, with a rib under each groin). Bays next to each other are kept apart
  by a row of arches, as in a loggia.
  What is round in plan (`roundOf`: a block, a wall, a slab, stairs, a cornice, a belt) is a
  group in one layer, cut by the circle that fits into its box; a group twice as long as wide
  is half a circle. A block and a slab are the whole disc, a wall its rim a cell wide; round
  stairs are a ring of two steps that rise toward the ring that lies higher — toward the
  middle (a podium) or away from it (the seats of a theatre). A cell is cut round only where
  it is open: against a block or a round body of another shape it goes on to its sides — the
  floor of a tower inside its wall, the core of a podium inside its steps meet without a gap.
  A molding runs around a wall a cell narrower, and the cells the circle between the two
  passes through show a piece of both (`roundFaces`). A dome, an onion, a spire and a tent of
  eight sides (`domeOf`) fill the box of their group in space: as wide as the box and as high;
  a dome is a shell a cell thick, one walks under it. The skin of a round body lies a little
  inside the circle that names its cells (`FIGURE_SKIN`) and is lit by the air its corners look
  into (`Mesher`), not by the cells beside it: those are pieces of the same skin and the room
  behind it.
  The area tool puts a figure at once: with a shape of a figure in hand, the box between its
  two corners takes the cells of the figure that fits it (`figureCells`) — an arch across the
  longer side of the box with legs of plain blocks under it, a dome as wide and as high as the
  box. The picture of a figure on a button is a small figure and not a piece of it
  (`pictureOf`, `Mesher::meshScene`). A piece so thin that nothing of it can be touched — the
  tip of a round wall in the corner of a cell — is not in the way: what is put into its cell
  takes its place (`Builder::givesWay`).
- **The dress of a wall and the ornaments** (`World/FacadeFaces.cpp`). A frame is a block whose
  free sides step back toward what is open beside them — the surround of a window, of a door;
  around an opening its cells make one frame, corners too. A panelled block has a sunk field
  on every free side: the panel of a pedestal, the coffer of a ceiling. A medallion has a round
  one. A niche is hollowed out of its front; piled, the hollow goes up through the cells and
  ends in a shell. A battlement is a parapet with a tooth, in a row teeth and gaps of one
  width; a swallowtail ends in two points. A quatrefoil is a thin slab with a hole of four
  leaves that joins like a lattice. A column put on the side of a wall is a half column
  (`Cell::engaged`). A pinnacle tapers over its pile like an obelisk; an acroterion, a finial
  and a cross stand on what they crown — a cross on an onion has three bars.
- **A cornice, a column and a balustrade** (`Shape::Cornice`, `Column`, `Balustrade`; the
  geometry is the game's own). A cornice is a molding in steps with a row of teeth
  (`CORNICE_BANDS`): as it stands it is the foot of a wall, wide below; put on the upper half of
  a side it hangs upside down, its shelf up — the cornice under a roof — exactly as a stair does,
  and like a stair it lies with its back to the wall it was put on and turns its corners itself
  (`stairFormOf`; around a corner the teeth close into a plain step). Its picture on the screen
  is the cornice, shelf up: as it stands it would look like a stair. A column is a round shaft
  with a base where it stands on something that is not a column and a capital where no column is
  over it, so cells one on another are one tall column. A balustrade is a rail on little pillars
  that joins like a fence (`joinsRail`): a row passes through a cell, and a post stands where the
  row ends, turns or meets another.
- **A lattice is a shape too** (`Shape::Lattice`): a thin grid of slats, four across the height of
  a cell and four along its width, so cells in a row and one on another make one even grid. Of
  wood it is the trellis of a garden, of metal the grille of a window. It joins what a thin wall
  joins, the same way (`latticeJoinsOf`); one that joins nothing stands across the look of the
  player who put it.
- **Figures of stone are models** (`Tools/make_models.py`): a statue and a caryatid two cells
  high — the caryatid ends in a slab that carries a beam, like a column —, a bust for a
  pedestal, a gargoyle that leans out of the wall it was put on. They are marble until painted.
- **The small things of a house and a garden are models with a rule each** — a gate, a shutter, a
  ladder, a chain, a torch, a candle, a vine. The rule is data of the kind (`BlockInfo`,
  `World/Blocks.cpp`), not a check for the kind in the code:
  `opening` — a tap opens and shuts it, and open it lets a player through: a door, a gate, a
  shutter. How such a model stands is `ModelPose` (`World/Shapes.hpp`): a door and a gate swung
  around the hinge to the side of their cell, a shutter stood up against the back of its cell. A
  gate stands in a fence as a door stands in a wall (`across`: a thin wall, a fence and a
  balustrade run into the one in their line). A shutter is modeled lying — so it is a hatch — and
  is put like a slab, low or high in its cell; on the side of a wall it begins open, the shutter
  beside a window.
  `onSide` — the kind a thing is when it was put on the side of a block: a torch leans out of the
  wall, a chain runs out of it. The catalog and a hand hold the first of the two
  (`Blocks::held`).
  `hangs` — put against a ceiling it is lifted under it: a lantern, under a chain too.
  `climb` — a ladder, a vine: a player whose feet are in its cell does not fall but slides down
  slowly, goes up when walked into the wall behind it or with the jump held, and stays where it
  is with Control (`Game/Player.cpp`) — as in the block games.
  A flame is a part of a model that is there only while the thing is lit
  (`Models::Part::Fire`): a tap puts out a torch, a candle, the candle of the cake.
- **The blocks have looks to choose from** — packs (`Tools/make_textures.py`, `PACKS`): the same
  atlas with some of its tiles made another way, so a pack costs a texture and no geometry (a
  second one only when it glows in its own way: a pack that glows as the first does shows the
  glow atlas of the first).
  Meadow is the look the game begins with. Old Town has olive grass, orchard leaves, limestone,
  clay in dark timber frames and woven rugs. Minecraft uses the pixels of Java Edition 1.21.1
  and matching 16×16 drawings for Neverland materials. Its sources are listed in
  `Tools/packs/minecraft/SOURCES.md`. A look is chosen on the first screen ("You" — "Blocks": a brick
  of each look with its name) and changes at once: the materials of the island get the atlases
  of the pack (`NeverlandGame::applyPack` — `packAlbedo` and `packGlow`, fields of the game
  script in the order of `Generated/Packs.hpp`), the pictures of the blocks on the screen are
  drawn anew from it (`IconRenderer::setAtlas`, `Hud::blocksChanged`) and the chips come from
  the emitter of that look. The look is a choice of the device, kept in its save by its number —
  a new pack goes to the end of `PACKS` — and is not sent over the network: two players may see
  the same island each in their own look.
- **The light is the world's own.** A cell holds how much of the sky reaches it and how much of
  the lamps around (0..15 each): the sky comes down the open columns and creeps a cell a level
  into the rooms, a lamp fills the cells around it a level less a cell — around corners, not
  through walls. The mesher writes it into the vertices (`color.a` — the lamps, `light` — the
  sky, `color.rgb` — the paint times the shade of the corner between blocks), and the shader of
  the blocks (`Assets/Shaders/blocks`) adds the sun with its shadows, the sky light times the
  share of the sky, and the lamps. So the island has any number of lamps and the frame pays for
  none of them: the project runs without the `lamps` shader feature, and without `ssao` — the
  corners are shaded in the vertices. A corner of a face takes its light from the clear cells
  of the layer before the face, each by how near its middle is to the corner (`Builder::light`
  in `World/Mesher.cpp`): at a corner of the cell that is the four cells around it, as blocks
  are lit everywhere; a corner that lies in the middle of its cell — a piece of a round step,
  the top of a round block — gets what lies between them, so the pieces of a figure that meet
  are lit alike where they meet. The skin of a round body is lit by the air along its normal;
  where the cells there are pieces of the body and hold no light of their own, by the air a
  step farther. A cell that is not clear holds no light: a corner must never fall back to the
  light of such a cell — that is a black patch on a white step. An edit computes the light again only in the box it can
  reach, and only the chunks whose light did change are meshed again; the chunks the edit itself
  touched are meshed in the same frame.
- **The furniture is models.** `Tools/make_models.py` writes them (`Assets/Models/*.gltf`, low
  poly, colored by their vertices; the alpha of a vertex color says what the face is: fixed,
  takes the paint of the cell, glows when the lamp is on, glass, a flame) with the kit of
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
  stairs and roofs rise away from the player, a slab, a stair, a roof, a cornice, a belt and a
  shutter hang from above when put on the upper half of a side, a slab onto a slab makes the
  block, furniture looks at the player, what hangs on a wall — a painting, a pilaster, a
  bracket — takes the side it was put on, a lantern put against a ceiling hangs from it. A piece
  of an arch or of a gable put on the side of a block goes on from that side — an arch springs
  from the pier one taps —, and put on a floor its row lies across the look of the player; put
  against a piece of its own shape it stands as that one does — the next cell of a row, of a
  pile. A half arch rises away from the player, or from the side it was put on. A column put on
  the side of a wall lies on it — a half column —, and so does a pediment, also when a wall
  stands right behind where it is put: the pediment over a window. There is no button that
  turns a block.
- **The hands**: nine slots on one tray. A block chosen among all the blocks, or picked from the
  island, takes the slot that holds it already, else the first place — the others move over and
  the last one leaves. A slot holds a block with its shape and its paint and shows it so. What
  is in hand, tapped again (or Q), opens its choices next to it, and one tap makes a choice: the
  slot in hand — the five plain shapes of its block in a row and the paints under them (a block that
  takes no paint has no paints, a flower has no choices at all); the brush — the paints it
  paints with, the one on it shown as a drop. The row of shapes ends with the shape in hand,
  when it is not a plain one, and with a door — a little temple — to all the other shapes: a
  window like the one of the blocks, the sets on top as signs and the shapes of the open set
  below, each with its picture and its name; it opens on the set of the shape in hand. The
  brush repaints what stands; a block is placed in the paint of its slot.
- **Controls** (`Game/Controls.hpp` tells them in full). With a mouse the cursor is locked and
  looks around; the left button breaks, the right one places or uses, held they repeat; the
  cursor is let go for the blocks (E), the choices of what is in hand (Q), the menu (Esc) and
  while Alt is held; P takes the brush. With
  fingers the left thumb walks, a drag looks, a tap uses the tool and a finger held still breaks —
  and until it is lifted goes on breaking what comes under it, a block every 0.3 s: it may stay
  and dig in, or move — it looks around then, as a drag does, and the breaking goes on where it
  is, as with a held button of the mouse. What is done once is not done again by a hand that
  stays (`Tap::again`): the paint taken by a held finger, a corner of the area. A block broken is a
  light tap of the phone in the hand (`Bamboo::Haptics`). A jump pressed twice starts and ends the
  flight — Space, or the button of the screen; in the flight Space rises and Control (or the
  second button) sinks — his choice: the block games sink with Shift. On a ladder Control holds
  the player in place. A run is twice a walk, on
  the ground and in the air: Shift with the keys, the stick pushed to its rim with a thumb
  (`MoveIntent::move` carries the pace as its length).

Generated content — run after changing the generator, then open or Reload the project:
`Tools/make_textures.py` (the block atlas with the twins for the paint — one for every look of
the blocks: `Assets/Textures/blocks_albedo.png` and `blocks_glow.png` for the first,
`Assets/Textures/Packs/<pack>_albedo.png` for another, with a `<pack>_glow.png` only when the
pack glows in its own way —, `Generated/AtlasTiles.hpp` and `Generated/Packs.hpp`), `Tools/make_models.py` (the furniture and `Generated/ModelList.hpp`),
`Tools/make_sky.py` (the four skies), `Tools/make_sounds.py` (every sound but the steps and the
music, which are recordings),
`Tools/make_icons.py` (the sheet of the signs of the screen, `Assets/Textures/icons.png`, and
`Generated/Icons.hpp`), `Tools/make_world.py` (the materials and `Assets/world.world` with the
script fields — the atlases of the looks, the clips of the sounds and the pieces of the music
among them — and an emitter of chips for every look; it reads the ids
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
first screen (`UI/Title.cpp`, `MUSIC_CREDITS`): a piece that asks for credit goes into both.

An icon of the screen may be a picture too, as a tile may (below): `Tools/icons/<name>.png` (the
name as in `Generated/Icons.hpp`, in lower case; square, on a transparent background; a sign —
anything but the star and the faces of the animals — white, the game tints it) takes its place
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

Another look of the blocks takes pictures the same way, from a folder of its own:
`Tools/packs/<pack>/<tile>.png` (the name of the pack as in `PACKS` of `Tools/make_textures.py`:
`Tools/packs/oldtown/brick.png`). A tile of a pack is its picture, else what the pack paints
itself, else the tile of the first look. A new pack is a line of `PACKS` — its file name, the name
a player reads, its painters and whether its pictures are pixel art —, then the tool, the project
opened in the editor once (the new textures get their sidecars), `Tools/make_world.py`, and a
build of the scripts (`Generated/Packs.hpp` changed). Pictures and models are made for Neverland.
The Minecraft pack is the exception for the textures listed in its source notes. It uses
nearest-neighbour sampling and uncompressed atlases so the source pixels keep their colors and edges.

The project is tuned for phones: no SSAO and no lamps in the frame (see the light above), two
shadow cascades over 60 m with the fixed filter of four taps (`softness` 0 in
`Tools/make_world.py`: the soft edge of a sun that is a disc costs twenty-eight taps a lit
pixel), and the shader of the blocks asks for the shadow only on the sides that show the sun. A build for an iPhone needs the team and a bundle
identifier of its owner: chosen in Xcode (Signing & Capabilities of the exported project — they
stay through the exports that follow and are in no file of the game), or written in
`Export/CMakeLists.txt` (`DEVELOPMENT_TEAM`, `BUNDLE_IDENTIFIER`).

Two games on one Mac find each other only after macOS allows them the local network (System
Settings → Privacy & Security → Local Network, for PandaEditor and for the built game); a test
names the other island by hand instead: `NEVERLAND_ISLANDS=127.0.0.1:47017` in the environment of
the second editor adds it to the Friends page of the first screen. A game that is only looked at — a test, a picture — keeps
to itself with `NEVERLAND_ALONE=1`: its island is not opened and not announced. How the pieces of
the music go into each other is heard without waiting for their ends with
`NEVERLAND_MUSIC_TAIL=12`: every piece starts twelve seconds before its end (the log names the
piece that begins). The save of a game in the editor is `.Panda/SaveData/island.nlsave`, and the
islands kept lie next to it (`island.kept.<n>.nlsave`); a file of another version of the game is
parked there as `island.unread.<n>.nlsave` and may be deleted by hand.

## Structure

- `Assets/` — worlds (`.world`, JSON: levels, and the parts placed in them), materials (`.mat`,
  JSON), textures, meshes (glTF). Next
  to each asset file the editor keeps a `<file>.pmeta` sidecar (asset id and import settings):
  together they are the asset registry. Only what lies in `Assets/` is an asset.
- `Scripts/Neverland/src/` — the scripts of the game, built into a library the editor
  loads. A project is written in one language, the `"language"` of `.Panda/project.json`. How a
  script and its fields are written in it, what the build is described by and where a library is
  added: `Scripts/Neverland/AGENTS.md`.
- `Scripts/Neverland/scripts/` — shell scripts for the builds (see "Building scripts").
- `.Panda/` — `project.json` (the project settings: text, edit it like any other file) and
  service data the editor writes (`scripts-manifest.json`, the caches, cooked data). Its
  `"name"` is the name of the project: the folder `Scripts/Neverland`, the script library
  and the game are called by it, so a new name is given to all of them at once. The folder of
  the project may be called anything.
- `.Panda/sdk` — a link to the PandaSDK of the editor, which the editor makes when it opens the
  project: the build files name the engine by it, and its documents are `.Panda/sdk/docs`. Not
  committed.
- `.mcp.json` — where an MCP client finds the editor of this project (see "The running editor").
- `Export/` — the standalone game: its entry point, its icon.
- `.zed/tasks.json` — tasks for the Zed editor (build, open the project of the game).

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
| `play`, `stop` | runs the game inside the editor — in the world on screen, or with `from: "startWorld"` from the start world of the project — and returns to editing |
| `build` | builds the scripts (or, with `target: "export"`, the game) the way the editor does and answers with what the build said, the compiler errors included; the editor loads scripts that were built |
| `export` | the game as it will ship: cooks its data and answers with what the pack holds and which assets were left out; `action: "run"` plays the built game by itself and answers with its log and the picture of its last frame |
| `camera` | places the editor camera of the `world` view |
| `save` | writes what the user changed in the editor to the files |
| `open_world`, `restart`, `quit` | another world in front (a level or a part such as a lamp), a new start of the editor |

## Working rules

- **Check your own work.** After editing files call `reload`, read its answer and `logs` for
  errors, and look at a `screenshot` before saying that something works. `play` and a
  `screenshot` of the `game` view show the game itself.
- **What a still picture cannot show is the user's to check**: motion, input, sound, the feel of
  the game. Say what to try.
- **Without the tools, ask.** If the editor's tools are not there (the editor is not running, or
  `"mcp"` is off in `.Panda/project.json`), do not launch the editor yourself: ask the user to
  look at the editor — it takes the changes by itself when it is in front — and to report what
  they see.
- `reload` synchronizes the editor with the disk in a single call: it rereads changed assets,
  the fresh script bundle and the world (by mtime). Broken world JSON is safe — the editor
  reports the error and keeps the current world. A file that changed on disk and also has
  unsaved edits in the editor is a conflict: `reload` fails and names it, and the user decides
  which version stays (do not pass `discard` without asking).
- An editor the user has in front does the same by itself a moment after a file changes (the
  user has no command for it), and leaves a document with unsaved edits alone. Still call
  `reload` after your edits: it works whether the editor is in front or not, and its answer
  tells what was taken.
- Build the scripts yourself (see "Building scripts") — the editor picks up the fresh library.
- New asset files are registered by the editor; do not edit `.pmeta` sidecars by hand.
- Detailed formats: one short page each, in `.Panda/sdk/docs/reference/`.

| About | Page |
|---|---|
| a world, its components | `world-file.md`, `components.md`, `physics.md` |
| a world placed in a world | `placed-worlds.md` |
| an asset, a material, a glTF model | `assets.md`, `materials.md`, `gltf.md` |
| a shader, a sky, particles | `shaders.md`, `shader-includes.md`, `sky-shaders.md`, `particle-shaders.md` |
| scripts, their fields, the API, the network | `scripts.md`, `fields.md`, `api.md`, `net.md` |
| the interface of the game | `interface.md`, `own-view.md`, `look.md` |
| the project, what a frame costs | `project.md`, `budget.md` |
| the exported game | `export.md`, `export-check.md` |
| the tools of the editor | `mcp.md` |

## Editing a world (`.world`)

A world is one JSON file under `Assets/`: `{"entities": [...]}`, and the entities form ONE tree —
one root (`"parent": 0`), everything else under it. Add new entities under the root (or deeper),
never beside it. Minimal entity:

```json
{
    "id": 2847561930,
    "tagComponent": { "tag": "MyEntity" },
    "relationshipComponent": { "parent": 2323607595, "children": [] },
    "transformComponent": {
        "position": {"x":0,"y":0,"z":0},
        "rotation": {"x":0,"y":0,"z":0,"w":1},
        "scale": {"x":1,"y":1,"z":1}
    },
    "scriptListComponent": { "scripts": [] }
}
```

- `id` — a random uint32, unique within the file, not 0. Generate it and check with grep.
  `parent` — here the root of the starter world (`Assets/world.world`); in another world, its root.
- `rotation` — a quaternion (identity = 0,0,0,1), not Euler angles.
- The hierarchy is two-sided: the parent's `children` AND the child's `parent`. `parent: 0` is
  the root of the world, and a file has one (a file with several is read with a root made for
  them, and the editor reports it). The positions of children are in the parent's local space.
- Optional components (camera, light, meshes, physics...) are just keys next to the others; the
  full list and the exact fields are in `components.md`. For an unfamiliar component, build it
  once in the editor, save the world and use the JSON as a sample.
- References to assets (mesh, texture, world) are ids from the assets' `.pmeta` sidecars
  (`<file>.pmeta` next to the asset file, key `id`).

## Worlds placed in worlds

Any world can be placed in another one — a lamp in a street, a car in a level. A world places
another with one entry in `entities`:

```json
{
    "id": 4100100001,
    "world": 3100002001,
    "relationshipComponent": { "parent": 2323607595, "children": [] },
    "tagComponent": { "tag": "Hall Lamp" },
    "transformComponent": { "position": {"x":3,"y":0,"z":1}, "rotation": {"x":0,"y":0,"z":0,"w":1} },
    "overrides": [
        { "entity": 78, "pointLightComponent": { "intensity": 20 } }
    ]
}
```

- `world` — the asset id of the placed world (its `.pmeta`). `id` — the id of the instance (it is
  the root of the placed world, placed here), unique in the file like any entity id.
- Nothing of the placed world is copied: the entry holds only what THIS instance has of its own.
  The component keys of the entry are for the root of the placed world; `overrides` are for the
  entities under it, each named by `entity` — its `id` in the placed world's file. Write only the
  fields that differ; `null` removes a component; a field of a script is
  `"scriptListComponent": {"scripts": {"<Class>": {"scriptFields": {"<field>": {"value": …}}}}}`.
- Always write the name (`tagComponent`), the `position` and the `rotation` of the instance:
  they are its own and never follow the placed world.
- To change every instance, edit the placed world's file; to change one, edit its entry. An
  entity of the world file whose `parent` is an entity of an instance is an addition to that
  instance alone — to give it to every instance, put it into the placed world's file.
- The other entities of an instance have no ids in the file: they are derived from the id of
  the instance and the id in the placed world (the formula and the rest of the format:
  `placed-worlds.md`).
- A script takes a world in a field of the type world (`"type": 5`) and places it with
  `instantiate` of `WorldAPI`, or goes to it with its `load`.
- Many copies that need not live — a swarm, a forest — are not instances: the `world` of a
  `particleEmitterComponent` makes every particle the meshes of the world, and a tree layer of
  a terrain takes a world for its trees, colliders included (`placed-worlds.md`).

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
- `name` — the name of the script class, as the sources declare it.
- `type` as a number: 0 integer, 1 float, 2 entity, 3 texture, 4 material, 5 world, 6 font, 7 mesh, 8 asset (the
  manifest has the same types as words).
- `value`: integer/float — a number; entity — the id of an entity of THIS world; texture/
  material/world/font/mesh/asset — the asset id from the asset's `.pmeta` sidecar. A list field
  (`"list": true` in the manifest, a list in the class) has an array of such values:
  `"value": [3100002001, 3100002002]`, `[]` when empty.
- List EVERY field of the script: a field that is not listed is written as zero when Play
  starts — the value the sources give the field is not used.
- A script without parameters: `{ "name": "MyScript", "scriptFields": [] }`.

## Assets and materials

- Put the file into `Assets/` and call `reload`: the editor registers new files (by itself
  while the user has it in front, on `reload`, on opening the project) and assigns their ids in
  the `.pmeta` sidecars — read the id of a new asset from its sidecar afterwards.
- Textures: `.png/.jpg`. sRGB (color) by default; DATA maps (normal, roughness, noise) need
  sRGB switched off — ask the user to toggle it in the texture inspector.
- Meshes: `.gltf` (+ `.bin` and textures next to it). For every glTF material the editor creates
  `<name>.mat` next to the mesh; meshes of one folder share materials by name.
- A material (`.mat`) is JSON `{"shader": 17, "inputs": [{"name","type","value"}]}`. `shader` —
  the asset id of its shader: built in (17 PBR, 11 Lit, 9 Unlit) or a shader of the project (the
  `id` of its `.pmeta`); without `shader` the material is PBR. `type`: 0 float, 1 uint, 2 vec4,
  3 texture (value — asset id, 0 = empty), 4 color (value — {x,y,z,w}). Edit the values freely;
  the SET and the ORDER of the fields are the shader's contract, do not change them. Create a new
  material in the editor (choosing a shader fills in the field template); to change the shader,
  choose it in the material's tab — the fields follow it. A material may name a `parent` (the
  asset id of another material): it takes from it every field it does not list, so its file
  lists only its own values.
- The sky of a world is a material as well: `skyComponent.material` names it, and its shader is
  a sky shader (`#include "panda/sky.hlsli"`; `sky-shaders.md`) — it
  draws the sky and, from the same light, the light of the sky in the world. The project's own
  sky is `Assets/Sky`: a gradient that follows the sun; change the fields of `sky.mat` or its
  shader freely. A photograph of the sky is a material of the built-in shader Sky Picture (2):
  `picture` (an equirectangular texture) and `exposure`.

## The exported game

The game starts in the start world of the project (`startWorld` of
`.Panda/project.json`) and carries only what that world reaches: its assets, the worlds its
scripts hold in `WorldHandle` fields, and what those use. An asset nothing reaches is left out,
and the cook names it in a warning. So:

- a script gets an asset through a published field and from nowhere else: an id written in
  the code names an asset the game was not given;
- a script that chooses among several assets publishes a list of handles (`levels`) and takes
  an item of it;
- to check an export: `save`, `export` (read the warnings and the list of what was left out),
  `build` with `target: "export"`, then `export` with `action: "run"` and look at the picture.

## Building scripts

1. Edit the code (the script skeleton and its fields: `Scripts/Neverland/AGENTS.md`;
   what a script and a field are: `scripts.md`, `fields.md`).
2. Build. With the editor running, call its `build` tool: it answers with the output of the
   build — the compiler errors are there — and the editor loads the library when the build
   succeeded and updates `.Panda/scripts-manifest.json`. A source file that was added is taken
   by the next build. Fix compilation errors yourself, using the output.
3. Without the editor, build from a terminal:
   `Scripts/Neverland/scripts/build_scripts.sh debug` (the Zed task "Build Debug").
   A running editor picks up the fresh library (by mtime): on `reload`, or by itself when the
   user has it in front. In a checkout no editor has opened yet the link to the SDK is made by
   hand: `ln -s <PandaSDK> .Panda/sdk`.
