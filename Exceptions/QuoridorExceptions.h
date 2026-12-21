#ifndef QUORIDOREXCEPTIONS_H
#define QUORIDOREXCEPTIONS_H

#include <stdexcept>
#include <string>

// Thrown when a pawn move or wall placement breaks the rules
class InvalidMoveException : public std::runtime_error
{
public:
    InvalidMoveException(const std::string &message)
        : std::runtime_error(message)
    {
    }
};

#endif
