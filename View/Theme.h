#ifndef THEME_H
#define THEME_H

#include <array>

#include <QColor>

// Every colour the player can change, in one place
struct Theme
{
    bool dark = false;
    QColor accent{"#ff5fa2"}; // pink
    std::array<QColor, 2> players{QColor("#ffffff"), QColor("#000000")};
    QColor wall{"#b13fd0"};   // purple, visible in both modes

    QColor window() const { return QColor(dark ? "#0b1733" : "#dbeeff"); }
    QColor panel() const { return QColor(dark ? "#14254a" : "#c2e0fb"); }
    QColor board() const { return QColor(dark ? "#1b3161" : "#9ccaf2"); }
    QColor cell() const { return QColor(dark ? "#2a4680" : "#eef7ff"); }
    QColor text() const { return QColor(dark ? "#eef4ff" : "#0b1f44"); }
};

#endif
