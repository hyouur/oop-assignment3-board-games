#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <vector>

// Misere Tic-Tac-Toe (لعبة رقم 5)
// زي XO العادية بالظبط بس بالعكس: اللي يكمّل 3 علامات بتوعه في خط واحد هو اللي بيخسر
// ولو البورد اتملى ومحدش عمل خط يبقى تعادل
class MisereBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

    bool has_line(char s) const;

public:
    MisereBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;

    // محتاجينهم عشان الـ Smart AI
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;
};

class MisereConsoleUI : public bgf::ConsoleUI<char> {
public:
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
