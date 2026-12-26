#include "evaluator.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

namespace dots_line {

ChainInfo analyzeChains(const Board& board) {
    const int rows = board.boxRows();
    const int cols = board.boxCols();
    const auto index = [cols](int r, int c) {
        return static_cast<std::size_t>(r) * static_cast<std::size_t>(cols)
             + static_cast<std::size_t>(c);
    };

    ChainInfo info;
    std::vector<uint8_t> visited(index(rows, 0), 0);
    std::vector<std::pair<int, int>> pending;

    // Queue a box once, and only if it can be part of a chain.
    const auto visit = [&](int r, int c) {
        if (r < 0 || r >= rows || c < 0 || c >= cols || visited[index(r, c)] != 0) {
            return;
        }
        const int edges = board.countBoxEdges(r, c);
        if (edges == 2 || edges == 3) {
            visited[index(r, c)] = 1;
            pending.emplace_back(r, c);
        }
    };

    for (int start_row = 0; start_row < rows; ++start_row) {
        for (int start_col = 0; start_col < cols; ++start_col) {
            visit(start_row, start_col);

            int length = 0;
            bool has_three_sided_box = false;
            while (!pending.empty()) {
                const auto [r, c] = pending.back();
                pending.pop_back();
                ++length;
                if (board.countBoxEdges(r, c) == 3) {
                    has_three_sided_box = true;
                }

                // Two neighbours are connected when their shared edge is undrawn.
                if (!board.hasHorizontalEdge(r, c)) {
                    visit(r - 1, c);
                }
                if (!board.hasHorizontalEdge(r + 1, c)) {
                    visit(r + 1, c);
                }
                if (!board.hasVerticalEdge(r, c)) {
                    visit(r, c - 1);
                }
                if (!board.hasVerticalEdge(r, c + 1)) {
                    visit(r, c + 1);
                }
            }

            if (length == 0) {
                continue;
            }
            if (has_three_sided_box) {
                info.capturable_boxes += length;
            } else if (info.shortest_closed_chain == 0) {
                info.shortest_closed_chain = length;
            } else {
                info.shortest_closed_chain = std::min(info.shortest_closed_chain, length);
            }
        }
    }
    return info;
}

bool hasSafeMove(const Board& board) {
    const int rows = board.boxRows();
    const int cols = board.boxCols();

    // Drawing one more side is harmless if the box has at most one side so far.
    // Positions outside the grid have no box, so they are harmless too.
    const auto stays_safe = [&](int r, int c) {
        return r < 0 || r >= rows || c < 0 || c >= cols || board.countBoxEdges(r, c) < 2;
    };

    for (int r = 0; r <= rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            if (!board.hasHorizontalEdge(r, c) && stays_safe(r - 1, c) && stays_safe(r, c)) {
                return true;
            }
        }
    }
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c <= cols; ++c) {
            if (!board.hasVerticalEdge(r, c) && stays_safe(r, c - 1) && stays_safe(r, c)) {
                return true;
            }
        }
    }
    return false;
}

int evaluate(const Board& board, int ai_player) {
    const int ai_score = board.score(ai_player);  // Throws for an invalid player.
    const int opponent_score = board.score(3 - ai_player);

    // Boxes the player to move is about to win (positive) or give away (negative).
    const ChainInfo chains = analyzeChains(board);
    int pending_boxes = chains.capturable_boxes;
    if (pending_boxes == 0 && !hasSafeMove(board)) {
        // Every move opens a chain, so the best option is the shortest one.
        pending_boxes = -chains.shortest_closed_chain;
    }

    // The turn does not always alternate, so ask the board who moves next.
    const int turn_sign = (board.currentPlayer() == ai_player) ? 1 : -1;
    return kBoxWeight * (ai_score - opponent_score)
         + kPendingBoxWeight * turn_sign * pending_boxes;
}

}  // namespace dots_line
