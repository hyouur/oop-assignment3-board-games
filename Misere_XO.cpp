#include "Misere_XO.h"
#include "Minimax_AI.h"
#include <iostream>
#include <limits>
#include <string>

// بيعمل بورد 3x3 فاضية
MisereBoard::MisereBoard() : bgf::Board<char>(3, 3, BLANK) {}

// بيشوف هل الرمز s عامل 3 في خط (صف أو عمود أو قطر)
bool MisereBoard::has_line(char s) const {
    for (int i = 0; i < 3; i++) {
        if (board[i][0] == s && board[i][1] == s && board[i][2] == s) return true; // صف
        if (board[0][i] == s && board[1][i] == s && board[2][i] == s) return true; // عمود
    }
    if (board[0][0] == s && board[1][1] == s && board[2][2] == s) return true;     // القطر الرئيسي
    if (board[0][2] == s && board[1][1] == s && board[2][0] == s) return true;     // القطر التاني
    return false;
}

// بيحط العلامة لو الخانة جوه البورد وفاضية، غير كده بيرفض الحركة
bool MisereBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) return false;

    board[x][y] = move.get_symbol();
    n_moves++;
    return true;
}

// في اللعبة دي محدش بيكسب بإنه يعمل خط، فدايمًا false
// والكسب بيحصل لما الخصم يخسر (الـ engine بيطلع اسم الخصم كسبان لما is_lose ترجع true)
bool MisereBoard::is_win(const bgf::Player<char>&) const {
    return false;
}

// اللاعب بيخسر لو هو اللي عمل 3 في خط بعلامته
bool MisereBoard::is_lose(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

// تعادل لو البورد اتملى (9 حركات) واللاعب ما عملش خط في آخر حركة
bool MisereBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && !is_lose(player);
}

// بيرجع كل الخانات الفاضية، والـ RandomPlayer بيختار منهم
std::vector<bgf::Move<char>> MisereBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            if (board[i][j] == BLANK)
                moves.emplace_back(i, j, symbol);
    return moves;
}

// بيرجّع حركة اتعملت (بيفضّي الخانة تاني) - الـ AI بيستخدمها بعد ما يجرب الحركة
bool MisereBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    n_moves--;
    return true;
}

// بيعمل نسخة من البورد، عشان الـ AI يجرب عليها من غير ما يغيّر البورد الحقيقي
std::unique_ptr<bgf::Board<char>> MisereBoard::clone() const {
    return std::make_unique<MisereBoard>(*this);
}

// ---------------- Console UI ----------------

// بيسأل عن اسم ونوع كل لاعب (Human أو Random أو Smart AI) ويعمله
// اللاعب الأول X والتاني O
std::array<std::shared_ptr<bgf::Player<char>>, 2> MisereConsoleUI::setup_players() {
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
            // في Misere البورد صغير، فالـ AI بيحسب كل الاحتمالات لحد آخر اللعبة (عمق 9)
            players[i] = std::make_shared<MinimaxPlayer>(name, symbols[i], 9);
    }
    return players;
}

// بيقرا الصف والعمود من اللاعب
// لو كتب حروف بدل أرقام بنرجع nullopt والـ engine هيقوله Invalid move ويسأله تاني
std::optional<bgf::Move<char>> MisereConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and column (0 to 2). Remember: 3 in a row LOSES! ";

    if (!(std::cin >> x >> y)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(x, y, player.get_symbol());
}
