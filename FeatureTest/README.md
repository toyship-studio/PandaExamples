# FeatureTest

<img src="../Pictures/FeatureTest.jpg" alt="Rows of spheres and models of many materials under a cloudy sky" style="width:1000px;"/>

The renderer of [Panda](https://github.com/toyship-studio/Panda) on one stage. Seven views, three lights,
a line about each.

Open the project and press Play.

| | |
|---|---|
| the arrows, 1–7 | from view to view |
| a drag, a finger | look around |
| the wheel | nearer |
| L | day, evening, studio |

| Evening | Studio |
|---|---|
| <img src="Docs/evening.jpg" alt="The stage in the light of a low sun" width="480"/> | <img src="Docs/studio.jpg" alt="The same stage between the lamps of a studio" width="480"/> |

## What is on

| | Where to change it |
|---|---|
| **The sky** is a photograph and lights everything | `Assets/Environment/day.mat`: `picture`, `exposure` |
| **Materials** of one PBR shader: a color, a metal, a roughness | `Assets/Showcase/Materials` |
| **Glass**, clear, tinted and frosted | `alphaMode` and `transmissionFactor` of `glass.mat` |
| **Lamps**: a point light and two spots | the inspector of Warm Light, Cool Spot, Soft Spot |
| **Shadows**: soft far from what casts them | the Sun; their maps — `shadows` in `.Panda/project.json` |
| **Ambient occlusion**, **bloom**, **exposure**, **tonemap** | the Camera |
| **Fog** in the evening | Evening Sky |

What a game does not need it does not pay for: `shaderFeatures` in `.Panda/project.json` lists what this
one uses.

## What is in it

The code is in `Scripts/FeatureTest/src`:

- **`Showcase`** — the script of the camera: the views and the lights it goes through are lists of
  entities of the world. A sky and a sun that wait for their turn are ordinary ones, only not the main.
- **`Orbit`** — a camera that turns around what it looks at.
- **`Guide`** — the card at the bottom; **`Stops`** — its words.

A view is an empty entity under **Views**: turn it, and the camera stands there.

## A sky of your own

1. Put an `.hdr` into `Assets/Environment` — [Poly Haven](https://polyhaven.com/hdris) has hundreds.
2. Drop it on `picture` of `day.mat`.
3. Turn the Sun to where it shines from: `python3 Tools/hdri_sun.py <the file>` says the Rotation.

## Sources

The skies and the models are from [Poly Haven](https://polyhaven.com), CC0:
`kloofendal_48d_partly_cloudy_puresky`, `belfast_sunset_puresky`, `studio_small_09`; `marble_bust_01`,
`Camera_01`, `brass_goblets`, `treasure_chest`, `boombox`.
