#include "board.h"

#include <ostream>
#include <sstream>
#include <stdexcept>

namespace dots_line {

Board::Board(int box_rows, int box_cols)
    : rows_(box_rows), cols_(box_cols) {
    if (rows_ < 1 || cols_ < 1) {
        throw std::invalid_argument("Board dimensions must be at least 1x1 boxes.");
    }
    reset();
}

void Board::reset() {
    current_player_ = 1;
    edges_remaining_ = totalEdges();
    scores_ = {0, 0};

    horizontal_.assign(rows_ + 1, std::vector<uint8_t>(cols_, 0));
    vertical_.assign(rows_, std::vector<uint8_t>(cols_ + 1, 0));
    boxes_.assign(rows_, std::vector<uint8_t>(cols_, 0));
}

int Board::score(int player) const {
    if (player != 1 && player != 2) {
        throw std::invalid_argument("Player must be 1 or 2.");
    }
    return scores_[player - 1];
}

int Board::winner() const {
    if (!isGameOver()) {
        return 0;
    }
    if (scores_[0] > scores_[1]) {
        return 1;
    }
    if (scores_[1] > scores_[0]) {
        return 2;
    }
    return 0;
}

bool Board::hasHorizontalEdge(int r, int c) const {
    if (r < 0 || r > rows_ || c < 0 || c >= cols_) {
        throw std::out_of_range("Horizontal edge coordinates out of range.");
    }
    return horizontal_[r][c] != 0;
}

bool Board::hasVerticalEdge(int r, int c) const {
    if (r < 0 || r >= rows_ || c < 0 || c > cols_) {
        throw std::out_of_range("Vertical edge coordinates out of range.");
    }
    return vertical_[r][c] != 0;
}

int Board::boxOwner(int r, int c) const {
    if (r < 0 || r >= rows_ || c < 0 || c >= cols_) {
        throw std::out_of_range("Box coordinates out of range.");
    }
    return static_cast<int>(boxes_[r][c]);
}

int Board::countBoxEdges(int r, int c) const {
    if (r < 0 || r >= rows_ || c < 0 || c >= cols_) {
        throw std::out_of_range("Box coordinates out of range.");
    }
    return static_cast<int>(horizontal_[r][c])
         + static_cast<int>(horizontal_[r + 1][c])
         + static_cast<int>(vertical_[r][c])
         + static_cast<int>(vertical_[r][c + 1]);
}

bool Board::isLegalMove(const Move& move) const {
    if (move.orientation == Orientation::Horizontal) {
        if (move.row < 0 || move.row > rows_ || move.col < 0 || move.col >= cols_) {
            return false;
        }
        return horizontal_[move.row][move.col] == 0;
    }
    if (move.row < 0 || move.row >= rows_ || move.col < 0 || move.col > cols_) {
        return false;
    }
    return vertical_[move.row][move.col] == 0;
}

std::vector<Move> Board::generateMoves() const {
    std::vector<Move> moves;
    moves.reserve(static_cast<size_t>(edges_remaining_));

    for (int r = 0; r <= rows_; ++r) {
        for (int c = 0; c < cols_; ++c) {
            if (horizontal_[r][c] == 0) {
                moves.push_back(Move{Orientation::Horizontal, r, c});
            }
        }
    }

    for (int r = 0; r < rows_; ++r) {
        for (int c = 0; c <= cols_; ++c) {
            if (vertical_[r][c] == 0) {
                moves.push_back(Move{Orientation::Vertical, r, c});
            }
        }
    }

    return moves;
}

bool Board::isBoxComplete(int r, int c) const {
    return horizontal_[r][c] != 0
        && horizontal_[r + 1][c] != 0
        && vertical_[r][c] != 0
        && vertical_[r][c + 1] != 0;
}

void Board::checkAndClaimBox(int r, int c, UndoInfo& undo) {
    if (boxes_[r][c] == 0 && isBoxComplete(r, c)) {
        boxes_[r][c] = static_cast<uint8_t>(current_player_);
        scores_[current_player_ - 1] += 1;
        undo.captured_boxes[undo.boxes_captured] = {r, c};
        undo.boxes_captured += 1;
    }
}

bool Board::makeMove(const Move& move, UndoInfo& undo) {
    if (!isLegalMove(move)) {
        return false;
    }

    undo.move = move;
    undo.previous_player = current_player_;
    undo.boxes_captured = 0;

    if (move.orientation == Orientation::Horizontal) {
        horizontal_[move.row][move.col] = 1;
        if (move.row > 0) {
            checkAndClaimBox(move.row - 1, move.col, undo);
        }
        if (move.row < rows_) {
            checkAndClaimBox(move.row, move.col, undo);
        }
    } else {
        vertical_[move.row][move.col] = 1;
        if (move.col > 0) {
            checkAndClaimBox(move.row, move.col - 1, undo);
        }
        if (move.col < cols_) {
            checkAndClaimBox(move.row, move.col, undo);
        }
    }

    edges_remaining_ -= 1;

    // Player keeps turn if they completed at least one box; otherwise switch.
    if (undo.boxes_captured == 0) {
        current_player_ = (current_player_ == 1) ? 2 : 1;
    }

    return true;
}

bool Board::makeMove(const Move& move) {
    UndoInfo undo;
    return makeMove(move, undo);
}

void Board::undoMove(const UndoInfo& undo) {
    const Move& move = undo.move;
    if (move.orientation == Orientation::Horizontal) {
        horizontal_[move.row][move.col] = 0;
    } else {
        vertical_[move.row][move.col] = 0;
    }

    for (int i = 0; i < undo.boxes_captured; ++i) {
        const auto [r, c] = undo.captured_boxes[i];
        boxes_[r][c] = 0;
        scores_[undo.previous_player - 1] -= 1;
    }

    edges_remaining_ += 1;
    current_player_ = undo.previous_player;
}

std::string Board::toString() const {
    std::ostringstream oss;
    print(oss);
    return oss.str();
}

void Board::print(std::ostream& os) const {
    for (int r = 0; r <= rows_; ++r) {
        // Dot & horizontal edge row
        for (int c = 0; c < cols_; ++c) {
            os << '+';
            os << (horizontal_[r][c] ? "---" : "   ");
        }
        os << "+\n";

        // Vertical edge & box owner row
        if (r < rows_) {
            for (int c = 0; c <= cols_; ++c) {
                os << (vertical_[r][c] ? '|' : ' ');
                if (c < cols_) {
                    if (boxes_[r][c] == 0) {
                        os << "   ";
                    } else {
                        os << ' ' << static_cast<int>(boxes_[r][c]) << ' ';
                    }
                }
            }
            os << '\n';
        }
    }
}

}  // namespace dots_line
