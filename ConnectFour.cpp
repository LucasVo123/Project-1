/*
    CONNECT FOUR - CIS/CSC 17C Project 1
    Class implementations for the Connect Four game.
    Compile together with main.cpp using g++ -std=c++14.
    No std::vector is used in this project.
*/

#include "ConnectFour.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <deque>
#include <forward_list>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iosfwd>
#include <iostream>
#include <istream>
#include <iterator>
#include <list>
#include <map>
#include <ostream>
#include <queue>
#include <random>
#include <set>
#include <sstream>
#include <stack>
#include <stdexcept>
#include <string>
#include <utility>

// Game type helper functions

namespace connectfour {

Player otherPlayer(Player player) {
    if (player == Player::Red) {
        return Player::Yellow;
    }
    if (player == Player::Yellow) {
        return Player::Red;
    }
    return Player::None;
}

char playerSymbol(Player player) {
    if (player == Player::Red) {
        return 'X';
    }
    if (player == Player::Yellow) {
        return 'O';
    }
    return EMPTY_SYMBOL;
}

std::string playerLabel(Player player) {
    if (player == Player::Red) {
        return "Red (X)";
    }
    if (player == Player::Yellow) {
        return "Yellow (O)";
    }
    return "No player";
}

std::string modeLabel(GameMode mode) {
    if (mode == GameMode::HumanVsComputer) {
        return "Human vs Computer";
    }
    return "Human vs Human";
}

} // namespace connectfour


// Board functions

namespace connectfour {

Board::Board() {
    reset();
}

void Board::reset() {
    cells_.clear();
    openColumns_.clear();
    for (int column = 0; column < BOARD_COLUMNS; ++column) {
        openColumns_.insert(column);
        for (int row = 0; row < BOARD_ROWS; ++row) {
            cells_.insert(std::make_pair(CellKey(column, row), Player::None));
        }
    }
}

bool Board::isValidColumn(int column) const {
    return column >= 0 && column < BOARD_COLUMNS;
}

bool Board::canDrop(int column) const {
    if (!isValidColumn(column)) {
        return false;
    }
    return openColumns_.find(column) != openColumns_.end();
}

Optional<Position> Board::drop(int column, Player player) {
    if (player == Player::None || !canDrop(column)) {
        return nullopt;
    }

    for (int row = BOARD_ROWS - 1; row >= 0; --row) {
        auto cell = cells_.find(CellKey(column, row));
        if (cell != cells_.end() && cell->second == Player::None) {
            cell->second = player;
            if (row == 0) {
                openColumns_.erase(column);
            }
            return Position{column, row};
        }
    }
    openColumns_.erase(column);
    return nullopt;
}

bool Board::removeAt(const Position& position) {
    if (!position.valid()) {
        return false;
    }
    auto cell = cells_.find(CellKey(position.column, position.row));
    if (cell == cells_.end() || cell->second == Player::None) {
        return false;
    }
    cell->second = Player::None;
    openColumns_.insert(position.column);
    return true;
}

Player Board::at(int column, int row) const {
    auto cell = cells_.find(CellKey(column, row));
    if (cell == cells_.end()) {
        return Player::None;
    }
    return cell->second;
}

bool Board::matchesFrom(int column, int row, int deltaColumn,
                        int deltaRow, Player player) const {
    for (int step = 0; step < CONNECT_LENGTH; ++step) {
        int nextColumn = column + step * deltaColumn;
        int nextRow = row + step * deltaRow;
        if (nextColumn < 0 || nextColumn >= BOARD_COLUMNS ||
            nextRow < 0 || nextRow >= BOARD_ROWS) {
            return false;
        }
        if (at(nextColumn, nextRow) != player) {
            return false;
        }
    }
    return true;
}

bool Board::hasWon(Player player) const {
    if (player == Player::None) {
        return false;
    }

    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (matchesFrom(column, row, 1, 0, player)) {
                return true;
            }
            if (matchesFrom(column, row, 0, 1, player)) {
                return true;
            }
            if (matchesFrom(column, row, 1, 1, player)) {
                return true;
            }
            if (matchesFrom(column, row, 1, -1, player)) {
                return true;
            }
        }
    }
    return false;
}

