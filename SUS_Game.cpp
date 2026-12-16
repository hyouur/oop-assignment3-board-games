#include "SUS_Game.h"

#include <algorithm>
#include <iostream>
#include <limits>

namespace {
    // The 8 possible lines on a 3x3 grid, each one is 3 cells {row, column}.
    const int LINES[8][3][2] = {
        { {0,0}, {0,1}, {0,2} }, // row 0
        { {1,0}, {1,1}, {1,2} }, // row 1
        { {2,0}, {2,1}, {2,2} }, // row 2
        { {0,0}, {1,0}, {2,0} }, // column 0
        { {0,1}, {1,1}, {2,1} }, // column 1
        { {0,2}, {1,2}, {2,2} }, // column 2
        { {0,0}, {1,1}, {2,2} }, // main diagonal
        { {0,2}, {1,1}, {2,0} }  // anti diagonal
    };

    char other_symbol(char s) { return (s == 'S') ? 'U' : 'S'; }
}

// ===========================================================================
// SUSBoard
// ===========================================================================

SUSBoard::SUSBoard() : bgf::Board<char>(3, 3, BLANK) {}

bool SUSBoard::is_full() const {
    return n_moves == rows * columns;
}

int SUSBoard::count_sus_through(int x, int y) const {
    int count = 0;
    for (const auto& line : LINES) {
        // Does this line contain the cell (x, y)?
        bool contains = false;
        for (const auto& cell : line)
            if (cell[0] == x && cell[1] == y) contains = true;
        if (!contains) continue;

        // S-U-S reads the same from both directions, so one check is enough.
        char a = board[line[0][0]][line[0][1]];
        char b = board[line[1][0]][line[1][1]];
        char c = board[line[2][0]][line[2][1]];
        if (a == 'S' && b == 'U' && c == 'S') ++count;
    }
    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char s = move.get_symbol();

    if (!in_bounds(x, y)) return false;      // outside the grid
    if (board[x][y] != BLANK) return false;  // cell already used
    if (s != 'S' && s != 'U') return false;  // only S or U are allowed

    board[x][y] = s;
    ++n_moves;

    // Only lines that contain the new cell can be newly completed.
    int gained = count_sus_through(x, y);
    if (s == 'S') score_S += gained;
    else          score_U += gained;
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y)) return false;
    if (board[x][y] == BLANK) return false;  // nothing to undo

    // Take back the points this move gave, then clear the cell.
    int lost = count_sus_through(x, y);
    if (board[x][y] == 'S') score_S -= lost;
    else                    score_U -= lost;

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

int SUSBoard::get_score(char symbol) const {
    return (symbol == 'S') ? score_S : score_U;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (!is_full()) return false;
    char me = player.get_symbol();
    return get_score(me) > get_score(other_symbol(me));
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (!is_full()) return false;
    char me = player.get_symbol();
    return get_score(me) < get_score(other_symbol(me));
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    if (!is_full()) return false;
    char me = player.get_symbol();
    return get_score(me) == get_score(other_symbol(me));
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i)
        for (int j = 0; j < columns; ++j)
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std::make_unique<SUSBoard>(*this); // full copy, including scores
}

// ===========================================================================
// SUSMinimaxPlayer
// ===========================================================================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {}

int SUSMinimaxPlayer::minimax(SUSBoard& b, char mover, char me) const {
    char opp = other_symbol(me);

    // Base case: board is full, the value is my score minus the opponent's.
    if (b.get_n_moves() == b.get_rows() * b.get_columns())
        return b.get_score(me) - b.get_score(opp);

    bool maximizing = (mover == me); // my turn: maximize, opponent's turn: minimize
    int best = maximizing ? std::numeric_limits<int>::min()
                          : std::numeric_limits<int>::max();

    for (const auto& m : b.get_valid_moves(mover)) {
        b.update_board(m);                              // try the move
        int value = minimax(b, other_symbol(mover), me); // see how it ends
        b.undo_move(m);                                 // take it back

        best = maximizing ? std::max(best, value) : std::min(best, value);
    }
    return best;
}

std::optional<bgf::Move<char>> SUSMinimaxPlayer::choose_move() {
    const bgf::Board<char>* real = get_board_ptr();
    if (!real) return std::nullopt;

    // Work on a private copy so the real game board is never touched.
    std::unique_ptr<bgf::Board<char>> copy = real->clone();
    SUSBoard* b = dynamic_cast<SUSBoard*>(copy.get());
    if (!b) return std::nullopt;

    char me = get_symbol();
    std::optional<bgf::Move<char>> best_move;
    int best_value = std::numeric_limits<int>::min();

    for (const auto& m : b->get_valid_moves(me)) {
        b->update_board(m);
        int value = minimax(*b, other_symbol(me), me);
        b->undo_move(m);

        if (value > best_value) {
            best_value = value;
            best_move = m;
        }
    }
    return best_move;
}

// ===========================================================================
// SUSConsoleUI
// ===========================================================================

SUSConsoleUI::SUSConsoleUI(const SUSBoard* b) : board(b) {}

void SUSConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    bgf::ConsoleUI<char>::display_board_matrix(matrix); // draw the grid
    std::cout << "Score -> S: " << board->get_score('S')
              << " | U: " << board->get_score('U') << "\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    const char symbols[2] = { 'S', 'U' }; // Player 1 = S, Player 2 = U

    for (int i = 0; i < 2; ++i) {
        std::string label = "Player " + std::to_string(i + 1) + " (" + symbols[i] + ")";
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        if (type == bgf::PlayerType::HUMAN)
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], type);
        else if (type == bgf::PlayerType::RANDOM)
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        else
            players[i] = std::make_shared<SUSMinimaxPlayer>(name, symbols[i]);
    }
    return players;
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << ") enter row and column (0-2): ";

    if (!(std::cin >> x >> y)) {
        // Not numbers: clean the input and let the engine ask again.
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
