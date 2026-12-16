#pragma once

#include "BoardGame_Framework.h"
#include "Minimax_AI.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Diamond tic tac toe - game 6
// بورد 5x5 بس بنلعب في شكل المعين بس (13 خانة)
// عشان تكسب لازم خط 3 + خط 4 في اتجاهين مختلفين
class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char OUTSIDE = ' '; // برا المعين
    static constexpr char EMPTY = '.'; // فاضية
    static constexpr int CELLS = 13;

    bool in_diamond(int r, int c) const;
    bool has_line(char s, int len, int dr, int dc) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // for the ai
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

// ai بتاع diamond بيعمل override لل evaluate بس
class DiamondAIPlayer : public MinimaxPlayer {
protected:
    int evaluate(const bgf::Board<char>& b) const override;

public:
    DiamondAIPlayer(std::string name, char symbol, int max_depth)
        : MinimaxPlayer(name, symbol, max_depth) {}
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
