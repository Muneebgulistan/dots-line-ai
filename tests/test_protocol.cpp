#include "protocol.h"

#include <cassert>
#include <iostream>
#include <sstream>
#include <string>

using dots_line::Board;
using dots_line::Move;
using dots_line::Orientation;
using dots_line::Protocol;

namespace {

std::string ask(Protocol& protocol, const std::string& line) {
    std::ostringstream out;
    const bool keep_running = protocol.handleLine(line, out);
    assert(keep_running);
    (void)keep_running;
    return out.str();
}

bool isError(const std::string& answer) {
    return answer.rfind("ERROR ", 0) == 0 && answer.back() == '\n';
}

void testNew() {
    Protocol protocol;
    assert(ask(protocol, "NEW 2 4") == "OK\n");
    assert(protocol.board().boxRows() == 2);
    assert(protocol.board().boxCols() == 4);

    for (const char* line : {"NEW", "NEW 2", "NEW 2 3 4", "NEW a 2", "NEW 2x 2", "NEW 1.5 2",
                             "NEW 0 2", "NEW 2 -1", "NEW 21 2", "NEW 99999999999 2"}) {
        assert(isError(ask(protocol, line)));
    }
    // A rejected command leaves the game unchanged.
    assert(protocol.board().boxRows() == 2);
    assert(protocol.board().boxCols() == 4);
}

void testMoveAndState() {
    Protocol protocol;
    ask(protocol, "NEW 1 1");
    assert(ask(protocol, "STATE") == "STATE score1 0 score2 0 turn 1 gameover 0 winner 0\n");
    assert(ask(protocol, "MOVE H 0 0") == "OK\n");
    assert(ask(protocol, "STATE") == "STATE score1 0 score2 0 turn 2 gameover 0 winner 0\n");

    for (const char* line : {"MOVE", "MOVE H 0", "MOVE X 0 0", "MOVE H a 0", "MOVE H 0 0",
                             "MOVE H 2 0", "MOVE V 0 -1", "MOVE V 0 0 0"}) {
        assert(isError(ask(protocol, line)));
    }
    assert(protocol.board().edgesRemaining() == 3);

    assert(ask(protocol, "MOVE H 1 0") == "OK\n");
    assert(ask(protocol, "MOVE V 0 0") == "OK\n");
    assert(ask(protocol, "MOVE V 0 1") == "OK\n");
    assert(ask(protocol, "STATE") == "STATE score1 0 score2 1 turn 2 gameover 1 winner 2\n");
    assert(isError(ask(protocol, "GO depth 1")));
}

void testGoUsesSearchWithoutChangingTheGame() {
    int received_depth = 0;
    Protocol protocol([&received_depth](Board& board, int depth) {
        received_depth = depth;
        const Move move{Orientation::Vertical, 1, 2};
        board.makeMove(move);  // Deliberately not undone.
        return move;
    });
    ask(protocol, "NEW 2 2");
    assert(ask(protocol, "GO depth 4") == "BESTMOVE V 1 2\n");
    assert(received_depth == 4);
    assert(protocol.board().edgesRemaining() == 12);

    for (const char* line : {"GO", "GO depth", "GO depth x", "GO depth 0", "GO 4"}) {
        assert(isError(ask(protocol, line)));
    }

    Protocol broken([](Board&, int) { return Move{Orientation::Horizontal, 99, 99}; });
    assert(isError(ask(broken, "GO depth 1")));
}

void testDefaultSearchTakesBoxesAndAvoidsGivingThemAway() {
    Protocol protocol;
    ask(protocol, "NEW 2 2");
    ask(protocol, "MOVE H 0 0");
    ask(protocol, "MOVE H 1 0");

    // Box (0, 0) has two sides, so neither V(0, 0) nor V(0, 1) may be chosen.
    const std::string answer = ask(protocol, "GO depth 1");
    assert(answer.rfind("BESTMOVE ", 0) == 0);
    assert(answer != "BESTMOVE V 0 0\n");
    assert(answer != "BESTMOVE V 0 1\n");

    ask(protocol, "MOVE V 0 0");
    assert(ask(protocol, "GO depth 1") == "BESTMOVE V 0 1\n");
}

void testParsingDetails() {
    Protocol protocol;
    assert(ask(protocol, "").empty());
    assert(ask(protocol, "   ").empty());
    assert(ask(protocol, "  new 2   2\r") == "OK\n");  // Case, spacing and Windows line ends.
    assert(ask(protocol, "move v 0 0") == "OK\n");
    assert(isError(ask(protocol, "HELLO")));
    assert(isError(ask(protocol, "STATE now")));
    assert(isError(ask(protocol, "QUIT now")));
}

void testRunStopsAtQuitOrEndOfInput() {
    std::istringstream with_quit("NEW 1 1\nQUIT\nSTATE\n");
    std::ostringstream quit_out;
    Protocol first;
    first.run(with_quit, quit_out);
    assert(quit_out.str() == "OK\n");

    std::istringstream without_quit("NEW 1 1\nSTATE");
    std::ostringstream end_out;
    Protocol second;
    second.run(without_quit, end_out);
    assert(end_out.str() == "OK\nSTATE score1 0 score2 0 turn 1 gameover 0 winner 0\n");
}

void testDefaultSearchFinishesWholeGames() {
    for (int size = 1; size <= 4; ++size) {
        Protocol protocol;
        ask(protocol, "NEW " + std::to_string(size) + " " + std::to_string(size));
        while (!protocol.board().isGameOver()) {
            const std::string best = ask(protocol, "GO depth 1");
            assert(best.rfind("BESTMOVE ", 0) == 0);
            const std::string applied = ask(protocol, best.substr(4));  // "MOVE ..."
            assert(applied == "OK\n");
        }
        assert(protocol.board().score(1) + protocol.board().score(2) == size * size);
    }
}

}  // namespace

int main() {
    testNew();
    testMoveAndState();
    testGoUsesSearchWithoutChangingTheGame();
    testDefaultSearchTakesBoxesAndAvoidsGivingThemAway();
    testParsingDetails();
    testRunStopsAtQuitOrEndOfInput();
    testDefaultSearchFinishesWholeGames();

    std::cout << "All protocol tests passed!\n";
    return 0;
}
