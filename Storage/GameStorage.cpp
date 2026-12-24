#include "Storage/GameStorage.h"

#include <filesystem>
#include <fstream>
#include <stdexcept>

using namespace std;

namespace
{
    // First line of every file, so other files are refused
    const char *const HEADER = "quoridor-save-1";
}

void GameStorage::save(const string &path, const SavedGame &game)
{
    ofstream file(filesystem::u8path(path));

    // Settings
    file << HEADER << '\n';
    file << game.settings.vsComputer << ' ' << static_cast<int>(game.settings.difficulty) << ' '
         << static_cast<int>(game.settings.humanPlayer) << '\n';

    // Moves: P is a pawn step, H and V are walls
    file << game.moves.size() << '\n';
    for (const Move &move : game.moves)
    {
        if (move.isWall)
        {
            file << (move.wall.orientation == Orientation::Horizontal ? 'H' : 'V') << ' '
                 << move.wall.row << ' ' << move.wall.col << '\n';
        }
        else
        {
            file << "P " << move.cell.row << ' ' << move.cell.col << '\n';
        }
    }

    // Closing writes the last bytes, so check for errors after it
    file.close();
    if (!file)
    {
        throw runtime_error("The game could not be saved");
    }
}

SavedGame GameStorage::load(const string &path)
{
    ifstream file(filesystem::u8path(path));
    if (!file)
    {
        throw runtime_error("The file could not be opened");
    }

    // Settings
    string header;
    int vsComputer = 0;
    int difficulty = 0;
    int humanPlayer = 0;
    int count = 0;
    file >> header >> vsComputer >> difficulty >> humanPlayer >> count;
    if (!file || header != HEADER || vsComputer < 0 || vsComputer > 1 || difficulty < 0 || difficulty > 2
        || humanPlayer < 0 || humanPlayer > 1 || count < 0)
    {
        throw runtime_error("This is not a valid saved game");
    }

    SavedGame game;
    game.settings.vsComputer = vsComputer == 1;
    game.settings.difficulty = static_cast<Difficulty>(difficulty);
    game.settings.humanPlayer = static_cast<Player>(humanPlayer);

    // Moves
    for (int i = 0; i < count; i++)
    {
        char kind = ' ';
        int row = 0;
        int col = 0;
        if (!(file >> kind >> row >> col) || (kind != 'P' && kind != 'H' && kind != 'V'))
        {
            throw runtime_error("This is not a valid saved game");
        }

        if (kind == 'P')
        {
            game.moves.push_back(Move{false, Position{row, col}, Wall{}});
        }
        else
        {
            const Orientation o = kind == 'H' ? Orientation::Horizontal : Orientation::Vertical;
            game.moves.push_back(Move{true, Position{}, Wall{o, row, col}});
        }
    }

    return game;
}
