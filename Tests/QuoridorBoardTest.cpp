#include <QtTest>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

#include "Model/QuoridorBoard.h"
#include "Storage/GameStorage.h"

using namespace std;

class QuoridorBoardTest : public QObject
{
    Q_OBJECT

private slots:
    void startPosition();
    void normalMoves();
    void wallBlocksMove();
    void boardEdges();
    void straightJump();
    void diagonalJumpBehindWall();
    void diagonalJumpBlockedSide();
    void diagonalJumpAtBoardEdge();
    void overlapAndCrossing();
    void tShapeAndEndToEnd();
    void wallOutOfRange();
    void noWallsLeft();
    void pathBlockedForBoth();
    void pathBlockedForPlayerZero();
    void pathBlockedForPlayerOne();
    void pathLengths();
    void failedActionsChangeNothing();
    void undoAndRedo();
    void newActionClearsRedo();
    void winAndAfterWin();
    void applyMoveActions();
    void searchCopyHasNoHistory();
    void movesAreListedInOrder();
    void savedGameComesBack();
    void badSavesAreRefused();
};

namespace
{
    const Orientation H = Orientation::Horizontal;
    const Orientation V = Orientation::Vertical;

    // True when the cell is among the current player's valid moves
    const auto canMoveTo = [](const QuoridorBoard &board, int row, int col)
    {
        const vector<Position> moves = board.getValidMoves();
        return find(moves.begin(), moves.end(), Position{row, col}) != moves.end();
    };

    // The message of the exception thrown by the action, or "" if none
    const auto errorOf = [](const auto &action)
    {
        try
        {
            action();
        }
        catch (const InvalidMoveException &e)
        {
            return string(e.what());
        }

        return string();
    };

    // Walks both pawns into the middle: player 0 at (4,4), player 1 at (3,4), player 1 to move
    const auto meetInMiddle = [](QuoridorBoard &board)
    {
        board.movePawn(7, 4);
        board.movePawn(1, 4);
        board.movePawn(6, 4);
        board.movePawn(2, 4);
        board.movePawn(5, 4);
        board.movePawn(3, 4);
        board.movePawn(4, 4);
    };
}

void QuoridorBoardTest::startPosition()
{
    const QuoridorBoard board;

    QVERIFY(board.getPawn(Player::Bottom) == (Position{8, 4}));
    QVERIFY(board.getPawn(Player::Top) == (Position{0, 4}));
    QCOMPARE(board.getCurrentPlayer(), Player::Bottom);
    QCOMPARE(board.getWallsLeft(Player::Bottom), 10);
    QCOMPARE(board.getWallsLeft(Player::Top), 10);
    QVERIFY(board.getWalls().empty());
    QVERIFY(!board.getWinner().has_value());
    QVERIFY(!board.canUndo());
    QVERIFY(!board.canRedo());
}

void QuoridorBoardTest::normalMoves()
{
    QuoridorBoard board;

    QCOMPARE(board.getValidMoves().size(), size_t(3));
    QVERIFY(canMoveTo(board, 7, 4));
    QVERIFY(canMoveTo(board, 8, 3));
    QVERIFY(canMoveTo(board, 8, 5));

    board.movePawn(7, 4);
    QVERIFY(board.getPawn(Player::Bottom) == (Position{7, 4}));
    QCOMPARE(board.getCurrentPlayer(), Player::Top);
    QCOMPARE(errorOf([&] { board.movePawn(2, 4); }), string("Illegal pawn move"));
}

void QuoridorBoardTest::wallBlocksMove()
{
    QuoridorBoard board;

    // Wall above player 0 and one to the right of it
    board.placeWall(H, 7, 3);
    board.placeWall(V, 7, 4);

    QVERIFY(!canMoveTo(board, 7, 4));
    QVERIFY(!canMoveTo(board, 8, 5));
    QVERIFY(canMoveTo(board, 8, 3));
    QCOMPARE(errorOf([&] { board.movePawn(7, 4); }), string("Illegal pawn move"));
}

