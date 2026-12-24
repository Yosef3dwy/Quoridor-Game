#ifndef IVIEWLISTENER_H
#define IVIEWLISTENER_H

#include <optional>
#include <string>

#include "View/ViewTypes.h"

// What the view reports to the controller
class IViewListener
{
public:
    virtual ~IViewListener() = default;

    virtual void onNewGame(const GameSettings &settings) = 0;
    virtual void onCellClicked(const Position &cell) = 0;
    virtual void onWallHovered(const std::optional<Wall> &wall) = 0;
    virtual void onWallClicked(const Wall &wall) = 0;
    virtual void onUndo() = 0;
    virtual void onRedo() = 0;
    virtual void onReset() = 0;
    virtual void onSave(const std::string &path) = 0;
    virtual void onLoad(const std::string &path) = 0;
    virtual void onMainMenu() = 0;
};

#endif
