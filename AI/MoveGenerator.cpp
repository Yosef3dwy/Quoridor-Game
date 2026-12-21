#include "AI/MoveGenerator.h"

#include <stdexcept>

using namespace std;

vector<Move> MoveGenerator::legalMoves(const QuoridorBoard &)
{
    // TODO: all legal pawn moves (getValidMoves) and walls (canPlaceWall over 8x8x2)
    throw logic_error("Not implemented: MoveGenerator::legalMoves");
}
