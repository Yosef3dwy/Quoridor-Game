#include "Controller/GameController.h"

#include <QCoreApplication>
#include <QEventLoop>

#include "AI/AlphaBetaAI.h"
#include "AI/GreedyAI.h"
#include "AI/MinimaxAI.h"

using namespace std;

GameController::GameController(QuoridorBoard &model, IGameView &view)
    : model(model),
      view(view),
      settings{}
{
}

void GameController::run()
{
    view.setListener(this);
    view.showMenu();
}

void GameController::onNewGame(const GameSettings &settings)
{
    this->settings = settings;
    ai = settings.vsComputer ? createAI(settings.difficulty) : nullptr;

    view.showGame();
    onReset();
}

void GameController::onCellClicked(const Position &cell)
{
    if (model.getWinner().has_value() || isComputerTurn())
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

    optional<Player> winner = model.getWinner();

    if (winner.has_value())
    {
        view.announceWinner(*winner);
        return;
    }

    if (isComputerTurn())
        playComputerTurn();
}

void GameController::onWallHovered(const optional<Wall> &wall)
{
    if (!wall.has_value() || model.getWinner().has_value() || isComputerTurn())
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
    if (model.getWinner().has_value() || isComputerTurn())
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
    model.undo();

    // Against the computer, step back until it is the human's turn
    while (isComputerTurn() && model.canUndo())
    {
        model.undo();
    }

    // No earlier human turn, so put the computer's move back
    if (isComputerTurn())
    {
        model.redo();
    }

    refresh();
}

void GameController::onRedo()
{
    model.redo();

    // Against the computer, step forward until it is the human's turn
    while (isComputerTurn() && model.canRedo())
    {
        model.redo();
    }

    refresh();
}

void GameController::onReset()
{
    model.reset();
    view.showMessage("");
    refresh();

    // The computer moves first if the human chose Player::Top
    if (isComputerTurn())
    {
        playComputerTurn();
    }
}

void GameController::onMainMenu()
{
    view.showMenu();
}

void GameController::refresh()
{
    // Copy what the view draws out of the model
    GameViewState state;
    state.pawns = {model.getPawn(Player::Bottom), model.getPawn(Player::Top)};
    state.wallsLeft = {model.getWallsLeft(Player::Bottom), model.getWallsLeft(Player::Top)};
    state.walls = model.getWalls();
    state.validMoves = model.getValidMoves();
    state.currentPlayer = model.getCurrentPlayer();
    state.canUndo = model.canUndo();
    state.canRedo = model.canRedo();

    view.render(state);
}

unique_ptr<IAIPlayer> GameController::createAI(Difficulty difficulty)
{
    if (difficulty == Difficulty::Easy)
    {
        return make_unique<GreedyAI>();
    }

    if (difficulty == Difficulty::Medium)
    {
        return make_unique<MinimaxAI>(3);
    }

    // Hard: 2000 ms per move, searching at most 10 moves ahead
    return make_unique<AlphaBetaAI>(2000, 10);
}

bool GameController::isComputerTurn() const
{
    return this->settings.vsComputer
        && !this->model.getWinner().has_value()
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

    const optional<Player> winner = this->model.getWinner();
    if (winner.has_value())
    {
        this->view.announceWinner(*winner);
    }
}
