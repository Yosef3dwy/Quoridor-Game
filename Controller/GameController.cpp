#include "Controller/GameController.h"
#include <QCoreApplication>
#include <QEventLoop>
using namespace std;

GameController::GameController(QuoridorBoard &model, IGameView &view)
    : model(model),
      view(view),
      settings{}
{
}

void GameController::run()
{
    // TODO: call view.setListener(this), then show the menu
}

void GameController::onNewGame(const GameSettings &)
{
    // TODO: store the settings, reset the model, show the game screen and refresh
    // TODO: create the AI, and move first if the human chose player 1
}

void GameController::onCellClicked(const Position &cell)
{
    if (model.getWinner() != -1 || isComputerTurn())
        return;

    try
    {
        model.movePawn(cell.row, cell.col);
    }
    catch (const InvalidMoveException &e)
    {
        view.showError(e.what());
        return;
    }

    refresh();

    int winner = model.getWinner();

    if (winner != -1)
    {
        view.announceWinner(winner);
        return;
    }

    if (isComputerTurn())
        playComputerTurn();
}

void GameController::onWallHovered(const optional<Wall> &wall)
{
    if (!wall.has_value() || model.getWinner() != -1 || isComputerTurn())
    {
        view.clearWallPreview();
        return;
    }

    bool legal = model.canPlaceWall(
        wall->orientation,
        wall->row,
        wall->col
    );

    view.showWallPreview(*wall, legal);
}

void GameController::onWallClicked(const Wall &wall)
{
    if (model.getWinner() != -1 || isComputerTurn())
        return;

    try
    {
        model.placeWall(wall.orientation, wall.row, wall.col);
    }
    catch (const InvalidMoveException &e)
    {
        view.showError(e.what());
        return;
    }

    view.clearWallPreview();

    refresh();

    if (isComputerTurn())
        playComputerTurn();
}

void GameController::onUndo()
{
    // TODO: undo in the model and refresh
    // TODO: against the computer, step until it is the human's turn again
}

void GameController::onRedo()
{
    // TODO: redo in the model and refresh
    // TODO: against the computer, step until it is the human's turn again
}

void GameController::onReset()
{
    // TODO: reset the model, clear the message and refresh
}

void GameController::onMainMenu()
{
    // TODO: show the menu screen
}

void GameController::refresh()
{
    // TODO: build a GameViewState from the model and pass it to view.render
}

unique_ptr<IAIPlayer> GameController::createAI(Difficulty)
{
    // TODO: Easy is GreedyAI, Medium is MinimaxAI with depth 3,
    // Hard is AlphaBetaAI with 2000 ms
    return nullptr;
}

bool GameController::isComputerTurn() const
{
     return this->settings.vsComputer
        && this->model.getWinner() == -1
        && this->model.getCurrentPlayer() != this->settings.humanPlayer;
}

void GameController::playComputerTurn()
{
     if (!this->isComputerTurn() || !this->ai)
    {
        return;
    }
    this->view.setInputEnabled(false);
    QCoreApplication::processEvents(QEventLoop::ExcludeUserInputEvents);

    try
    {
        const Move move = this->ai->chooseMove(this->model);
        this->model.applyMove(move);
    }
    catch (const exception &e)
    {
        this->view.setInputEnabled(true);
        this->view.showError(e.what());
        return;
    }

    this->refresh();
    this->view.setInputEnabled(true);

    const int winner = this->model.getWinner();
    if (winner != -1)
    {
        this->view.announceWinner(winner);
    }
}
