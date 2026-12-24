#ifndef EVALUATOR_H
#define EVALUATOR_H

#include "Model/QuoridorBoard.h"

class Evaluator
{
public:
    double evaluate(const QuoridorBoard &board, Player player) const;
};

#endif
