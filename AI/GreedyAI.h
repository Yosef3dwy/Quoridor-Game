#ifndef GREEDYAI_H
#define GREEDYAI_H

#include "AI/AIFacade.h"
#include "AI/IAIPlayer.h"

class GreedyAI : public IAIPlayer
{
public:
    Move chooseMove(const QuoridorBoard &board) override;

private:
    AIFacade facade;
};

#endif
