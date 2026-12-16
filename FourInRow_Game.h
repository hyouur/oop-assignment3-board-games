#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// FourInRowBoard: the rules of Four-in-a-row on a 6 x 7 grid.
// Player 1 plays 'X', Player 2 plays 'O'.
// Row 0 is the TOP row, row 5 is the BOTTOM row.
// A piece can only be placed in the lowest free square of a column.
// The first player to get 4 marks in a row (horizontal, vertical or
// diagonal) wins. A full board with no winner is a draw.
// ---------------------------------------------------------------------------
class FourInRowBoard : public bgf::Board<char> {
private:
    // True when all 42 cells are filled.
    bool is_full() const;

public:
    static constexpr char BLANK = '.'; // symbol of an empty cell

    FourInRowBoard();

    // Required by the framework
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // Optional, used by the Random player and the Smart AI
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // True if this symbol has 4 marks in a row anywhere on the board.
    bool has_four(char symbol) const;

    // Lowest empty row in a column, or -1 if the column is full / invalid.
    int lowest_empty_row(int col) const;
};

// ---------------------------------------------------------------------------
// FourInRowMinimaxPlayer: Smart AI.
// Minimax with Alpha-Beta pruning, limited to a fixed depth, plus a simple
// scoring function for positions that are not finished yet.
// ---------------------------------------------------------------------------
class FourInRowMinimaxPlayer : public bgf::Player<char> {
private:
    // Valid moves of 'symbol', sorted so the center columns come first
    // (center moves are usually better, and it makes pruning faster).
    std::vector<bgf::Move<char>> ordered_moves(const FourInRowBoard& b, char symbol) const;

    // Guess how good an unfinished board is for 'me' (positive = good).
    int evaluate(const FourInRowBoard& b, char me) const;

    // Best value for 'me' looking 'depth' moves ahead, 'mover' plays now.
    int minimax(FourInRowBoard& b, int depth, int alpha, int beta,
                char mover, char me) const;

public:
    FourInRowMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ---------------------------------------------------------------------------
// FourInRowConsoleUI: terminal input/output for Four-in-a-row.
// The human only types a column number; the row is found automatically.
// ---------------------------------------------------------------------------
class FourInRowConsoleUI : public bgf::ConsoleUI<char> {
private:
    const FourInRowBoard* board; // read-only, used to find the lowest free row

public:
    explicit FourInRowConsoleUI(const FourInRowBoard* b);

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
