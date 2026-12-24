#ifndef QUORIDORBOARD_H
#define QUORIDORBOARD_H

#include <array>
#include <optional>
#include <vector>

#include "Common/Move.h"
#include "Common/Types.h"
#include "Exceptions/QuoridorExceptions.h"

class QuoridorBoard
{
public:
    // Setup
    QuoridorBoard();
    void reset();

    // Actions, throw InvalidMoveException
    void movePawn(int row, int col);
    void placeWall(Orientation o, int row, int col);
    void applyMove(const Move &move);

    // For search: same current state, no history
    QuoridorBoard searchCopy() const;

    // Queries
    std::vector<Position> getValidMoves() const;
    bool canPlaceWall(Orientation o, int row, int col) const;
    Position getPawn(Player player) const;
    int getWallsLeft(Player player) const;
    std::vector<Wall> getWalls() const;
    std::vector<Move> getMoves() const;
    const std::vector<Position> &getPathLength(Player player) const;
    Player getCurrentPlayer() const;
    std::optional<Player> getWinner() const;

    // Undo / redo
    bool canUndo() const;
    bool canRedo() const;
    void undo();
    void redo();

private:
    // true = blocked
    using Grid = std::array<std::array<bool, 19>, 19>;

    struct State
    {
        Grid grid;
        std::array<Position, 2> pawns;
        std::array<int, 2> wallsLeft;
        std::vector<Wall> walls;
        std::array<std::vector<Position>, 2> paths; // a shortest path for each player
        Player currentPlayer;
    };

    // For searchCopy: a board with this state that keeps no history
    explicit QuoridorBoard(const State &state);

    // Helpers
    static bool isOpen(const Grid &grid, const Position &from, const Position &to);
    static std::array<Position, 3> wallSlots(Orientation o, int row, int col);
    static bool isWallFree(const Grid &grid, Orientation o, int row, int col);
    static bool isPathOpen(const Grid &grid, const std::vector<Position> &path);
    static std::vector<Position> pathLength(const Grid &grid, const Position &start, int goalRow);
    void saveState();

    State state;
    std::vector<State> undoStack;
    std::vector<State> redoStack;
    bool keepHistory = true;
};

#endif
