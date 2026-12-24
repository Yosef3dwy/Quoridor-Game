#include "AI/MinimaxAI.h"

#include <algorithm>
#include <limits>
#include <optional>
#include <stdexcept>
#include <vector>

#include "AI/WallMap.h"

using namespace std;

MinimaxAI::MinimaxAI(int depth)
    : depth(depth)
{
}

Move MinimaxAI::chooseMove(const QuoridorBoard &board)
{
    const Player currPlayer = board.getCurrentPlayer();

    // Pawn moves first, so a wall is only chosen when it scores strictly higher
    vector<Move> moves;
    for (const Position &cell : board.getValidMoves())
    {
        moves.push_back(Move{false, cell, Wall{}});
    }
    for (const Move &wallMove : WallMap::candidateWalls(board))
    {
        moves.push_back(wallMove);
    }

    Move bestMove = moves.at(0);
    double bestMoveVal = -numeric_limits<double>::infinity();

    for (const Move &move : moves)
    {
        // Try the move on a fresh copy, so nothing has to be undone
        QuoridorBoard child = board.searchCopy();
        child.applyMove(move);

        // Nothing beats winning, so stop searching
        if (child.getWinner().has_value())
        {
            return move;
        }

        const double moveVal = this->minimax(child, this->depth - 1, currPlayer);

        if (moveVal > bestMoveVal)
        {
            bestMoveVal = moveVal;
            bestMove = move;
        }
    }

    return bestMove;
}

double MinimaxAI::minimax(const QuoridorBoard &board, int depth, Player player)
{
    // A finished game: prefer a quicker win and a slower loss
    const optional<Player> winner = board.getWinner();
    if (winner.has_value())
    {
        return *winner == player ? 1000000 + depth : -1000000 - depth;
    }

    // Depth limit reached: judge the position
    if (depth <= 0)
    {
        return this->evaluator.evaluate(board, player);
    }

    // Walls worth trying, then every pawn move
    vector<Move> moves = WallMap::candidateWalls(board);
    for (const Position &cell : board.getValidMoves())
    {
        moves.push_back(Move{false, cell, Wall{}});
    }

    // Our turn takes the highest score, the opponent's turn the lowest
    const bool isMaximizing = board.getCurrentPlayer() == player;
    double bestScore = isMaximizing ? -numeric_limits<double>::infinity() : numeric_limits<double>::infinity();

    for (const Move &move : moves)
    {
        QuoridorBoard child = board.searchCopy();
        child.applyMove(move);

        const double score = this->minimax(child, depth - 1, player);
        bestScore = isMaximizing ? max(bestScore, score) : min(bestScore, score);
    }

    return bestScore;
}
