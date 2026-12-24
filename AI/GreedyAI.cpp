#include "AI/GreedyAI.h"

#include <stdexcept>
#include <limits>

using namespace std;

Move GreedyAI::chooseMove(const QuoridorBoard &board)
{
    // Pawn moves only: Easy never places a wall
    vector<Move> moves;
    for (const Position &cell : board.getValidMoves())
    {
        moves.push_back(Move{false, cell, Wall{}});
    }
    if (moves.empty())
    {
        throw logic_error("No legal moves available");
    }

    facade.update(board);
    const Player player = board.getCurrentPlayer();

    Move bestMove = moves.at(0);
    int bestLength = numeric_limits<int>::max();

    for (const Move &move : moves)
    {
        QuoridorBoard child = board.searchCopy();
        child.applyMove(move);
        const int length = static_cast<int>(
    child.getPathLength(player).size()
) - 1 + facade.visits(move);

        if (length < bestLength)
        {
            bestLength = length;
            bestMove = move;
        }
    }

    return bestMove;
}
