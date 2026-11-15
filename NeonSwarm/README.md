# Neon Swarm

<img src="Screenshot.png" alt="The ship in the middle of the swarm" style="width:1000px;"/>

A twin-stick arcade: one ship, a floor of light that every blast bends, and a swarm that grows until
it wins. A small game on [Panda](https://github.com/toyship-studio/Panda), written in Zig. It shows light
and shaders: glowing tubes and a bloom, eight lamps that go where the action is, thousands of sparks a
second — and three shaders the project wrote for itself: the floor, the sparks and the sky.

Open the project and press Play.

| | |
|---|---|
| W A S D | fly |
| the mouse, or the arrows | shoot |
| Space or the right button | the bomb: everybody is gone |
| P or Esc | pause |
| Enter or a click | start |

On a touch screen there are two sticks, each where its finger comes down: the left half of the
screen flies, the right half shoots; the ring in the corner is the bomb.

| | | |
|---|---|---|
| <img src="Docs/title.png" alt="The sign over the arena" width="320"/> | <img src="Docs/well.png" alt="A well bends the floor" width="320"/> | <img src="Docs/swarm.png" alt="The swarm comes from all sides" width="320"/> |

What is broken leaves green shards. Each makes every next point worth more, and every so many of them
the gun grows — so the ship has to go where the swarm was.

## What is in it

The code is in `Scripts/NeonSwarm/src`, a file for a thing. Five of the files are scripts and stand on
entities of the arena; the rest is plain Zig they use.

- **`Game.zig`** — the title, a play and its end; the fields are the parts the game is made of.
- **`game/`** — `Stage` is all that is in the arena and a step of its time, `Rules` who breaks whom,
  `Director` and `waves` who comes and when, `Score` and `record` what the player has.
- **`ship/`**, **`controls/`** — the ship, its gun and its shots; the keys, the mouse and two thumbs, all
  of which fill one `Order`.
- **`swarm/`** — an enemy is a body and a mind, and a mind is a file of its own in `minds/`:

  ```zig
  pub const traits: Enemy.Traits = .{ .radius = 0.58, .points = 25 };

  pub fn think(_: *Hunter, body: *Body, around: Around, delta: f32) void {
      const speed = @min(7.8, 4.6 + 0.16 * body.age);
      body.steer(vec.times(around.toShip(body), speed), 2.6, delta);
      body.look(body.velocity, 12, delta);
  }
  ```

  All of them are one tagged union, so a new kind is a new file and a line in `Enemy.zig`: the
  compiler names every other place that has to know of it.
- **`effects/`** — `Effects` has a function for every event, and in it everything that answers: the
  sparks, a lamp, a wave in the floor, a sound, a shake of the camera.
- **`camera/`**, **`sound/`**, **`ui/`** — the camera that comes after the ship, the bank of sounds and
  the music, the numbers over the game.

## How the light is made

- **The floor** (`Assets/Arena/floor.*.hlsl`) is a flat sheet of triangles. Its shader moves the vertices
  by twelve waves and five dents, draws the lines where the sheet was before it was bent, and lets the
  lamps shine on both. The game only writes where a wave began and when: `effects/Floor.zig`.
- **The sparks** (`Assets/Sparks/spark.*.hlsl`) are particles of one emitter that is asked for a burst
  at every blast. A particle shader says how they move — out over the floor, braked by the air — and
  draws each as a streak along its way that the bloom takes up.
- **The tubes** are ordinary meshes with a glowing picture around them, white on top and deep below.
  A swarm of one kind is one draw, however many there are.
- **The music** is four loops of one tempo that play all the time. Their volumes follow the crowd.

The shapes, the pictures, the sounds and the music are made by the tools in `Tools/` — Python with
nothing but its standard library — so everything of this game may be used freely. The font is
[Audiowide](https://fonts.google.com/specimen/Audiowide) by Astigmatic (the SIL Open Font License,
`Assets/Fonts/OFL.txt`).

## Written in Zig

The language of a project is chosen when it is made (New Project, Language) and is one for the whole
project: `"language": "zig"` in `.Panda/project.json`. It needs Zig 0.17 on the machine. How a script,
a field and a view are written is said in `docs/reference/languages/zig.md` of the PandaSDK.