bool Board::isFull() const {
    return openColumns_.empty();
}

std::size_t Board::pieceCount() const {
    return static_cast<std::size_t>(std::count_if(
        cells_.begin(), cells_.end(),
        [](const std::pair<const CellKey, Player>& cell) {
            return cell.second != Player::None;
        }));
}

std::size_t Board::countPieces(Player player) const {
    return static_cast<std::size_t>(std::count_if(
        cells_.begin(), cells_.end(),
        [player](const std::pair<const CellKey, Player>& cell) {
            return cell.second == player;
        }));
}

std::deque<int> Board::availableColumns() const {
    std::deque<int> columns;
    for (auto iterator = openColumns_.cbegin();
         iterator != openColumns_.cend(); ++iterator) {
        columns.push_back(*iterator);
    }
    return columns;
}

const std::map<CellKey, Player>& Board::cells() const {
    return cells_;
}

const std::set<int>& Board::openColumns() const {
    return openColumns_;
}

void Board::display(std::ostream& output) const {
    output << "\n";
    output << "  ";
    std::deque<int> columnLabels;
    for (int column = 1; column <= BOARD_COLUMNS; ++column) {
        columnLabels.push_back(column);
    }
    std::for_each(columnLabels.cbegin(), columnLabels.cend(),
                  [&output](int label) { output << label << "   "; });
    output << "\n";
    output << "+---+---+---+---+---+---+---+\n";
    for (int row = 0; row < BOARD_ROWS; ++row) {
        output << "|";
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            output << " " << playerSymbol(at(column, row)) << " |";
        }
        output << "\n+---+---+---+---+---+---+---+\n";
    }
    output << "\n";
}

} // namespace connectfour


// Move history functions

namespace connectfour {

void MoveHistory::clear() {
    moves_.clear();
    columnUsage_.clear();
}

void MoveHistory::record(const Move& move) {
    moves_.push_back(move);
    columnUsage_.insert(move.position.column);
}

bool MoveHistory::undoLast() {
    if (moves_.empty()) {
        return false;
    }
    int column = moves_.back().position.column;
    auto usage = columnUsage_.find(column);
    if (usage != columnUsage_.end()) {
        columnUsage_.erase(usage);
    }
    moves_.pop_back();
    return true;
}

Optional<Move> MoveHistory::lastMove() const {
    if (moves_.empty()) {
        return nullopt;
    }
    return moves_.back();
}

std::size_t MoveHistory::size() const {
    return moves_.size();
}

std::size_t MoveHistory::countFor(Player player) const {
    return static_cast<std::size_t>(std::count_if(
        moves_.cbegin(), moves_.cend(),
        [player](const Move& move) { return move.player == player; }));
}

std::size_t MoveHistory::countInColumn(int column) const {
    return columnUsage_.count(column);
}

const std::list<Move>& MoveHistory::moves() const {
    return moves_;
}

const std::multiset<int>& MoveHistory::columnUsage() const {
    return columnUsage_;
}

void MoveHistory::display(std::ostream& output) const {
    if (moves_.empty()) {
        output << "No moves have been made.\n";
        return;
    }
    output << "Move history:\n";
    for (auto iterator = moves_.cbegin(); iterator != moves_.cend(); ++iterator) {
        output << "  " << iterator->turnNumber << ". "
               << iterator->playerName << " placed "
               << playerSymbol(iterator->player) << " in column "
               << (iterator->position.column + 1) << "\n";
    }
}

} // namespace connectfour


// Statistics functions

