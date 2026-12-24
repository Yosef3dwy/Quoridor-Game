#ifndef GAMESTORAGE_H
#define GAMESTORAGE_H

#include <string>
#include <vector>

#include "Common/Move.h"
#include "View/ViewTypes.h"

// Everything needed to rebuild a game: its settings and every move so far
struct SavedGame
{
    GameSettings settings;
    std::vector<Move> moves;
};

// Reads and writes saved games. Paths are UTF-8; both throw runtime_error on failure
class GameStorage
{
public:
    static void save(const std::string &path, const SavedGame &game);
    static SavedGame load(const std::string &path);
};

#endif
