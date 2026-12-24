# Quoridor: Model and GUI

## Your task
Build the **Model** and the **Qt GUI** of a two-player Quoridor game, starting from an empty folder.
The controller is an **empty skeleton**. The user's team writes its logic and the AI later.

Out of scope: any AI, computer-player logic or AI interface; save/load; any feature not listed here.
The only bonus feature is **undo/redo**.

## Design authority
`docs/quoridor_class_diagram_v4.puml` is the design. Follow it **exactly**.

- **Ask the user before** adding, removing, renaming or changing any class, struct, function, member or source file not covered by the diagram or the layout below. Say what you need and why, then wait.
- Allowed without asking: Q_OBJECT macros, defaulted destructors, lambdas, `const` qualifiers and const references, include guards, constants (sizes, colours) inside `.cpp` files, private test slots, CMake files, and the temporary controller described under "Checking the GUI".
- If the diagram and this file disagree, ask.

## Environment
- Windows, C++17, Qt 6 (Widgets, Test) from the Qt Online Installer, CMake.
- The user is new to Qt and build tools. Explain any step they must do themselves in plain words.
- Find the installed Qt kit and compiler (usually under `C:\Qt`). Do not hardcode that path into project files. If Qt or a compiler is missing, stop and tell the user what to install.
- The project must open and run from Qt Creator by opening `CMakeLists.txt`.
- CMake targets: a model library, the app `quoridor`, and the tests `quoridor_tests` (registered with CTest).

## Layout
```
CMakeLists.txt
main.cpp
docs/quoridor_class_diagram_v4.puml
Common/Types.h                  Orientation, Position, Wall
Exceptions/QuoridorExceptions.h InvalidMoveException
Model/QuoridorBoard.h/.cpp
View/ViewTypes.h                Difficulty, GameSettings, GameViewState
View/IGameView.h
View/IViewListener.h
View/QtGameView.h/.cpp
View/MenuScreen.h/.cpp
View/GameScreen.h/.cpp
View/BoardWidget.h/.cpp
Controller/GameController.h/.cpp
Tests/QuoridorBoardTest.cpp
```

## Code style
Match the user's earlier Sudoku project:

```cpp
using namespace std;   // .cpp files only, never in headers

bool QuoridorBoard::isWallFree(const Grid &grid, Orientation o, int row, int col)
{
    // Every one of the 3 slots must be empty
    for (const Position &slot : wallSlots(o, row, col))
    {
        if (grid.at(slot.row).at(slot.col))
        {
            return false;
        }
    }

    return true;
}
```

- Braces on their own lines, 4-space indent, braces even for one-line blocks.
- PascalCase classes and files, camelCase functions and members, no member prefixes.
- `this->` for member access, `.at()` for container access.
- Short comments that say what each step does.

## Dependency rules
- `Common`, `Exceptions` and `Model` include no Qt headers.
- The view never includes or calls the model. It draws only what arrives in `GameViewState`.
- The model knows nothing about the view or controller.
- `IGameView` and `IViewListener` are plain C++ interfaces, not QObjects.

## Game rules
- 9x9 board. In code, player 0 is `Player::Bottom` and player 1 is `Player::Top`.
- Player 0 starts at (8,4) and must reach row 0. Player 1 starts at (0,4) and must reach row 8. Row 0 is the top.
- **Player 0 always moves first.** Against the computer, the human picks either side (`humanPlayer`).
- Each player has 10 walls. A turn is one pawn move or one wall.
- Pawns step one square orthogonally, never through a wall or off the board.
- **Jumping**, when the opponent is adjacent with no wall between:
  - If the square behind the opponent is reachable, the straight jump is the only move in that direction.
  - If a wall or the board edge is behind the opponent, the pawn may instead move to either side of the opponent, if no wall separates the opponent from that side square.
- Walls are two squares long. They may not overlap or cross. T-shapes and end-to-end walls are legal.
- A wall may not leave **either** player without a path to their goal row. The path check ignores pawns.
- A player wins on reaching their goal row.

## Model
### Grid
`Grid` is `array<array<bool, 19>, 19>`, `true` meaning blocked. The mapping is in the diagram note. The outer border is filled on reset, so movement needs no separate edge check. Only `QuoridorBoard` knows grid indices. `wallSlots` returns grid indices stored in `Position`; everything public uses cell or wall coordinates.

Pawns are stored in `State::pawns`, not in the grid.

### Behaviour
- `movePawn` and `placeWall` validate first. On failure they throw `InvalidMoveException` and change nothing, including the undo and redo stacks.
- Exception messages, checked in this order:
  1. `The game is over`
  2. pawn: `Illegal pawn move`
  3. wall: `Wall is outside the board`
  4. wall: `No walls left`
  5. wall: `Wall overlaps or crosses another wall`
  6. wall: `Wall would block a player's path`
