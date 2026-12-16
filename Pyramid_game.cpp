#include "Pyramid_game.h"
#include <iostream>
#include <limits>

static const int LINES[7][6] = {
    {2, 0, 2, 1, 2, 2}, 
    {2, 1, 2, 2, 2, 3}, 
    {2, 2, 2, 3, 2, 4}, 
    {1, 1, 1, 2, 1, 3}, 
    {0, 2, 1, 2, 2, 2}, 
    {0, 2, 1, 1, 2, 0}, 
    {0, 2, 1, 3, 2, 4}  
};

// ==================== PyramidBoard ====================

PyramidBoard::PyramidBoard()
    : bgf::Board<char>(3, 5, OUTSIDE) {
    board[0][2] = BLANK;
    for (int j = 1; j <= 3; ++j) board[1][j] = BLANK;
    for (int j = 0; j <= 4; ++j) board[2][j] = BLANK;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != move.get_symbol()) return false;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool PyramidBoard::has_line(char s) const {
    for (int i = 0; i < 7; ++i) {
        if (board[LINES[i][0]][LINES[i][1]] == s &&
            board[LINES[i][2]][LINES[i][3]] == s &&
            board[LINES[i][4]][LINES[i][5]] == s) {
            return true;
        }
    }
    return false;
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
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

// ==================== PyramidMinimaxPlayer ==================== //
// ==================== Using Claude ==================== //

PyramidMinimaxPlayer::PyramidMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char PyramidMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

// my_turn = true means it is the AI's turn to move on board b
int PyramidMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, bool my_turn) const {
    bgf::Player<char> me("me", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("opp", opponent_symbol(), bgf::PlayerType::AI);

    // Check the result of the player who just moved
    const bgf::Player<char>& last = my_turn ? opp : me;
    if (b.is_win(last)) return my_turn ? (depth - 10) : (10 - depth); // faster win is better
    if (b.is_draw(last)) return 0;

    char current = my_turn ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = b.get_valid_moves(current);
    if (moves.empty()) return 0;

    // AI wants the highest score, the opponent wants the lowest
    int best = my_turn ? -100 : 100;
    for (const auto& m : moves) {
        b.update_board(m);
        int score = minimax(b, depth + 1, !my_turn);
        b.undo_move(m);

        if (my_turn) best = (score > best) ? score : best;
        else         best = (score < best) ? score : best;
    }
    return best;
}

// Try every move on a copy of the board and pick the best one
std::optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim = board->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = -100;
    bgf::Move<char> best_move = moves[0];

    for (const auto& m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, 1, false);
        sim->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

// ==================== PyramidConsoleUI ==================== //

PyramidConsoleUI::PyramidConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    if (matrix.empty()) return;

    std::cout << "\n     ";
    for (int j = 0; j < static_cast<int>(matrix[0].size()); ++j)
        std::cout << " " << j << "  ";
    std::cout << "\n";

    for (int i = 0; i < static_cast<int>(matrix.size()); ++i) {
        std::cout << "  " << i << "  ";
        for (int j = 0; j < static_cast<int>(matrix[i].size()); ++j) {
            if (matrix[i][j] == '#') std::cout << "    ";
            else                     std::cout << "[" << matrix[i][j] << "] ";
        }
        std::cout << "\n";
    }
    std::cout << std::endl;
}

std::shared_ptr<bgf::Player<char>> PyramidConsoleUI::make_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == bgf::PlayerType::AI)
        return std::make_shared<PyramidMinimaxPlayer>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    return {
        make_player("Player X", 'X'),
        make_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row (0 to 2) and column (0 to 4): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter row (0 to 2) and column (0 to 4): ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}