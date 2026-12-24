#ifndef ALPHABETAAI_H
#define ALPHABETAAI_H

#include <chrono>
#include <vector>

#include "AI/Evaluator.h"
#include "AI/IAIPlayer.h"

class AlphaBetaAI : public IAIPlayer
{
public:
    AlphaBetaAI(int timeLimitMs, int maxDepth);

    Move chooseMove(const QuoridorBoard &board) override;

private:
    double alphaBeta(const QuoridorBoard &board, int depth, double alpha, double beta, Player player);
    void orderMoves(const QuoridorBoard &board, std::vector<Move> &moves);
    bool isTimeUp() const;

    int timeLimitMs;
    int maxDepth;
    Evaluator evaluator;
    std::chrono::steady_clock::time_point deadline;
};

#endif
