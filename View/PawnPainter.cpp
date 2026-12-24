#include "View/PawnPainter.h"

#include <algorithm>

#include <QPainter>
#include <QPainterPath>
#include <QRadialGradient>

using namespace std;

namespace
{
    constexpr double MAX_MOUTH_ANGLE = 45;
    constexpr int GHOST_FEET = 3;

    const QColor EYE_COLOR("#ffffff");
    const QColor PUPIL_COLOR("#1b2fd0");
    const QColor SHADOW_COLOR(0, 0, 0, 110);
}

void PawnPainter::draw(QPainter &painter, const Theme &theme, Player player, const QPointF &center, double radius,
                       bool facesRight, double mouth)
{
    const QColor color = theme.players.at(static_cast<int>(player));
    painter.save();

    if (!theme.pacman)
    {
        // The accent outline keeps white and black pawns visible on any board
        painter.setPen(QPen(theme.accent, max(2.0, 0.19 * radius)));
        painter.setBrush(color);
        painter.drawEllipse(center, radius, radius);
        painter.restore();
        return;
    }

    // Shadow under the character
    painter.setPen(Qt::NoPen);
    painter.setBrush(SHADOW_COLOR);
    painter.drawEllipse(center + QPointF(0, 0.95 * radius), 0.85 * radius, 0.22 * radius);

    // Both characters are drawn facing right, so mirror them to face left
    painter.translate(center);
    painter.scale(facesRight ? 1 : -1, 1);

    // Light from above makes the body look round
    QRadialGradient body(QPointF(-0.3 * radius, -0.45 * radius), 1.7 * radius);
    body.setColorAt(0, color.lighter(135));
    body.setColorAt(0.45, color);
    body.setColorAt(1, color.darker(170));
    painter.setBrush(body);

    if (player == Player::Bottom)
    {
        drawPacman(painter, QPointF(0, 0), radius, mouth);
    }
    else
    {
        drawGhost(painter, QPointF(0, 0), radius);
    }

    painter.restore();
}

void PawnPainter::drawPacman(QPainter &painter, const QPointF &center, double radius, double mouth)
{
    // A disc with a slice missing; Qt counts angles in 1/16 of a degree
    const double angle = MAX_MOUTH_ANGLE * mouth;
    const QRectF disc(center.x() - radius, center.y() - radius, 2 * radius, 2 * radius);
    painter.drawPie(disc, static_cast<int>(angle * 16), static_cast<int>((360 - 2 * angle) * 16));

    // Eye
    painter.setBrush(Qt::black);
    painter.drawEllipse(center + QPointF(0.1 * radius, -0.55 * radius), 0.14 * radius, 0.14 * radius);
}

void PawnPainter::drawGhost(QPainter &painter, const QPointF &center, double radius)
{
    // Round head and straight sides
    const double width = 0.92 * radius;
    const double bottom = center.y() + 0.95 * radius;
    QPainterPath body;
    body.moveTo(center.x() - width, bottom);
    body.lineTo(center.x() - width, center.y() - 0.05 * radius);
    body.arcTo(QRectF(center.x() - width, center.y() - radius, 2 * width, 1.9 * radius), 180, -180);
    body.lineTo(center.x() + width, bottom);

    // Wavy feet, from right to left
    const double step = 2 * width / (2 * GHOST_FEET);
    for (int i = 1; i <= 2 * GHOST_FEET; i++)
    {
        const double x = center.x() + width - i * step;
        body.lineTo(x, i % 2 == 1 ? bottom - 0.28 * radius : bottom);
    }
    painter.drawPath(body);

    // Eyes, looking ahead
    for (double x : {-0.28, 0.42})
    {
        const QPointF eye = center + QPointF(x * radius, -0.22 * radius);
        painter.setBrush(EYE_COLOR);
        painter.drawEllipse(eye, 0.25 * radius, 0.31 * radius);
        painter.setBrush(PUPIL_COLOR);
        painter.drawEllipse(eye + QPointF(0.09 * radius, 0.04 * radius), 0.13 * radius, 0.16 * radius);
    }
}
