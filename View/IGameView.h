#ifndef IGAMEVIEW_H
#define IGAMEVIEW_H

#include <string>

#include "View/IViewListener.h"
#include "View/ViewTypes.h"

// What the controller can ask the view to do
class IGameView
{
public:
    virtual ~IGameView() = default;

    virtual void setListener(IViewListener *listener) = 0;
    virtual void showMenu() = 0;
    virtual void showGame() = 0;
    virtual void render(const GameViewState &state) = 0;
    virtual void showWallPreview(const Wall &wall, bool legal) = 0;
    virtual void clearWallPreview() = 0;
    virtual void showMessage(const std::string &text) = 0;
    virtual void showError(const std::string &text) = 0;
    virtual void announceWinner(Player player) = 0;
    virtual void setInputEnabled(bool enabled) = 0;
    virtual void setThinking(bool thinking) = 0;
};

#endif
