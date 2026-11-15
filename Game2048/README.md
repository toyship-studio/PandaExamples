# 2048

<img src="Screenshot.png" alt="The board in the middle of a game" style="width:1000px;"/>

The number puzzle on [Panda](https://github.com/toyship-studio/Panda), written in Swift: push the tiles,
join equal ones, get to 2048. It shows a game that is nothing but an interface — views of PandaUI,
which is made after UIKit, with springs, swipes and a layout for a desktop and for a phone — and how
little such a game needs: every shader feature and every module of the engine is off in its
`project.json`.

Open the project and press Play.

| | |
|---|---|
| the arrows, W A S D, a swipe anywhere on the screen | push the tiles; a key held goes on pushing |
| Z, Backspace, **Undo** | take a turn back, up to twenty of them |
| R, **New game** | start anew |

The game is kept between runs — the board, the points, the best score and the turns that can be taken
back.

## What is in it

The code is in `Scripts/Game2048/src`, a file for a thing:

- **`GameController`** — the only script of the world: it holds the game, turns keys, swipes and
  buttons into turns and tells the screen what came of them. **`GameStore`** keeps the game in a file
  of JSON (`Codable`).
- **`Model/`** — the game with no screen in it. `Board+Push` is the rule: how the tiles slide and which
  of them join. A push returns a **`Turn`**, a value that says what went where, what joined and what
  came; `History` holds the last ones.
- **`Input/`** — `KeyboardMoves` repeats a key that is held, `Swipe` makes a move of a press as soon as
  it has gone far enough.
- **`Views/`** — the screen. A tile is a view that lives as long as its tile does, so a turn is shown by
  giving the views new frames inside `View.animate`: `BoardView+Turn` plays a turn, and plays it
  backwards for Undo. `GameScreen` puts the header beside the board or over it, by the shape of the
  window. `ConfettiView` is a view that draws itself: 140 pieces of paper in one `draw`.
- **`Style/`** — the colors, the shadows, the times and the springs. To repaint the game is to change
  `Palette`.

## Written in Swift

The language of a project is chosen when it is made (New Project, Language) and is one for the whole
project: `"language": "swift"` in `.Panda/project.json`. It takes Swift 6.2 or newer on the machine —
Xcode 26 on a Mac, a toolchain of [swift.org](https://www.swift.org/install/) elsewhere — and an editor
whose PandaSDK is packaged with Swift. How a script, a field and a view are written is said in
`docs/reference/languages/swift.md` of the PandaSDK.
