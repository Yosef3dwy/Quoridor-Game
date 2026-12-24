#ifndef VISITMEMORY_H
#define VISITMEMORY_H

#include <array>
#include <cstddef>

#include "Common/Move.h"
#include "Model/QuoridorBoard.h"

// Remembers where the computer's pawn has been, so it does not walk in circles
class VisitMemory
{
public:
    // Call once at the start of every turn
    void update(const QuoridorBoard &board);

    // How many times this move's square was visited since the last wall
    int visits(const Move &move) const;

private:
    std::array<std::array<int, 9>, 9> counts{};
    std::size_t wallCount = 0;
};

#endif
