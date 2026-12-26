#ifndef DOTS_LINE_MOVE_H
#define DOTS_LINE_MOVE_H

#include <array>
#include <cstdint>
#include <string>
#include <utility>

namespace dots_line {

/**
 * @brief Orientation of an edge on the Dots and Lines grid.
 */
enum class Orientation : uint8_t {
    Horizontal = 0,
    Vertical = 1
};

/**
 * @brief Represents a single line (edge) drawn between two adjacent dots.
 *
 * For a board with R x C boxes (i.e. (R + 1) x (C + 1) dots):
 * - Horizontal moves: row in [0, R], col in [0, C - 1]
 * - Vertical moves:   row in [0, R - 1], col in [0, C]
 */
struct Move {
    Orientation orientation = Orientation::Horizontal;
    int row = 0;
    int col = 0;

    bool operator==(const Move& other) const {
        return orientation == other.orientation && row == other.row && col == other.col;
    }

    bool operator!=(const Move& other) const {
        return !(*this == other);
    }

    std::string toString() const {
        const char prefix = (orientation == Orientation::Horizontal) ? 'H' : 'V';
        return std::string(1, prefix) + "(" + std::to_string(row) + ", " + std::to_string(col) + ")";
    }
};

/**
 * @brief Snapshot of state changes caused by a single move, enabling O(1) undo.
 */
struct UndoInfo {
    Move move{};
    int previous_player = 1;
    int boxes_captured = 0;
    std::array<std::pair<int, int>, 2> captured_boxes{};
};

}  // namespace dots_line

#endif  // DOTS_LINE_MOVE_H
