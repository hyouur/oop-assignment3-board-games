#include "FourInRow_Game.h"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>

namespace {
    // The 4 directions a line can go: {row step, column step}.
    // right, down, down-right diagonal, down-left diagonal.
    // (Left, up and the other diagonals are the same lines read backwards.)
    const int DIRS[4][2] = { {0, 1}, {1, 0}, {1, 1}, {1, -1} };

    const int WIN_SCORE = 100000;     // value of a win for the AI
    const int INF = 1000000000;       // bigger than any possible value
    const int SEARCH_DEPTH = 6;       // how many moves ahead the AI looks

    char other_symbol(char s) { return (s == 'X') ? 'O' : 'X'; }
}

// ===========================================================================
// FourInRowBoard
// ===========================================================================

FourInRowBoard::FourInRowBoard() : bgf::Board<char>(6, 7, BLANK) {}

bool FourInRowBoard::is_full() const {
    return n_moves == rows * columns;
}

int FourInRowBoard::lowest_empty_row(int col) const {
    if (col < 0 || col >= columns) return -1;      // not a real column
    for (int r = rows - 1; r >= 0; --r)            // start from the bottom
        if (board[r][col] == BLANK) return r;
    return -1;                                     // column is full
}

bool FourInRowBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(); // row
    int y = move.get_y(); // column
    char s = move.get_symbol();

    if (!in_bounds(x, y)) return false;            // outside the grid
    if (s != 'X' && s != 'O') return false;        // only X or O are allowed
    if (x != lowest_empty_row(y)) return false;    // must be the lowest free square

    board[x][y] = s;
    ++n_moves;
    return true;
}

