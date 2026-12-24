#include "AI/Evaluator.h"

using namespace std;

double Evaluator::evaluate(const QuoridorBoard &board, Player player) const
{
    const Player opponent = (player == Player::Bottom) ? Player::Top : Player::Bottom;

    double playerPath = board.getPathLength(player).size() - 1;
    double opponentPath = board.getPathLength(opponent).size() - 1;

    double playerWalls = board.getWallsLeft(player);
    double opponentWalls = board.getWallsLeft(opponent);

    return ((opponentPath - playerPath)*10 + (playerWalls - opponentWalls)*2);
}
