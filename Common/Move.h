#ifndef MOVE_H
#define MOVE_H

#include "Common/Types.h"

// One turn: a pawn step or a wall
struct Move
{
    bool isWall = false;
    Position cell{};   // used when isWall is false
    Wall wall{};       // used when isWall is true
};

#endif
