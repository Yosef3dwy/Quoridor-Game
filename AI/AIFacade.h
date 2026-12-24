#ifndef AIFACADE_H
#define AIFACADE_H

#include <array>
#include <bitset>
#include <cstddef>
#include <vector>

#include "Common/Move.h"
#include "Common/Types.h"
#include "Model/QuoridorBoard.h"

// The one helper the AI players use to judge a position, pick walls and
// remember where their pawn has been. Each player owns one, so memories stay apart
class AIFacade
{
public:
    // Score from player's side; higher is better
    double evaluate(const QuoridorBoard &board, Player player) const;

    // Legal wall moves worth branching on for the current player
    static std::vector<Move> candidateWalls(const QuoridorBoard &board);

    // Call once at the start of every turn
    void update(const QuoridorBoard &board);

    // How many times this move's square was visited since the last wall
    int visits(const Move &move) const;

private:
    static int wallIndex(Orientation o, int row, int col);

    // Bit wallIndex(o, row, col) is set if that wall crosses the path
    static std::bitset<128> wallsCutting(const std::vector<Position> &path);

    // Bit set if that wall is in the small box around the pawn
    static std::bitset<128> wallsNear(const Position &pawn);

    std::array<std::array<int, 9>, 9> counts{};
    std::size_t wallCount = 0;
};

#endif
