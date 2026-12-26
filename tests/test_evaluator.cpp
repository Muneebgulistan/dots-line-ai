#include "evaluator.h"

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <vector>

using dots_line::analyzeChains;
using dots_line::Board;
using dots_line::ChainInfo;
using dots_line::evaluate;
using dots_line::hasSafeMove;
using dots_line::kBoxWeight;
using dots_line::kPendingBoxWeight;
using dots_line::Move;
using dots_line::Orientation;
using dots_line::UndoInfo;

namespace {

constexpr Orientation H = Orientation::Horizontal;
constexpr Orientation V = Orientation::Vertical;

void playAll(Board& board, const std::vector<Move>& moves) {
    for (const Move& move : moves) {
        const bool ok = board.makeMove(move);
        assert(ok);
        (void)ok;
    }
}

void testEmptyBoardIsEven() {
    const Board board(3, 3);
    assert(evaluate(board, 1) == 0);
    assert(evaluate(board, 2) == 0);
    assert(hasSafeMove(board));

    const ChainInfo chains = analyzeChains(board);
    assert(chains.capturable_boxes == 0);
    assert(chains.shortest_closed_chain == 0);
}

void testInvalidPlayerThrows() {
    const Board board(1, 1);
    for (const int player : {0, 3}) {
        bool threw = false;
        try {
            evaluate(board, player);
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);
    }
}

void testThreeSidedBoxHelpsPlayerToMove() {
    Board board(2, 2);
    playAll(board, {{H, 0, 0}, {H, 1, 0}, {V, 0, 0}});
    assert(board.countBoxEdges(0, 0) == 3);
    assert(board.currentPlayer() == 2);
    assert(evaluate(board, 2) == kPendingBoxWeight);
    assert(evaluate(board, 1) == -kPendingBoxWeight);

    // Taking the box is worth more than only being able to take it.
    playAll(board, {{V, 0, 1}});
    assert(board.score(2) == 1);
    assert(evaluate(board, 2) == kBoxWeight);
}

void testOpenChainCountsEveryBox() {
    // 1x3 corridor closed on the left: all three boxes can be taken in a row.
    Board board(1, 3);
    playAll(board, {{H, 0, 0}, {H, 1, 0}, {H, 0, 1}, {H, 1, 1}, {H, 0, 2}, {H, 1, 2}, {V, 0, 0}});
    const ChainInfo chains = analyzeChains(board);
    assert(chains.capturable_boxes == 3);
    assert(chains.shortest_closed_chain == 0);
    assert(board.currentPlayer() == 2);
    assert(evaluate(board, 2) == 3 * kPendingBoxWeight);
}

void testForcedToOpenShortestChain() {
    // A wall between the rows leaves three separate chains:
    //
    //   +---+---+---+
    //                      chain of 3
    //   +---+---+---+
    //   |       |   |      chain of 2, and a 3-sided box
    //
    Board board(2, 3);
    playAll(board, {{H, 0, 0}, {H, 0, 1}, {H, 0, 2}, {H, 1, 0}, {H, 1, 1}, {H, 1, 2},
                    {V, 1, 0}, {V, 1, 2}, {V, 1, 3}});
    ChainInfo chains = analyzeChains(board);
    assert(chains.capturable_boxes == 1);
    assert(chains.shortest_closed_chain == 2);

    // Player 2 takes the 3-sided box, keeps the turn and must now open a chain.
    assert(board.currentPlayer() == 2);
    playAll(board, {{H, 2, 2}});
    assert(board.currentPlayer() == 2);
    assert(!hasSafeMove(board));
    chains = analyzeChains(board);
    assert(chains.capturable_boxes == 0);
    assert(chains.shortest_closed_chain == 2);
    assert(evaluate(board, 2) == kBoxWeight - 2 * kPendingBoxWeight);
}

void testSymmetryAndTerminalScoreInEveryPosition(Board& board) {
    assert(evaluate(board, 1) == -evaluate(board, 2));
    if (board.isGameOver()) {
        assert(evaluate(board, 1) == kBoxWeight * (board.score(1) - board.score(2)));
        return;
    }
    for (const Move& move : board.generateMoves()) {
        UndoInfo undo;
        board.makeMove(move, undo);
        testSymmetryAndTerminalScoreInEveryPosition(board);
        board.undoMove(undo);
    }
}

}  // namespace

int main() {
    testEmptyBoardIsEven();
    testInvalidPlayerThrows();
    testThreeSidedBoxHelpsPlayerToMove();
    testOpenChainCountsEveryBox();
    testForcedToOpenShortestChain();

    Board board(1, 2);
    testSymmetryAndTerminalScoreInEveryPosition(board);

    std::cout << "All evaluator tests passed!\n";
    return 0;
}
