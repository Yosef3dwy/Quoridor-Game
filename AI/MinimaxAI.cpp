#include "AI/MinimaxAI.h"

#include <algorithm>
#include <atomic>
#include <future>
#include <limits>
#include <optional>
#include <stdexcept>
#include <thread>
#include <vector>

#include "AI/WallMap.h"

using namespace std;

namespace
{
    constexpr double WIN_SCORE = 1000000;
    constexpr double VISIT_PENALTY = 10; // one step of path in Evaluator
}

MinimaxAI::MinimaxAI(int depth)
    : depth(depth)
{
}

Move MinimaxAI::chooseMove(const QuoridorBoard &board)
{
    const Player currPlayer = board.getCurrentPlayer();
    this->memory.update(board);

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

    // Play each move on its own copy, so nothing has to be undone
    vector<QuoridorBoard> children;
    for (const Move &move : moves)
    {
        QuoridorBoard child = board.searchCopy();
        child.applyMove(move);

        // Nothing beats winning, so stop searching
        if (child.getWinner().has_value())
        {
            return move;
        }
        children.push_back(child);
    }

    // The moves do not depend on each other, so several threads share them.
    // Each thread takes the next unscored move until none are left
    vector<double> scores(moves.size());
    atomic<size_t> nextMove{0};
    const auto scoreMoves = [&]
    {
        for (size_t i = nextMove++; i < children.size(); i = nextMove++)
        {
            scores.at(i) = this->minimax(children.at(i), this->depth - 1, currPlayer);
        }
    };

    // Leave one core free for the window
    const size_t cores = max(2u, thread::hardware_concurrency()) - 1;
    vector<future<void>> workers;
    for (size_t i = 0; i < min(cores, children.size()); i++)
    {
        workers.push_back(async(launch::async, scoreMoves));
    }
    for (future<void> &worker : workers)
    {
        worker.get();
    }

    // Each earlier visit to a square costs one step, unless the move wins for certain
    for (size_t i = 0; i < moves.size(); i++)
    {
        if (scores.at(i) < WIN_SCORE)
        {
            scores.at(i) -= VISIT_PENALTY * this->memory.visits(moves.at(i));
        }
    }

    // The first of the highest scores, so the result never depends on the threads
    return moves.at(max_element(scores.begin(), scores.end()) - scores.begin());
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
