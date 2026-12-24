#ifndef GAMECONTROLLER_H
#define GAMECONTROLLER_H

#include <memory>
#include <optional>

#include "AI/IAIPlayer.h"
#include "Model/QuoridorBoard.h"
#include "View/IGameView.h"
#include "View/IViewListener.h"

class GameController : public IViewListener
{
public:
    GameController(QuoridorBoard &model, IGameView &view);
    ~GameController() override;

    void run();

    void onNewGame(const GameSettings &settings) override;
    void onCellClicked(const Position &cell) override;
    void onWallHovered(const std::optional<Wall> &wall) override;
    void onWallClicked(const Wall &wall) override;
    void onUndo() override;
    void onRedo() override;
    void onReset() override;
    void onSave(const std::string &path) override;
    void onLoad(const std::string &path) override;
    void onMainMenu() override;

private:
    void refresh();
    std::unique_ptr<IAIPlayer> createAI(Difficulty difficulty);
    bool isComputerTurn() const;
    void playComputerTurn();
    void cancelComputerTurn();

    QuoridorBoard &model;
    IGameView &view;
    GameSettings settings;
    std::shared_ptr<IAIPlayer> ai; // shared with the background search
    int turnId;
};

#endif
