#include "AI/MoveGenerator.h"



using namespace std;

vector<Move> MoveGenerator::legalMoves(const QuoridorBoard &board)
{
    vector<Move> moves;

    for (const Position &cell : board.getValidMoves())
    {
        moves.push_back(Move{false, cell, {}});
    }
    for (Orientation o : {Orientation::Horizontal, Orientation::Vertical})
    {
        for (int row = 0; row < 8; row++)
        {
            for (int col = 0; col < 8; col++)
            {
                if (board.canPlaceWall(o, row, col))
                {
                    moves.push_back(Move{true, {}, Wall{o, row, col}});
                }
            }
        }
    }

    return moves;
}
