# Neverland

<img src="../Pictures/Neverland.jpg" alt="A cottage on an island of blocks in the evening" style="width:1000px;"/>

A cozy builder for friends. Every device has a floating island of its own above a sea of clouds: build a
dream house on it from blocks in many shapes and paints, furnish it, light the lamps in the evening, and
visit the islands of the others in the same Wi-Fi. No monsters and no hunger — only building, and Tomi,
the cat of the island. A game on [Panda](https://github.com/toyship-studio/Panda), written in C++, for
phones and tablets held sideways and for a mouse and keys. It shows a world the game makes by itself:
the blocks are cells, and their light, their meshes and what the friends change in them are its own code.

Open the project and press Play. A friend in the same network finds your island on the first screen.

| | |
|---|---|
| W A S D, the arrows | walk; with Shift — run |
| the mouse | look around |
| the left button | take a block away |
| the right button | put a block, use the thing there |
| the middle button | take the block into the hand |
| 1 … 9, the wheel | what is in the hand |
| E, Q | all the blocks; the shapes and the paints of the one in the hand |
| P | the brush |
| F | build a whole area by its two corners; − and + are its height |
| Z | undo |
| Space | jump; twice — fly, and then Space is up and Control is down |
| H | a star to everyone on the island |
| Alt, Esc | let the cursor go; the menu |

On a touch screen the left thumb walks, a drag looks around, a tap uses what is in the hand, and a finger
held still takes blocks away.

## What is in it

The code is in `Scripts/Neverland/src`; one script on one entity, `NeverlandGame`, owns the parts.

- **`World/`** — the cells and their light, the shapes of a block and the figures of many, the island that
  grows from a seed, the ready houses, and the meshes of all of it (`Mesher`).
- **`Game/`** — the player, the hands with undo, the gestures of fingers and mouse, the chunks on the
  screen, the four times of the day, the cat, the sounds and the music, the save.
- **`Net/`** — the island in the network: the host is found by its name, orders every edit and sends it to
  its guests.
- **`UI/`** — the first screen, the hands and the menus, the pictures of blocks and islands.

How it is built, and why so, is told in [AGENTS.md](AGENTS.md); whose music and pictures are in it — in
[CREDITS.md](CREDITS.md).
