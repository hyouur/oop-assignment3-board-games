#include "5x5_game.h"
#include <algorithm>
#include <iostream>
#include <limits>

namespace {
std::array<std::shared_ptr<bgf::Player<char>>, 2> create_five_players() {
    int mode;
    std::cout << "\n1. Human vs Human\n2. Human vs Simple Computer\n3. Human vs Smart AI\nChoose mode: ";
    while (!(std::cin >> mode) || mode < 1 || mode > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Enter 1, 2, or 3: ";
    }
    std::string name;
    std::cout << "Your name (X): ";
    std::getline(std::cin >> std::ws, name);
    auto human = std::make_shared<bgf::Player<char>>(name, 'X', bgf::PlayerType::HUMAN);
    if (mode == 1) {
        std::cout << "Player O name: ";
        std::getline(std::cin >> std::ws, name);
        return {human, std::make_shared<bgf::Player<char>>(name, 'O', bgf::PlayerType::HUMAN)};
    }
    if (mode == 2)
        return {human, std::make_shared<bgf::RandomPlayer<char>>("Computer", 'O')};
    return {human, std::make_shared<FiveSmartPlayer>("Smart AI", 'O')};
}

int evaluate_five(const FiveBoard& board, char ai, char opponent) {
    if (board.get_n_moves() == 24)
        return 10000 * (board.score(ai) - board.score(opponent));
    const auto& cells = board.get_board_matrix();
    const int dr[] = {0, 1, 1, 1};
    const int dc[] = {1, 0, 1, -1};
    const int weight[] = {0, 1, 5, 30};
    int value = 0;
    for (int r = 0; r < 5; ++r) for (int c = 0; c < 5; ++c)
        for (int d = 0; d < 4; ++d) {
            int er = r + 2 * dr[d], ec = c + 2 * dc[d];
            if (er < 0 || er >= 5 || ec < 0 || ec >= 5) continue;
            int mine = 0, theirs = 0;
            for (int k = 0; k < 3; ++k) {
                char cell = cells[r + k * dr[d]][c + k * dc[d]];
                mine += cell == ai;
                theirs += cell == opponent;
            }
            if (!theirs) value += weight[mine];
            if (!mine) value -= weight[theirs];
        }
    return value;
}

int minimax_five(const FiveBoard& board, int depth, char turn, char ai, char opponent,
                 int alpha, int beta) {
    if (depth == 0 || board.get_n_moves() == 24)
        return evaluate_five(board, ai, opponent);
    bool maximizing = turn == ai;
    int best = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const auto& move : board.get_valid_moves(turn)) {
        FiveBoard next = board;
        next.update_board(move);
        int value = minimax_five(next, depth - 1, maximizing ? opponent : ai, ai, opponent, alpha, beta);
        if (maximizing) { best = std::max(best, value); alpha = std::max(alpha, best); }
        else { best = std::min(best, value); beta = std::min(beta, best); }
        if (beta <= alpha) break;
    }
    return best;
}
}

FiveBoard::FiveBoard() : bgf::Board<char>(5, 5, ' ') {}

bool FiveBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x(), col = move.get_y();
    if (!in_bounds(row, col) || board[row][col] != ' ' ||
        (move.get_symbol() != 'X' && move.get_symbol() != 'O')) return false;
    board[row][col] = move.get_symbol();
    ++n_moves;
    return true;
}

int FiveBoard::score(char symbol) const {
    const int dr[] = {0, 1, 1, 1}, dc[] = {1, 0, 1, -1};
    int count = 0;
    for (int r = 0; r < 5; ++r) for (int c = 0; c < 5; ++c)
        for (int d = 0; d < 4; ++d) {
            int er = r + 2 * dr[d], ec = c + 2 * dc[d];
            if (er < 0 || er >= 5 || ec < 0 || ec >= 5) continue;
            if (board[r][c] == symbol && board[r + dr[d]][c + dc[d]] == symbol &&
                board[er][ec] == symbol) ++count;
        }
    return count;
}

bool FiveBoard::is_win(const bgf::Player<char>& player) const {
    char other = player.get_symbol() == 'X' ? 'O' : 'X';
    return n_moves == 24 && score(player.get_symbol()) > score(other);
}
bool FiveBoard::is_lose(const bgf::Player<char>& player) const {
    char other = player.get_symbol() == 'X' ? 'O' : 'X';
    return n_moves == 24 && score(other) > score(player.get_symbol());
}
bool FiveBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 24 && score('X') == score('O');
}
std::vector<bgf::Move<char>> FiveBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 5; ++r) for (int c = 0; c < 5; ++c)
        if (board[r][c] == ' ') moves.emplace_back(r, c, symbol);
    return moves;
}

FiveSmartPlayer::FiveSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

std::optional<bgf::Move<char>> FiveSmartPlayer::choose_move() {
    auto board = dynamic_cast<const FiveBoard*>(get_board_ptr());
    if (!board) return std::nullopt;
    char opponent = symbol == 'X' ? 'O' : 'X';
    int best = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> choice;
    for (const auto& move : board->get_valid_moves(symbol)) {
        FiveBoard next = *board;
        next.update_board(move);
        int value = minimax_five(next, 3, opponent, symbol, opponent,
                                 std::numeric_limits<int>::min(), std::numeric_limits<int>::max());
        if (value > best) { best = value; choice = move; }
    }
    return choice;
}

FiveUI::FiveUI() : bgf::ConsoleUI<char>(3) {}
std::array<std::shared_ptr<bgf::Player<char>>, 2> FiveUI::setup_players() {
    return create_five_players();
}
std::optional<bgf::Move<char>> FiveUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    std::cout << player.get_name() << " (" << player.get_symbol() << "), row and column (0-4): ";
    while (!(std::cin >> row >> col) || row < 0 || row > 4 || col < 0 || col > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Enter row and column from 0 to 4: ";
    }
    return bgf::Move<char>(row, col, player.get_symbol());
}