#pragma once

#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// Board
class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr int MAX_MOVES = 60; // draw after this many moves (game can go on forever)

    bool has_three(char s) const;

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

// Smart AI 
// Minimax with alpha-beta pruning
class FourByFourMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 5; // how many moves ahead the AI thinks

    char opponent_symbol() const;

    int evaluate(const bgf::Board<char>& b) const;

    int minimax(bgf::Board<char>& b, int depth, bool my_turn, int alpha, int beta) const;

public:
    FourByFourMinimaxPlayer(std::string name, char symbol);

    std::optional<bgf::Move<char>> choose_move() override;
};

// Console UI
class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
private:
    std::shared_ptr<bgf::Player<char>> make_player(const std::string& label, char symbol);

public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};