#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
    private:
        std::array<bool, 10> used{}; 
        int winner = 0;              

        bool line_is_15(int r1, int c1, int r2, int c2, int r3, int c3) const;

    public:
        static constexpr int BLANK = 0; // an empty cell holds 0

        NumericalBoard();

        bool update_board(const bgf::Move<int>& move) override;
        bool is_win(const bgf::Player<int>& player) const override;
        bool is_draw(const bgf::Player<int>& player) const override;

        std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
    public:
        void display_board_matrix(const std::vector<std::vector<int>>& matrix) const override;
        std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;
        std::optional<bgf::Move<int>> get_human_move(const bgf::Player<int>& player) override;
};