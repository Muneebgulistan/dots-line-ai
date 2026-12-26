#include "board.h"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

using dots_line::Board;
using dots_line::Move;
using dots_line::Orientation;
using dots_line::UndoInfo;

namespace {

void testInitialStateAndDimensions() {
    Board b1(1, 1);
    assert(b1.boxRows() == 1);
    assert(b1.boxCols() == 1);
    assert(b1.totalEdges() == 4);
    assert(b1.edgesRemaining() == 4);
    assert(b1.currentPlayer() == 1);
    assert(b1.score(1) == 0);
    assert(b1.score(2) == 0);
    assert(!b1.isGameOver());
    assert(b1.winner() == 0);
    assert(b1.generateMoves().size() == 4);

    Board b2(2, 3);
    // Horizontal: (2+1)*3 = 9, Vertical: 2*(3+1) = 8 => 17
    assert(b2.totalEdges() == 17);
    assert(b2.generateMoves().size() == 17);

    bool threw = false;
    try {
        Board invalid(0, 3);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
}

void testMoveValidationAndUniqueness() {
    Board board(2, 2);
    const std::vector<Move> moves = board.generateMoves();
    assert(moves.size() == 12);

    std::set<std::string> unique;
    for (const Move& m : moves) {
        assert(board.isLegalMove(m));
        unique.insert(m.toString());
    }
    assert(unique.size() == 12);

    // Out-of-bounds checks
    assert(!board.isLegalMove({Orientation::Horizontal, -1, 0}));
    assert(!board.isLegalMove({Orientation::Horizontal, 3, 0}));
    assert(!board.isLegalMove({Orientation::Horizontal, 0, 2}));
    assert(!board.isLegalMove({Orientation::Vertical, 2, 0}));
    assert(!board.isLegalMove({Orientation::Vertical, 0, 3}));

    // Duplicate move rejection
    Move first{Orientation::Horizontal, 0, 0};
    assert(board.makeMove(first));
    assert(!board.isLegalMove(first));
    assert(!board.makeMove(first));
    assert(board.edgesRemaining() == 11);
    assert(board.generateMoves().size() == 11);
}

void testSingleBoxCaptureAndExtraTurn() {
    Board board(2, 2);
    assert(board.makeMove({Orientation::Horizontal, 0, 0}));  // P1 -> P2
    assert(board.currentPlayer() == 2);
    assert(board.makeMove({Orientation::Horizontal, 1, 0}));  // P2 -> P1
    assert(board.currentPlayer() == 1);
    assert(board.makeMove({Orientation::Vertical, 0, 0}));    // P1 -> P2
    assert(board.currentPlayer() == 2);
    assert(board.countBoxEdges(0, 0) == 3);

    // P2 completes box (0,0) and keeps turn
    UndoInfo undo;
    assert(board.makeMove({Orientation::Vertical, 0, 1}, undo));
    assert(undo.boxes_captured == 1);
    assert(board.boxOwner(0, 0) == 2);
    assert(board.score(1) == 0);
    assert(board.score(2) == 1);
    assert(board.currentPlayer() == 2);

    // Undo restores state completely
    board.undoMove(undo);
    assert(board.boxOwner(0, 0) == 0);
    assert(board.score(2) == 0);
    assert(board.currentPlayer() == 2);
    assert(board.edgesRemaining() == 9);
    assert(board.countBoxEdges(0, 0) == 3);
}

void testDoubleBoxCapture() {
    // 1x2 board: two boxes (0,0) and (0,1) share Vertical(0,1)
    Board board(1, 2);
    assert(board.makeMove({Orientation::Horizontal, 0, 0}));  // P1
    assert(board.makeMove({Orientation::Horizontal, 1, 0}));  // P2
    assert(board.makeMove({Orientation::Vertical, 0, 0}));    // P1
    assert(board.makeMove({Orientation::Horizontal, 0, 1}));  // P2
    assert(board.makeMove({Orientation::Horizontal, 1, 1}));  // P1
    assert(board.makeMove({Orientation::Vertical, 0, 2}));    // P2

    // Now P1 plays the shared middle edge V(0,1) and captures both boxes
    assert(board.currentPlayer() == 1);
    UndoInfo undo;
    assert(board.makeMove({Orientation::Vertical, 0, 1}, undo));
    assert(undo.boxes_captured == 2);
    assert(board.boxOwner(0, 0) == 1);
    assert(board.boxOwner(0, 1) == 1);
    assert(board.score(1) == 2);
    assert(board.score(2) == 0);
    assert(board.currentPlayer() == 1);
    assert(board.isGameOver());
    assert(board.winner() == 1);

    board.undoMove(undo);
    assert(!board.isGameOver());
    assert(board.score(1) == 0);
    assert(board.boxOwner(0, 0) == 0);
    assert(board.boxOwner(0, 1) == 0);
    assert(board.currentPlayer() == 1);
}

uint64_t exhaustivePerft(Board& board) {
    if (board.isGameOver()) {
        assert(board.edgesRemaining() == 0);
        assert(board.generateMoves().empty());
        assert(board.score(1) + board.score(2) == board.boxRows() * board.boxCols());
        return 1;
    }

    uint64_t leaves = 0;
    const std::vector<Move> moves = board.generateMoves();
    assert(static_cast<int>(moves.size()) == board.edgesRemaining());

    for (const Move& m : moves) {
        UndoInfo undo;
        const bool ok = board.makeMove(m, undo);
        assert(ok);
        leaves += exhaustivePerft(board);
        board.undoMove(undo);
    }
    return leaves;
}

void testExhaustivePerft2x1() {
    // 2x1 board has 7 edges => 7! = 5040 complete game sequences
    Board board(2, 1);
    const uint64_t leaves = exhaustivePerft(board);
    assert(leaves == 5040);
    assert(board.edgesRemaining() == 7);
    assert(board.score(1) == 0 && board.score(2) == 0);
    assert(board.currentPlayer() == 1);
}

}  // namespace

int main() {
    testInitialStateAndDimensions();
    testMoveValidationAndUniqueness();
    testSingleBoxCaptureAndExtraTurn();
    testDoubleBoxCapture();
    testExhaustivePerft2x1();

    std::cout << "All board and move generation tests passed!\n";
    return 0;
}
