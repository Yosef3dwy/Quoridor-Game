# Quoridor

A desktop version of the board game Quoridor, written in C++17 with Qt 6.
Play against a friend on the same computer or against the computer at three levels.

## Run the game (Windows)

The ready-to-run exe is in this repo:

**[`Quoridor_Game/quoridor.exe`](Quoridor_Game/quoridor.exe)**

1. Download or clone the whole repo (on GitHub: **Code > Download ZIP**, then extract it).
2. Open the `Quoridor_Game` folder.
3. Double-click `quoridor.exe`.

Keep the exe inside its folder. It needs the DLL files next to it, so downloading the exe alone will not work.
You do not need to install Qt.

## The idea

Two pawns start on opposite sides of a 9x9 board. The first one to reach the other side wins.

On your turn you do one of two things:

- **Move** your pawn one square, or jump over the other pawn if it is right in front of you.
- **Place a wall** to make the other player's path longer. Each player has 10 walls.

Walls cannot overlap or cross, and a wall can never close off a player's last path to the goal.

## Controls

- Click a marked square to move there.
- Hover over a gap between squares to preview a wall: green is legal, red is not. Click to place it.
- The side buttons are Undo, Redo, Reset, Save, Load and Menu.
- The top bar changes the theme (light, dark or Pac-Man) and the colours.

## Computer levels

| Level | How it plays |
|---|---|
| Easy | Greedy: follows its shortest path and never places walls |
| Medium | Minimax: looks 4 moves ahead and uses walls |
| Hard | Alpha-beta search: looks as deep as it can in about 2 seconds per move |

## Code layout

| Folder | Contents |
|---|---|
| `Model` | Board, rules and undo/redo |
| `View` | Qt windows and drawing |
| `Controller` | Connects the board, the view and the AI |
| `AI` | The three computer players |
| `Storage` | Saving and loading games |
| `Tests` | Unit tests |
| `docs` | Class diagram |

## Build from source

You need CMake 3.21 or newer, a C++17 compiler and Qt 6 (Widgets and Test).

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=<path to Qt>
cmake --build build
```
