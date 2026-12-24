#ifndef MINIMAXAI_H
#define MINIMAXAI_H

#include "AI/Evaluator.h"
#include "AI/IAIPlayer.h"

class MinimaxAI : public IAIPlayer
{
public:
    MinimaxAI(int depth);

    Move chooseMove(const QuoridorBoard &board) override;

private:
    double minimax(const QuoridorBoard &board, int depth, Player player);

    int depth;
    Evaluator evaluator;
};

#endif
