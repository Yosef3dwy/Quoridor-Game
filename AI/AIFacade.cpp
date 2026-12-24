#include "AI/AIFacade.h"

#include <algorithm>

using namespace std;

double AIFacade::evaluate(const QuoridorBoard &board, Player player) const
{
    const Player opponent = (player == Player::Bottom) ? Player::Top : Player::Bottom;

    double playerPath = board.getPathLength(player).size() - 1;
    double opponentPath = board.getPathLength(opponent).size() - 1;

    double playerWalls = board.getWallsLeft(player);
    double opponentWalls = board.getWallsLeft(opponent);

    return ((opponentPath - playerPath)*10 + (playerWalls - opponentWalls)*2);
}

vector<Move> AIFacade::candidateWalls(const QuoridorBoard &board)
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

int AIFacade::wallIndex(Orientation o, int row, int col)
{
    // Horizontal walls are 0..63, vertical walls are 64..127
    return static_cast<int>(o) * 64 + row * 8 + col;
}

bitset<128> AIFacade::wallsCutting(const vector<Position> &path)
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

bitset<128> AIFacade::wallsNear(const Position &pawn)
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

void AIFacade::update(const QuoridorBoard &board)
{
    // A new wall changes the routes, so old visits no longer matter
    const size_t walls = board.getWalls().size();
    if (walls != this->wallCount)
    {
        this->counts = {};
        this->wallCount = walls;
    }

    // Count the square the pawn is standing on
    const Position pawn = board.getPawn(board.getCurrentPlayer());
    this->counts.at(pawn.row).at(pawn.col)++;
}

int AIFacade::visits(const Move &move) const
{
    // Placing a wall is never a repeat
    return move.isWall ? 0 : this->counts.at(move.cell.row).at(move.cell.col);
}