namespace connectfour {

Statistics::Statistics() : gamesPlayed_(0) {
}

void Statistics::clear() {
    scores_.clear();
    leaderboard_.clear();
    scoreValues_.clear();
    gamesPlayed_ = 0;
}

void Statistics::changeScore(const std::string& name, int points) {
    if (name.empty()) {
        return;
    }
    auto oldScore = scores_.find(name);
    if (oldScore != scores_.end()) {
        auto oldValue = scoreValues_.find(oldScore->second);
        if (oldValue != scoreValues_.end()) {
            scoreValues_.erase(oldValue);
        }
        oldScore->second += points;
    } else {
        scores_[name] = points;
    }
    scoreValues_.insert(scores_[name]);
    rebuildRanking();
}

void Statistics::recordWin(const std::string& name) {
    changeScore(name, 3);
    ++gamesPlayed_;
}

void Statistics::recordDraw(const std::string& name) {
    changeScore(name, 1);
    ++gamesPlayed_;
}

void Statistics::recordLoss(const std::string& name) {
    if (!name.empty() && scores_.find(name) == scores_.end()) {
        scores_[name] = 0;
        scoreValues_.insert(0);
        rebuildRanking();
    }
    ++gamesPlayed_;
}

void Statistics::recordGame(const std::string& firstName,
                            const std::string& secondName,
                            const std::string& winnerName, bool draw) {
    if (draw) {
        changeScore(firstName, 1);
        if (!secondName.empty()) {
            changeScore(secondName, 1);
        }
    } else {
        changeScore(winnerName, 3);
        const std::string& loserName = winnerName == firstName ? secondName : firstName;
        if (!loserName.empty() && scores_.find(loserName) == scores_.end()) {
            scores_[loserName] = 0;
            scoreValues_.insert(0);
        }
        rebuildRanking();
    }
    ++gamesPlayed_;
}

int Statistics::scoreFor(const std::string& name) const {
    auto result = scores_.find(name);
    if (result == scores_.end()) {
        return 0;
    }
    return result->second;
}

std::size_t Statistics::gamesPlayed() const {
    return gamesPlayed_;
}

std::size_t Statistics::uniquePlayers() const {
    return scores_.size();
}

std::size_t Statistics::tiedScoreCount(int score) const {
    return static_cast<std::size_t>(scoreValues_.count(score));
}

void Statistics::rebuildRanking() {
    leaderboard_.clear();
    for (auto iterator = scores_.cbegin(); iterator != scores_.cend(); ++iterator) {
        leaderboard_.insert(std::make_pair(iterator->second, iterator->first));
    }
}

std::deque<PlayerResult> Statistics::ranking() const {
    std::deque<PlayerResult> results;
    for (auto iterator = leaderboard_.cbegin();
         iterator != leaderboard_.cend(); ++iterator) {
        results.push_back(PlayerResult{iterator->second, iterator->first});
    }
    std::sort(results.begin(), results.end(),
              [](const PlayerResult& left, const PlayerResult& right) {
                  if (left.score != right.score) {
                      return left.score > right.score;
                  }
                  return left.name < right.name;
              });
    return results;
}

void Statistics::load(const std::string& fileName) {
    std::ifstream input(fileName);
    if (!input) {
        return;
    }

    clear();
    std::string line;
    while (std::getline(input, line)) {
        if (line.empty()) {
            continue;
        }
        std::stringstream row(line);
        std::string name;
        std::string scoreText;
        if (!std::getline(row, name, '|') || !std::getline(row, scoreText)) {
            continue;
        }
        try {
            int score = std::stoi(scoreText);
            if (name == "@games") {
                gamesPlayed_ = static_cast<std::size_t>(score);
            } else if (!name.empty()) {
                scores_[name] = score;
                scoreValues_.insert(score);
            }
        } catch (const std::exception&) {
            continue;
        }
    }
    rebuildRanking();
}

void Statistics::save(const std::string& fileName) const {
    std::ofstream output(fileName);
    if (!output) {
        return;
    }
    output << "@games|" << gamesPlayed_ << "\n";
    for (auto iterator = scores_.cbegin(); iterator != scores_.cend(); ++iterator) {
        output << iterator->first << "|" << iterator->second << "\n";
    }
}

} // namespace connectfour


