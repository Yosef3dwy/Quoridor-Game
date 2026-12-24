#include "View/QtGameView.h"

#include <QMessageBox>
#include <QStackedWidget>

#include "View/BoardWidget.h"
#include "View/GameScreen.h"
#include "View/MenuScreen.h"

using namespace std;

namespace
{
    // Dark theme for the whole window and its dialogs
    const char *const STYLE_SHEET = R"(
        QWidget { background-color: #1e1f22; color: #e6e6e6; font-size: 14px; }
        QLabel#title { font-size: 40px; font-weight: bold; color: #d9a441; }
        QLabel#playerPanel, QLabel#messageBar {
            background-color: #2b2d31; border-radius: 8px; padding: 10px;
        }
        QLabel#playerPanel { border: 2px solid #2b2d31; }
        QLabel#playerPanel[player="0"] { color: #4ea1ff; }
        QLabel#playerPanel[player="1"] { color: #ff6b6b; }
        QLabel#playerPanel[current="true"] { font-weight: bold; }
        QLabel#playerPanel[player="0"][current="true"] { border-color: #4ea1ff; }
        QLabel#playerPanel[player="1"][current="true"] { border-color: #ff6b6b; }
        QLabel#messageBar[error="true"] { color: #ff5555; }
        QPushButton, QComboBox {
            background-color: #2b2d31; border: 1px solid #4a4d55; border-radius: 6px; padding: 8px 14px;
        }
        QPushButton:hover, QComboBox:hover { border-color: #d9a441; }
        QPushButton:pressed { background-color: #3a3d43; }
        QPushButton:disabled, QComboBox:disabled, QLabel:disabled { color: #6b6e75; border-color: #33353a; }
    )";
}

QtGameView::QtGameView(QWidget *parent)
    : QMainWindow(parent),
      listener(nullptr),
      stack(new QStackedWidget(this)),
      menu(new MenuScreen(this)),
      game(new GameScreen(this))
{
    this->setWindowTitle("Quoridor");
    this->setStyleSheet(STYLE_SHEET);

    // The menu is added first, so it shows at start-up
    this->stack->addWidget(this->menu);
    this->stack->addWidget(this->game);
    this->setCentralWidget(this->stack);
    this->resize(900, 650);

    this->connectSignals();
}

void QtGameView::setListener(IViewListener *listener)
{
    this->listener = listener;
}

void QtGameView::showMenu()
{
    this->stack->setCurrentWidget(this->menu);
}

void QtGameView::showGame()
{
    this->stack->setCurrentWidget(this->game);
}

void QtGameView::render(const GameViewState &state)
{
    this->game->render(state);
}

void QtGameView::showWallPreview(const Wall &wall, bool legal)
{
    this->game->boardWidget()->setPreview(wall, legal);
}

void QtGameView::clearWallPreview()
{
    this->game->boardWidget()->setPreview(nullopt, false);
}

void QtGameView::showMessage(const string &text)
{
    this->game->setMessage(QString::fromStdString(text), false);
}

void QtGameView::showError(const string &text)
{
    this->game->setMessage(QString::fromStdString(text), true);
}

void QtGameView::announceWinner(Player player)
{
    const QString name = player == Player::Bottom ? "Player 1 (bottom)" : "Player 2 (top)";
    QMessageBox::information(this, "Game over", name + " wins!");
}

void QtGameView::setInputEnabled(bool enabled)
{
    this->game->setInputEnabled(enabled);
}

void QtGameView::connectSignals()
{
    // Forward every widget signal to the listener, if there is one
    connect(this->menu, &MenuScreen::startRequested, this, [this](const GameSettings &settings)
    {
        if (this->listener)
        {
            this->listener->onNewGame(settings);
        }
    });

    BoardWidget *board = this->game->boardWidget();
    connect(board, &BoardWidget::cellClicked, this, [this](const Position &cell)
    {
        if (this->listener)
        {
            this->listener->onCellClicked(cell);
        }
    });
    connect(board, &BoardWidget::wallHovered, this, [this](const optional<Wall> &wall)
    {
        if (this->listener)
        {
            this->listener->onWallHovered(wall);
        }
    });
    connect(board, &BoardWidget::wallClicked, this, [this](const Wall &wall)
    {
        if (this->listener)
        {
            this->listener->onWallClicked(wall);
        }
    });

    connect(this->game, &GameScreen::undoRequested, this, [this]
    {
        if (this->listener)
        {
            this->listener->onUndo();
        }
    });
    connect(this->game, &GameScreen::redoRequested, this, [this]
    {
        if (this->listener)
        {
            this->listener->onRedo();
        }
    });
    connect(this->game, &GameScreen::resetRequested, this, [this]
    {
        if (this->listener)
        {
            this->listener->onReset();
        }
    });
    connect(this->game, &GameScreen::menuRequested, this, [this]
    {
        if (this->listener)
        {
            this->listener->onMainMenu();
        }
    });
}
