#ifndef TYPES_H
#define TYPES_H

// Direction a wall runs in
enum class Orientation
{
    Horizontal,
    Vertical
};

// A (row, col) pair
struct Position
{
    int row;
    int col;

    bool operator==(const Position &other) const
    {
        return this->row == other.row && this->col == other.col;
    }
};

// A wall in wall coordinates (0..7)
struct Wall
{
    Orientation orientation;
    int row;
    int col;

    bool operator==(const Wall &other) const
    {
        return this->orientation == other.orientation && this->row == other.row && this->col == other.col;
    }
};

#endif
