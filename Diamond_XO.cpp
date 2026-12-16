#include "Diamond_XO.h"
#include <cstdlib>
#include <iostream>
#include <limits>
#include <string>

// بيعمل بورد 5x5 كلها برا المعيّن، وبعدين يعلّم خانات المعيّن إنها فاضية
DiamondBoard::DiamondBoard() : bgf::Board<char>(5, 5, OUTSIDE) {
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++)
            if (in_diamond(i, j))
                board[i][j] = EMPTY;
}

// الخانة جوه المعيّن لو بُعدها عن النص (2,2) مش أكتر من 2
// يعني: |صف - 2| + |عمود - 2| <= 2
// لو شكل المعيّن في الأساينمنت مختلف، ده السطر الوحيد اللي يتغير
bool DiamondBoard::in_diamond(int r, int c) const {
    return in_bounds(r, c) && std::abs(r - 2) + std::abs(c - 2) <= 2;
}

// بيدوّر على خط طوله len من الرمز s في اتجاه واحد (dr, dc)
// بيجرب يبدأ الخط من كل خانة، ولازم كل خانات الخط تكون جوه المعيّن وفيها s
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

// بيحط العلامة لو الخانة جوه المعيّن وفاضية، غير كده بيرفض الحركة
bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_diamond(x, y) || board[x][y] != EMPTY) return false;

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

// الاتجاهات الأربعة: أفقي، رأسي، قطر، قطر تاني
// بنجرب كل اتجاهين مختلفين: خط 3 في واحد منهم وخط 4 في التاني
// (لازم مختلفين، عشان خط الـ 4 جواه أصلًا خط 3 في نفس الاتجاه)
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

// تعادل لو كل الـ 13 خانة اتملوا ومحدش كسب
bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == CELLS && !is_win(player);
}

// بيرجع كل خانات المعيّن الفاضية، والـ RandomPlayer بيختار منهم
std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 5; j++)
            if (in_diamond(i, j) && board[i][j] == EMPTY)
                moves.emplace_back(i, j, symbol);
    return moves;
}

// ---------------- Console UI ----------------

// بيسأل عن اسم ونوع كل لاعب (Human أو Random) ويعمله
// اللاعب الأول X والتاني O
std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    const char symbols[2] = { 'X', 'O' };

    for (int i = 0; i < 2; i++) {
        std::string label = std::string("Player ") + symbols[i];
        std::string name = prompt_player_name(label);

        std::cout << "Choose " << label << " type:\n1. Human\n2. Random Computer\n> ";
        int choice = 0;
        while (!(std::cin >> choice) || (choice != 1 && choice != 2)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            std::cout << "Invalid choice. Enter 1 or 2: ";
        }

        if (choice == 1)
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        else
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
    }
    return players;
}

// بيقرا الصف والعمود من اللاعب (الخانات اللي فيها '.' بس هي اللي ينفع تتلعب)
// لو كتب حروف بدل أرقام بنرجع nullopt والـ engine هيقوله Invalid move ويسأله تاني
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
