#ifndef MENUSCREEN_H
#define MENUSCREEN_H

#include <QWidget>

#include "View/ViewTypes.h"

class QComboBox;
class QPushButton;

class MenuScreen : public QWidget
{
    Q_OBJECT

public:
    MenuScreen(QWidget *parent = nullptr);

signals:
    void startRequested(const GameSettings &settings);
    void loadRequested();

private:
    QComboBox *modeBox;
    QComboBox *difficultyBox;
    QComboBox *sideBox;
    QPushButton *startButton;
    QPushButton *loadButton;
};

#endif