void QuoridorBoardTest::boardEdges()
{
    QuoridorBoard board;

    QVERIFY(!canMoveTo(board, 9, 4));
    QCOMPARE(errorOf([&] { board.movePawn(9, 4); }), string("Illegal pawn move"));

    // Walk player 0 into the bottom-left corner
    for (int col = 3; col >= 0; col--)
    {
        board.movePawn(8, col);
        board.movePawn(col % 2 == 1 ? 1 : 0, 4);
    }

    QCOMPARE(board.getValidMoves().size(), size_t(2));
    QVERIFY(!canMoveTo(board, 8, -1));
}

void QuoridorBoardTest::straightJump()
{
    QuoridorBoard board;
    meetInMiddle(board);

    QVERIFY(canMoveTo(board, 5, 4));
    QVERIFY(!canMoveTo(board, 4, 4));
    QVERIFY(!canMoveTo(board, 4, 3));
    QVERIFY(!canMoveTo(board, 4, 5));

    board.movePawn(5, 4);
    QVERIFY(board.getPawn(Player::Top) == (Position{5, 4}));
}

void QuoridorBoardTest::diagonalJumpBehindWall()
{
    QuoridorBoard board;
    meetInMiddle(board);

    // Player 1 puts a wall behind player 0, then player 1 passes a turn with a far wall
    board.placeWall(H, 4, 4);
    board.placeWall(H, 0, 0);

    // Player 1 to move: the straight jump to (5,4) is walled off
    QCOMPARE(board.getCurrentPlayer(), Player::Top);
    QVERIFY(!canMoveTo(board, 5, 4));
    QVERIFY(canMoveTo(board, 4, 3));
    QVERIFY(canMoveTo(board, 4, 5));
}

void QuoridorBoardTest::diagonalJumpBlockedSide()
{
    QuoridorBoard board;
    meetInMiddle(board);

    // Wall behind player 0 and another on player 0's right side
    board.placeWall(H, 4, 4);
    board.placeWall(V, 3, 4);

    QVERIFY(canMoveTo(board, 4, 3));
    QVERIFY(!canMoveTo(board, 4, 5));
    QVERIFY(!canMoveTo(board, 5, 4));
}

void QuoridorBoardTest::diagonalJumpAtBoardEdge()
{
    QuoridorBoard board;

    // Player 1 spends one turn on a wall so it ends back on (0,4)
    board.movePawn(7, 4);
    board.placeWall(H, 7, 0);
    board.movePawn(6, 4);
    board.movePawn(0, 3);
    board.movePawn(5, 4);
    board.movePawn(0, 2);
    board.movePawn(4, 4);
    board.movePawn(0, 1);
    board.movePawn(3, 4);
    board.movePawn(0, 2);
    board.movePawn(2, 4);
    board.movePawn(0, 3);
    board.movePawn(1, 4);
    board.movePawn(0, 4);

    // Player 0 is below player 1, who has the board edge behind them
    QCOMPARE(board.getCurrentPlayer(), Player::Bottom);
    QVERIFY(canMoveTo(board, 0, 3));
    QVERIFY(canMoveTo(board, 0, 5));
    QVERIFY(!canMoveTo(board, 0, 4));
}

void QuoridorBoardTest::overlapAndCrossing()
{
    QuoridorBoard board;
    board.placeWall(H, 3, 3);

    const string overlap = "Wall overlaps or crosses another wall";
    QCOMPARE(errorOf([&] { board.placeWall(H, 3, 3); }), overlap);
    QCOMPARE(errorOf([&] { board.placeWall(H, 3, 2); }), overlap);
    QCOMPARE(errorOf([&] { board.placeWall(H, 3, 4); }), overlap);
    QCOMPARE(errorOf([&] { board.placeWall(V, 3, 3); }), overlap);
    QVERIFY(!board.canPlaceWall(V, 3, 3));
    QVERIFY(!board.canPlaceWall(H, 3, 4));
}

void QuoridorBoardTest::tShapeAndEndToEnd()
{
    QuoridorBoard board;
    board.placeWall(H, 3, 3);

    // End to end on both sides
    board.placeWall(H, 3, 1);
    board.placeWall(H, 3, 5);

    // T-shapes from below and above, and against the side of a wall
    board.placeWall(V, 4, 3);
    board.placeWall(V, 2, 3);
    board.placeWall(H, 2, 4);

    QCOMPARE(board.getWalls().size(), size_t(6));
}

