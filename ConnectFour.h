#pragma once

// All class declarations and shared game types are in this header.

#include <cstddef>
#include <deque>
#include <functional>
#include <iosfwd>
#include <list>
#include <map>
#include <queue>
#include <random>
#include <set>
#include <stack>
#include <string>
#include <utility>

namespace connectfour {

struct NullOptType {};
static const NullOptType nullopt = NullOptType();

template <typename T>
class Optional {
public:
    Optional() : hasValue_(false), value_() {}
    Optional(NullOptType) : hasValue_(false), value_() {}
    Optional(const T& value) : hasValue_(true), value_(value) {}
    Optional(T&& value) : hasValue_(true), value_(std::move(value)) {}

    bool has_value() const {
        return hasValue_;
    }

    T& operator*() {
        return value_;
    }

    const T& operator*() const {
        return value_;
    }

    T* operator->() {
        return &value_;
    }

    const T* operator->() const {
        return &value_;
    }

    T& value() {
        return value_;
    }

    const T& value() const {
        return value_;
    }

    T value_or(const T& defaultValue) const {
        return hasValue_ ? value_ : defaultValue;
    }

private:
    bool hasValue_;
    T value_;
};

constexpr int BOARD_COLUMNS = 7;
constexpr int BOARD_ROWS = 6;
constexpr int CONNECT_LENGTH = 4;
constexpr char EMPTY_SYMBOL = '.';

using CellKey = std::pair<int, int>;

enum class Player {
    None,
    Red,
    Yellow
};

enum class GameMode {
    HumanVsHuman,
    HumanVsComputer
};

struct Position {
    int column;
    int row;

    Position(int columnValue = -1, int rowValue = -1)
        : column(columnValue), row(rowValue) {}

    bool valid() const {
        return column >= 0 && column < BOARD_COLUMNS &&
               row >= 0 && row < BOARD_ROWS;
    }
};

struct Move {
    Player player;
    Position position;
    int turnNumber;
    std::string playerName;

    Move()
        : player(Player::None), position(), turnNumber(0), playerName() {}

    Move(Player playerValue, const Position& positionValue,
         int turnNumberValue, const std::string& playerNameValue)
        : player(playerValue), position(positionValue),
          turnNumber(turnNumberValue), playerName(playerNameValue) {}
};

struct GameEvent {
    std::string message;
    bool important;

    GameEvent() : message(), important(false) {}
    GameEvent(const std::string& messageValue, bool importantValue = false)
        : message(messageValue), important(importantValue) {}
};

struct MoveCandidate {
    int column = -1;
    int score = 0;
    int tieBreak = 0;

    bool operator<(const MoveCandidate& other) const {
        if (score != other.score) {
            return score < other.score;
        }
        return tieBreak < other.tieBreak;
    }
};

Player otherPlayer(Player player);
char playerSymbol(Player player);
std::string playerLabel(Player player);
std::string modeLabel(GameMode mode);

class Board {
public:
    Board();

    void reset();
    bool canDrop(int column) const;
    Optional<Position> drop(int column, Player player);
    bool removeAt(const Position& position);
    Player at(int column, int row) const;
    bool hasWon(Player player) const;
    bool isFull() const;
    std::size_t pieceCount() const;
    std::size_t countPieces(Player player) const;
    std::deque<int> availableColumns() const;
    const std::map<CellKey, Player>& cells() const;
    const std::set<int>& openColumns() const;
    void display(std::ostream& output) const;
    bool isValidColumn(int column) const;

private:
    std::map<CellKey, Player> cells_;
    std::set<int> openColumns_;

    bool matchesFrom(int column, int row, int deltaColumn,
                     int deltaRow, Player player) const;
};

struct GameSnapshot {
    Board board;
    Player currentPlayer = Player::Red;
    bool gameOver = false;
    Player winner = Player::None;
};

class MoveHistory {
public:
    void clear();
    void record(const Move& move);
    bool undoLast();
    Optional<Move> lastMove() const;
    std::size_t size() const;
    std::size_t countFor(Player player) const;
    std::size_t countInColumn(int column) const;
    const std::list<Move>& moves() const;
    const std::multiset<int>& columnUsage() const;
    void display(std::ostream& output) const;

private:
    std::list<Move> moves_;
    std::multiset<int> columnUsage_;
};

struct PlayerResult {
    std::string name;
    int score;

