#ifndef THINKINGBAR_H
#define THINKINGBAR_H

#include <QElapsedTimer>
#include <QTimer>
#include <QWidget>

#include "View/Theme.h"
#include "View/ViewTypes.h"

// Shown while the computer thinks: its pawn hops along a small track, over the walls
class ThinkingBar : public QWidget
{
    Q_OBJECT

public:
    ThinkingBar(QWidget *parent = nullptr);

    void setTheme(const Theme &theme);
    void setPlayer(Player player);
    void setRunning(bool running);

protected:
    void paintEvent(QPaintEvent *e) override;

private:
    Theme theme;
    Player player;
    QTimer timer;
    QElapsedTimer clock;
};

#endif
