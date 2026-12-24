#include "Model/QuoridorBoard.h"

#include <algorithm>
#include <queue>

using namespace std;

namespace
{
    constexpr int WALL_RANGE = 8;
    constexpr int GRID_SIZE = 19;
    constexpr int WALLS_PER_PLAYER = 10;
    constexpr array<int, 2> GOAL_ROWS = {0, 8};

    // Up, down, left, right
    constexpr array<array<int, 2>, 4> DIRECTIONS = {{{-1, 0}, {1, 0}, {0, -1}, {0, 1}}};
}

QuoridorBoard::QuoridorBoard()
{
    this->reset();
}

void QuoridorBoard::reset()
{
    // Open the whole grid, then fill the outer border
    for (int row = 0; row < GRID_SIZE; row++)
    {
        for (int col = 0; col < GRID_SIZE; col++)
        {
            this->state.grid.at(row).at(col) =
                row == 0 || col == 0 || row == GRID_SIZE - 1 || col == GRID_SIZE - 1;
        }
    }

    // Starting pieces
    this->state.pawns = {Position{8, 4}, Position{0, 4}};
    this->state.wallsLeft = {WALLS_PER_PLAYER, WALLS_PER_PLAYER};
    this->state.walls.clear();
    this->state.currentPlayer = Player::Bottom;

    // Forget the history
    this->undoStack.clear();
    this->redoStack.clear();
}

void QuoridorBoard::movePawn(int row, int col)
{
    if (this->getWinner().has_value())
    {
        throw InvalidMoveException("The game is over");
    }

    const vector<Position> moves = this->getValidMoves();
    if (find(moves.begin(), moves.end(), Position{row, col}) == moves.end())
    {
        throw InvalidMoveException("Illegal pawn move");
    }

    this->saveState();
    this->redoStack.clear();
    this->state.pawns.at(static_cast<int>(this->state.currentPlayer)) = Position{row, col};

    // The winning move does not pass the turn
    if (!this->getWinner().has_value())
    {
        this->state.currentPlayer =
            this->state.currentPlayer == Player::Bottom ? Player::Top : Player::Bottom;
    }
}

void QuoridorBoard::placeWall(Orientation o, int row, int col)
{
    // Checks run in the order the messages are listed
    if (this->getWinner().has_value())
    {
        throw InvalidMoveException("The game is over");
    }

    if (row < 0 || row >= WALL_RANGE || col < 0 || col >= WALL_RANGE)
    {
        throw InvalidMoveException("Wall is outside the board");
    }

    if (this->state.wallsLeft.at(static_cast<int>(this->state.currentPlayer)) <= 0)
    {
        throw InvalidMoveException("No walls left");
    }

    if (!isWallFree(this->state.grid, o, row, col))
    {
        throw InvalidMoveException("Wall overlaps or crosses another wall");
    }

    // Only the path rule can still fail here
    if (!this->canPlaceWall(o, row, col))
    {
        throw InvalidMoveException("Wall would block a player's path");
    }

    this->saveState();
    this->redoStack.clear();

    // Block the wall's slots and pass the turn
    for (const Position &slot : wallSlots(o, row, col))
    {
        this->state.grid.at(slot.row).at(slot.col) = true;
    }
    this->state.walls.push_back(Wall{o, row, col});
    this->state.wallsLeft.at(static_cast<int>(this->state.currentPlayer))--;
    this->state.currentPlayer =
        this->state.currentPlayer == Player::Bottom ? Player::Top : Player::Bottom;
}

void QuoridorBoard::applyMove(const Move &move)
{
    // Hand over to the matching action, which validates
    if (move.isWall)
    {
        this->placeWall(move.wall.orientation, move.wall.row, move.wall.col);
    }
    else
    {
        this->movePawn(move.cell.row, move.cell.col);
    }
}

QuoridorBoard QuoridorBoard::searchCopy() const
{
    // A new board has empty stacks; only the current state is copied over
    QuoridorBoard copy;
    copy.state = this->state;
    return copy;
}

vector<Position> QuoridorBoard::getValidMoves() const
{
    vector<Position> moves;
    if (this->getWinner().has_value())
    {
        return moves;
    }

    const Position pawn = this->state.pawns.at(static_cast<int>(this->state.currentPlayer));
    const Position opponent = this->state.pawns.at(1 - static_cast<int>(this->state.currentPlayer));

    for (const array<int, 2> &direction : DIRECTIONS)
    {
        const Position next{pawn.row + direction.at(0), pawn.col + direction.at(1)};
        if (!isOpen(this->state.grid, pawn, next))
        {
            continue;
        }

        // Plain step
        if (!(next == opponent))
        {
            moves.push_back(next);
            continue;
        }

        // Straight jump over the opponent
        const Position behind{next.row + direction.at(0), next.col + direction.at(1)};
        if (isOpen(this->state.grid, next, behind))
        {
            moves.push_back(behind);
            continue;
        }

        // Diagonal jumps: the two sides at right angles to the direction
        for (int sign : {-1, 1})
        {
            const Position side{next.row + sign * direction.at(1), next.col + sign * direction.at(0)};
            if (isOpen(this->state.grid, next, side))
            {
                moves.push_back(side);
            }
        }
    }

    return moves;
}

