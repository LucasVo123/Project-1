/*
    CONNECT FOUR - CIS/CSC 17C Project 1
    Program entry point and optional automated tests.

    Build the game:
        g++ -std=c++14 main.cpp ConnectFour.cpp -o ConnectFour.exe
        ConnectFour.exe

    Build and run tests:
        g++ -std=c++14 -DRUN_TESTS main.cpp ConnectFour.cpp -o tests.exe
        tests.exe
*/

#include "ConnectFour.h"

#include <cstdio>
#include <iostream>
#include <string>

#ifdef RUN_TESTS
// -------------------- AUTOMATED TESTS --------------------

using namespace connectfour;

namespace {

int testsPassed = 0;
int testsFailed = 0;

void check(bool condition, const std::string& name) {
    if (condition) {
        ++testsPassed;
        std::cout << "[PASS] " << name << "\n";
    } else {
        ++testsFailed;
        std::cout << "[FAIL] " << name << "\n";
    }
}

void testBoardStartsEmpty() {
    Board board;
    check(board.cells().size() == 42, "board has 42 cells");
    check(board.pieceCount() == 0, "board starts with no pieces");
    check(board.availableColumns().size() == 7, "all columns start open");
}

void testDropAndColumnLimit() {
    Board board;
    bool allDropsWorked = true;
    for (int count = 0; count < BOARD_ROWS; ++count) {
        allDropsWorked = allDropsWorked &&
            board.drop(2, count % 2 == 0 ? Player::Red : Player::Yellow).has_value();
    }
    check(allDropsWorked, "six pieces can be dropped in one column");
    check(!board.canDrop(2), "a full column is closed");
    check(!board.drop(2, Player::Red).has_value(), "a full column rejects a move");
    check(!board.drop(7, Player::Red).has_value(), "an invalid column is rejected");
}

void testHorizontalWin() {
    Board board;
    board.drop(0, Player::Red);
    board.drop(0, Player::Yellow);
    board.drop(1, Player::Red);
    board.drop(1, Player::Yellow);
    board.drop(2, Player::Red);
    board.drop(2, Player::Yellow);
    board.drop(3, Player::Red);
    check(board.hasWon(Player::Red), "horizontal connect four is detected");
}

void testVerticalWin() {
    Board board;
    board.drop(4, Player::Red);
    board.drop(3, Player::Yellow);
    board.drop(4, Player::Red);
    board.drop(3, Player::Yellow);
    board.drop(4, Player::Red);
    board.drop(2, Player::Yellow);
    board.drop(4, Player::Red);
    check(board.hasWon(Player::Red), "vertical connect four is detected");
}

void testDiagonalWin() {
    Board board;
    board.drop(0, Player::Red);
    board.drop(1, Player::Yellow);
    board.drop(1, Player::Red);
    board.drop(2, Player::Yellow);
    board.drop(2, Player::Yellow);
    board.drop(2, Player::Red);
    board.drop(3, Player::Yellow);
    board.drop(3, Player::Yellow);
    board.drop(3, Player::Yellow);
    board.drop(3, Player::Red);
    check(board.hasWon(Player::Red), "diagonal connect four is detected");
}

void testHistoryAndMultiset() {
    MoveHistory history;
    history.record(Move{Player::Red, Position{2, 5}, 1, "R"});
    history.record(Move{Player::Yellow, Position{2, 4}, 2, "Y"});
    history.record(Move{Player::Red, Position{4, 5}, 3, "R"});
    check(history.size() == 3, "move history stores all moves");
    check(history.countInColumn(2) == 2, "multiset counts repeated columns");
    check(history.countFor(Player::Red) == 2, "history counts moves by player");
    check(history.undoLast(), "history removes the last move");
    check(history.size() == 2, "undo updates list size");
}

void testGameUndo() {
    GameSetup setup;
    setup.redName = "A";
    setup.yellowName = "B";
    ConnectFourGame game(setup, 5);
    check(game.makeMove(0), "first player can make a move");
    check(game.makeMove(1), "second player can make a move");
    check(game.undoLastTurn(), "undo removes the last human turn");
    check(game.history().size() == 1, "undo restores history");
    check(game.board().pieceCount() == 1, "undo restores the board");
    check(game.currentPlayer() == Player::Yellow, "undo restores the current player");
}

void testDrawCondition() {
    GameSetup setup;
    setup.redName = "Draw Red";
    setup.yellowName = "Draw Yellow";
    ConnectFourGame game(setup, 19);
    const int moves[] = {
        6, 6, 6, 2, 4, 2, 1, 4, 0, 5, 2, 2, 4, 4,
        6, 4, 1, 6, 5, 6, 3, 1, 0, 0, 1, 5, 4, 3,
        0, 1, 5, 0, 5, 1, 3, 3, 3, 3, 2, 0, 2, 5
    };
    bool allMovesAccepted = true;
    for (int column : moves) {
        allMovesAccepted = allMovesAccepted && game.makeMove(column);
    }
    check(allMovesAccepted, "draw test accepts all 42 moves");
    check(game.isGameOver() && game.isDraw(), "a full board ends in a draw");
    check(game.history().size() == 42, "draw keeps the complete move history");
}

void testComputerUndoRound() {
    GameSetup setup;
    setup.mode = GameMode::HumanVsComputer;
    setup.redName = "Human";
    setup.yellowName = "Computer";
    ConnectFourGame game(setup, 21);
    check(game.makeMove(3), "human makes a move before computer turn");
    check(game.computerMove() >= 0, "computer makes its response");
    check(game.history().size() == 2, "human and computer moves are recorded");
    check(game.undoLastTurn(), "undo removes both moves in one computer round");
    check(game.history().size() == 0, "computer round undo clears both moves");
    check(game.board().pieceCount() == 0, "computer round undo restores empty board");
}

void testComputerWinsAndBlocks() {
    Board winBoard;
    winBoard.drop(0, Player::Yellow);
    winBoard.drop(0, Player::Yellow);
    winBoard.drop(0, Player::Yellow);
    ComputerPlayer computer(11);
    check(computer.chooseColumn(winBoard, Player::Yellow, Player::Red) == 0,
          "computer takes an immediate winning move");

    Board blockBoard;
    blockBoard.drop(5, Player::Red);
    blockBoard.drop(5, Player::Red);
    blockBoard.drop(5, Player::Red);
    check(computer.chooseColumn(blockBoard, Player::Yellow, Player::Red) == 5,
          "computer blocks an immediate human win");
}

void testInputValidation() {
    check(InputValidator::parseColumn("1").value_or(-1) == 0,
          "column one is converted to index zero");
    check(InputValidator::parseColumn("7").value_or(-1) == 6,
          "column seven is accepted");
    check(!InputValidator::parseColumn("9").has_value(),
          "column nine is rejected");
    check(!InputValidator::parseColumn("2x").has_value(),
          "text after a number is rejected");
    check(!InputValidator::parseMenuChoice("0", 1, 5).has_value(),
          "menu values outside the range are rejected");
    check(InputValidator::isCommand(" U ", 'u'),
          "commands ignore case and spaces");
}

void testStatisticsSaveLoad() {
    const std::string fileName = "test_scores_tmp.txt";
    Statistics stats;
    stats.recordGame("Amy", "Ben", "Amy", false);
    stats.recordGame("Amy", "Ben", "", true);
    stats.save(fileName);

    Statistics loaded;
    loaded.load(fileName);
    check(loaded.scoreFor("Amy") == 4, "statistics save and load the winner score");
    check(loaded.scoreFor("Ben") == 1, "statistics save and load the draw score");
    check(loaded.gamesPlayed() == 2, "statistics save and load game count");
    std::remove(fileName.c_str());
}

} // namespace

int main() {
    std::cout << "CONNECT FOUR AUTOMATED TESTS\n";
    testBoardStartsEmpty();
    testDropAndColumnLimit();
    testHorizontalWin();
    testVerticalWin();
    testDiagonalWin();
    testHistoryAndMultiset();
    testGameUndo();
    testComputerWinsAndBlocks();
    testDrawCondition();
    testComputerUndoRound();
    testInputValidation();
    testStatisticsSaveLoad();
    std::cout << "\nPassed: " << testsPassed << "  Failed: " << testsFailed << "\n";
    return testsFailed == 0 ? 0 : 1;
}



#else
// -------------------- GAME PROGRAM --------------------

int main(int argc, char* argv[]) {
    connectfour::ConsoleUI application(std::cin, std::cout,
                                       "connect_four_scores.txt");
    if (argc > 1) {
        std::string option = argv[1];
        if (option == "--demo") {
            application.playDemo();
            return 0;
        }
        if (option == "--help") {
            std::cout << "Usage: connect_four [--demo] [--help]\n";
            return 0;
        }
    }
    application.run();
    return 0;
}



#endif // RUN_TESTS