void QuoridorBoardTest::wallOutOfRange()
{
    QuoridorBoard board;
    const string outside = "Wall is outside the board";

    QCOMPARE(errorOf([&] { board.placeWall(H, -1, 0); }), outside);
    QCOMPARE(errorOf([&] { board.placeWall(H, 0, 8); }), outside);
    QCOMPARE(errorOf([&] { board.placeWall(V, 8, 0); }), outside);
    QCOMPARE(errorOf([&] { board.placeWall(V, 0, -1); }), outside);
    QVERIFY(!board.canPlaceWall(H, 8, 8));
}

void QuoridorBoardTest::noWallsLeft()
{
    QuoridorBoard board;

    // 20 walls: five rows of four, column 8 stays open
    for (int row = 0; row < 5; row++)
    {
        for (int col = 0; col < 8; col += 2)
        {
            board.placeWall(H, row, col);
        }
    }

    QCOMPARE(board.getWallsLeft(Player::Bottom), 0);
    QCOMPARE(board.getWallsLeft(Player::Top), 0);
    QCOMPARE(errorOf([&] { board.placeWall(H, 6, 0); }), string("No walls left"));
    QVERIFY(!board.canPlaceWall(H, 6, 0));
}

void QuoridorBoardTest::pathBlockedForBoth()
{
    QuoridorBoard board;

    // A barrier across rows 3/4 with a detour through column 8
    for (int col = 0; col < 8; col += 2)
    {
        board.placeWall(H, 3, col);
    }
    board.placeWall(V, 3, 7);

    QVERIFY(!board.canPlaceWall(H, 2, 7));
    QCOMPARE(errorOf([&] { board.placeWall(H, 2, 7); }), string("Wall would block a player's path"));
}

void QuoridorBoardTest::pathBlockedForPlayerZero()
{
    QuoridorBoard board;

    // Walls on both sides of player 0; the lid would trap only player 0
    board.placeWall(V, 7, 3);
    board.placeWall(V, 7, 4);

    QVERIFY(!board.canPlaceWall(H, 6, 4));
    QCOMPARE(errorOf([&] { board.placeWall(H, 6, 4); }), string("Wall would block a player's path"));
}

void QuoridorBoardTest::pathBlockedForPlayerOne()
{
    QuoridorBoard board;

    // Walls on both sides of player 1; the floor would trap only player 1
    board.placeWall(V, 0, 3);
    board.placeWall(V, 0, 4);

    QVERIFY(!board.canPlaceWall(H, 1, 4));
    QCOMPARE(errorOf([&] { board.placeWall(H, 1, 4); }), string("Wall would block a player's path"));
}

void QuoridorBoardTest::pathLengths()
{
    QuoridorBoard board;
    QCOMPARE(board.getPathLength(Player::Bottom).size(), size_t(9));
    QCOMPARE(board.getPathLength(Player::Top).size(), size_t(9));

    // One wall in front of player 0 costs one extra step
    board.placeWall(H, 7, 4);
    QCOMPARE(board.getPathLength(Player::Bottom).size(), size_t(10));
}

void QuoridorBoardTest::failedActionsChangeNothing()
{
    QuoridorBoard board;
    board.placeWall(H, 3, 3);
    board.movePawn(1, 4);
    board.undo();

    QVERIFY(!errorOf([&] { board.movePawn(0, 0); }).empty());
    QVERIFY(!errorOf([&] { board.placeWall(H, 3, 3); }).empty());
    QVERIFY(!errorOf([&] { board.placeWall(H, 9, 9); }).empty());

    QCOMPARE(board.getCurrentPlayer(), Player::Top);
    QCOMPARE(board.getWalls().size(), size_t(1));
    QCOMPARE(board.getWallsLeft(Player::Top), 10);
    QVERIFY(board.getPawn(Player::Bottom) == (Position{8, 4}));
    QVERIFY(board.getPawn(Player::Top) == (Position{0, 4}));

    // Both stacks survived
    QVERIFY(board.canUndo());
    QVERIFY(board.canRedo());
    board.redo();
    QVERIFY(board.getPawn(Player::Top) == (Position{1, 4}));
}

