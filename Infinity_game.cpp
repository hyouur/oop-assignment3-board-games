#include "Infinity_game.h"
#include <cctype>
#include <iostream>
#include <limits>
#include <string>

// ==================== InfinityBoard ==================== //

InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityBoard::has_line(char s) const {
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
           (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = sym;
    history.push_back({ x, y });
    ++n_moves;

    if (has_line(sym)) {
        winner = sym;
    }
    else if (history.size() > MAX_MARKS) {
        std::pair<int, int> oldest = history.front();
        board[oldest.first][oldest.second] = BLANK;
        history.pop_front();
    }
    return true;
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return winner == player.get_symbol();
}

bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}

std::vector<std::vector<char>> InfinityBoard::get_display_matrix() const {
    std::vector<std::vector<char>> shown = board;

    if (winner == BLANK && history.size() == MAX_MARKS) {
        std::pair<int, int> oldest = history.front();
        char& cell = shown[oldest.first][oldest.second];
        cell = static_cast<char>(std::tolower(static_cast<unsigned char>(cell)));
    }
    return shown;
}

// ==================== InfinityConsoleUI ==================== // 

InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    display_message("A lowercase mark (x or o) will vanish after the next move.\n");

    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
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

        if (choice == 2) {
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        }
        return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
    };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}