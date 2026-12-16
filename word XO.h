#pragma once

#include "BoardGame_Framework.h"
#include <set>

class WordBoard : public bgf::Board<char> {
public:
    explicit WordBoard(const std::string& dictionary_file = "dic.txt");
    bool update_board(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char letter) const override;
    bool has_word() const;

private:
    std::shared_ptr<std::set<std::string>> words;
};

class WordSmartPlayer : public bgf::Player<char> {
public:
    WordSmartPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordRandomPlayer : public bgf::Player<char> {
public:
    WordRandomPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class WordUI : public bgf::ConsoleUI<char> {
public:
    WordUI();
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
