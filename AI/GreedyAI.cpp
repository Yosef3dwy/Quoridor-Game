#include "AI/GreedyAI.h"

#include <stdexcept>
#include "AI/MoveGenerator.h"
#include <limits>

using namespace std;

Move GreedyAI::chooseMove(const QuoridorBoard &board)
{
    const vector<Move> moves = MoveGenerator::legalMoves(board);
    if (moves.empty())
    {
        throw logic_error("No legal moves available");
    }

    memory.update(board);
    const Player player = board.getCurrentPlayer();

    Move bestMove = moves.at(0);
    int bestLength = numeric_limits<int>::max();

    for (const Move &move : moves)
    {
     
        if (move.isWall)
        {
            continue;
        }


        QuoridorBoard child = board.searchCopy();
        child.applyMove(move);
        const int length = static_cast<int>(
    child.getPathLength(player).size()
) - 1 + memory.visits(move);

        if (length < bestLength)
        {
            bestLength = length;
            bestMove = move;
        }
    }

    return bestMove;
}
