#include "BoardGame_Framework.h"
#include "XO_Game.h"
#include "SUS_Game.h"
#include "FourInRow_Game.h"
#include "5x5_game.h"
#include "Word_game.h"
#include "Misere_XO.h"
#include "Diamond_XO.h"
#include "FourByFour_game.h"
#include "Pyramid_game.h"
#include "Numerical_XO.h"
#include "Infinity_game.h"
#include "memory_XO.h"
#include <iostream>
#include <limits>
#include <memory>
using namespace std;

template <typename T, typename BoardType, typename UIType>
void play_game() {
    auto board = make_shared<BoardType>();
    auto ui = make_shared<UIType>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> engine(board, players, ui);
    engine.run();
}

void play_sus() {
    auto board = make_shared<SUSBoard>();
    auto ui = make_shared<SUSConsoleUI>(board.get());
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_four_in_row() {
    auto board = make_shared<FourInRowBoard>();
    auto ui = make_shared<FourInRowConsoleUI>(board.get());
    auto players = ui->setup_players();

    bgf::GameEngine<char> engine(board, players, ui);
    engine.run();
}

void play_five_by_five() {
    play_game<char, FiveBoard, FiveUI>();
}

void play_word() {
    play_game<char, WordBoard, WordUI>();
}

void play_misere() {
    play_game<char, MisereBoard, MisereConsoleUI>();
}

void play_diamond() {
    play_game<char, DiamondBoard, DiamondConsoleUI>();
}

void play_four_by_four() {
    play_game<char, FourByFourBoard, FourByFourConsoleUI>();
}

void play_pyramid() {
    play_game<char, PyramidBoard, PyramidConsoleUI>();
}

void play_numerical() {
    play_game<int, NumericalBoard, NumericalConsoleUI>();
}

void play_infinity() {
    play_game<char, InfinityBoard, InfinityConsoleUI>();
}

void play_memory() {
    play_game<char, MemoryBoard, MemoryConsoleUI>();
}

void play_xo() {
    play_game<char, XOBoard, XOConsoleUI>();
}

void print_menu() {
    cout << "\n==============================\n"
         << "        Board Games Menu\n"
         << "==============================\n"
         << " 1. SUS\n"
         << " 2. Four-in-a-row\n"
         << " 3. 5 x 5 Tic Tac Toe\n"
         << " 4. Word Tic-Tac-Toe\n"
         << " 5. Misere Tic Tac Toe\n"
         << " 6. Diamond Tic-Tac-Toe\n"
         << " 7. 4 x 4 Tic-Tac-Toe\n"
         << " 8. Pyramid Tic-Tac-Toe\n"
         << " 9. Numerical Tic-Tac-Toe\n"
         << "10. Infinity Tic-Tac-Toe\n"
         << "11. Memory Tic-Tac-Toe\n"
         << "12. Classic X-O\n"
         << " 0. Exit\n"
         << "Choose a game: ";
}

int read_choice() {
    int choice;
    while (!(cin >> choice) || choice < 0 || choice > 12) {
        if (cin.eof()) return 0;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << "Invalid choice. Enter a number from 0 to 12: ";
    }
    return choice;
}

int main() {
    while (true) {
        print_menu();
        int choice = read_choice();

        switch (choice) {
        case 1: play_sus(); break;
        case 2: play_four_in_row(); break;
        case 3: play_five_by_five(); break;
        case 4: play_word(); break;
        case 5: play_misere(); break;
        case 6: play_diamond(); break;
        case 7: play_four_by_four(); break;
        case 8: play_pyramid(); break;
        case 9: play_numerical(); break;
        case 10: play_infinity(); break;
        case 11: play_memory(); break;
        case 12: play_xo(); break;
        case 0:
            cout << "Goodbye!\n";
            return 0;
        }
    }
}