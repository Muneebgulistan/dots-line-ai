#ifndef DOTS_LINE_BOARD_H
#define DOTS_LINE_BOARD_H

#include "move.h"

#include <array>
#include <cstdint>
#include <iosfwd>
#include <string>
#include <vector>

namespace dots_line {

/**
 * @brief Matrix-based board representation for Dots and Lines (Dots and Boxes).
 *
 * Uses separate 2D matrices for horizontal edges, vertical edges, and box owners.
 * Designed for clarity and fast O(1) makeMove / undoMove during AI tree search.
 */
class Board {
public:
    /**
     * @brief Construct a board with box_rows x box_cols boxes.
     * @throws std::invalid_argument if box_rows < 1 or box_cols < 1.
     */
    explicit Board(int box_rows = 3, int box_cols = 3);

    /**
     * @brief Reset the board to an empty starting state.
     */
    void reset();

    int boxRows() const { return rows_; }
    int boxCols() const { return cols_; }
    int totalEdges() const { return (rows_ + 1) * cols_ + rows_ * (cols_ + 1); }
    int edgesRemaining() const { return edges_remaining_; }
    int currentPlayer() const { return current_player_; }

    /**
     * @brief Get the score for player 1 or player 2.
     */
    int score(int player) const;

    bool isGameOver() const { return edges_remaining_ == 0; }

    /**
     * @brief Return winning player (1 or 2), or 0 if game is not over or is a tie.
     */
    int winner() const;

    bool hasHorizontalEdge(int r, int c) const;
    bool hasVerticalEdge(int r, int c) const;
    int boxOwner(int r, int c) const;

    /**
     * @brief Count how many of the 4 sides of box (r, c) are currently drawn (0..4).
     */
    int countBoxEdges(int r, int c) const;

    /**
     * @brief Check whether a move is within bounds and not yet played.
     */
    bool isLegalMove(const Move& move) const;

    /**
     * @brief Generate all legal (unplayed) moves in deterministic order
     *        (all horizontal edges row-major, then all vertical edges row-major).
     */
    std::vector<Move> generateMoves() const;

    /**
     * @brief Apply a move to the board and record undo information.
     * @return true if the move was legal and applied; false otherwise.
     */
    bool makeMove(const Move& move, UndoInfo& undo);

    /**
     * @brief Convenience overload when undo information is not needed.
     */
    bool makeMove(const Move& move);

    /**
     * @brief Revert a move previously applied with makeMove.
     */
    void undoMove(const UndoInfo& undo);

    /**
     * @brief Render an ASCII representation of the current board.
     */
    std::string toString() const;
    void print(std::ostream& os) const;

private:
    int rows_;
    int cols_;
    int current_player_;
    int edges_remaining_;
    std::array<int, 2> scores_{};

    // Matrix representation:
    // horizontal_: (rows_ + 1) x cols_
    // vertical_:   rows_ x (cols_ + 1)
    // boxes_:      rows_ x cols_ (0 = unclaimed, 1 = Player 1, 2 = Player 2)
    std::vector<std::vector<uint8_t>> horizontal_;
    std::vector<std::vector<uint8_t>> vertical_;
    std::vector<std::vector<uint8_t>> boxes_;

    bool isBoxComplete(int r, int c) const;
    void checkAndClaimBox(int r, int c, UndoInfo& undo);
};

}  // namespace dots_line

#endif  // DOTS_LINE_BOARD_H
