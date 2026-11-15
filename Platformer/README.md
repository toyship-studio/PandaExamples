# Platformer

<img src="Screenshot.png" alt="The menu of the game" style="width:1000px;"/>

A small side-scrolling game on [Panda](https://github.com/toyship-studio/Panda): a knight walks a
night wood in three chapters — over the pits, past what lives there, from fire to fire. It shows
a 2D game made whole: a character that jumps the way players expect, creatures with a mind of
their own, levels, saved progress, and screens with a look.

Open the project and press Play: the game starts in its menu (`Assets/menu.world`).

| Keys | |
|---|---|
| A / D, Left / Right | walk |
| Space, W, Up | jump — held longer, higher |
| Escape, P | rest by the road (pause) |
| Arrows, W / S, Enter | the menus; the pointer works too |

On a touch screen the left quarter walks left, the next one right, the right half jumps.

## What is in it

- **The knight** (`Player`): gathers speed and loses it, jumps a moment late or a moment early
  and still jumps, falls faster than he rises. Three hearts; a creature he walks into costs one
  and throws him back, a jump onto its head hurts the creature instead.
- **Creatures** (`Mob`): the treant walks its ground and comes after the knight when he is near;
  the scarecrow stands still, shivers — the warning — and rushes. Neither ever steps off its
  platform.
- **Fires** (`Bonfire`): a fire the knight lights is where he comes back to after a fall, with
  his hearts mended. **Coins** (`Coin`) are counted; the **gate** (`ExitGate`) ends a chapter.
- **Progress** (`Game/Run`): the chapters reached and the best of each — the coins, the time —
  are kept in the save folder of the game; the menu goes on from where the journey stopped.
- **Screens** (`UI/`): the menu, the rest by the road, the end of a chapter — dark grounds, bone
  and worn gold, an ember for what is chosen; titles in Cinzel.

## The worlds are written by a tool

`Tools/make_levels.py` writes the menu and the chapters from tables: platforms by their left end,
their top and their width, and what stands on which. It gives a creature the stretch of its own
platform to keep to and refuses a fire on a platform with a creature, so a chapter cannot be laid
out wrong in the ways that matter. Change a table, run `python3 -I Tools/make_levels.py`, Reload.
`PLATFORMER_START="2:7:8.5"` in its environment puts the knight of chapter 2 on its platform 7
for a look at that place.

## Credits

The titles are set in [Cinzel](https://github.com/NDISCOVER/Cinzel) by Natanael Gama, under the
SIL Open Font License 1.1 (`Assets/Fonts/Cinzel-OFL.txt`).
