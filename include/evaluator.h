#ifndef DOTS_LINE_EVALUATOR_H
#define DOTS_LINE_EVALUATOR_H

#include "board.h"

namespace dots_line {

/// Value of one captured box.
constexpr int kBoxWeight = 100;

/// Value of one box that is expected to be captured soon. It is lower than
/// kBoxWeight so that really taking a box always beats only being able to.
constexpr int kPendingBoxWeight = 50;

/**
 * @brief Summary of the chains on a board.
 *
 * A chain is a group of unclaimed boxes that each have 2 or 3 sides drawn and
 * are connected through undrawn edges.
 */
struct ChainInfo {
    /// Boxes the player to move can capture right now, one after another.
    /// These are the boxes of every chain that contains a 3-sided box.
    int capturable_boxes = 0;

    /// Length of the shortest chain without a 3-sided box (0 if there is none).
    int shortest_closed_chain = 0;
};

/**
 * @brief Find the chains on the board and summarize them.
 */
ChainInfo analyzeChains(const Board& board);

/**
 * @brief Check whether a move exists that neither captures a box nor creates a
 *        3-sided box for the opponent.
 */
bool hasSafeMove(const Board& board);

/**
 * @brief Static evaluation of a position from ai_player's point of view.
 *
 * Positive values are good for ai_player, negative values are good for the
 * opponent. evaluate(board, 1) == -evaluate(board, 2) for every position.
 *
 * @throws std::invalid_argument if ai_player is not 1 or 2.
 */
int evaluate(const Board& board, int ai_player);

}  // namespace dots_line

#endif  // DOTS_LINE_EVALUATOR_H
