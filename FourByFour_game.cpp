#include "FourByFour_game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

// ==================== FourByFourBoard ==================== //

FourByFourBoard::FourByFourBoard()
    : bgf::Board<char>(4, 4, BLANK) {
    for (int j = 0; j < 4; ++j) {
        board[0][j] = (j % 2 == 0) ? 'O' : 'X';
        board[3][j] = (j % 2 == 0) ? 'X' : 'O';
    }
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int x = move.get_x();
    int y = move.get_y();
    int fx = move.get_from_x().value();
    int fy = move.get_from_y().value();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (board[fx][fy] != sym) return false;
    if (board[x][y] != BLANK) return false;

    int distance = std::abs(x - fx) + std::abs(y - fy);
    if (distance != 1) return false;

    board[fx][fy] = BLANK;
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    if (!move.has_origin()) return false;

    int x = move.get_x();
    int y = move.get_y();
    int fx = move.get_from_x().value();
    int fy = move.get_from_y().value();
    char sym = move.get_symbol();

    if (!in_bounds(x, y) || !in_bounds(fx, fy)) return false;
    if (board[x][y] != sym || board[fx][fy] != BLANK) return false;

    board[x][y] = BLANK;
    board[fx][fy] = sym;
    --n_moves;
    return true;
}

bool FourByFourBoard::has_three(char s) const {
    int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} }; 

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (int d = 0; d < 4; ++d) {
                bool all_same = true;
                for (int k = 0; k < 3; ++k) {
                    int nr = r + dirs[d][0] * k;
                    int nc = c + dirs[d][1] * k;
                    if (!in_bounds(nr, nc) || board[nr][nc] != s) {
                        all_same = false;
                        break;
                    }
                }
                if (all_same) return true;
            }
        }
    }
    return false;
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return has_three(player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    if (is_win(player)) return false;
    if (n_moves >= MAX_MOVES) return true;

    char opponent = (player.get_symbol() == 'X') ? 'O' : 'X';
    return get_valid_moves(opponent).empty();
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    int dirs[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] != symbol) continue;

            for (int d = 0; d < 4; ++d) {
                int ni = i + dirs[d][0];
                int nj = j + dirs[d][1];
                if (in_bounds(ni, nj) && board[ni][nj] == BLANK) {
                    moves.emplace_back(ni, nj, symbol, i, j);
                }
            }
        }
    }
    return moves;
}

// ==================== FourByFourMinimaxPlayer ==================== //
// ==================== Using Claude ==================== //

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (symbol == 'X') ? 'O' : 'X';
}

int FourByFourMinimaxPlayer::evaluate(const bgf::Board<char>& b) const {
    int score = 0;
    int dirs[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    for (int r = 0; r < b.get_rows(); ++r) {
        for (int c = 0; c < b.get_columns(); ++c) {
            for (int d = 0; d < 4; ++d) {
                int mine = 0, theirs = 0, cells = 0;
                for (int k = 0; k < 3; ++k) {
                    int nr = r + dirs[d][0] * k;
                    int nc = c + dirs[d][1] * k;
                    if (!b.in_bounds(nr, nc)) break;
                    ++cells;
                    if (b.get_cell(nr, nc) == symbol) ++mine;
                    else if (b.get_cell(nr, nc) == opponent_symbol()) ++theirs;
                }
                if (cells < 3) continue;

                if (theirs == 0) score += (mine == 2) ? 10 : (mine == 1 ? 1 : 0);
                if (mine == 0)   score -= (theirs == 2) ? 10 : (theirs == 1 ? 1 : 0);
            }
        }
    }
    return score;
}

int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, bool my_turn, int alpha, int beta) const {
    bgf::Player<char> me("me", symbol, bgf::PlayerType::AI);
    bgf::Player<char> opp("opp", opponent_symbol(), bgf::PlayerType::AI);

    const bgf::Player<char>& last = my_turn ? opp : me;
    if (b.is_win(last)) return my_turn ? -(1000 - depth) : (1000 - depth); 
    if (b.is_draw(last)) return 0;
    if (depth == MAX_DEPTH) return evaluate(b);

    char current = my_turn ? symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = b.get_valid_moves(current);
    if (moves.empty()) return 0;

    int best = my_turn ? -100000 : 100000;
    for (const auto& m : moves) {
        b.update_board(m);
        int score = minimax(b, depth + 1, !my_turn, alpha, beta);
        b.undo_move(m);

        if (my_turn) {
            best = std::max(best, score);
            alpha = std::max(alpha, best);
        }
        else {
            best = std::min(best, score);
            beta = std::min(beta, best);
        }
        if (beta <= alpha) break;
    }
    return best;
}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim = board->clone();
    if (!sim) return std::nullopt;

    std::vector<bgf::Move<char>> moves = sim->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = -100000;
    bgf::Move<char> best_move = moves[0];

    for (const auto& m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, 1, false, -100000, 100000);
        sim->undo_move(m);

        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

// ==================== FourByFourConsoleUI ==================== //

FourByFourConsoleUI::FourByFourConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::shared_ptr<bgf::Player<char>> FourByFourConsoleUI::make_player(const std::string& label, char symbol) {
    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    if (type == bgf::PlayerType::RANDOM)
        return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
    if (type == bgf::PlayerType::AI)
        return std::make_shared<FourByFourMinimaxPlayer>(name, symbol);
    return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    return {
        make_player("Player X", 'X'),
        make_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter from_row from_col to_row to_col (0 to 3): ";

    while (!(std::cin >> fx >> fy >> x >> y) ||
        fx < 0 || fx > 3 || fy < 0 || fy > 3 || x < 0 || x > 3 || y < 0 || y > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter four numbers between 0 and 3: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol(), fx, fy);
}