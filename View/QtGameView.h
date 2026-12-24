#ifndef QTGAMEVIEW_H
#define QTGAMEVIEW_H

#include <QMainWindow>

#include "View/IGameView.h"
#include "View/Theme.h"

class GameScreen;
class MenuScreen;
class QStackedWidget;

class QtGameView : public QMainWindow, public IGameView
{
    Q_OBJECT

public:
    QtGameView(QWidget *parent = nullptr);

    void setListener(IViewListener *listener) override;
    void showMenu() override;
    void showGame() override;
    void render(const GameViewState &state) override;
    void showWallPreview(const Wall &wall, bool legal) override;
    void clearWallPreview() override;
    void showMessage(const std::string &text) override;
    void showError(const std::string &text) override;
    void announceWinner(Player player) override;
    void setInputEnabled(bool enabled) override;
    void setThinking(bool thinking) override;

private:
    void connectSignals();
    void buildThemeBar();
    void applyTheme();

    IViewListener *listener;
    QStackedWidget *stack;
    MenuScreen *menu;
    GameScreen *game;
    Theme theme;
};

#endif