// Input validation functions

namespace connectfour {

std::string InputValidator::trim(const std::string& input) {
    auto first = std::find_if_not(input.begin(), input.end(),
        [](unsigned char character) { return std::isspace(character) != 0; });
    auto last = std::find_if_not(input.rbegin(), input.rend(),
        [](unsigned char character) { return std::isspace(character) != 0; }).base();
    if (first >= last) {
        return std::string();
    }
    return std::string(first, last);
}

Optional<int> InputValidator::parseColumn(const std::string& input) {
    std::string value = trim(input);
    if (value.empty()) {
        return nullopt;
    }
    std::stringstream stream(value);
    int column = 0;
    char extra = '\0';
    if (!(stream >> column)) {
        return nullopt;
    }
    if (stream >> extra) {
        return nullopt;
    }
    if (column < 1 || column > 7) {
        return nullopt;
    }
    return column - 1;
}

Optional<int> InputValidator::parseMenuChoice(const std::string& input,
                                                   int minimum, int maximum) {
    std::string value = trim(input);
    if (value.empty()) {
        return nullopt;
    }
    std::stringstream stream(value);
    int choice = 0;
    char extra = '\0';
    if (!(stream >> choice) || (stream >> extra)) {
        return nullopt;
    }
    if (choice < minimum || choice > maximum) {
        return nullopt;
    }
    return choice;
}

std::string InputValidator::cleanName(const std::string& input) {
    std::string value = trim(input);
    value.erase(std::remove_if(value.begin(), value.end(),
        [](unsigned char character) {
            return character == '|' || character == '\n' || character == '\r';
        }), value.end());
    if (value.size() > 24) {
        value.resize(24);
    }
    std::transform(value.begin(), value.end(), value.begin(),
        [](unsigned char character) {
            return static_cast<char>(character);
        });
    return value;
}

bool InputValidator::isCommand(const std::string& input, char command) {
    std::string value = trim(input);
    if (value.size() != 1) {
        return false;
    }
    char typed = static_cast<char>(std::tolower(
        static_cast<unsigned char>(value.front())));
    char expected = static_cast<char>(std::tolower(
        static_cast<unsigned char>(command)));
    return typed == expected;
}

} // namespace connectfour


// Computer player functions

