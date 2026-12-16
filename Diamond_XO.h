#pragma once

#include "BoardGame_Framework.h"
#include "Minimax_AI.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Diamond Tic-Tac-Toe (لعبة رقم 6)
// البورد 5x5 بس الخانات اللي بتتلعب بس هي اللي على شكل معيّن (diamond):
//
//         .
//       . . .
//     . . . . .
//       . . .
//         .
//
// تكسب لو عملت خط من 3 وخط من 4 في نفس الوقت، في اتجاهين مختلفين
// (ممكن يشتركوا في علامة واحدة)
class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char OUTSIDE = ' '; // خانة برا المعيّن، مينفعش تتلعب
    static constexpr char EMPTY = '.';   // خانة جوه المعيّن وفاضية
    static constexpr int CELLS = 13;     // عدد خانات المعيّن (1 + 3 + 5 + 3 + 1)

    bool in_diamond(int r, int c) const;
    bool has_line(char s, int len, int dr, int dc) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // محتاجينهم عشان الـ Smart AI
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

// Smart AI مخصوص لـ Diamond: نفس الـ Minimax بس بتقييم أذكى للبورد
// (من غيره الـ AI كان بيعرف يمنع الخسارة بس، ومش بيعرف يخطط للكسب)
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
