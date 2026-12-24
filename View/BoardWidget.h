#ifndef BOARDWIDGET_H
#define BOARDWIDGET_H

#include <optional>

#include <QPointF>
#include <QRectF>
#include <QWidget>

#include "View/Theme.h"
#include "View/ViewTypes.h"

class BoardWidget : public QWidget
{
    Q_OBJECT

public:
    BoardWidget(QWidget *parent = nullptr);

    void setState(const GameViewState &state);
    void setPreview(const std::optional<Wall> &wall, bool legal);
    void setInputEnabled(bool enabled);
    void setTheme(const Theme &theme);

signals:
    void cellClicked(const Position &cell);
    void wallHovered(const std::optional<Wall> &wall);
    void wallClicked(const Wall &wall);

protected:
    void paintEvent(QPaintEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void leaveEvent(QEvent *e) override;

private:
    QRectF cellRect(const Position &cell) const;
    QRectF wallRect(const Wall &wall) const;
    std::optional<Position> cellAt(const QPointF &pixel) const;
    std::optional<Wall> wallAt(const QPointF &pixel) const;

    GameViewState state;
    Theme theme;
    std::optional<Wall> preview;
    bool previewLegal;
    bool inputEnabled;
    std::optional<Wall> hovered;
};

#endif
