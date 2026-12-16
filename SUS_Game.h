#pragma once

#include "BoardGame_Framework.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// ---------------------------------------------------------------------------
// SUSBoard: the rules of SUS on a 3x3 grid.
// Player 1 always plays 'S', Player 2 always plays 'U'.
// Every "S-U-S" line created by a move gives that player 1 point.
// The game ends when the board is full; the higher score wins.
// ---------------------------------------------------------------------------
class SUSBoard : public bgf::Board<char> {
private:
    int score_S = 0; // points of the player who plays 'S'
    int score_U = 0; // points of the player who plays 'U'

    // Counts the S-U-S lines that pass through cell (x, y) right now.
    int count_sus_through(int x, int y) const;

    // True when all 9 cells are filled.
    bool is_full() const;

public:
    static constexpr char BLANK = '.'; // symbol of an empty cell

    SUSBoard();

    // Required by the framework
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    // Optional, used by the Random player and the Smart AI
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // Score of the player who uses this symbol ('S' or 'U')
    int get_score(char symbol) const;
};

// ---------------------------------------------------------------------------
// SUSMinimaxPlayer: Smart AI. Tries every future move with Minimax and
// picks the one that gives the best final score difference.
// ---------------------------------------------------------------------------
class SUSMinimaxPlayer : public bgf::Player<char> {
private:
    // Returns the best final value (my score - opponent score) for 'me',
    // assuming 'mover' plays now and both sides play perfectly.
    int minimax(SUSBoard& b, char mover, char me) const;

public:
    SUSMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// ---------------------------------------------------------------------------
// SUSConsoleUI: terminal input/output for SUS.
// ---------------------------------------------------------------------------
class SUSConsoleUI : public bgf::ConsoleUI<char> {
private:
    const SUSBoard* board; // read-only, only used to print the scores

public:
    explicit SUSConsoleUI(const SUSBoard* b);

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
