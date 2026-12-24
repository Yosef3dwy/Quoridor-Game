#include "View/ThinkingBar.h"

#include <cmath>

#include <QPainter>

#include "View/PawnPainter.h"

using namespace std;

namespace
{
    constexpr int HEIGHT = 110;
    constexpr int FRAME_MS = 16;
    constexpr int HOP_MS = 280;
    constexpr int DOT_MS = 400;
    constexpr int CELLS = 9;
    constexpr double PADDING = 12;
    constexpr double GAP = 5;
    constexpr double WALL_WIDTH = 4;
    constexpr double PI = 3.14159265358979;

    // The walls stand after these cells
    constexpr array<int, 2> WALLS = {2, 5};

    const QColor PELLET_COLOR("#ffd9b3");
}

ThinkingBar::ThinkingBar(QWidget *parent)
    : QWidget(parent),
      player(Player::Top)
{
    this->setFixedHeight(HEIGHT);
    this->hide();

    this->timer.setInterval(FRAME_MS);
    connect(&this->timer, &QTimer::timeout, this, [this]
    {
        this->update();
    });
}

void ThinkingBar::setTheme(const Theme &theme)
{
    this->theme = theme;
    this->update();
}

void ThinkingBar::setPlayer(Player player)
{
    this->player = player;
    this->update();
}

void ThinkingBar::setRunning(bool running)
{
    this->setVisible(running);
    if (running)
    {
        this->clock.start();
        this->timer.start();
    }
    else
    {
        this->timer.stop();
    }
}

void ThinkingBar::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    const qint64 time = this->clock.isValid() ? this->clock.elapsed() : 0;

    // Panel and caption with growing dots
    painter.setPen(Qt::NoPen);
    painter.setBrush(this->theme.panel());
    painter.drawRoundedRect(this->rect(), 8, 8);
    painter.setPen(this->theme.text());
    painter.drawText(QRectF(PADDING, 8, this->width() - 2 * PADDING, 24), Qt::AlignLeft | Qt::AlignVCenter,
                     "Opponent is thinking" + QString(static_cast<int>(time / DOT_MS % 4), '.'));
    painter.setPen(Qt::NoPen);

    // The pawn runs to the last cell, then back
    const int hops = CELLS - 1;
    const int hop = static_cast<int>(time / HOP_MS % (2 * hops));
    const double part = static_cast<double>(time % HOP_MS) / HOP_MS;
    const bool forward = hop < hops;
    const int from = forward ? hop : 2 * hops - hop;
    const double place = forward ? from + part : from - part;

    // Track: cells near the pawn light up
    const double size = (this->width() - 2 * PADDING - hops * GAP) / CELLS;
    const double top = this->height() - PADDING - size;
    for (int cell = 0; cell < CELLS; cell++)
    {
        const QRectF rect(PADDING + cell * (size + GAP), top, size, size);
        painter.setBrush(this->theme.cell());
        painter.drawRoundedRect(rect, 3, 3);

        // Pac-Man theme: pellets wait ahead and are gone behind
        if (this->theme.pacman)
        {
            if (forward ? cell > place : cell < place)
            {
                painter.setBrush(PELLET_COLOR);
                painter.drawEllipse(rect.center(), 0.16 * size, 0.16 * size);
            }
            continue;
        }

        QColor glow = this->theme.accent;
        glow.setAlphaF(static_cast<float>(max(0.0, 1 - abs(cell - place) / 2.5)));
        painter.setBrush(glow);
        painter.drawRoundedRect(rect, 3, 3);
    }

    // Walls
    painter.setBrush(this->theme.wall);
    bool overWall = false;
    for (int wall : WALLS)
    {
        const double x = PADDING + (wall + 1) * (size + GAP) - GAP / 2;
        painter.drawRoundedRect(QRectF(x - WALL_WIDTH / 2, top - size * 0.6, WALL_WIDTH, size * 1.6), 2, 2);
        overWall = overWall || min(from, forward ? from + 1 : from - 1) == wall;
    }

    // Pawn: a small hop, or a high one over a wall
    const double radius = size * (this->theme.pacman ? 0.6 : 0.42);
    const double height = size * (overWall ? 1.5 : 0.5) * sin(PI * part);
    PawnPainter::draw(painter, this->theme, this->player,
                      QPointF(PADDING + place * (size + GAP) + size / 2, top + size / 2 - height), radius, forward,
                      abs(cos(PI * part)));
}