void QuoridorBoardTest::undoAndRedo()
{
    QuoridorBoard board;

    // Nothing to restore does nothing
    board.undo();
    board.redo();
    QCOMPARE(board.getCurrentPlayer(), Player::Bottom);

    board.movePawn(7, 4);
    board.placeWall(H, 3, 3);
    board.undo();

    QVERIFY(board.getWalls().empty());
    QCOMPARE(board.getWallsLeft(Player::Top), 10);
    QCOMPARE(board.getCurrentPlayer(), Player::Top);
    QVERIFY(board.canPlaceWall(H, 3, 3));

    board.undo();
    QVERIFY(board.getPawn(Player::Bottom) == (Position{8, 4}));
    QCOMPARE(board.getCurrentPlayer(), Player::Bottom);
    QVERIFY(!board.canUndo());

    board.redo();
    board.redo();
    QVERIFY(board.getPawn(Player::Bottom) == (Position{7, 4}));
    QCOMPARE(board.getWalls().size(), size_t(1));
    QCOMPARE(board.getCurrentPlayer(), Player::Bottom);
    QVERIFY(!board.canRedo());
}

void QuoridorBoardTest::newActionClearsRedo()
{
    QuoridorBoard board;
    board.movePawn(7, 4);
    board.undo();
    QVERIFY(board.canRedo());

    board.movePawn(8, 3);
    QVERIFY(!board.canRedo());
}

void QuoridorBoardTest::winAndAfterWin()
{
    QuoridorBoard board;

    // Player 1 steps aside while player 0 walks to the top
    for (int row = 7; row >= 1; row--)
    {
        board.movePawn(row, 4);
        board.movePawn(0, row % 2 == 1 ? 3 : 2);
    }
    QVERIFY(!board.getWinner().has_value());
    board.movePawn(0, 4);

    QVERIFY(board.getWinner() == Player::Bottom);
    QCOMPARE(board.getCurrentPlayer(), Player::Bottom);
    QVERIFY(board.getValidMoves().empty());
    QVERIFY(!board.canPlaceWall(H, 4, 4));
    QVERIFY(!board.canUndo());
    QVERIFY(!board.canRedo());

    board.undo();
    board.redo();
    QVERIFY(board.getPawn(Player::Bottom) == (Position{0, 4}));

    const string over = "The game is over";
    QCOMPARE(errorOf([&] { board.movePawn(1, 4); }), over);
    QCOMPARE(errorOf([&] { board.placeWall(H, 4, 4); }), over);
    QCOMPARE(errorOf([&] { board.placeWall(H, 9, 9); }), over);

    board.reset();
    QVERIFY(!board.getWinner().has_value());
    QVERIFY(board.getPawn(Player::Bottom) == (Position{8, 4}));
    QVERIFY(!board.canUndo());
}

void QuoridorBoardTest::applyMoveActions()
{
    QuoridorBoard board;

    board.applyMove(Move{false, Position{7, 4}, {}});
    QVERIFY(board.getPawn(Player::Bottom) == (Position{7, 4}));

    board.applyMove(Move{true, {}, Wall{H, 3, 3}});
    QVERIFY(board.getWalls().at(0) == (Wall{H, 3, 3}));
    QCOMPARE(board.getWallsLeft(Player::Top), 9);
    QCOMPARE(board.getCurrentPlayer(), Player::Bottom);

    // Same exceptions as the direct calls, and nothing changes
    QCOMPARE(errorOf([&] { board.applyMove(Move{false, Position{0, 0}, {}}); }), string("Illegal pawn move"));
    QCOMPARE(errorOf([&] { board.applyMove(Move{true, {}, Wall{V, 3, 3}}); }),
             string("Wall overlaps or crosses another wall"));
    QCOMPARE(board.getCurrentPlayer(), Player::Bottom);
    QCOMPARE(board.getWalls().size(), size_t(1));
}

