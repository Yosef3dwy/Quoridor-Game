#ifndef IAIPLAYER_H
#define IAIPLAYER_H

#include "Common/Move.h"
#include "Model/QuoridorBoard.h"

class IAIPlayer
{
public:
    virtual ~IAIPlayer() = default;

    // Returns a legal move for board.getCurrentPlayer()
    virtual Move chooseMove(const QuoridorBoard &board) = 0;
};

#endif
