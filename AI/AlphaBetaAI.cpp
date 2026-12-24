#include "AI/AlphaBetaAI.h"
#include "AI/WallMap.h"
#include <algorithm>
#include <limits>
#include <stdexcept>
#include <utility>

using namespace std;
struct SearchTimeout{}; // empty struct to make exceptions 

namespace
{
    constexpr int SAFETY_MS = 50;         // stop a little early so a move never passes the limit
    constexpr double WIN_SCORE = 1000000;
    constexpr double VISIT_PENALTY = 10;    // one step of path in Evaluator
    constexpr double EXTRA_WALL_WEIGHT = 8; // Evaluator gives a wall 2 points, Hard needs 10

    // Only the walls that matter (see WallMap), then every pawn move
    const auto candidateMoves = [](const QuoridorBoard &board)
    {
        vector<Move> moves = WallMap::candidateWalls(board);
        for (const Position &cell : board.getValidMoves())
        {
            moves.push_back(Move{false, cell, {}});
        }

        return moves;
    };

    // Added to the evaluation so that Hard does not waste its walls
    const auto wallBonus = [](const QuoridorBoard &board, Player player)
    {
        const Player opponent = (player == Player::Bottom) ? Player::Top : Player::Bottom;

        return EXTRA_WALL_WEIGHT * (board.getWallsLeft(player) - board.getWallsLeft(opponent));
    };
}

AlphaBetaAI::AlphaBetaAI(int timeLimitMs, int maxDepth)
    : timeLimitMs(timeLimitMs),
      maxDepth(maxDepth)
{
}

Move AlphaBetaAI::chooseMove(const QuoridorBoard &board)
{
    deadline = chrono::steady_clock::now()+ chrono::milliseconds(timeLimitMs - SAFETY_MS);  // dealine time to get to before breaking 

    Player player = board.getCurrentPlayer(); // get whose turn 
    memory.update(board);

    vector<Move> moves = candidateMoves(board); // useful walls and pawn moves

    if (moves.empty())
        throw logic_error("No legal moves available");

    Move bestMove = moves[0];

    try
    {
        orderMoves(board, moves);

        for (int depth = 1; depth <= maxDepth; depth++)
        {
            double alpha = -numeric_limits<double>::infinity();
            double beta = numeric_limits<double>::infinity();

            double bestScore = -numeric_limits<double>::infinity();

            Move currentBestMove = moves[0];

            for (const Move &move : moves)
            {
                if (isTimeUp())
                    throw SearchTimeout{};

                QuoridorBoard temp = board.searchCopy();

                temp.applyMove(move);

                // Each earlier visit to a square costs one step, unless the move wins for certain
                const double penalty = VISIT_PENALTY * memory.visits(move);
                double score = alphaBeta(temp, depth - 1, alpha + penalty, beta, player);
                if (score < WIN_SCORE)
                    score -= penalty;

                if (score > bestScore)
                {
                    bestScore = score;
                    currentBestMove = move;
                }

                alpha = max(alpha, bestScore);
            }

            if (isTimeUp())
                throw SearchTimeout{};

            bestMove = currentBestMove;

            // Search the best move first at the next depth, so more gets pruned
            const auto best = find_if(moves.begin(), moves.end(), [&bestMove](const Move &move)
            {
                return move.isWall == bestMove.isWall && move.cell == bestMove.cell && move.wall == bestMove.wall;
            });
            rotate(moves.begin(), best, best + 1);

            // A certain win cannot get better, so stop here
            if (bestScore >= WIN_SCORE)
                break;
        }
    }
    catch (const SearchTimeout &)
    {
        // Keep the best move from the last completed depth.
    }

    return bestMove;
}

double AlphaBetaAI::alphaBeta(const QuoridorBoard &board,int depth,double alpha,double beta,Player player)
{
    if (isTimeUp())                 // every time this function is called recursivly check the time 
        throw SearchTimeout{};

    optional<Player> winner = board.getWinner();      // get the winner, empty = none 

    if (winner.has_value())                   // winner ? add a huge score to the remaining depth 
    {           
        if (winner == player)
            return WIN_SCORE + depth;     // 1000000 + 5 > 1000000 +4
        else
            return -WIN_SCORE - depth;    // -1000000 - 5 < -1000000 -4
    }

    if (depth == 0)                     // another base case for recursion
        return evaluator.evaluate(board, player) + wallBonus(board, player);

    vector<Move> moves = candidateMoves(board); // useful walls and pawn moves

    orderMoves(board, moves); // order all possible moves on board 

    if (isTimeUp())
        throw SearchTimeout{};

    if (board.getCurrentPlayer() == player)
    {
        // maximizing player
        double bestScore = -numeric_limits<double>::infinity(); // initializes bestScore to negative infinity

        for (const Move &move : moves)
        {
            if (isTimeUp())
                throw SearchTimeout{};

            QuoridorBoard temp = board.searchCopy();
            temp.applyMove(move);

            double score = alphaBeta(temp, depth - 1, alpha, beta, player);

            bestScore = max(bestScore, score);

            alpha = max(alpha, bestScore);

            if (alpha >= beta)              //pruning 
                break;
        }

        return bestScore;
    }
    else
    {
        // minimizing player
        double bestScore = numeric_limits<double>::infinity();

        for (const Move &move : moves)
        {
            if (isTimeUp())
                throw SearchTimeout{};

            QuoridorBoard temp = board.searchCopy();
            temp.applyMove(move);

            double score = alphaBeta(temp, depth - 1,
                                     alpha, beta, player);

            bestScore = min(bestScore, score);

            beta = min(beta, bestScore);

            if (alpha >= beta)
                break;
        }

        return bestScore;
    }
}

void AlphaBetaAI::orderMoves(const QuoridorBoard &board, vector<Move> &moves)
{
    Player player = board.getCurrentPlayer(); // save whose turn before making anything

    vector<pair<double, Move>> scoredMoves; // score for each expected upcoming move

    for (const Move &move : moves) // for each move evalute its score
    {
        if (isTimeUp()) // check if the time is reached
            return;

        QuoridorBoard temp = board.searchCopy(); // make a copy of the board

        temp.applyMove(move); // make this move

        double score = evaluator.evaluate(temp, player) + wallBonus(temp, player); // find score

        scoredMoves.push_back({score, move}); // push score
    }

    sort(scoredMoves.begin(), scoredMoves.end(), [](const pair<double, Move> &a, const pair<double, Move> &b)
         { return a.first > b.first; });

    for (size_t i = 0; i < moves.size(); i++)
    {
        moves[i] = scoredMoves[i].second;
    }
}

bool AlphaBetaAI::isTimeUp() const
{
    return std::chrono::steady_clock::now() >= deadline;
}
