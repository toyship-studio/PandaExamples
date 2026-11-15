# Falling Sand

<img src="Screenshot.png" alt="A flame runs along the oil to the powder under the lake" style="width:1000px;"/>

A world where every pixel is a grain. Sand falls and makes a heap, water looks for a way down, lava
melts ice, oil carries a flame, acid eats stone — and a fish in a bowl waits for water. Dig a way for
it. A small game on [Panda](https://github.com/toyship-studio/Panda), written in Rust. It shows what a game
can do with pixels of its own: 130 thousand grains take 120 steps a second on another thread, two
textures are made anew in every frame, and one shader of the project turns them into a lit world.

Open the project and press Play.

| | |
|---|---|
| the left button, or a finger | dig; in the sandbox — pour |
| the wheel | how wide it pours |
| 1 2 3 4 | the levels |
| 5 | the sandbox: everything is there to be poured |
| R | start over |
| Enter | go on when the level is over |

| | | |
|---|---|---|
| <img src="Docs/pond.png" alt="Water runs down a tunnel into the bowl" width="320"/> | <img src="Docs/ice.png" alt="Lava melts a block of ice from below" width="320"/> | <img src="Docs/sandbox.png" alt="Sand, water, oil and lava in the sandbox" width="320"/> |

## What is in it

The code is in `Scripts/FallingSand/src`, a file for a thing. One of the files is a script,
`game/game.rs`; the rest is plain Rust it uses.

- **`grains/`** — a matter is a file: what it is, and what a grain of it does in a step. This is all
  there is to water:

  ```rust
  pub const NATURE: Nature = Nature {
      name: "Water",
      ink: [58, 141, 222],
      form: Form::Liquid,
      weight: 100,
      colors: ([40, 122, 214], [70, 156, 236]),
      opacity: 0.72,
      ..Nature::PLAIN
  };

  pub fn step(field: &mut Field, at: usize) {
      if field.fall(at).is_none() {
          field.flow(at, REACH);
      }
  }
  ```

  A new one is a new file and a line in `matter.rs`: the compiler makes the rest out of the list.
- **`field/`** — the grid the grains are in: how they fall, flow and rise, the brush, the blast.
- **`level/`** — a level is a picture, `Assets/Levels/1-pond.png`: the color of a pixel says what lies
  there (`ink`), so any editor of pictures is an editor of levels. The bowl and the fish are here too.
- **`picture/`** — the colors of the grains and the light: daylight falls in from above, lava, fire and
  lamps give their own, and it spreads through the caves and fades in the ground.
- **`work/`** — a frame of the world as a job of the engine (`Async::compute`). Everything the job needs
  is a `Bench` that is moved to the other thread and back: there is nothing to lock, and the compiler
  sees to it that nobody looks at the world while it changes.
- **`game/`**, **`input/`**, **`screen/`**, **`sound/`**, **`ui/`** — the level that is played and when it is won,
  the way of the pointer, the textures and the material, what is heard, the buttons and the palette.

## How it is drawn

The game gives the picture of the grains and the picture of the light to two textures
(`TextureAPI::update_rgba8`) and they to a material: `screen/screen.rs`. The rest is done by
`Assets/Field/field.frag.hlsl` for a sheet in front of the camera. It keeps the pixels square and their
edges smooth at any size of the window, puts the grains over the backdrop of the level, lets them throw
a shadow on the wall of the cave, brightens the ones that have air above, and gives what glows to the
bloom.

The levels, the backdrops, the fish, the sounds and the music are made by the tools in `Tools/` — Python
with nothing but its standard library — so everything of this game may be used freely. The font is
[Jersey 15](https://fonts.google.com/specimen/Jersey+15) by Sarah Cadigan-Fried (the SIL Open Font
License, `Assets/Fonts/OFL.txt`).

## Written in Rust

The language of a project is chosen when it is made (New Project, Language) and is one for the whole
project: `"language": "rust"` in `.Panda/project.json`. It needs Rust 1.85 on the machine. How a script,
a field and a view are written is said in `docs/reference/languages/rust.md` of the PandaSDK.
