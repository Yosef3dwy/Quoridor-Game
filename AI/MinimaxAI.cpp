#include "AI/MinimaxAI.h"

#include <stdexcept>

using namespace std;

MinimaxAI::MinimaxAI(int depth)
    : depth(depth)
{
}

Move MinimaxAI::chooseMove(const QuoridorBoard &)
{
    // TODO: plain minimax, fixed depth (at least 3). No pruning
    throw logic_error("Not implemented: MinimaxAI::chooseMove");
}

double MinimaxAI::minimax(const QuoridorBoard &, int, Player)
{
    // TODO: plain minimax, fixed depth (at least 3). No pruning
    throw logic_error("Not implemented: MinimaxAI::minimax");
}
