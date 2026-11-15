# Marble Run

<img src="Screenshot.png" alt="The marble on the track of the first level" style="width:1000px;"/>

A glass marble, three tracks over the clouds and a ring at the end of each. A small game on
[Panda](https://github.com/toyship-studio/Panda), written in C. It shows the 3D physics: a ball that is
turned and rolls by the friction of the floor, a track that is one mesh to roll on, platforms that
carry, arms that push, pins that fall — and a game made of parts: a gem, a bumper or a checkpoint is a
small world of its own, placed on the tracks as many times as they need it.

Open the project and press Play.

| | |
|---|---|
| W A S D, the arrows | roll the marble; up is always on along the track |
| Space | jump |
| R | start the level anew |
| 1, 2, 3 or the buttons on the screen | go to a level |
| Enter | the next level, when this one is done |

On a touch screen the left half is a stick that appears under the finger, a tap on the right half
jumps.

| Morning | Sunset | Night |
|---|---|---|
| <img src="Docs/morning.png" alt="Pins before the goal of the first level" width="320"/> | <img src="Docs/sunset.png" alt="Bumpers on the second level" width="320"/> | <img src="Docs/night.png" alt="Tiles that drop on the third level" width="320"/> |

Gems are counted, a flag is where a fallen marble comes back to, and the best run of every level is
kept between the games.

## What is in it

The code is in `Scripts/MarbleRun/src`, a file for a thing; a file with a script is called as the
script is.

- **`Marble/`** — the marble. `Rolling` is the heart of the game: it asks a torque of the body and
  leaves the rest to the physics, so the marble climbs, slides and bounces the way a ball does.
  `Controls` reads the keys and the touches, `Ground` tells whether there is a floor under it.
- **`Track/`** — what stands on the tracks, a small script each: `Mover`, `Spinner`, `Bumper`, `Pad`,
  `FallingTile`, `Pins`. `Path` is the way along the track: the camera learns from it where to look.
- **`Level/`** — `Level` counts the time and the gems, brings a fallen marble back and ends at the
  goal; `Gem`, `Checkpoint` and `Goal` tell it what happened; `Records` keeps the best runs.
- **`Camera/`**, **`Effects/`** — the camera behind the marble, the sparks, the sounds, and a tune
  that is played by one note of a kalimba at different speeds.
- **`UI/`** — the plates, the buttons and the cards over the game, and the stick for a finger.

## The levels are drawn by a tool

A level is a line of a pen that goes, turns, rises and curls its edges up, and things put where it
went (`Tools/levels.py`):

```python
course.go(12, rise=-2.5)                                    # a slope down
course.go(8).put("Checkpoint", 0.5)                         # a flag in the middle of a straight
course.jump(4.5, rise=-1.2).gems(3, up=1.2, arc=0.8)        # a gap with gems over it
course.go(26, turn=-90, rise=-6, curl=0.75).gems(5)         # a chute that turns to the right
```

`python3 -I Tools/make_levels.py` makes the mesh of the track and the world of every level out of
that; the editor takes them by itself. The models, the pictures and the sounds are made by the tools
beside it as well — Python with nothing but its standard library — so everything of this game may be
used freely. The parts in `Assets/Parts` are ordinary worlds: open one, and what you change is changed
on every track.

## Written in C

The language of a project is chosen when it is made (New Project, Language) and is one for the whole
project: `"language": "c"` in `.Panda/project.json`. A C project takes nothing but the compiler the
editor builds with. How a script, a field and a view are written is said in `docs/reference/languages/c.md` of
the PandaSDK.
