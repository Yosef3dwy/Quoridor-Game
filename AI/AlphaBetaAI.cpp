#include "AI/AlphaBetaAI.h"

#include <stdexcept>

using namespace std;

AlphaBetaAI::AlphaBetaAI(int timeLimitMs, int maxDepth)
    : timeLimitMs(timeLimitMs),
      maxDepth(maxDepth)
{
}

Move AlphaBetaAI::chooseMove(const QuoridorBoard &)
{
    // TODO: alpha-beta with iterative deepening up to maxDepth, move ordering,
    // always return a legal move within timeLimitMs, discard an unfinished depth
    throw logic_error("Not implemented: AlphaBetaAI::chooseMove");
}

double AlphaBetaAI::alphaBeta(const QuoridorBoard &, int, double, double, int)
{
    // TODO: alpha-beta search of one position; stop early when time is up
    throw logic_error("Not implemented: AlphaBetaAI::alphaBeta");
}

void AlphaBetaAI::orderMoves(const QuoridorBoard &, vector<Move> &)
{
    // TODO: move ordering, most promising moves first
    throw logic_error("Not implemented: AlphaBetaAI::orderMoves");
}

bool AlphaBetaAI::isTimeUp() const
{
    // TODO: true once the deadline set from timeLimitMs has passed
    throw logic_error("Not implemented: AlphaBetaAI::isTimeUp");
}
