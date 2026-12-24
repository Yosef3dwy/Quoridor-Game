#include "AI/Evaluator.h"

#include <stdexcept>

using namespace std;

double Evaluator::evaluate(const QuoridorBoard &, Player) const
{
    // TODO: score from `player`'s side using the path-length difference; higher is better
    throw logic_error("Not implemented: Evaluator::evaluate");
}
