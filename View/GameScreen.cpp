#include "View/GameScreen.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

#include "View/BoardWidget.h"
#include "View/ThinkingBar.h"

using namespace std;

namespace
{
    constexpr int SIDE_WIDTH = 220;
    constexpr array<const char *, 2> PLAYER_NAMES = {"Player 1 (bottom)", "Player 2 (top)"};
}

GameScreen::GameScreen(QWidget *parent)
    : QWidget(parent),
      board(new BoardWidget),
      playerLabels{new QLabel, new QLabel},
      thinkingBar(new ThinkingBar),
      messageLabel(new QLabel),
      undoButton(new QPushButton("Undo")),
      redoButton(new QPushButton("Redo")),
      resetButton(new QPushButton("Reset")),
      saveButton(new QPushButton("Save")),
      loadButton(new QPushButton("Load")),
      menuButton(new QPushButton("Menu"))
{
    // Side column: player panels, then buttons
    QWidget *side = new QWidget;
    side->setFixedWidth(SIDE_WIDTH);
    QVBoxLayout *sideLayout = new QVBoxLayout(side);
    sideLayout->setContentsMargins(0, 0, 0, 0);

    // Top player's panel goes above the bottom player's, like on the board
    for (Player player : {Player::Top, Player::Bottom})
    {
        const int index = static_cast<int>(player);
        QLabel *label = this->playerLabels.at(index);
        label->setObjectName("playerPanel");
        label->setProperty("player", index);
        label->setText(PLAYER_NAMES.at(index));
        sideLayout->addWidget(label);
    }

    // Hidden until the computer thinks
    sideLayout->addWidget(this->thinkingBar);

    // Every button but Menu shares a box so they can be disabled together
    QWidget *actions = new QWidget;
    QVBoxLayout *actionsLayout = new QVBoxLayout(actions);
    actionsLayout->setContentsMargins(0, 0, 0, 0);
    actionsLayout->addWidget(this->undoButton);
    actionsLayout->addWidget(this->redoButton);
    actionsLayout->addWidget(this->resetButton);
    actionsLayout->addWidget(this->saveButton);
    actionsLayout->addWidget(this->loadButton);

    sideLayout->addStretch();
    sideLayout->addWidget(actions);
    sideLayout->addWidget(this->menuButton);

    this->messageLabel->setObjectName("messageBar");
    this->messageLabel->setWordWrap(true);

    QHBoxLayout *top = new QHBoxLayout;
    top->addWidget(this->board, 1);
    top->addWidget(side);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addLayout(top, 1);
    layout->addWidget(this->messageLabel);

    connect(this->undoButton, &QPushButton::clicked, this, &GameScreen::undoRequested);
    connect(this->redoButton, &QPushButton::clicked, this, &GameScreen::redoRequested);
    connect(this->resetButton, &QPushButton::clicked, this, &GameScreen::resetRequested);
    connect(this->saveButton, &QPushButton::clicked, this, &GameScreen::saveRequested);
    connect(this->loadButton, &QPushButton::clicked, this, &GameScreen::loadRequested);
    connect(this->menuButton, &QPushButton::clicked, this, &GameScreen::menuRequested);
}

BoardWidget *GameScreen::boardWidget() const
{
    return this->board;
}

void GameScreen::render(const GameViewState &state)
{
    // Board first, without any old preview
    this->board->setState(state);
    this->board->setPreview(nullopt, false);
    this->thinkingBar->setPlayer(state.currentPlayer);

    // Panels: name, walls left, current player highlighted
    for (int player = 0; player < 2; player++)
    {
        QLabel *label = this->playerLabels.at(player);
        label->setText(QString("%1\nWalls left: %2").arg(PLAYER_NAMES.at(player)).arg(state.wallsLeft.at(player)));
        label->setProperty("current", player == static_cast<int>(state.currentPlayer));

        // Re-apply the stylesheet after changing a property
        label->style()->unpolish(label);
        label->style()->polish(label);
    }

    this->undoButton->setEnabled(state.canUndo);
    this->redoButton->setEnabled(state.canRedo);
}

void GameScreen::setMessage(const QString &text, bool isError)
{
    this->messageLabel->setText(text);
    this->messageLabel->setProperty("error", isError);
    this->messageLabel->style()->unpolish(this->messageLabel);
    this->messageLabel->style()->polish(this->messageLabel);
}

void GameScreen::setInputEnabled(bool enabled)
{
    this->board->setInputEnabled(enabled);

    // Disabling the box keeps each button's own state for later
    this->undoButton->parentWidget()->setEnabled(enabled);
}

void GameScreen::setThinking(bool thinking)
{
    this->thinkingBar->setRunning(thinking);
}

void GameScreen::setTheme(const Theme &theme)
{
    this->board->setTheme(theme);
    this->thinkingBar->setTheme(theme);
}