bool QuoridorBoard::canPlaceWall(Orientation o, int row, int col) const
{
    if (this->getWinner().has_value())
    {
        return false;
    }

    if (row < 0 || row >= WALL_RANGE || col < 0 || col >= WALL_RANGE)
    {
        return false;
    }

    if (this->state.wallsLeft.at(static_cast<int>(this->state.currentPlayer)) <= 0)
    {
        return false;
    }

    if (!isWallFree(this->state.grid, o, row, col))
    {
        return false;
    }

    // Try the wall on a copy and check both players can still finish
    Grid grid = this->state.grid;
    for (const Position &slot : wallSlots(o, row, col))
    {
        grid.at(slot.row).at(slot.col) = true;
    }

    for (int player = 0; player < 2; player++)
    {
        if (pathLength(grid, this->state.pawns.at(player), GOAL_ROWS.at(player)).empty())
        {
            return false;
        }
    }

    return true;
}

Position QuoridorBoard::getPawn(Player player) const
{
    return this->state.pawns.at(static_cast<int>(player));
}

int QuoridorBoard::getWallsLeft(Player player) const
{
    return this->state.wallsLeft.at(static_cast<int>(player));
}

vector<Wall> QuoridorBoard::getWalls() const
{
    return this->state.walls;
}

vector<Move> QuoridorBoard::getMoves() const
{
    vector<Move> moves;

    // Compare each stored state with the one after it to see what was played
    for (size_t i = 0; i < this->undoStack.size(); i++)
    {
        const State &before = this->undoStack.at(i);
        const State &after = i + 1 < this->undoStack.size() ? this->undoStack.at(i + 1) : this->state;

        if (after.walls.size() > before.walls.size())
        {
            moves.push_back(Move{true, Position{}, after.walls.back()});
        }
        else
        {
            moves.push_back(Move{false, after.pawns.at(static_cast<int>(before.currentPlayer)), Wall{}});
        }
    }

    return moves;
}

vector<Position> QuoridorBoard::getPathLength(Player player) const
{
    const int index = static_cast<int>(player);

    return pathLength(this->state.grid, this->state.pawns.at(index), GOAL_ROWS.at(index));
}

Player QuoridorBoard::getCurrentPlayer() const
{
    return this->state.currentPlayer;
}

optional<Player> QuoridorBoard::getWinner() const
{
    for (int player = 0; player < 2; player++)
    {
        if (this->state.pawns.at(player).row == GOAL_ROWS.at(player))
        {
            return static_cast<Player>(player);
        }
    }

    return nullopt;
}

bool QuoridorBoard::canUndo() const
{
    return !this->getWinner().has_value() && !this->undoStack.empty();
}

bool QuoridorBoard::canRedo() const
{
    return !this->getWinner().has_value() && !this->redoStack.empty();
}

void QuoridorBoard::undo()
{
    if (!this->canUndo())
    {
        return;
    }

    // Keep the current state for redo, then step back
    this->redoStack.push_back(this->state);
    this->state = this->undoStack.back();
    this->undoStack.pop_back();
}

void QuoridorBoard::redo()
{
    if (!this->canRedo())
    {
        return;
    }

    // Keep the current state for undo, then step forward
    this->undoStack.push_back(this->state);
    this->state = this->redoStack.back();
    this->redoStack.pop_back();
}

bool QuoridorBoard::isOpen(const Grid &grid, const Position &from, const Position &to)
{
    // The slot between two neighbouring cells; off-board neighbours hit the border
    return !grid.at(from.row + to.row + 1).at(from.col + to.col + 1);
}

array<Position, 3> QuoridorBoard::wallSlots(Orientation o, int row, int col)
{
    // Two edges and the intersection between them, as grid indices
    if (o == Orientation::Horizontal)
    {
        const int gridRow = 2 * row + 2;
        const int gridCol = 2 * col + 1;
        return {Position{gridRow, gridCol}, Position{gridRow, gridCol + 1}, Position{gridRow, gridCol + 2}};
    }

    const int gridRow = 2 * row + 1;
    const int gridCol = 2 * col + 2;
    return {Position{gridRow, gridCol}, Position{gridRow + 1, gridCol}, Position{gridRow + 2, gridCol}};
}

bool QuoridorBoard::isWallFree(const Grid &grid, Orientation o, int row, int col)
{
    // Every one of the 3 slots must be empty
    for (const Position &slot : wallSlots(o, row, col))
    {
        if (grid.at(slot.row).at(slot.col))
        {
            return false;
        }
    }

    return true;
}

vector<Position> QuoridorBoard::pathLength(
    const Grid &grid,
    const Position &start,
    int goalRow)
{
    array<array<bool, 9>, 9> visited{};
    array<array<Position, 9>, 9> parent;

    queue<Position> frontier;

    frontier.push(start);
    visited.at(start.row).at(start.col) = true;

    while (!frontier.empty())
    {
        Position cell = frontier.front();
        frontier.pop();

        if (cell.row == goalRow)
        {
            vector<Position> path;
            Position current = cell;

            while (!(current == start))
            {
                path.push_back(current);
                current = parent.at(current.row).at(current.col);
            }

            path.push_back(start);
            reverse(path.begin(), path.end());

            return path;
        }

        for (const array<int, 2> &direction : DIRECTIONS)
        {
            Position next{
                cell.row + direction.at(0),
                cell.col + direction.at(1)
            };

            if (isOpen(grid, cell, next) &&
                !visited.at(next.row).at(next.col))
            {
                visited.at(next.row).at(next.col) = true;
                parent.at(next.row).at(next.col) = cell;

                frontier.push(next);
            }
        }
    }

    return {};
}

void QuoridorBoard::saveState()
{
    this->undoStack.push_back(this->state);
}
