# Quoridor: AI skeleton

## Your task
Add the **AI skeleton** and its interfaces to the model and controller. **Do not write any algorithm.** The team writes them.

Do this only after the work in `CLAUDE.md` is finished and its tests pass.

This file extends `CLAUDE.md`. All its rules (exact design, ask first, code style) still apply, with these changes:
- AI classes and interfaces listed here are now in scope.
- The design is now `docs/quoridor_class_diagram_v4.puml`, which replaces v3.

If existing code differs from v3 in a way that affects this work, ask before changing it.

## New files
```
Common/Move.h
AI/IAIPlayer.h          IAIPlayer
AI/GreedyAI.h/.cpp
AI/MinimaxAI.h/.cpp
AI/AlphaBetaAI.h/.cpp
AI/Evaluator.h/.cpp     Evaluator
AI/MoveGenerator.h/.cpp
AI/WallMap.h/.cpp       WallMap
```
Add a `quoridor_ai` CMake library that links the model library and uses no Qt. The app links it.

## Interfaces
```cpp
// Common/Move.h
struct Move
{
    bool isWall = false;
    Position cell{};   // used when isWall is false
    Wall wall{};       // used when isWall is true
};

// AI/IAIPlayer.h
class IAIPlayer
{
public:
    virtual ~IAIPlayer() = default;

    // Returns a legal move for board.getCurrentPlayer()
    virtual Move chooseMove(const QuoridorBoard &board) = 0;
};
```

Rules of the boundary:
- The AI **reads** the real board and never changes it. To try a move: `QuoridorBoard child = node.searchCopy(); child.applyMove(move);`
- The AI never includes view or controller headers, and knows nothing about `Difficulty`.
- Only the controller applies the chosen move to the real board.
- `chooseMove` is not called after the game is over.
- Search uses copies, not `undo()`, which is disabled after a winning move.

## Model changes
These are the only two additions. Add Qt Test cases for both.
- `void applyMove(const Move &move)`: calls `placeWall` or `movePawn`, with the same exceptions.
- `QuoridorBoard searchCopy() const`: same current state, **empty** undo and redo stacks, so copies stay cheap during search.

## Skeleton bodies
Declare everything in the diagram. Constructors only initialise members.

Every other AI function body is a `// TODO` comment followed by `throw logic_error("Not implemented: <Class>::<function>");`.

Put these requirements in the TODO comments:

| Class | TODO |
|---|---|
| `MoveGenerator` | All legal pawn moves (`getValidMoves`) and walls (`canPlaceWall` over 8x8x2) |
| `GreedyAI` | Follow the shortest path to the goal |
| `MinimaxAI` | Plain minimax, fixed depth (at least 3). No alpha-beta pruning. Walls are limited to `WallMap::candidateWalls` |
| `AlphaBetaAI` | Alpha-beta with iterative deepening up to `maxDepth`, move ordering, always return a legal move within `timeLimitMs`, discard an unfinished depth |
| `Evaluator` | Score from `player`'s side using the path-length difference; higher is better |

## Controller changes
Add the members from the diagram. They stay skeletons: `createAI` returns `nullptr`, `isComputerTurn` returns false, `playComputerTurn` is empty. Nothing throws, and the controller does not call the AI yet.

TODO comments to include:
- `createAI`: Easy is `GreedyAI`, Medium is `MinimaxAI` with depth 3, Hard is `AlphaBetaAI` with 2000 ms.
- `isComputerTurn`: game is against the computer, not over, and the current player is not `humanPlayer`.
- `playComputerTurn`: disable input, let the view repaint, call `chooseMove`, `applyMove`, refresh, enable input. A direct call freezes the window while the AI thinks; if it runs on another thread, ignore results that arrive after Reset or Menu.
- `onNewGame`: create the AI, and move first if the human chose `Player::Top`.
- `onUndo` / `onRedo`: against the computer, step until it is the human's turn again.

## Done means
- A clean build with no warnings, all tests pass, and the app behaves as before.
- No algorithm has been written.