namespace connectfour {

ComputerPlayer::ComputerPlayer(unsigned int seed) : generator_(seed) {
}

int ComputerPlayer::centerPreference(int column) const {
    return 10 - std::abs(3 - column) * 2;
}

int ComputerPlayer::scoreWindow(const Board& board, int startColumn,
                                int startRow, int deltaColumn,
                                int deltaRow, Player computer,
                                Player human) const {
    int computerCount = 0;
    int humanCount = 0;
    int emptyCount = 0;

    for (int step = 0; step < CONNECT_LENGTH; ++step) {
        Player occupant = board.at(startColumn + step * deltaColumn,
                                   startRow + step * deltaRow);
        if (occupant == computer) {
            ++computerCount;
        } else if (occupant == human) {
            ++humanCount;
        } else {
            ++emptyCount;
        }
    }

    if (computerCount > 0 && humanCount > 0) {
        return 0;
    }
    if (computerCount == 4) {
        return 100000;
    }
    if (humanCount == 4) {
        return -100000;
    }
    if (computerCount == 3 && emptyCount == 1) {
        return 120;
    }
    if (computerCount == 2 && emptyCount == 2) {
        return 18;
    }
    if (humanCount == 3 && emptyCount == 1) {
        return -140;
    }
    if (humanCount == 2 && emptyCount == 2) {
        return -16;
    }
    return computerCount * 2 - humanCount * 2;
}

int ComputerPlayer::evaluateBoard(const Board& board, Player computer,
                                 Player human) const {
    int score = 0;
    for (int row = 0; row < BOARD_ROWS; ++row) {
        for (int column = 0; column < BOARD_COLUMNS; ++column) {
            if (column <= BOARD_COLUMNS - CONNECT_LENGTH) {
                score += scoreWindow(board, column, row, 1, 0,
                                     computer, human);
            }
            if (row <= BOARD_ROWS - CONNECT_LENGTH) {
                score += scoreWindow(board, column, row, 0, 1,
                                     computer, human);
            }
            if (column <= BOARD_COLUMNS - CONNECT_LENGTH &&
                row <= BOARD_ROWS - CONNECT_LENGTH) {
                score += scoreWindow(board, column, row, 1, 1,
                                     computer, human);
            }
            if (column <= BOARD_COLUMNS - CONNECT_LENGTH &&
                row >= CONNECT_LENGTH - 1) {
                score += scoreWindow(board, column, row, 1, -1,
                                     computer, human);
            }
        }
    }
    return score;
}

int ComputerPlayer::evaluateColumn(const Board& board, int column,
                                   Player computer, Player human) const {
    if (!board.canDrop(column)) {
        return -1000000;
    }

    Board afterComputer = board;
    afterComputer.drop(column, computer);
    if (afterComputer.hasWon(computer)) {
        return 1000000 + centerPreference(column);
    }

    Board afterHuman = board;
    afterHuman.drop(column, human);
    if (afterHuman.hasWon(human)) {
        return 900000 + centerPreference(column);
    }

    return evaluateBoard(afterComputer, computer, human) +
           centerPreference(column);
}

int ComputerPlayer::chooseColumn(const Board& board, Player computer,
                                 Player human) {
    std::deque<int> columns = board.availableColumns();
    if (columns.empty()) {
        return -1;
    }

    std::sort(columns.begin(), columns.end(),
        [](int left, int right) {
            int leftDistance = std::abs(3 - left);
            int rightDistance = std::abs(3 - right);
            if (leftDistance != rightDistance) {
                return leftDistance < rightDistance;
            }
            return left < right;
        });
    std::shuffle(columns.begin(), columns.end(), generator_);

    std::priority_queue<MoveCandidate> choices;
    int tieBreak = 0;
    for (auto iterator = columns.cbegin(); iterator != columns.cend(); ++iterator) {
        MoveCandidate candidate;
        candidate.column = *iterator;
        candidate.score = evaluateColumn(board, *iterator, computer, human);
        candidate.tieBreak = tieBreak++;
        choices.push(candidate);
    }

    if (choices.empty()) {
        return -1;
    }
    int preferredColumn = choices.top().column;
    auto selected = std::find(columns.cbegin(), columns.cend(), preferredColumn);
    if (selected == columns.cend()) {
        return -1;
    }
    return *selected;
}

} // namespace connectfour


// Game controller functions

