# Panda Examples

Games and scenes made with [Panda](https://github.com/toyship-studio/Panda), a lightweight 2D and 3D
game engine with an editor of its own. Every example is a whole project and is about something of its
own: play it, read how it is made, take what you need.

## Games

<table>
<tr>
<td width="50%" valign="top">

[<img src="Pictures/FallingSand.jpg" alt="A flame runs along the oil under a lake"/>](FallingSand)

**[Falling Sand](FallingSand)** · Rust

Every pixel is a grain: sand, water, lava, acid — and a fish that waits for water. Pixels of the game's
own, made anew in every frame on another thread.

</td>
<td width="50%" valign="top">

[<img src="Pictures/NeonSwarm.jpg" alt="A blast bends the floor of light under a ship"/>](NeonSwarm)

**[Neon Swarm](NeonSwarm)** · Zig

A twin-stick arcade on a floor of light that every blast bends. Bloom, lamps, thousands of sparks and
three shaders of the project.

</td>
</tr>
<tr>
<td valign="top">

[<img src="Pictures/MarbleRun.jpg" alt="A marble on a track over the clouds"/>](MarbleRun)

**[Marble Run](MarbleRun)** · C

A glass marble on three tracks over the clouds. The 3D physics, and levels put together out of small
worlds.

</td>
<td valign="top">

[<img src="Pictures/Game2048.jpg" alt="The board of 2048 in the middle of a game"/>](Game2048)

**[2048](Game2048)** · Swift

The number puzzle: a game that is nothing but an interface — views, springs and swipes, and a layout for
a desktop and for a phone.

</td>
</tr>
<tr>
<td valign="top">

[<img src="Pictures/Platformer.jpg" alt="A knight in a night wood"/>](Platformer)

**[Platformer](Platformer)** · C++

A knight walks a night wood in three chapters. A 2D game made whole: a menu, levels, creatures, saved
progress.

</td>
<td valign="top">

[<img src="Pictures/Neverland.jpg" alt="A cottage on an island of blocks in the evening"/>](Neverland)

**[Neverland](Neverland)** · C++

Build a dream house on a floating island and visit your friends over the local network. A world of
blocks whose meshes the game makes itself, for fingers and for a mouse.

</td>
</tr>
</table>

## Scenes

<table>
<tr>
<td width="33%" valign="top">

[<img src="Pictures/FeatureTest.jpg" alt="Rows of spheres and models of many materials"/>](FeatureTest)

**[FeatureTest](FeatureTest)** · C++

The renderer on one stage: materials, glass, lamps, soft shadows — by day, in the evening and in a
studio.

</td>
<td width="33%" valign="top">

[<img src="Pictures/Flora.jpg" alt="A road through a meadow in flower"/>](Flora)

**[Flora](Flora)** · C++

Two kilometres of meadow and wood: a terrain, grass and trees in the wind, a whole year of seasons.

</td>
<td width="33%" valign="top">

[<img src="Pictures/PhysicsTest.jpg" alt="A car among boxes on a test track"/>](PhysicsTest)

**[PhysicsTest](PhysicsTest)** · C++

A track of obstacles and two cars, each on a model of a wheel of its own.

</td>
</tr>
</table>

## Open one

1. Install the editor: [pandaengine.dev/download](https://pandaengine.dev/download). The engine is young
   and its files change, so the examples go with the latest build of it.
2. Clone this repository; with `--depth 1` it is a quarter of a gigabyte.
3. Open the folder of a project in the editor and press Play. The first time the editor offers to build
   the scripts. It has all it needs for that but the compiler of their language:

   | | |
   |---|---|
   | C, C++ | Xcode or its command line tools on a Mac, Visual Studio 2022 on Windows, GCC or Clang on Linux |
   | Swift | Swift 6.2 or newer: Xcode 26 on a Mac, a toolchain of [swift.org](https://www.swift.org/install/) elsewhere |
   | Rust | [Rust](https://rustup.rs) 1.85 or newer |
   | Zig | [Zig](https://ziglang.org/download/) 0.17 |

The page of an example tells its keys and what is in its code. A project of your own is made in the
editor: New Project, and a language for it.

## Where to look

| How to | |
|---|---|
| make an interface and animate it | [Game2048](Game2048/Scripts/Game2048/src/Views) |
| make a menu, a pause and the end of a level | [Platformer](Platformer/Scripts/Platformer/src/UI), [MarbleRun](MarbleRun/Scripts/MarbleRun/src/UI) |
| keep the progress of a player | [Platformer](Platformer/Scripts/Platformer/src/Game), [Game2048](Game2048/Scripts/Game2048/src/GameStore.swift), [MarbleRun](MarbleRun/Scripts/MarbleRun/src/Level/Records.c) |
| move a character in 2D | [Platformer](Platformer/Scripts/Platformer/src/Player.cpp) |
| push, carry and drop bodies in 3D | [MarbleRun](MarbleRun/Scripts/MarbleRun/src/Track), [PhysicsTest](PhysicsTest/Scripts/PhysicsTest/src) |
| build levels out of parts | [MarbleRun](MarbleRun/Assets/Parts) |
| take the touches of a phone | [NeonSwarm](NeonSwarm/Scripts/NeonSwarm/src/controls), [MarbleRun](MarbleRun/Scripts/MarbleRun/src/UI/TouchStick.c), [Neverland](Neverland/Scripts/Neverland/src/Game/Controls.cpp) |
| light a scene by a photograph of the sky | [FeatureTest](FeatureTest/Assets/Environment) |
| write a shader of your own | [NeonSwarm](NeonSwarm/Assets/Arena), [FallingSand](FallingSand/Assets/Field), [Flora](Flora/Assets/Sky) |
| throw sparks, chips and leaves | [NeonSwarm](NeonSwarm/Assets/Sparks), [Neverland](Neverland/Scripts/Neverland/src/Game/Chips.cpp), [Flora](Flora/Assets/LeafFall) |
| make textures and meshes in the game | [FallingSand](FallingSand/Scripts/FallingSand/src/screen), [Neverland](Neverland/Scripts/Neverland/src/World/Mesher.cpp) |
| work on another thread | [FallingSand](FallingSand/Scripts/FallingSand/src/work) |
| play together over a network | [Neverland](Neverland/Scripts/Neverland/src/Net) |
| play sounds, and music that follows the game | [NeonSwarm](NeonSwarm/Scripts/NeonSwarm/src/sound), [Neverland](Neverland/Scripts/Neverland/src/Game/Music.cpp) |
| cover a land with grass and trees | [Flora](Flora/Assets/Terrain) |
