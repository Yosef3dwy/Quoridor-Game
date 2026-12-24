#include "View/QtGameView.h"

#include <QAction>
#include <QColorDialog>
#include <QFileDialog>
#include <QMessageBox>
#include <QPixmap>
#include <QStackedWidget>
#include <QToolBar>

#include <utility>

#include "View/BoardWidget.h"
#include "View/GameScreen.h"
#include "View/MenuScreen.h"

using namespace std;

namespace
{
    constexpr int SWATCH_SIZE = 16;
    const char *const SAVE_FILTER = "Quoridor game (*.quoridor)";
}

QtGameView::QtGameView(QWidget *parent)
    : QMainWindow(parent),
      listener(nullptr),
      stack(new QStackedWidget(this)),
      menu(new MenuScreen(this)),
      game(new GameScreen(this))
{
    this->setWindowTitle("Quoridor");

    // The menu is added first, so it shows at start-up
    this->stack->addWidget(this->menu);
    this->stack->addWidget(this->game);
    this->setCentralWidget(this->stack);
    this->resize(900, 650);

    this->connectSignals();
    this->buildThemeBar();
    this->applyTheme();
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
    // The message bar is not visible on the menu
    if (this->stack->currentWidget() == this->menu)
    {
        QMessageBox::warning(this, "Quoridor", QString::fromStdString(text));
        return;
    }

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

void QtGameView::setThinking(bool thinking)
{
    this->game->setThinking(thinking);
}

void QtGameView::connectSignals()
{
    // Load is on both screens; the listener gets the chosen file
    const auto chooseLoad = [this]
    {
        const QString path = QFileDialog::getOpenFileName(this, "Load game", QString(), SAVE_FILTER);
        if (this->listener && !path.isEmpty())
        {
            this->listener->onLoad(path.toStdString());
        }
    };
    connect(this->menu, &MenuScreen::loadRequested, this, chooseLoad);
    connect(this->game, &GameScreen::loadRequested, this, chooseLoad);

    connect(this->game, &GameScreen::saveRequested, this, [this]
    {
        QFileDialog dialog(this, "Save game", QString(), SAVE_FILTER);
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setDefaultSuffix("quoridor");
        if (dialog.exec() == QDialog::Accepted && this->listener)
        {
            this->listener->onSave(dialog.selectedFiles().at(0).toStdString());
        }
    });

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

void QtGameView::buildThemeBar()
{
    // A toolbar belongs to the window, so it shows on the menu and in the game
    QToolBar *bar = this->addToolBar("Appearance");
    bar->setMovable(false);
    bar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    // Without this, a right-click could hide the toolbar for good
    bar->toggleViewAction()->setEnabled(false);

    QAction *mode = bar->addAction("Dark mode");
    connect(mode, &QAction::triggered, this, [this, mode]
    {
        this->theme.dark = !this->theme.dark;
        mode->setText(this->theme.dark ? "Light mode" : "Dark mode");
        this->applyTheme();
    });

    // Each look keeps its own colours: the one not in use waits inside this button
    Theme arcade;
    arcade.pacman = true;
    arcade.accent = QColor("#1e90ff");
    arcade.players = {QColor("#ffe100"), QColor("#ff2d2d")};
    arcade.wall = QColor("#1e90ff");

    QAction *pacman = bar->addAction("Pac-Man theme");
    connect(pacman, &QAction::triggered, this, [this, mode, pacman, other = arcade]() mutable
    {
        swap(this->theme, other);
        pacman->setText(this->theme.pacman ? "Classic theme" : "Pac-Man theme");

        // Light and dark belong to the classic look
        mode->setEnabled(!this->theme.pacman);
        this->applyTheme();
    });

    // One button per colour: open a picker and store the choice
    const auto addPicker = [this, bar, pacman](const QString &name, QColor *target)
    {
        // The icon is a small square of the current colour
        QAction *action = bar->addAction(name);
        const auto updateIcon = [action, target]
        {
            QPixmap swatch(SWATCH_SIZE, SWATCH_SIZE);
            swatch.fill(*target);
            action->setIcon(swatch);
        };
        updateIcon();
        connect(pacman, &QAction::triggered, action, updateIcon);

        connect(action, &QAction::triggered, this, [this, name, target, updateIcon]
        {
            const QColor color = QColorDialog::getColor(*target, this, name);
            if (!color.isValid())
            {
                // The player pressed Cancel
                return;
            }

            // The two pawns must stay different, or nobody can tell them apart
            const bool isPawn = target == &this->theme.players.at(0) || target == &this->theme.players.at(1);
            if (isPawn && (color == this->theme.players.at(0) || color == this->theme.players.at(1)) && color != *target)
            {
                QMessageBox::warning(this, name, "The other player already uses this colour.");
                return;
            }

            *target = color;
            updateIcon();
            this->applyTheme();
        });
    };

    addPicker("Accent colour", &this->theme.accent);
    addPicker("Player 1 colour", &this->theme.players.at(0));
    addPicker("Player 2 colour", &this->theme.players.at(1));
    addPicker("Wall colour", &this->theme.wall);
}

void QtGameView::applyTheme()
{
    // %1 = window, %2 = text, %3 = panel, %4 = accent, %5 and %6 = players
    const QString style = QString(R"(
        QWidget { background-color: %1; color: %2; font-size: 14px; }
        QLabel#title { font-size: 40px; font-weight: bold; color: %4; }
        QLabel#playerPanel, QLabel#messageBar { background-color: %3; border-radius: 8px; padding: 10px; }
        QLabel#playerPanel { border: 2px solid %3; border-top-left-radius: 0; border-bottom-left-radius: 0; }
        QLabel#playerPanel[player="0"] { border-left: 14px solid %5; }
        QLabel#playerPanel[player="1"] { border-left: 14px solid %6; }
        QLabel#playerPanel[current="true"] { font-weight: bold; border-top-color: %4;
            border-right-color: %4; border-bottom-color: %4; }
        QLabel#messageBar[error="true"] { color: #e0245e; }
        QPushButton, QComboBox, QToolButton {
            background-color: %3; border: 1px solid %4; border-radius: 6px; padding: 8px 14px;
        }
        QPushButton:hover, QComboBox:hover, QToolButton:hover { border-width: 2px; }
        QPushButton:disabled, QComboBox:disabled, QToolButton:disabled, QLabel:disabled { color: #7f8aa3; }
    )")
        .arg(this->theme.window().name(), this->theme.text().name(), this->theme.panel().name(),
             this->theme.accent.name(), this->theme.players.at(0).name(), this->theme.players.at(1).name());

    this->setStyleSheet(style);
    this->game->setTheme(this->theme);
}
