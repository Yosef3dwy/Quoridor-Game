#ifndef GAMESCREEN_H
#define GAMESCREEN_H

#include <array>

#include <QString>
#include <QWidget>

#include "View/ViewTypes.h"

class BoardWidget;
class QLabel;
class QPushButton;

class GameScreen : public QWidget
{
    Q_OBJECT

public:
    GameScreen(QWidget *parent = nullptr);

    BoardWidget *boardWidget() const;
    void render(const GameViewState &state);
    void setMessage(const QString &text, bool isError);
    void setInputEnabled(bool enabled);

signals:
    void undoRequested();
    void redoRequested();
    void resetRequested();
    void menuRequested();

private:
    BoardWidget *board;
    std::array<QLabel *, 2> playerLabels;
    QLabel *messageLabel;
    QPushButton *undoButton;
    QPushButton *redoButton;
    QPushButton *resetButton;
    QPushButton *menuButton;
};

#endif
