#ifndef MOVEGENERATOR_H
#define MOVEGENERATOR_H

#include <vector>

#include "Common/Move.h"
#include "Model/QuoridorBoard.h"

class MoveGenerator
{
public:
    static std::vector<Move> legalMoves(const QuoridorBoard &board);
};

#endif