void QuoridorBoardTest::searchCopyHasNoHistory()
{
    QuoridorBoard board;
    board.movePawn(7, 4);
    board.placeWall(H, 3, 3);
    board.movePawn(6, 4);
    board.undo();

    QuoridorBoard copy = board.searchCopy();

    // Same current state
    QVERIFY(copy.getPawn(Player::Bottom) == board.getPawn(Player::Bottom));
    QVERIFY(copy.getPawn(Player::Top) == board.getPawn(Player::Top));
    QVERIFY(copy.getWalls() == board.getWalls());
    QCOMPARE(copy.getWallsLeft(Player::Bottom), board.getWallsLeft(Player::Bottom));
    QCOMPARE(copy.getWallsLeft(Player::Top), board.getWallsLeft(Player::Top));
    QCOMPARE(copy.getCurrentPlayer(), board.getCurrentPlayer());
    QCOMPARE(copy.getPathLength(Player::Top), board.getPathLength(Player::Top));

    // Empty stacks
    QVERIFY(!copy.canUndo());
    QVERIFY(!copy.canRedo());

    // Changing the copy leaves the original alone
    copy.movePawn(6, 4);
    QVERIFY(board.getPawn(Player::Bottom) == (Position{7, 4}));
    QVERIFY(board.canUndo());
    QVERIFY(board.canRedo());
}

void QuoridorBoardTest::movesAreListedInOrder()
{
    QuoridorBoard board;
    QVERIFY(board.getMoves().empty());

    board.movePawn(7, 4);
    board.placeWall(H, 3, 3);
    board.movePawn(6, 4);
    board.undo();

    // The undone move is not listed
    const vector<Move> moves = board.getMoves();
    QCOMPARE(moves.size(), size_t(2));
    QVERIFY(!moves.at(0).isWall);
    QVERIFY(moves.at(0).cell == (Position{7, 4}));
    QVERIFY(moves.at(1).isWall);
    QVERIFY(moves.at(1).wall == (Wall{H, 3, 3}));
}

void QuoridorBoardTest::savedGameComesBack()
{
    QuoridorBoard board;
    meetInMiddle(board);
    board.placeWall(V, 5, 6);
    board.placeWall(H, 0, 0);

    // An Arabic file name must work too
    const QTemporaryDir folder;
    const string path = folder.filePath(QString::fromUtf8("لعبة.quoridor")).toStdString();
    GameStorage::save(path, SavedGame{GameSettings{true, Difficulty::Hard, Player::Top}, board.getMoves()});
    const SavedGame game = GameStorage::load(path);

    QVERIFY(game.settings.vsComputer);
    QCOMPARE(game.settings.difficulty, Difficulty::Hard);
    QCOMPARE(game.settings.humanPlayer, Player::Top);

    // Replaying the moves gives the same position
    QuoridorBoard loaded;
    for (const Move &move : game.moves)
    {
        loaded.applyMove(move);
    }
    QVERIFY(loaded.getPawn(Player::Bottom) == board.getPawn(Player::Bottom));
    QVERIFY(loaded.getPawn(Player::Top) == board.getPawn(Player::Top));
    QVERIFY(loaded.getWalls() == board.getWalls());
    QCOMPARE(loaded.getWallsLeft(Player::Bottom), board.getWallsLeft(Player::Bottom));
    QCOMPARE(loaded.getWallsLeft(Player::Top), board.getWallsLeft(Player::Top));
    QCOMPARE(loaded.getCurrentPlayer(), board.getCurrentPlayer());
    QVERIFY(loaded.canUndo());
}

void QuoridorBoardTest::badSavesAreRefused()
{
    const QTemporaryDir folder;
    const QString path = folder.filePath("bad.quoridor");
    QVERIFY_THROWS_EXCEPTION(runtime_error, GameStorage::load(path.toStdString()));

    // Not a save, bad settings, and a file cut short
    for (const char *text : {"", "hello", "quoridor-save-1\n1 9 0\n0\n", "quoridor-save-1\n1 0 0\n2\nP 7 4\n"})
    {
        QFile file(path);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write(text);
        file.close();
        QVERIFY_THROWS_EXCEPTION(runtime_error, GameStorage::load(path.toStdString()));
    }

    // A folder that does not exist
    QVERIFY_THROWS_EXCEPTION(runtime_error,
                             GameStorage::save(folder.filePath("none/x.quoridor").toStdString(), SavedGame{}));
}

QTEST_APPLESS_MAIN(QuoridorBoardTest)

#include "QuoridorBoardTest.moc"