bool FourInRowBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] == BLANK) return false;                // nothing to undo
    if (x > 0 && board[x - 1][y] != BLANK) return false;   // only the top piece can be removed

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool FourInRowBoard::has_four(char symbol) const {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            for (const auto& d : DIRS) {
                // Last cell of a 4-cell line that starts at (r, c)
                int end_r = r + 3 * d[0];
                int end_c = c + 3 * d[1];
                if (!in_bounds(end_r, end_c)) continue;    // line would leave the board

                bool all_same = true;
                for (int k = 0; k < 4; ++k) {
                    if (board[r + k * d[0]][c + k * d[1]] != symbol) {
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

bool FourInRowBoard::is_win(const bgf::Player<char>& player) const {
    return has_four(player.get_symbol());
}

bool FourInRowBoard::is_draw(const bgf::Player<char>& player) const {
    return is_full() && !has_four(player.get_symbol());
}

std::vector<bgf::Move<char>> FourInRowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int c = 0; c < columns; ++c) {
        int r = lowest_empty_row(c);               // where a piece would land
        if (r != -1)
            moves.emplace_back(r, c, symbol);
    }
    return moves;
}

std::unique_ptr<bgf::Board<char>> FourInRowBoard::clone() const {
    return std::make_unique<FourInRowBoard>(*this); // full copy of the board
}

// ===========================================================================
// FourInRowMinimaxPlayer
// ===========================================================================

FourInRowMinimaxPlayer::FourInRowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

std::vector<bgf::Move<char>>
FourInRowMinimaxPlayer::ordered_moves(const FourInRowBoard& b, char symbol) const {
    std::vector<bgf::Move<char>> moves = b.get_valid_moves(symbol);
    int center = b.get_columns() / 2;
    // Moves closer to the center column come first.
    std::sort(moves.begin(), moves.end(),
        [center](const bgf::Move<char>& a, const bgf::Move<char>& c) {
            return std::abs(a.get_y() - center) < std::abs(c.get_y() - center);
        });
    return moves;
}

int FourInRowMinimaxPlayer::evaluate(const FourInRowBoard& b, char me) const {
    char opp = other_symbol(me);
    int score = 0;

    // 1. The center column is strong: +3 for my piece, -3 for the opponent's.
    int center = b.get_columns() / 2;
    for (int r = 0; r < b.get_rows(); ++r) {
        if (b.get_cell(r, center) == me)  score += 3;
        if (b.get_cell(r, center) == opp) score -= 3;
    }

    // 2. Look at every possible line of 4 cells.
    for (int r = 0; r < b.get_rows(); ++r) {
        for (int c = 0; c < b.get_columns(); ++c) {
            for (const auto& d : DIRS) {
                if (!b.in_bounds(r + 3 * d[0], c + 3 * d[1])) continue;

                int mine = 0, theirs = 0;
                for (int k = 0; k < 4; ++k) {
                    char cell = b.get_cell(r + k * d[0], c + k * d[1]);
                    if (cell == me) ++mine;
                    else if (cell == opp) ++theirs;
                }

                if (mine > 0 && theirs > 0) continue; // blocked line, worth nothing

                if (mine == 3) score += 5;            // 3 of mine + 1 empty
                else if (mine == 2) score += 2;       // 2 of mine + 2 empty
                if (theirs == 3) score -= 5;          // danger: opponent has 3
                else if (theirs == 2) score -= 2;
            }
        }
    }
    return score;
}

int FourInRowMinimaxPlayer::minimax(FourInRowBoard& b, int depth, int alpha, int beta,
                                    char mover, char me) const {
    char opp = other_symbol(me);

    // Base cases. 'depth' is added so that faster wins score higher
    // and slower losses score higher.
    if (b.has_four(me))  return WIN_SCORE + depth;
    if (b.has_four(opp)) return -(WIN_SCORE + depth);
    if (b.get_n_moves() == b.get_rows() * b.get_columns()) return 0; // draw
    if (depth == 0) return evaluate(b, me);                          // stop looking

    bool maximizing = (mover == me); // my turn: maximize, opponent's turn: minimize
    int best = maximizing ? -INF : INF;

    for (const auto& m : ordered_moves(b, mover)) {
        b.update_board(m);                                              // try the move
        int value = minimax(b, depth - 1, alpha, beta, other_symbol(mover), me);
        b.undo_move(m);                                                 // take it back

        if (maximizing) {
            best = std::max(best, value);
            alpha = std::max(alpha, best);
        } else {
            best = std::min(best, value);
            beta = std::min(beta, best);
        }
        if (alpha >= beta) break; // pruning: the opponent will never allow this branch
    }
    return best;
}

std::optional<bgf::Move<char>> FourInRowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real = get_board_ptr();
    if (!real) return std::nullopt;

    // Work on a private copy so the real game board is never touched.
    std::unique_ptr<bgf::Board<char>> copy = real->clone();
    FourInRowBoard* b = dynamic_cast<FourInRowBoard*>(copy.get());
    if (!b) return std::nullopt;

    char me = get_symbol();
    std::optional<bgf::Move<char>> best_move;
    int best_value = -INF - 1;

    for (const auto& m : ordered_moves(*b, me)) {
        b->update_board(m);
        int value = minimax(*b, SEARCH_DEPTH - 1, -INF, INF, other_symbol(me), me);
        b->undo_move(m);

        if (value > best_value) {
            best_value = value;
            best_move = m;
        }
    }
    return best_move;
}

// ===========================================================================
// FourInRowConsoleUI
// ===========================================================================

FourInRowConsoleUI::FourInRowConsoleUI(const FourInRowBoard* b) : board(b) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInRowConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    const char symbols[2] = { 'X', 'O' }; // Player 1 = X, Player 2 = O

    for (int i = 0; i < 2; ++i) {
        std::string label = "Player " + std::to_string(i + 1) + " (" + symbols[i] + ")";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN)
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], type);
        else if (type == bgf::PlayerType::RANDOM)
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        else
            players[i] = std::make_shared<FourInRowMinimaxPlayer>(name, symbols[i]);
    }
    return players;
}

std::optional<bgf::Move<char>> FourInRowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter column (0-6): ";

    if (!(std::cin >> col)) {
        // Not a number: clean the input and let the engine ask again.
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }

    int row = board->lowest_empty_row(col); // where the piece will land
    if (row == -1) return std::nullopt;     // bad column or column is full

    return bgf::Move<char>(row, col, player.get_symbol());
}
