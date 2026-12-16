#include "Word_game.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <limits>

namespace {
std::array<std::shared_ptr<bgf::Player<char>>, 2> create_word_players() {
    int mode;
    std::cout << "\n1. Human vs Human\n2. Human vs Simple Computer\n3. Human vs Smart AI\nChoose mode: ";
    while (!(std::cin >> mode) || mode < 1 || mode > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Enter 1, 2, or 3: ";
    }
    std::string name;
    std::cout << "Your name: ";
    std::getline(std::cin >> std::ws, name);
    auto human = std::make_shared<bgf::Player<char>>(name, 'X', bgf::PlayerType::HUMAN);
    if (mode == 1) {
        std::cout << "Player O name: ";
        std::getline(std::cin >> std::ws, name);
        return {human, std::make_shared<bgf::Player<char>>(name, 'O', bgf::PlayerType::HUMAN)};
    }
    if (mode == 2)
        return {human, std::make_shared<WordRandomPlayer>("Computer", 'O')};
    return {human, std::make_shared<WordSmartPlayer>("Smart AI", 'O')};
}

std::vector<bgf::Move<char>> all_letter_moves(const WordBoard& board) {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c)
        if (board.get_cell(r, c) == ' ')
            for (char letter = 'A'; letter <= 'Z'; ++letter)
                moves.emplace_back(r, c, letter);
    return moves;
}

// At this search depth, a move scores as a win, an immediate loss, or a safe move.
int minimax_word(const WordBoard& board, int depth, bool maximizing, int alpha, int beta) {
    if (depth == 0) return 0;
    auto moves = all_letter_moves(board);
    if (moves.empty()) return 0;
    int best = maximizing ? -1000 : 1000;
    for (const auto& move : moves) {
        WordBoard next = board;
        next.update_board(move);
        int value;
        if (next.has_word()) value = maximizing ? 100 : -100;
        else value = minimax_word(next, depth - 1, !maximizing, alpha, beta);
        if (maximizing) { best = std::max(best, value); alpha = std::max(alpha, best); }
        else { best = std::min(best, value); beta = std::min(beta, best); }
        if (beta <= alpha) break;
    }
    return best;
}
}

WordBoard::WordBoard(const std::string& dictionary_file)
    : bgf::Board<char>(3, 3, ' '), words(std::make_shared<std::set<std::string>>()) {
    std::ifstream file(dictionary_file);
    std::string word;
    while (file >> word) {
        if (word.size() != 3) continue;
        for (char& letter : word)
            letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
        words->insert(word);
    }
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x(), col = move.get_y();
    char letter = move.get_symbol();
    if (!in_bounds(row, col) || board[row][col] != ' ' ||
        !std::isalpha(static_cast<unsigned char>(letter))) return false;
    board[row][col] = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
    ++n_moves;
    return true;
}

bool WordBoard::has_word() const {
    const int dr[] = {0, 1, 1, 1};
    const int dc[] = {1, 0, 1, -1};
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c)
        for (int d = 0; d < 4; ++d) {
            int end_r = r + 2 * dr[d], end_c = c + 2 * dc[d];
            if (!in_bounds(end_r, end_c)) continue;
            std::string candidate;
            for (int k = 0; k < 3; ++k)
                candidate += board[r + k * dr[d]][c + k * dc[d]];
            if (words->count(candidate)) return true;
        }
    return false;
}

bool WordBoard::is_win(const bgf::Player<char>&) const { return has_word(); }
bool WordBoard::is_draw(const bgf::Player<char>&) const { return n_moves == 9 && !has_word(); }

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char letter) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 3; ++c)
        if (board[r][c] == ' ') moves.emplace_back(r, c, letter);
    return moves;
}

WordSmartPlayer::WordSmartPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

std::optional<bgf::Move<char>> WordSmartPlayer::choose_move() {
    auto board = dynamic_cast<const WordBoard*>(get_board_ptr());
    if (!board) return std::nullopt;
    auto moves = all_letter_moves(*board);
    if (moves.empty()) return std::nullopt;
    int best = -1000;
    std::optional<bgf::Move<char>> choice;
    for (const auto& move : moves) {
        WordBoard next = *board;
        next.update_board(move);
        int value = next.has_word() ? 100 : minimax_word(next, 1, false, -1000, 1000);
        if (value > best) { best = value; choice = move; }
        if (best == 100) break;
    }
    return choice;
}

WordRandomPlayer::WordRandomPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::RANDOM) {}

std::optional<bgf::Move<char>> WordRandomPlayer::choose_move() {
    auto board = dynamic_cast<const WordBoard*>(get_board_ptr());
    if (!board) return std::nullopt;
    auto moves = all_letter_moves(*board);
    if (moves.empty()) return std::nullopt;
    return moves[std::rand() % moves.size()];
}

WordUI::WordUI() : bgf::ConsoleUI<char>(3) {}
std::array<std::shared_ptr<bgf::Player<char>>, 2> WordUI::setup_players() {
    return create_word_players();
}
std::optional<bgf::Move<char>> WordUI::get_human_move(const bgf::Player<char>& player) {
    int row, col;
    char letter;
    std::cout << player.get_name() << " enter row, column (0-2) and a letter: ";
    while (!(std::cin >> row >> col >> letter) || row < 0 || row > 2 || col < 0 || col > 2 ||
           !std::isalpha(static_cast<unsigned char>(letter))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Enter valid row, column, and one letter: ";
    }
    return bgf::Move<char>(row, col, letter);
}
