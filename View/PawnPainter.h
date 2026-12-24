#ifndef PAWNPAINTER_H
#define PAWNPAINTER_H

#include <QPointF>

#include "Common/Types.h"
#include "View/Theme.h"

class QPainter;

// Draws one pawn: a plain disc, or Pac-Man (player 0) and a ghost (player 1) in the Pac-Man theme
class PawnPainter
{
public:
    // mouth goes from 0 (closed) to 1 (wide open)
    static void draw(QPainter &painter, const Theme &theme, Player player, const QPointF &center, double radius,
                     bool facesRight, double mouth);

private:
    static void drawPacman(QPainter &painter, const QPointF &center, double radius, double mouth);
    static void drawGhost(QPainter &painter, const QPointF &center, double radius);
};

#endif
