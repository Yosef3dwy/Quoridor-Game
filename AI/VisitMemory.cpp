#include "AI/VisitMemory.h"

using namespace std;

void VisitMemory::update(const QuoridorBoard &board)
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

int VisitMemory::visits(const Move &move) const
{
    // Placing a wall is never a repeat
    return move.isWall ? 0 : this->counts.at(move.cell.row).at(move.cell.col);
}