namespace connectfour {

ConnectFourGame::ConnectFourGame(const GameSetup& setup,
                                 unsigned int randomSeed)
    : setup_(setup), computer_(randomSeed == 0 ? std::random_device{}() : randomSeed),
      currentPlayer_(Player::Red), winner_(Player::None), gameOver_(false) {
    reset(setup);
}

void ConnectFourGame::reset(const GameSetup& setup) {
    setup_ = setup;
    board_.reset();
    history_.clear();
    while (!undoStack_.empty()) {
        undoStack_.pop();
    }
    while (!events_.empty()) {
        events_.pop();
    }
    currentPlayer_ = Player::Red;
    winner_ = Player::None;
    gameOver_ = false;
    addEvent("A new game has started.", true);
}

void ConnectFourGame::saveSnapshot() {
    GameSnapshot snapshot;
    snapshot.board = board_;
    snapshot.currentPlayer = currentPlayer_;
    snapshot.gameOver = gameOver_;
    snapshot.winner = winner_;
    undoStack_.push(snapshot);
}

bool ConnectFourGame::makeMove(int column) {
    if (gameOver_) {
        addEvent("The game is already over.", true);
        return false;
    }
    if (!board_.canDrop(column)) {
        addEvent("Invalid move. Choose an open column from 1 to 7.", true);
        return false;
    }

    saveSnapshot();
    Optional<Position> position = board_.drop(column, currentPlayer_);
    if (!position.has_value()) {
        undoStack_.pop();
        addEvent("The selected column is full.", true);
        return false;
    }

    Move move;
    move.player = currentPlayer_;
    move.position = *position;
    move.turnNumber = static_cast<int>(history_.size() + 1);
    move.playerName = nameFor(currentPlayer_);
    history_.record(move);
    addEvent(move.playerName + " dropped a piece in column " +
             std::to_string(column + 1) + ".");
    finishIfNeeded();
    if (!gameOver_) {
        switchPlayer();
    }
    return true;
}

void ConnectFourGame::finishIfNeeded() {
    if (board_.hasWon(currentPlayer_)) {
        winner_ = currentPlayer_;
        gameOver_ = true;
        addEvent(nameFor(winner_) + " wins! Four pieces are connected.", true);
        return;
    }
    if (board_.isFull()) {
        gameOver_ = true;
        winner_ = Player::None;
        addEvent("The board is full. The game is a draw.", true);
    }
}

void ConnectFourGame::switchPlayer() {
    currentPlayer_ = otherPlayer(currentPlayer_);
    addEvent("It is now " + currentPlayerName() + "'s turn.");
}

bool ConnectFourGame::undoOneMove() {
    if (undoStack_.empty() || history_.size() == 0) {
        return false;
    }
    GameSnapshot snapshot = undoStack_.top();
    undoStack_.pop();
    history_.undoLast();
    board_ = snapshot.board;
    currentPlayer_ = snapshot.currentPlayer;
    gameOver_ = snapshot.gameOver;
    winner_ = snapshot.winner;
    return true;
}

bool ConnectFourGame::undoLastTurn() {
    if (history_.size() == 0) {
        addEvent("There is no move to undo.", true);
        return false;
    }

    bool removedAny = undoOneMove();
    if (removedAny && mode() == GameMode::HumanVsComputer && history_.size() > 0) {
        Optional<Move> last = history_.lastMove();
        if (last.has_value() && last->player == Player::Red) {
            undoOneMove();
        }
    }
    if (removedAny) {
        addEvent("The last turn was undone.", true);
    }
    return removedAny;
}

bool ConnectFourGame::isGameOver() const {
    return gameOver_;
}

bool ConnectFourGame::isDraw() const {
    return gameOver_ && winner_ == Player::None;
}

Player ConnectFourGame::currentPlayer() const {
    return currentPlayer_;
}

Player ConnectFourGame::winner() const {
    return winner_;
}

const Board& ConnectFourGame::board() const {
    return board_;
}

const MoveHistory& ConnectFourGame::history() const {
    return history_;
}

std::string ConnectFourGame::currentPlayerName() const {
    return nameFor(currentPlayer_);
}

std::string ConnectFourGame::nameFor(Player player) const {
    if (player == Player::Red) {
        return setup_.redName;
    }
    if (player == Player::Yellow) {
        return setup_.yellowName;
    }
    return "No player";
}

GameMode ConnectFourGame::mode() const {
    return setup_.mode;
}

int ConnectFourGame::computerMove() {
    if (gameOver_ || mode() != GameMode::HumanVsComputer ||
        currentPlayer_ != Player::Yellow) {
        return -1;
    }
    int column = computer_.chooseColumn(board_, Player::Yellow, Player::Red);
    if (column >= 0) {
        makeMove(column);
    }
    return column;
}

void ConnectFourGame::addEvent(const std::string& message, bool important) {
    events_.push(GameEvent{message, important});
}

bool ConnectFourGame::hasEvents() const {
    return !events_.empty();
}

GameEvent ConnectFourGame::popEvent() {
    if (events_.empty()) {
        return GameEvent{"No event is available.", false};
    }
    GameEvent event = events_.front();
    events_.pop();
    return event;
}

std::size_t ConnectFourGame::undoDepth() const {
    return undoStack_.size();
}

void ConnectFourGame::recordResult(Statistics& statistics) const {
    if (!gameOver_) {
        return;
    }
    if (setup_.mode == GameMode::HumanVsComputer) {
        if (winner_ == Player::None) {
            statistics.recordGame(setup_.redName, "", "", true);
        } else {
            statistics.recordGame(setup_.redName, "", nameFor(winner_), false);
        }
        return;
    }
    statistics.recordGame(setup_.redName, setup_.yellowName,
                          winner_ == Player::None ? "" : nameFor(winner_),
                          winner_ == Player::None);
}

} // namespace connectfour


