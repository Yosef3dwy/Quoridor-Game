#include "View/BoardWidget.h"

#include <algorithm>

#include <QMouseEvent>
#include <QPainter>

using namespace std;

namespace
{
    constexpr int BOARD_SIZE = 9;
    constexpr int WALL_RANGE = 8;
    constexpr int MIN_SIDE = 360;

    // Sizes measured in cell widths
    constexpr double GAP = 0.22;
    constexpr double MARGIN = 0.22;
    constexpr double PAWN_RADIUS = 0.36;
    constexpr double MOVE_RADIUS = 0.16;
    constexpr double BOARD_UNITS = BOARD_SIZE + WALL_RANGE * GAP + 2 * MARGIN;

    const QColor LEGAL_COLOR(80, 220, 120, 140);
    const QColor ILLEGAL_COLOR(255, 80, 80, 140);
}

BoardWidget::BoardWidget(QWidget *parent)
    : QWidget(parent),
      state{},
      previewLegal(false),
      inputEnabled(true)
{
    // Needed to get mouse moves with no button held
    this->setMouseTracking(true);
    this->setMinimumSize(MIN_SIDE, MIN_SIDE);
}

void BoardWidget::setState(const GameViewState &state)
{
    this->state = state;
    this->update();
}

void BoardWidget::setTheme(const Theme &theme)
{
    this->theme = theme;
    this->update(); // ask Qt to repaint with the new colours
}

void BoardWidget::setPreview(const optional<Wall> &wall, bool legal)
{
    // No preview while input is off
    this->preview = this->inputEnabled ? wall : nullopt;
    this->previewLegal = legal;
    this->update();
}

void BoardWidget::setInputEnabled(bool enabled)
{
    this->inputEnabled = enabled;
    if (!enabled)
    {
        this->preview.reset();
        this->hovered.reset();
    }
    this->update();
}

void BoardWidget::paintEvent(QPaintEvent *)
{
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.setPen(Qt::NoPen);

    const double cellSize = this->cellRect(Position{0, 0}).width();

    // Board background
    const double margin = MARGIN * cellSize;
    const QRectF board = this->cellRect(Position{0, 0})
                             .united(this->cellRect(Position{BOARD_SIZE - 1, BOARD_SIZE - 1}))
                             .adjusted(-margin, -margin, margin, margin);
    painter.setBrush(this->theme.board());
    painter.drawRoundedRect(board, margin, margin);

    // Cells
    painter.setBrush(this->theme.cell());
    for (int row = 0; row < BOARD_SIZE; row++)
    {
        for (int col = 0; col < BOARD_SIZE; col++)
        {
            painter.drawRoundedRect(this->cellRect(Position{row, col}), 0.08 * cellSize, 0.08 * cellSize);
        }
    }

    // Valid moves of the current player
    QColor moveColor = this->theme.accent;
    moveColor.setAlpha(170);
    painter.setBrush(moveColor);
    for (const Position &move : this->state.validMoves)
    {
        painter.drawEllipse(this->cellRect(move).center(), MOVE_RADIUS * cellSize, MOVE_RADIUS * cellSize);
    }

    // Pawns
    for (int player = 0; player < 2; player++)
    {
        // The accent outline keeps white and black pawns visible on any board
        painter.setPen(QPen(this->theme.accent, 0.07 * cellSize));
        painter.setBrush(this->theme.players.at(player));
        painter.drawEllipse(this->cellRect(this->state.pawns.at(player)).center(),
                            PAWN_RADIUS * cellSize, PAWN_RADIUS * cellSize);
    }

    // Placed walls
    painter.setPen(Qt::NoPen);
    painter.setBrush(this->theme.wall);
    for (const Wall &wall : this->state.walls)
    {
        painter.drawRoundedRect(this->wallRect(wall), 2, 2);
    }

    // Hover preview
    if (this->preview)
    {
        painter.setBrush(this->previewLegal ? LEGAL_COLOR : ILLEGAL_COLOR);
        painter.drawRoundedRect(this->wallRect(*this->preview), 2, 2);
    }
}

void BoardWidget::mouseMoveEvent(QMouseEvent *e)
{
    if (!this->inputEnabled)
    {
        return;
    }

    // Report only changes of the hovered wall
    const optional<Wall> wall = this->wallAt(e->position());
    if (!(wall == this->hovered))
    {
        this->hovered = wall;
        emit this->wallHovered(wall);
    }
}

void BoardWidget::mousePressEvent(QMouseEvent *e)
{
    if (!this->inputEnabled || e->button() != Qt::LeftButton)
    {
        return;
    }

    if (const optional<Position> cell = this->cellAt(e->position()))
    {
        emit this->cellClicked(*cell);
    }
    else if (const optional<Wall> wall = this->wallAt(e->position()))
    {
        emit this->wallClicked(*wall);
    }
}

void BoardWidget::leaveEvent(QEvent *)
{
    if (this->inputEnabled && this->hovered)
    {
        this->hovered.reset();
        emit this->wallHovered(nullopt);
    }
}

QRectF BoardWidget::cellRect(const Position &cell) const
{
    // The largest square that fits, centred in the widget
    const double side = min(this->width(), this->height());
    const double size = side / BOARD_UNITS;
    const double left = (this->width() - side) / 2 + MARGIN * size;
    const double top = (this->height() - side) / 2 + MARGIN * size;
    const double step = (1 + GAP) * size;

    return QRectF(left + cell.col * step, top + cell.row * step, size, size);
}

QRectF BoardWidget::wallRect(const Wall &wall) const
{
    // The gap after the top-left cell, stretched over two cells
    const QRectF first = this->cellRect(Position{wall.row, wall.col});
    const QRectF last = this->cellRect(Position{wall.row + 1, wall.col + 1});

    if (wall.orientation == Orientation::Horizontal)
    {
        return QRectF(QPointF(first.left(), first.bottom()), QPointF(last.right(), last.top()));
    }

    return QRectF(QPointF(first.right(), first.top()), QPointF(last.left(), last.bottom()));
}

optional<Position> BoardWidget::cellAt(const QPointF &pixel) const
{
    for (int row = 0; row < BOARD_SIZE; row++)
    {
        for (int col = 0; col < BOARD_SIZE; col++)
        {
            if (this->cellRect(Position{row, col}).contains(pixel))
            {
                return Position{row, col};
            }
        }
    }

    return nullopt;
}

optional<Wall> BoardWidget::wallAt(const QPointF &pixel) const
{
    for (int line = 0; line < WALL_RANGE; line++)
    {
        for (int across = 0; across < BOARD_SIZE; across++)
        {
            // Gap below row `line`, in column `across`
            const QRectF above = this->cellRect(Position{line, across});
            const double nextTop = this->cellRect(Position{line + 1, across}).top();
            const QRectF below(QPointF(above.left(), above.bottom()), QPointF(above.right(), nextTop));
            if (below.contains(pixel))
            {
                const int col = pixel.x() < above.center().x() ? across - 1 : across;
                return Wall{Orientation::Horizontal, line, clamp(col, 0, WALL_RANGE - 1)};
            }

            // Gap right of column `line`, in row `across`
            const QRectF before = this->cellRect(Position{across, line});
            const double nextLeft = this->cellRect(Position{across, line + 1}).left();
            const QRectF right(QPointF(before.right(), before.top()), QPointF(nextLeft, before.bottom()));
            if (right.contains(pixel))
            {
                const int row = pixel.y() < before.center().y() ? across - 1 : across;
                return Wall{Orientation::Vertical, clamp(row, 0, WALL_RANGE - 1), line};
            }
        }
    }

    return nullopt;
}
