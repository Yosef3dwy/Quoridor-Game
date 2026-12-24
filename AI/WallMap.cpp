#include "AI/WallMap.h"

#include <algorithm>

using namespace std;

vector<Move> WallMap::candidateWalls(const QuoridorBoard &board)
{
    const Player current = board.getCurrentPlayer();
    if (board.getWallsLeft(current) == 0)
    {
        return {};
    }

    const Player opponent = (current == Player::Bottom) ? Player::Top : Player::Bottom;

    // Rule 1 (crosses the opponent's path) OR rule 2 (near either pawn)
    bitset<128> mask = wallsCutting(board.getPathLength(opponent));
    mask |= wallsNear(board.getPawn(current));
    mask |= wallsNear(board.getPawn(opponent));

    // Turn each set bit back into a wall, keeping only the legal ones
    vector<Move> moves;
    for (int i = 0; i < 128; i++)
    {
        if (!mask.test(i))
        {
            continue;
        }

        const Wall wall{static_cast<Orientation>(i / 64), (i % 64) / 8, i % 8};
        if (board.canPlaceWall(wall.orientation, wall.row, wall.col))
        {
            moves.push_back(Move{true, Position{}, wall});
        }
    }

    return moves;
}

int WallMap::wallIndex(Orientation o, int row, int col)
{
    // Horizontal walls are 0..63, vertical walls are 64..127
    return static_cast<int>(o) * 64 + row * 8 + col;
}

bitset<128> WallMap::wallsCutting(const vector<Position> &path)
{
    bitset<128> cuts;

    // Look at each step of the path
    for (size_t i = 1; i < path.size(); i++)
    {
        const Position a = path.at(i - 1);
        const Position b = path.at(i);

        // A step up or down is cut by horizontal walls, a step sideways by vertical ones
        const bool vertical = a.col == b.col;
        const Orientation o = vertical ? Orientation::Horizontal : Orientation::Vertical;

        // Two walls can cross one step
        for (int offset : {-1, 0})
        {
            const int row = vertical ? min(a.row, b.row) : a.row + offset;
            const int col = vertical ? a.col + offset : min(a.col, b.col);

            // Skip walls that would be off the board
            if (row >= 0 && row < 8 && col >= 0 && col < 8)
            {
                cuts.set(wallIndex(o, row, col));
            }
        }
    }

    return cuts;
}

bitset<128> WallMap::wallsNear(const Position &pawn)
{
    bitset<128> near;

    // Every wall touching the 3x3 cells around the pawn, both directions
    for (int row = pawn.row - 2; row <= pawn.row + 1; row++)
    {
        for (int col = pawn.col - 2; col <= pawn.col + 1; col++)
        {
            // Skip walls that would be off the board
            if (row >= 0 && row < 8 && col >= 0 && col < 8)
            {
                near.set(wallIndex(Orientation::Horizontal, row, col));
                near.set(wallIndex(Orientation::Vertical, row, col));
            }
        }
    }

    return near;
}
