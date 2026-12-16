#include "Diamond_XO.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

// كله برا المعين الأول وبعدين نفضّي خانات المعين
DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, OUTSIDE) {
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++)
            if (in_diamond(i, j))
                board[i][j] = EMPTY;
}

// جوه المعين لو |r-2| + |c-2| <= 2
bool DiamondBoard::in_diamond(int r, int c) const {
    return in_bounds(r, c) && std::abs(r - 2) + std::abs(c - 2) <= 2;
}

// فيه خط طوله len في الاتجاه (dr, dc)؟
bool DiamondBoard::has_line(char s, int len, int dr, int dc) const {
    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 5; c++) {
            int k = 0;
            while (k < len && in_diamond(r + k * dr, c + k * dc) && board[r + k * dr][c + k * dc] == s)
                k++;
            if (k == len) return true;
        }
    }
    return false;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_diamond(x, y) || board[x][y] != EMPTY) return false;

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

// 4 اتجاهات: أفقي رأسي وقطرين
// a != b عشان خط ال 4 فيه خط 3 في نفس الاتجاه
bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    const int dr[4] = { 0, 1, 1, 1 };
    const int dc[4] = { 1, 0, 1, -1 };
    char s = player.get_symbol();

    for (int a = 0; a < 4; a++)
        for (int b = 0; b < 4; b++)
            if (a != b && has_line(s, 3, dr[a], dc[a]) && has_line(s, 4, dr[b], dc[b]))
                return true;
    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == CELLS && !is_win(player);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++)
            if (in_diamond(i, j) && board[i][j] == EMPTY)
                moves.emplace_back(i, j, symbol);
    return moves;
}

// بيلغي الحركة، الـ ai بيستخدمها
bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_diamond(x, y) || board[x][y] == EMPTY) return false;

    board[x][y] = EMPTY;
    n_moves--;
    return true;
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

// AI

// تقييم البورد: كل خط مفتوح ليا بيزود وكل خط مفتوح للخصم بينقص
// بنربع العدد عشان الخط اللي فيه علامات أكتر أهم
int DiamondAIPlayer::evaluate(const bgf::Board<char>& b) const {
    const int dr[4] = { 0, 1, 1, 1 };
    const int dc[4] = { 1, 0, 1, -1 };
    char me = symbol, opp = opponent_symbol();
    int score = 0;

    for (int len = 3; len <= 4; len++)
        for (int d = 0; d < 4; d++)
            for (int r = 0; r < 5; r++)
                for (int c = 0; c < 5; c++) {
                    int mine = 0, theirs = 0;
                    bool ok = true;
                    for (int k = 0; k < len && ok; k++) {
                        int x = r + k * dr[d], y = c + k * dc[d];
                        if (!b.in_bounds(x, y) || b.get_cell(x, y) == ' ') ok = false;
                        else if (b.get_cell(x, y) == me) mine++;
                        else if (b.get_cell(x, y) == opp) theirs++;
                    }
                    if (!ok) continue;
                    if (theirs == 0) score += mine * mine;
                    if (mine == 0) score -= theirs * theirs;
                }
    return score;
}

// UI

// player 1 = X , player 2 = O
std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    const char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; i++) {
        std::string label = std::string("Player ") + symbols[i];
        std::string name = prompt_player_name(label);

        std::cout << "Choose " << label << " type:\n1. Human\n2. Random Computer\n3. Smart AI\n> ";
        int choice = 0;
        while (!(std::cin >> choice) || choice < 1 || choice > 3) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Enter 1, 2 or 3: ";
        }

        if (choice == 1)
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        else if (choice == 2)
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        else
            // depth 3 كان أحسن من 4 و 5 لما جربت
            players[i] = std::make_shared<DiamondAIPlayer>(name, symbols[i], 3);
    }
    return players;
}

// لو كتب حروف بنرجع nullopt والـ engine يقوله invalid
std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column of a '.' cell (0 to 4): ";

    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
