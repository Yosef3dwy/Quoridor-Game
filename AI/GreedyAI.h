#ifndef GREEDYAI_H
#define GREEDYAI_H

#include "AI/IAIPlayer.h"
#include "AI/VisitMemory.h"

class GreedyAI : public IAIPlayer
{
public:
    Move chooseMove(const QuoridorBoard &board) override;

private:
    VisitMemory memory;
};

#endif
