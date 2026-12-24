#ifndef WALLMAP_H
#define WALLMAP_H

#include <bitset>
#include <vector>

#include "Common/Move.h"
#include "Common/Types.h"
#include "Model/QuoridorBoard.h"

class WallMap
{
public:
    // Legal wall moves worth branching on for the current player
    static std::vector<Move> candidateWalls(const QuoridorBoard &board);

private:
    static int wallIndex(Orientation o, int row, int col);

    // Bit wallIndex(o, row, col) is set if that wall crosses the path
    static std::bitset<128> wallsCutting(const std::vector<Position> &path);

    // Bit set if that wall is in the small box around the pawn
    static std::bitset<128> wallsNear(const Position &pawn);
};

#endif