- A successful action calls `saveState()`, clears the redo stack, applies the change and passes the turn. The winning move does not pass the turn.
- `canPlaceWall` applies the same wall checks, returns a bool and never throws. It tests the path rule on a **copy** of the grid.
- `getValidMoves` is for the current player.
- `pathLength` is a breadth-first search returning the number of steps to the goal row, or -1 if unreachable.
- Undo and redo restore one whole `State`, one turn at a time. With nothing to restore they do nothing.
- **After a win the game is final:** `getValidMoves` is empty, `canPlaceWall`, `canUndo` and `canRedo` are false, `undo` and `redo` do nothing, and actions throw. Only `reset` continues.

## GUI
Build all widgets in code (no `.ui` files).

### Screens
- **Menu:** mode (Human vs Human / Human vs Computer), difficulty, side (bottom or top), Start. Difficulty and side are enabled only for Human vs Computer.
- **Game:** board on the left; on the right, two player panels (name, walls left, the current one highlighted) and Undo, Redo, Reset, Menu; a message bar at the bottom.
- Names are "Player 1 (bottom)" for player 0 and "Player 2 (top)" for player 1.

### Dark theme
Apply one stylesheet in `QtGameView`. Suggested colours: background `#1e1f22`, panels `#2b2d31`, cells `#3a3d43`, text `#e6e6e6`, walls `#d9a441`, player 0 `#4ea1ff`, player 1 `#ff6b6b`, legal preview translucent green, illegal preview translucent red, errors red.

### Board interaction
- The board stays square and scales with the window.
- Highlight `validMoves`. Clicking any cell emits `cellClicked`; the controller decides whether it is legal.
- There is no move/wall mode switch. Hovering a gap between cells selects a wall:
  - Gap below row `r` (0..7), mouse in column `c`: horizontal wall at row `r`, col `c-1` if in the left half of the cell, else `c`, clamped to 0..7.
  - Gap right of column `c` (0..7), mouse in row `r`: vertical wall at col `c`, row `r-1` if in the top half, else `r`, clamped to 0..7.
  - Over a cell or a gap intersection: no wall.
- Emit `wallHovered` only when the hovered wall changes, including to none (also on leaving the widget).
- The view never judges legality. The controller answers a hover with `showWallPreview` or `clearWallPreview`.
- `setInputEnabled(false)` ignores board clicks and hovering and clears the preview. It also disables Undo, Redo and Reset. Menu stays usable. Re-enabling restores Undo and Redo from the last state.

### View behaviour
- `render` updates the board, panels and Undo/Redo enabled state, and clears the wall preview. It does not clear the message bar.
- `showMessage` and `showError` write to the message bar, errors in red.
- `announceWinner` shows a dialog naming the winner.
- Reset has no confirmation dialog.
- Widgets emit Qt signals. Only `QtGameView` holds the listener and forwards to it, doing nothing while it is null.

## Controller skeleton
Declare everything in the diagram. The constructor only initialises members. Every other function body is empty apart from a `// TODO` comment saying what belongs there; in `run()`, note that it must call `view.setListener(this)`. Do not add logic.

`main.cpp` creates the board, view and controller, calls `controller.run()`, shows the window and starts the event loop. With the skeleton, the app opens on the menu and buttons do nothing. That is expected.

## Testing
Write Qt Test cases in `Tests/QuoridorBoardTest.cpp` using only the public interface. Reach positions by playing real moves. Cover at least:
- start positions, first player, wall counts
- normal moves, wall-blocked moves, board edges
- straight jump; diagonal jump behind a wall and at the board edge
- overlap, crossing, legal T-shape and end-to-end walls, out of range, no walls left
- path blocking rejected for either player
- failed actions leave the state unchanged
- undo, redo, redo cleared by a new action
- win detection and everything listed under "after a win"

## Checking the GUI
The skeleton cannot drive the GUI, so:
1. Write a temporary controller in `Temp/`, Human vs Human only, and point `main.cpp` and CMake at it.
2. Build, run and check the menu, moves, jumps, wall previews, illegal-move errors, undo/redo, reset, menu, the win dialog, disabled input and resizing.
3. Delete `Temp/`, restore `main.cpp` and CMake, then rebuild and rerun the tests.

If you cannot see or click the window, say so and give the user a short checklist to run before step 3. Never report a check you did not perform.

## Done means
- A clean build with no warnings from project code, and all tests pass.
- The temporary controller is gone and the skeleton is in place.
- You tell the user how to open and run the project in Qt Creator, and what you could not verify.
