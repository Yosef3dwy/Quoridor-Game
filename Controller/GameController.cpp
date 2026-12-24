#include "Controller/GameController.h"

#include <QCoreApplication>
#include <QMetaObject>
#include <QThreadPool>
#include <QTimer>

#include "AI/AlphaBetaAI.h"
#include "AI/GreedyAI.h"
#include "AI/MinimaxAI.h"
#include "Storage/GameStorage.h"

using namespace std;

namespace
{
    constexpr int EASY_DELAY_MS = 1000;
}

GameController::GameController(QuoridorBoard &model, IGameView &view)
    : model(model),
      view(view),
      settings{},
      turnId(0)
{
}

GameController::~GameController()
{
    // Let a running search finish before the program ends
    QThreadPool::globalInstance()->waitForDone();
}

void GameController::run()
{
    view.setListener(this);
    view.showMenu();
}

void GameController::onNewGame(const GameSettings &settings)
{
    this->settings = settings;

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

    // Remove any old error
    view.showMessage("");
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

    // Remove any old error
    view.showMessage("");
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
    cancelComputerTurn();
    model.reset();

    // A new AI, so it forgets the squares of the last game
    ai = settings.vsComputer ? createAI(settings.difficulty) : nullptr;
    view.showMessage("");
    refresh();

    // The computer moves first if the human chose Player::Top
    if (isComputerTurn())
    {
        playComputerTurn();
    }
}

void GameController::onSave(const string &path)
{
    try
    {
        GameStorage::save(path, SavedGame{this->settings, this->model.getMoves()});
        this->view.showMessage("Game saved");
    }
    catch (const exception &e)
    {
        this->view.showError(e.what());
    }
}

void GameController::onLoad(const string &path)
{
    SavedGame game;
    QuoridorBoard board;
    try
    {
        // Replay on a new board, so a bad file leaves the current game alone
        game = GameStorage::load(path);
        for (const Move &move : game.moves)
        {
            board.applyMove(move);
        }
    }
    catch (const InvalidMoveException &)
    {
        this->view.showError("This is not a valid saved game");
        return;
    }
    catch (const exception &e)
    {
        this->view.showError(e.what());
        return;
    }

    this->cancelComputerTurn();
    this->settings = game.settings;
    this->ai = this->settings.vsComputer ? this->createAI(this->settings.difficulty) : nullptr;
    this->model = board;

    this->view.showGame();
    this->view.showMessage("Game loaded");
    this->refresh();

    if (this->isComputerTurn())
    {
        this->playComputerTurn();
    }
}

void GameController::onMainMenu()
{
    cancelComputerTurn();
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
        return make_unique<MinimaxAI>(4);
    }

    // Hard: 2000 ms per move, searching at most 30 moves ahead
    return make_unique<AlphaBetaAI>(2000, 30);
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

    // Lock the board so the human cannot play for the computer
    this->view.setInputEnabled(false);
    this->view.showMessage("Computer is thinking...");
    this->view.setThinking(true);

    // Easy answers at once, so make it wait
    const int delay = this->settings.difficulty == Difficulty::Easy ? EASY_DELAY_MS : 0;
    const int myTurn = ++this->turnId;

    // Step 3, back in the window's thread: play the move
    const auto finish = [this, myTurn](const Move &move, const string &error)
    {
        // Menu or a new game happened while we waited
        if (myTurn != this->turnId)
        {
            return;
        }

        this->view.setThinking(false);
        this->view.setInputEnabled(true);

        try
        {
            if (!error.empty())
            {
                throw runtime_error(error);
            }
            this->model.applyMove(move);
            this->view.showMessage("");
        }
        catch (const exception &e)
        {
            this->view.showError(e.what());
        }

        this->refresh();

        const optional<Player> winner = this->model.getWinner();
        if (winner.has_value())
        {
            this->view.announceWinner(*winner);
        }
    };

    // Step 1: wait
    QTimer::singleShot(delay, [this, myTurn, finish]
    {
        if (myTurn != this->turnId)
        {
            return;
        }

        // Step 2, in the background so the window stays alive: search on a copy of the board
        QThreadPool::globalInstance()->start([player = this->ai, board = this->model.searchCopy(), finish]
        {
            Move move;
            string error;
            try
            {
                move = player->chooseMove(board);
            }
            catch (const exception &e)
            {
                error = e.what();
            }

            QMetaObject::invokeMethod(QCoreApplication::instance(), [finish, move, error]
            {
                finish(move, error);
            }, Qt::QueuedConnection);
        });
    });
}

void GameController::cancelComputerTurn()
{
    // A new number makes a waiting computer move do nothing
    this->turnId++;
    this->view.setThinking(false);
    this->view.setInputEnabled(true);
}
