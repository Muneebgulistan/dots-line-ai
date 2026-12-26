#ifndef DOTS_LINE_PROTOCOL_H
#define DOTS_LINE_PROTOCOL_H

#include "board.h"
#include "move.h"

#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

namespace dots_line {

/**
 * @brief Function that picks a move for board.currentPlayer().
 *
 * It is only called when at least one legal move exists. It receives a copy of
 * the game, so it may freely use makeMove / undoMove on the board.
 */
using SearchFunction = std::function<Move(Board& board, int depth)>;

/**
 * @brief Pick the move with the best evaluate() result, looking one move ahead.
 *
 * Placeholder until the Alpha-Beta search exists. The depth is ignored.
 */
Move chooseGreedyMove(Board& board, int depth);

/**
 * @brief Text protocol that lets a terminal user or the GUI drive the engine.
 *
 * Reads one command per line and answers each one with exactly one line.
 * See docs/evaluation_and_protocol.md for the command reference.
 */
class Protocol {
public:
    /// Largest accepted number of box rows or columns.
    static constexpr int kMaxBoardSize = 20;

    /**
     * @brief Start with an empty 3x3 board.
     * @param search Function used to answer GO.
     */
    explicit Protocol(SearchFunction search = chooseGreedyMove);

    /**
     * @brief Handle commands until QUIT or the end of the input.
     */
    void run(std::istream& in, std::ostream& out);

    /**
     * @brief Handle a single command line and write the answer to out.
     * @return false if the command was QUIT; true otherwise.
     */
    bool handleLine(const std::string& line, std::ostream& out);

    /**
     * @brief The game in its current state.
     */
    const Board& board() const { return board_; }

private:
    Board board_;
    SearchFunction search_;

    std::string handleNew(const std::vector<std::string>& tokens);
    std::string handleMove(const std::vector<std::string>& tokens);
    std::string handleGo(const std::vector<std::string>& tokens) const;
    std::string handleState(const std::vector<std::string>& tokens) const;
};

}  // namespace dots_line

#endif  // DOTS_LINE_PROTOCOL_H
