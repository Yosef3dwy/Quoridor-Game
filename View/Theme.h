#ifndef THEME_H
#define THEME_H

#include <array>

#include <QColor>

// Every colour the player can change, in one place
struct Theme
{
    bool dark = false;
    bool pacman = false;      // arcade board and characters
    QColor accent{"#ff5fa2"}; // pink
    std::array<QColor, 2> players{QColor("#ffffff"), QColor("#000000")};
    QColor wall{"#b13fd0"};   // purple, visible in both modes

    QColor window() const { return QColor(pacman ? "#04050c" : dark ? "#0b1733" : "#dbeeff"); }
    QColor panel() const { return QColor(pacman ? "#10141f" : dark ? "#14254a" : "#c2e0fb"); }
    QColor board() const { return QColor(pacman ? "#090b13" : dark ? "#1b3161" : "#9ccaf2"); }
    QColor cell() const { return QColor(pacman ? "#1f2533" : dark ? "#2a4680" : "#eef7ff"); }
    QColor text() const { return QColor(pacman ? "#f2f5ff" : dark ? "#eef4ff" : "#0b1f44"); }
};

#endif
