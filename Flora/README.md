# Flora

<img src="../Pictures/Flora.jpg" alt="A road through a meadow in flower" style="width:1000px;"/>

A 2,048 × 2,048 m landscape for looking at low-poly vegetation at walking height and across
a valley. A winding cart road cuts through a meadow. The higher ground carries mixed stands,
patches of conifers and broadleaved groves. Shrubs gather along their edges and in the folds
of the land. The trees, plants, terrain and materials are ready to use in `Assets`.

Use a matching current PandaEditor and PandaSDK. This scene uses the shared impostor baker
for 26 models and the seasonal terrain material. Rebuild the scripts in the editor if needed,
open `Assets/world.world` and enter Play. VegetationLab and Blender are only needed for
authoring. Allow the distant crowns a few seconds to fill in at first load and after a change
of season. The baker renders one angle per frame.

## Looking around

The camera starts in the middle of the map. In Play and in the standalone game the number
keys move it to these views. The lighting stays as you set it.

| Key | Place | World X, Z in m | Height above ground |
| --- | --- | --- | --- |
| 1 | Opening view across the road, rowan and field oak | 0, 0 | 1.7 m |
| 2 | Road through the flowers and hawthorn | 0, 9.1 | 1.66 m |
| 3 | Willows among the meadow grasses | 4, −2 | 1.36 m |
| 4 | Clover at the forest edge | −75, −105 | 1.6 m |
| 5 | Ferns and bilberry in a patch of light | −86, −115 | 0.7 m |
| 6 | Among pines, spruces and birches | −102, −122 | 1.67 m |
| 7 | Above the road and the solitary oak | −10, −12 | 19 m |
| 8 | Juniper on the ridge | −82, −96 | 1.61 m |
| 9 | Hazel under the broadleaved canopy | 90, 125 | 1.62 m |

- Move with **W A S D**. Hold **Shift** for five times the speed. **Q** lowers the camera
  and **E** raises it. Turn with the arrow keys or drag with the right mouse button.
- **T** cycles through low sun (9°), sunset (1°), high sun (60°) and the starting light (28°).
- `FloraTour` on the Camera follows the elevation of the Land and stops at its boundary.
  It can pass through plants and trunks. Set `speed` in metres per second on the script.
  The table of views lives in `Scripts/Flora/src/FloraTour.cpp`.

For the view across a distant meadow, place the editor camera at (176, −424), 1.7 m above
the ground, and look towards (0, −200).

## A year in the valley

Set `year` on Season in the world. Try 0.082 for the first foliage, 0.25 for summer,
0.584 for the first gold birches and red rowan, 0.633 for leaf fall under the trees and
0.86 for bare deciduous trees among the conifers. Each species has a calendar in
`Assets/Vegetation/<Species>/crown.mat`. The timing varies between trees and between leaves.

`Assets/Terrain/land.mat` carries `grassSeason` with two intervals of the year. The meadow
greens up over 0.037–0.17 and dries over 0.428–0.753. The alpha of `dryGrassColor` sets
the strength of the dry tint. This reaches the blades, the plant meshes and the distant
grass on the ground together. Flower heads stay on their stems through the dry season.
`farGrassContrast` controls the variation across distant patches. The grass distance in
`.Panda/project.json` is 92 m.

## Planting

- `Assets/Terrain/land.terrain` contains the heights, the masks for meadow, forest floor,
  earth and gravel, 16 grass layers and 46,095 woody plant positions in 26 layers.
  `land.mat` supplies the four surfaces.
- `Assets/Vegetation` holds the 28,680 original trees as variations of Pine, Spruce, Birch,
  Oak, Maple and Linden. A forest pine grows among neighbours. Spruce, Oak and Linden
  lose their lower branches as they grow to leave room for understory.
- A second pass adds 17,356 plants in groups. Hazel favours shade, hawthorn the open verges,
  willow the hollows and juniper the drier ridges. Rowan often heads a group. A separate
  pass places 59 wide-crowned field oaks in clearings, including one across the road from
  the camera. The two passes have their own random streams.
- The grass layers include two carpets of blades, dry patches and short forest tufts.
  `Assets/Meadow` holds the four meadow grasses (Tufts, MeadowGrass, Vernal and Hairgrass),
  six flowers (Daisy, Buttercup, Clover, Bellflower, Clary and Yarrow), Fern and Bilberry.
  The meadow plants use three crossed cards each. Fern and Bilberry use bent shoots with
  the wind weight in the alpha of `COLOR_0`.

## Growing the assets again

Each of the twelve species has its own Growth recipe next to its models, for instance
`Assets/Vegetation/Hazel/hazel.veg`. Edit that file in VegetationLab. The Lab library can
change independently. The original six forest species retain their original growth sequence
and shoot recipes. Hazel, Hawthorn, Willow, Juniper, Rowan and FieldOak grow individual
leaves or needles on the wood. All twelve export with **Bake branches** enabled.

