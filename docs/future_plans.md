# Future plans

## AI facade (not implemented)

### Goal
Replace the `MoveGenerator`, `Evaluator` and `WallMap` classes with one facade class, `AIFacade`. Their logic moves **into** the facade, and their files are removed.

```
GreedyAI    ─┐
MinimaxAI   ─┼──> AIFacade ──> QuoridorBoard (reads only)
AlphaBetaAI ─┘
```

`AIFacade` is a working name.

### Interface

```cpp
// AI/AIFacade.h
class AIFacade
{
public:
    // All legal pawn moves (getValidMoves) and walls (canPlaceWall over 8x8x2)
    std::vector<Move> legalMoves(const QuoridorBoard &board) const;

    // Score from `player`'s side using the path-length difference; higher is better
    double evaluate(const QuoridorBoard &board, Player player) const;

    // From WallMap: legal walls worth branching on (its helpers stay private)
    static std::vector<Move> candidateWalls(const QuoridorBoard &board);
};
```

Optional addition: `QuoridorBoard tryMove(const QuoridorBoard &board, const Move &move) const`, which plays a move on a `searchCopy()`. It would replace the copy-then-apply lines repeated in `AlphaBetaAI`.

### Changes needed
| Where | Change |
|---|---|
| `AI/AIFacade.h/.cpp` | New |
| `AI/MoveGenerator.h/.cpp`, `AI/Evaluator.h/.cpp`, `AI/WallMap.h/.cpp` | Delete |
| `AI/MinimaxAI.h`, `AI/AlphaBetaAI.h` | Hold an `AIFacade` instead of an `Evaluator` |
| `AI/AlphaBetaAI.cpp` | Call the facade. The search logic stays the same |
| `CMakeLists.txt` | Update the `quoridor_ai` file list |
| `docs/quoridor_class_diagram_v4.puml` and `.pdf` | Replace the three classes with `AIFacade` |
| `AI.md` | Update the file list and the TODO table |

### Trade-off
The AIs depend on a single helper and the diagram gets simpler. In return, listing moves and scoring positions share one class, so changing the scoring means editing the same file as move listing.

## Shortest path and wall map (partly done)

### Done
The private `QuoridorBoard::pathLength` now returns `vector<Position>` instead of `int`. Its body is still a `TODO`.
The path runs from the pawn's cell to a goal-row cell, and is empty if the goal is unreachable.
The public `getPathLength(Player player)` returns the same vector, so the AI can read it. The number of steps is `size() - 1`.

### Still to do
1. Write the BFS in `pathLength`, recording which cell each cell was reached from.
2. Use `WallMap::candidateWalls` (written) in the other AIs that need it: `MinimaxAI` (written) already does this. It returns the legal walls that cross the opponent's shortest path or are near either pawn, and nothing when the current player has no walls left.
   `WallMap` is a separate class for now. It will move into the AI facade.

## BFS reduction per node (not implemented)

### Goal
Run the BFS once at the start of each node, not once for every wall candidate before branching.
"Once" means one shortest path for each player.

### Today
`WallMap::candidateWalls` finds the opponent's path, then calls `canPlaceWall` for every candidate. `canPlaceWall` runs the BFS again for both players.

### Plan
Reuse the two paths found at the start of the node:
- A wall that does not cross a player's path cannot trap that player, so no BFS is needed for them.
- A wall that crosses neither path only needs the other checks: inside the board, walls left, no overlap.

### Limit
A wall that **does** cross a path still needs a BFS for that player, to prove another route exists. One BFS per player per node is the target for all other walls, not for these.

### Changes needed
- The model needs a way to run the other checks without the path check. `isWallFree` is private today, so this means a new or changed function in `QuoridorBoard`.
- `candidateWalls` keeps the two path masks separate, to know which player's path a wall crosses.
- `placeWall` still calls `canPlaceWall` when a move is applied to a child board. Removing that BFS needs a further model change.

### Documents to update
- `docs/quoridor_class_diagram_v4.puml` and `.pdf`: still show `pathLength(...) : int` and `getPathLength(...) : int`.
- `CLAUDE.md`: still says `pathLength` returns the number of steps.
