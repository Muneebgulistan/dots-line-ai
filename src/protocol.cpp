#include "protocol.h"

#include "evaluator.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <istream>
#include <limits>
#include <ostream>
#include <sstream>
#include <system_error>
#include <utility>

namespace dots_line {

namespace {

/// Split a line into upper-case words, so commands are case-insensitive.
std::vector<std::string> tokenize(const std::string& line) {
    std::istringstream stream(line);
    std::vector<std::string> tokens;
    std::string token;
    while (stream >> token) {
        std::transform(token.begin(), token.end(), token.begin(), [](unsigned char ch) {
            return static_cast<char>(std::toupper(ch));
        });
        tokens.push_back(token);
    }
    return tokens;
}

/// Parse a whole word as an int. Rejects text such as "2x" or "1.5".
bool parseInt(const std::string& text, int& value) {
    const char* const end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    return result.ec == std::errc() && result.ptr == end;
}

}  // namespace

Move chooseGreedyMove(Board& board, int /*depth*/) {
    const int player = board.currentPlayer();
    Move best_move;
    int best_value = std::numeric_limits<int>::min();
    for (const Move& move : board.generateMoves()) {
        UndoInfo undo;
        board.makeMove(move, undo);
        const int value = evaluate(board, player);
        board.undoMove(undo);
        if (value > best_value) {
            best_value = value;
            best_move = move;
        }
    }
    return best_move;
}

Protocol::Protocol(SearchFunction search)
    : board_(3, 3), search_(std::move(search)) {}

void Protocol::run(std::istream& in, std::ostream& out) {
    std::string line;
    while (std::getline(in, line)) {
        const bool keep_running = handleLine(line, out);
        // The GUI reads through a pipe, so answers must not stay in the buffer.
        out.flush();
        if (!keep_running) {
            return;
        }
    }
}

bool Protocol::handleLine(const std::string& line, std::ostream& out) {
    const std::vector<std::string> tokens = tokenize(line);
    if (tokens.empty()) {
        return true;
    }

    const std::string& command = tokens[0];
    if (command == "QUIT" && tokens.size() == 1) {
        return false;
    }

    std::string answer;
    if (command == "NEW") {
        answer = handleNew(tokens);
    } else if (command == "MOVE") {
        answer = handleMove(tokens);
    } else if (command == "GO") {
        answer = handleGo(tokens);
    } else if (command == "STATE") {
        answer = handleState(tokens);
    } else if (command == "QUIT") {
        answer = "ERROR usage: QUIT";
    } else {
        answer = "ERROR unknown command";
    }
    out << answer << '\n';
    return true;
}

std::string Protocol::handleNew(const std::vector<std::string>& tokens) {
    int rows = 0;
    int cols = 0;
    if (tokens.size() != 3 || !parseInt(tokens[1], rows) || !parseInt(tokens[2], cols)) {
        return "ERROR usage: NEW <rows> <cols>";
    }
    if (rows < 1 || rows > kMaxBoardSize || cols < 1 || cols > kMaxBoardSize) {
        return "ERROR board size must be between 1 and " + std::to_string(kMaxBoardSize);
    }
    board_ = Board(rows, cols);
    return "OK";
}

std::string Protocol::handleMove(const std::vector<std::string>& tokens) {
    Move move;
    if (tokens.size() != 4 || (tokens[1] != "H" && tokens[1] != "V")
        || !parseInt(tokens[2], move.row) || !parseInt(tokens[3], move.col)) {
        return "ERROR usage: MOVE <H|V> <row> <col>";
    }
    move.orientation = (tokens[1] == "H") ? Orientation::Horizontal : Orientation::Vertical;
    if (!board_.makeMove(move)) {
        return "ERROR illegal move";
    }
    return "OK";
}

std::string Protocol::handleGo(const std::vector<std::string>& tokens) const {
    int depth = 0;
    if (tokens.size() != 3 || tokens[1] != "DEPTH" || !parseInt(tokens[2], depth) || depth < 1) {
        return "ERROR usage: GO depth <d> (d >= 1)";
    }
    if (board_.isGameOver()) {
        return "ERROR game is over";
    }

    // Search on a copy so the real game cannot be changed by the search.
    Board search_board = board_;
    const Move move = search_(search_board, depth);
    if (!board_.isLegalMove(move)) {
        return "ERROR search returned an illegal move";
    }
    const char* const orientation = (move.orientation == Orientation::Horizontal) ? "H" : "V";
    return std::string("BESTMOVE ") + orientation + " " + std::to_string(move.row) + " "
         + std::to_string(move.col);
}

std::string Protocol::handleState(const std::vector<std::string>& tokens) const {
    if (tokens.size() != 1) {
        return "ERROR usage: STATE";
    }
    std::ostringstream answer;
    answer << "STATE score1 " << board_.score(1)
           << " score2 " << board_.score(2)
           << " turn " << board_.currentPlayer()
           << " gameover " << (board_.isGameOver() ? 1 : 0)
           << " winner " << board_.winner();
    return answer.str();
}

}  // namespace dots_line