1. Build VegetationLab in `../../VegetationLab` or set `VEGETATIONLAB_PATH` to its repository.
   From the Flora directory run
   `python3 Tools/make_trees.py Hazel Hawthorn Willow Juniper Rowan FieldOak`.
   Omit the names to rebuild all twelve species. The script exports consecutive seeds starting
   at the saved seed. FieldOak uses 7 and 8. Pine and Birch have three variations each, the
   other species two.
2. Open the project or reload it in PandaEditor to import the files. Keep each asset and its
   `.pmeta` together. Each model binds its own branch atlas and inherits the species settings
   from `crown.mat`. The deciduous atlases include a leaf map. The original leaf images are
   inputs to the Lab and stay out of the cooked game.
3. To refit falling leaves after changing the crown, run
   `python3 Tools/make_terrain.py --leaf-fall Rowan FieldOak` and reload. Omit the species
   names after `--leaf-fall` to refit all emitters. This leaves the planting intact.

**Running `python3 Tools/make_terrain.py` without options replaces the entire terrain,
including manual edits.** Use it to regenerate the landscape and planting. It also updates
plant materials, falling-leaf materials and tree worlds.

In `make_terrain.py`, `SEED` controls the hills and planting. The centre stays 20 m above the
world origin. `STANDS` sets the mix of trees, `UNDERSTORY` sets the spacing and scale of smaller
plants, and `ROADSIDE_OAK` fixes the first landmark. `PLANTS` sets the share of each soil, spacing,
tone and distant appearance of a grass or flower. The generator writes the tone into both
`grass.mat` and the far colour of the layer.

### The forest floor

The source files are in `Tools/Fern` and `Tools/Bilberry`. Each plant has a VegetationLab
recipe for a shoot and an editable Blender 5.3 model for the arrangement and curve of its cards.

| Plant | Lab recipe | Lab output | Texture in the plant's Assets/Meadow folder | Blender file | glTF |
| --- | --- | --- | --- | --- | --- |
| Fern | frond.veg | fern_crown.png | frond.png | Fern.blend | fern.gltf |
| Bilberry | sprig.veg | bilberry_crown.png | sprig.png | Bilberry.blend | bilberry.gltf |

Export the recipe into a temporary folder and copy the indicated texture to the plant folder.
Open the Blender file with the project layout intact so the relative texture path resolves.
Export glTF Separate beside the texture with Custom Properties, Active Vertex Color and Keep
Originals enabled. The material's `panda` property selects the vegetation shader. Reload the
editor after export.

## The fall of the leaves

Birch, Oak, Maple, Linden, Rowan and FieldOak have a `<model>.world` for each variation.
Each copy carries a Leaf Fall emitter stretched into the crown. The low shrubs shed through
the crown shader alone. The particle shader in `Assets/LeafFall` uses `seasonShedding` to
follow the time and colour of leaves leaving the crown. A leaf falls at 0.9–1.5 m/s, rocks
and rolls, drifts with the wind up to 20 m and continues underground. It is drawn up to
500 times its length from the camera.

`fall.mat` inherits the season from `crown.mat` and supplies the mean leaf length of the shoot.
The generator fits the emitter to the crown above one metre. `FALL_DENSITY` gives the number
of leaves in the air per square metre of ground at peak shedding. The lifetime is long enough
for a leaf to fall from the top of the largest tree in the layer.

## The sky and the sun

The Sun lights the Sky in `Assets/world.world`. The camera adapts its exposure in the woods.
`Assets/Sky/air.hlsli` models scattering in the atmosphere. `air.vert.hlsl` and `air.frag.hlsl`
use it for the sky, the light at cloud height and the sun disc. `clouds.hlsli` adds a stationary
cloud layer with shaded bases and bright edges. The clouds cast no ground shadows. Set
`cloudCover` in `air.mat` to zero for a clear sky. The same material controls haze, the ground
below the horizon and the size of the sun disc.

With the environment feature enabled the engine draws the sky into the environment map when
the sun or sky settings change. The view samples the map and adds the disc. The model takes
the strength of the sun from the light intensity. In Play, `SunThroughAir` on the Sun gives
the direct light its colour from the haze and solar elevation. In Edit the light retains the
colour saved in the world for 28°. Check other hours in Play.

## Sources

- Ground textures are from Poly Haven's *Pine Fir Forest* scene, published under CC0.
  `forest_leaves_04` supplies the muted forest floor and a green variant under the meadow,
  `forest_ground_04` the bare earth and `rocky_trail` the road. All are scaled to 1024.
- Bark and leaf textures come from the VegetationLab library. The grasses and flowers were
  made in VegetationLab by the project author. The fern and bilberry shoots use the Lab's
  rowan and alder leaf shapes.