    PlayerResult() : name(), score(0) {}
    PlayerResult(const std::string& nameValue, int scoreValue)
        : name(nameValue), score(scoreValue) {}
};

class Statistics {
public:
    Statistics();

    void clear();
    void recordWin(const std::string& name);
    void recordDraw(const std::string& name);
    void recordLoss(const std::string& name);
    void recordGame(const std::string& firstName, const std::string& secondName,
                    const std::string& winnerName, bool draw);
    int scoreFor(const std::string& name) const;
    std::size_t gamesPlayed() const;
    std::size_t uniquePlayers() const;
    std::size_t tiedScoreCount(int score) const;
    std::deque<PlayerResult> ranking() const;
    void load(const std::string& fileName);
    void save(const std::string& fileName) const;

private:
    std::map<std::string, int> scores_;
    std::multimap<int, std::string, std::greater<int>> leaderboard_;
    std::multiset<int> scoreValues_;
    std::size_t gamesPlayed_;

    void rebuildRanking();
    void changeScore(const std::string& name, int points);
};

class ComputerPlayer {
public:
    explicit ComputerPlayer(unsigned int seed = std::random_device{}());
    int chooseColumn(const Board& board, Player computer, Player human);
    int evaluateColumn(const Board& board, int column,
                       Player computer, Player human) const;

private:
    std::mt19937 generator_;

    int evaluateBoard(const Board& board, Player computer, Player human) const;
    int scoreWindow(const Board& board, int startColumn, int startRow,
                    int deltaColumn, int deltaRow,
                    Player computer, Player human) const;
    int centerPreference(int column) const;
};

class InputValidator {
public:
    static Optional<int> parseColumn(const std::string& input);
    static Optional<int> parseMenuChoice(const std::string& input,
                                              int minimum, int maximum);
    static std::string cleanName(const std::string& input);
    static bool isCommand(const std::string& input, char command);

private:
    static std::string trim(const std::string& input);
};

struct GameSetup {
    GameMode mode = GameMode::HumanVsHuman;
    std::string redName = "Player 1";
    std::string yellowName = "Player 2";
};

class ConnectFourGame {
public:
    explicit ConnectFourGame(const GameSetup& setup,
                             unsigned int randomSeed = 0);

    void reset(const GameSetup& setup);
    bool makeMove(int column);
    bool undoLastTurn();
    bool isGameOver() const;
    bool isDraw() const;
    Player currentPlayer() const;
    Player winner() const;
    const Board& board() const;
    const MoveHistory& history() const;
    std::string currentPlayerName() const;
    std::string nameFor(Player player) const;
    GameMode mode() const;
    int computerMove();
    void addEvent(const std::string& message, bool important = false);
    bool hasEvents() const;
    GameEvent popEvent();
    std::size_t undoDepth() const;
    void recordResult(Statistics& statistics) const;

private:
    GameSetup setup_;
    Board board_;
    MoveHistory history_;
    std::stack<GameSnapshot> undoStack_;
    std::queue<GameEvent> events_;
    ComputerPlayer computer_;
    Player currentPlayer_;
    Player winner_;
    bool gameOver_;

    void saveSnapshot();
    void switchPlayer();
    bool undoOneMove();
    void finishIfNeeded();
};

class ConsoleUI {
public:
    ConsoleUI(std::istream& input, std::ostream& output,
              const std::string& scoreFile);
    void run();
    void playDemo();

private:
    std::istream& input_;
    std::ostream& output_;
    std::string scoreFile_;
    Statistics statistics_;

    void showMenu() const;
    void startNewGame(GameMode mode);
    void playGame(const GameSetup& setup);
    std::string askName(const std::string& prompt,
                        const std::string& defaultName);
    void showRules() const;
    void showLeaderboard() const;
    void showHelp() const;
    void printEvents(ConnectFourGame& game);
    bool processCommand(const std::string& command,
                        ConnectFourGame& game, bool& quitGame);
    void printFinalResult(const ConnectFourGame& game) const;
};

} // namespace connectfour