// Console interface functions

namespace connectfour {

ConsoleUI::ConsoleUI(std::istream& input, std::ostream& output,
                     const std::string& scoreFile)
    : input_(input), output_(output), scoreFile_(scoreFile) {
    statistics_.load(scoreFile_);
}

void ConsoleUI::showMenu() const {
    output_ << "\n==============================\n";
    output_ << "       CONNECT FOUR\n";
    output_ << "==============================\n";
    output_ << "1. Human vs Human\n";
    output_ << "2. Human vs Computer\n";
    output_ << "3. Rules and Help\n";
    output_ << "4. Leaderboard\n";
    output_ << "5. Exit\n";
    output_ << "Choose an option: ";
}

void ConsoleUI::run() {
    bool running = true;
    while (running) {
        showMenu();
        std::string line;
        if (!std::getline(input_, line)) {
            break;
        }
        Optional<int> choice = InputValidator::parseMenuChoice(line, 1, 5);
        if (!choice.has_value()) {
            output_ << "Please enter a number from 1 to 5.\n";
            continue;
        }
        switch (*choice) {
            case 1:
                startNewGame(GameMode::HumanVsHuman);
                break;
            case 2:
                startNewGame(GameMode::HumanVsComputer);
                break;
            case 3:
                showRules();
                break;
            case 4:
                showLeaderboard();
                break;
            case 5:
                running = false;
                output_ << "Thanks for playing.\n";
                break;
            default:
                output_ << "Invalid menu option.\n";
                break;
        }
    }
    statistics_.save(scoreFile_);
}

std::string ConsoleUI::askName(const std::string& prompt,
                               const std::string& defaultName) {
    output_ << prompt << " [" << defaultName << "]: ";
    std::string name;
    if (!std::getline(input_, name)) {
        return defaultName;
    }
    name = InputValidator::cleanName(name);
    return name.empty() ? defaultName : name;
}


void ConsoleUI::startNewGame(GameMode mode) {
    GameSetup setup;
    setup.mode = mode;
    output_ << "Player 1 name";
    setup.redName = askName(":", "Player 1");
    if (setup.mode == GameMode::HumanVsHuman) {
        setup.yellowName = askName("Player 2 name", "Player 2");
    } else {
        setup.yellowName = "Computer";
    }
    playGame(setup);
}

void ConsoleUI::playGame(const GameSetup& setup) {
    ConnectFourGame game(setup);
    bool quitGame = false;
    printEvents(game);
    showHelp();

    while (!game.isGameOver() && !quitGame) {
        game.board().display(output_);
        output_ << game.currentPlayerName() << "'s turn. ";
        output_ << "Enter 1-7, u (undo), h (help), or q (quit): ";
        std::string line;
        if (!std::getline(input_, line)) {
            break;
        }

        if (processCommand(line, game, quitGame)) {
            printEvents(game);
            continue;
        }
        Optional<int> column = InputValidator::parseColumn(line);
        if (!column.has_value()) {
            output_ << "Invalid input. Type a column number from 1 to 7.\n";
            continue;
        }
        if (!game.makeMove(*column)) {
            printEvents(game);
            continue;
        }
        printEvents(game);

        if (!game.isGameOver() &&
            setup.mode == GameMode::HumanVsComputer &&
            game.currentPlayer() == Player::Yellow) {
            int computerColumn = game.computerMove();
            if (computerColumn >= 0) {
                output_ << "Computer selected column "
                        << (computerColumn + 1) << ".\n";
            }
            printEvents(game);
        }
    }

    game.board().display(output_);
    if (game.isGameOver()) {
        printFinalResult(game);
        game.recordResult(statistics_);
        statistics_.save(scoreFile_);
    } else if (quitGame) {
        output_ << "You left the current game.\n";
    }
    game.history().display(output_);
}

bool ConsoleUI::processCommand(const std::string& command,
                               ConnectFourGame& game, bool& quitGame) {
    if (InputValidator::isCommand(command, 'h')) {
        showHelp();
        return true;
    }
    if (InputValidator::isCommand(command, 'u')) {
        if (!game.undoLastTurn()) {
            output_ << "Nothing to undo.\n";
        }
        return true;
    }
    if (InputValidator::isCommand(command, 'q')) {
        quitGame = true;
        return true;
    }
    return false;
}

void ConsoleUI::printEvents(ConnectFourGame& game) {
    while (game.hasEvents()) {
        GameEvent event = game.popEvent();
        if (event.important) {
            output_ << "[!] ";
        }
        output_ << event.message << "\n";
    }
}

void ConsoleUI::showRules() const {
    output_ << "\nRULES\n";
    output_ << "Connect Four is played on a 7-column by 6-row board.\n";
    output_ << "Players take turns dropping one piece into an open column.\n";
    output_ << "A piece falls to the lowest empty position in that column.\n";
    output_ << "The first player to connect four pieces horizontally, vertically,\n";
    output_ << "or diagonally wins. If the board fills with no winner, it is a draw.\n";
    output_ << "Commands during a game: u = undo, h = help, q = quit.\n";
}

void ConsoleUI::showHelp() const {
    output_ << "\nHow to play:\n";
    const std::forward_list<std::string> tips = {
        "Choose a column number from 1 to 7. The piece falls down.",
        "Connect four X or O pieces in a straight line to win.",
        "A line can be horizontal, vertical, or diagonal.",
        "Use u to undo the last turn, h for help, or q to leave."
    };
    for (auto iterator = tips.cbegin(); iterator != tips.cend(); ++iterator) {
        output_ << "- " << *iterator << "\n";
    }
    output_ << "\n";
}

void ConsoleUI::showLeaderboard() const {
    std::deque<PlayerResult> results = statistics_.ranking();
    output_ << "\nLEADERBOARD (3 points for a win, 1 for a draw)\n";
    if (results.empty()) {
        output_ << "No saved scores yet.\n";
        return;
    }
    int rank = 1;
    for (auto iterator = results.cbegin(); iterator != results.cend(); ++iterator) {
        output_ << std::setw(2) << rank << ". "
                << std::setw(24) << std::left << iterator->name
                << std::right << iterator->score << " points\n";
        ++rank;
    }
}

void ConsoleUI::printFinalResult(const ConnectFourGame& game) const {
    if (game.isDraw()) {
        output_ << "Game over. It is a draw.\n";
    } else {
        output_ << "Game over. " << game.nameFor(game.winner())
                << " is the winner!\n";
    }
}

void ConsoleUI::playDemo() {
    GameSetup setup;
    setup.mode = GameMode::HumanVsHuman;
    setup.redName = "Alice";
    setup.yellowName = "Bob";
    ConnectFourGame game(setup, 17);

    output_ << "CONNECT FOUR DEMO\n";
    output_ << "Input validation: column 9 -> ";
    if (!InputValidator::parseColumn("9").has_value()) {
        output_ << "rejected\n";
    } else {
        output_ << "accepted\n";
    }

    const int scriptedMoves[] = {0, 1, 0, 1, 0, 1, 0};
    for (int column : scriptedMoves) {
        game.makeMove(column);
        while (game.hasEvents()) {
            GameEvent event = game.popEvent();
            output_ << event.message << "\n";
        }
    }
    game.board().display(output_);
    printFinalResult(game);
    game.history().display(output_);
}

} // namespace connectfour
