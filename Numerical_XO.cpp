#include "Numerical_XO.h"
#include <iostream>
#include <limits>
#include <iomanip>
#include <string>


NumericalBoard::NumericalBoard() : bgf::Board<int>(3, 3, BLANK) {}

bool NumericalBoard::line_is_15(int r1, int c1, int r2, int c2, int r3, int c3) const {
    int a = board[r1][c1];
    int b = board[r2][c2];
    int c = board[r3][c3];
    return a != BLANK && b != BLANK && c != BLANK && a + b + c == 15;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();       // row
    int y = move.get_y();       // column
    int n = move.get_symbol();  // value

    if (!in_bounds(x, y)) return false;      // outside the grid
    if (board[x][y] != BLANK) return false;  // cell already has a number
    if (n < 1 || n > 9) return false;        // only numbers 1 to 9
    if (used[n]) return false;               // each number can be used once

    bool odd_turn = (n_moves % 2 == 0);
    bool odd_number = (n % 2 == 1);
    if (odd_turn != odd_number) return false;

    board[x][y] = n;
    used[n] = true;
    ++n_moves;

    bool found = false;
    for (int i = 0; i < 3; ++i) {
        if (line_is_15(i, 0, i, 1, i, 2)) found = true; // row i
        if (line_is_15(0, i, 1, i, 2, i)) found = true; // column i
    }
    if (line_is_15(0, 0, 1, 1, 2, 2)) found = true;     // main diagonal
    if (line_is_15(0, 2, 1, 1, 2, 0)) found = true;     // other diagonal

    if (found) {
        if (odd_number) winner = 1; // odd numbers belong to Player 1
        else            winner = 2; // even numbers belong to Player 2
    }
    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    if (winner == 0) return false;
    int player_number = (player.get_symbol() % 2 == 1) ? 1 : 2;
    return winner == player_number;
}

bool NumericalBoard::is_draw(const bgf::Player<int>&) const {
    return n_moves == 9 && winner == 0;
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (board[i][j] != BLANK) continue;          // skip filled cells
            for (int n = 1; n <= 9; ++n) {
                bool same_kind = (n % 2 == symbol % 2);  // odd with odd, even with even
                if (same_kind && !used[n])
                    moves.emplace_back(i, j, n);
            }
        }
    }
    return moves;
}


std::array<std::shared_ptr<bgf::Player<int>>, 2> NumericalConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<int>>, 2> players;
    const int symbols[2] = { 1, 2 };                 // Player 1 = odd, Player 2 = even
    const std::string kinds[2] = { "odd", "even" };

    for (int i = 0; i < 2; ++i) {
        std::string label = "Player " + std::to_string(i + 1) + " (" + kinds[i] + " numbers)";
        std::string name = prompt_player_name(label);

        std::cout << "Choose " << label << " type:\n"
                  << "1. Human\n"
                  << "2. Random Computer\n> ";
        int choice = 0;
        while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Enter 1 or 2: ";
        }

        if (choice == 1)
            players[i] = std::make_shared<bgf::Player<int>>(name, symbols[i], bgf::PlayerType::HUMAN);
        else
            players[i] = std::make_shared<bgf::RandomPlayer<int>>(name, symbols[i]);
    }
    return players;
}

std::optional<bgf::Move<int>> NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {
    int number, row, col;
    std::cout << player.get_name() << " enter: number row column (example: 5 1 1): ";

    if (!(std::cin >> number >> row >> col)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<int>(row, col, number);
}

void NumericalConsoleUI::display_board_matrix(const std::vector<std::vector<int>>& matrix) const {
    const std::string line = "   " + std::string(15, '-') + "\n";
    std::cout << "\n      0    1    2\n" << line;
    for (int i = 0; i < static_cast<int>(matrix.size()); ++i) {
        std::cout << std::setw(2) << i << " |";
        for (int value : matrix[i]) {
            std::string text = (value == NumericalBoard::BLANK) ? " " : std::to_string(value);
            std::cout << std::setw(3) << text << " |";
        }
        std::cout << "\n" << line;
    }
    std::cout << std::endl;
}