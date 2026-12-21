#include <QApplication>

#include "Controller/GameController.h"
#include "Model/QuoridorBoard.h"
#include "View/QtGameView.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QuoridorBoard board;
    QtGameView view;
    GameController controller(board, view);

    controller.run();
    view.show();

    return app.exec();
}
