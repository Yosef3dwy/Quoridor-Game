#include "View/MenuScreen.h"

#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

using namespace std;

namespace
{
    constexpr int MENU_WIDTH = 360;
}

MenuScreen::MenuScreen(QWidget *parent)
    : QWidget(parent),
      modeBox(new QComboBox),
      difficultyBox(new QComboBox),
      sideBox(new QComboBox),
      startButton(new QPushButton("Start")),
      loadButton(new QPushButton("Load game"))
{
    // Item order matches the values read back on Start
    this->modeBox->addItems({"Human vs Human", "Human vs Computer"});
    this->difficultyBox->addItems({"Easy", "Medium", "Hard"});
    this->sideBox->addItems({"Bottom (moves first)", "Top"});

    QLabel *title = new QLabel("Quoridor");
    title->setObjectName("title");
    title->setAlignment(Qt::AlignCenter);

    QFormLayout *form = new QFormLayout;
    form->addRow("Mode", this->modeBox);
    form->addRow("Difficulty", this->difficultyBox);
    form->addRow("Your side", this->sideBox);

    // A fixed-width column in the middle of the window
    QWidget *column = new QWidget;
    column->setFixedWidth(MENU_WIDTH);
    QVBoxLayout *columnLayout = new QVBoxLayout(column);
    columnLayout->setSpacing(20);
    columnLayout->addWidget(title);
    columnLayout->addLayout(form);
    columnLayout->addWidget(this->startButton);
    columnLayout->addWidget(this->loadButton);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(column, 0, Qt::AlignCenter);

    // Difficulty and side only matter against the computer
    const auto updateEnabled = [this]
    {
        const bool vsComputer = this->modeBox->currentIndex() == 1;
        this->difficultyBox->setEnabled(vsComputer);
        this->sideBox->setEnabled(vsComputer);
    };
    connect(this->modeBox, &QComboBox::currentIndexChanged, this, updateEnabled);
    updateEnabled();

    connect(this->loadButton, &QPushButton::clicked, this, &MenuScreen::loadRequested);
    connect(this->startButton, &QPushButton::clicked, this, [this]
    {
        GameSettings settings;
        settings.vsComputer = this->modeBox->currentIndex() == 1;
        settings.difficulty = static_cast<Difficulty>(this->difficultyBox->currentIndex());
        settings.humanPlayer = static_cast<Player>(this->sideBox->currentIndex());
        emit this->startRequested(settings);
    });
}
