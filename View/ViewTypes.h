#ifndef VIEWTYPES_H
#define VIEWTYPES_H

#include <array>
#include <vector>

#include "Common/Types.h"

enum class Difficulty
{
    Easy,
    Medium,
    Hard
};

// What the player picked on the menu
struct GameSettings
{
    bool vsComputer;
    Difficulty difficulty;
    Player humanPlayer;
};

// Everything the view needs to draw a game
struct GameViewState
{
    std::array<Position, 2> pawns;
    std::array<int, 2> wallsLeft;
    std::vector<Wall> walls;
    std::vector<Position> validMoves;
    Player currentPlayer;
    bool canUndo;
    bool canRedo;
};

#endif
