#pragma once

#include "BoardGame_Framework.h"

class FiveBoard : public bgf::Board<char> {
public:
    FiveBoard();
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_lose(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    int score(char symbol) const;
};

class FiveSmartPlayer : public bgf::Player<char> {
public:
    FiveSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FiveUI : public bgf::ConsoleUI<char> {
public:
    FiveUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};