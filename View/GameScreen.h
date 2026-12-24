#ifndef GAMESCREEN_H
#define GAMESCREEN_H

#include <array>

#include <QString>
#include <QWidget>

#include "View/Theme.h"
#include "View/ViewTypes.h"

class BoardWidget;
class QLabel;
class QPushButton;
class ThinkingBar;

class GameScreen : public QWidget
{
    Q_OBJECT

public:
    GameScreen(QWidget *parent = nullptr);

    BoardWidget *boardWidget() const;
    void render(const GameViewState &state);
    void setMessage(const QString &text, bool isError);
    void setInputEnabled(bool enabled);
    void setThinking(bool thinking);
    void setTheme(const Theme &theme);

signals:
    void undoRequested();
    void redoRequested();
    void resetRequested();
    void saveRequested();
    void loadRequested();
    void menuRequested();

private:
    BoardWidget *board;
    std::array<QLabel *, 2> playerLabels;
    ThinkingBar *thinkingBar;
    QLabel *messageLabel;
    QPushButton *undoButton;
    QPushButton *redoButton;
    QPushButton *resetButton;
    QPushButton *saveButton;
    QPushButton *loadButton;
    QPushButton *menuButton;
};

#endif
