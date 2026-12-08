#ifndef CPU_HPP
#define CPU_HPP

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>
using namespace std;

class NumericalBoard : public bgf::Board<int> {
    private:
        array<bool, 10> used{}; // used[n] is true when number n is already on the board
        int winner = 0;              // 0 = nobody yet, 1 = Player 1 won, 2 = Player 2 won

        // Do the 3 given cells all have numbers, and add up to 15?
        bool line_is_15(int r1, int c1, int r2, int c2, int r3, int c3) const;

    public:
        static constexpr int BLANK = 0; // an empty cell holds 0

        NumericalBoard();

        bool update_board(const bgf::Move<int>& move) override;
        bool is_win(const bgf::Player<int>& player) const override;
        bool is_draw(const bgf::Player<int>& player) const override;

        // Lets the framework's RandomPlayer work for this game
        vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
    public:
        array<shared_ptr<bgf::Player<int>>, 2> setup_players() override;
        optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};

#endif