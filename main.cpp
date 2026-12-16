
#include "BoardGame_Framework.h"
<<<<<<< HEAD
#include "Numerical_XO.h"
#include "memory_XO.h"

=======
#include "XO_Game.h"
#include "memory XO.h"
#include "5 x 5 Tic Tac Toe.h"
#include "word XO.h"
>>>>>>> 6c8307d (hassan's games)
#include <iostream>
#include <limits>
#include <memory>
using namespace std;

<<<<<<< HEAD
template <typename T, typename BoardType, typename UIType>
void play_game() {
    auto board = std::make_shared<BoardType>();
    auto ui = std::make_shared<UIType>();
=======
// Classic X-O (3x3)
void play_xo() {
    auto ui = make_shared<XOConsoleUI>();
    auto board = make_shared<XOBoard>();
>>>>>>> 6c8307d (hassan's games)
    auto players = ui->setup_players();

    bgf::GameEngine<T> engine(board, players, ui);
    engine.run();
}

<<<<<<< HEAD
int read_menu_choice() {
    std::cout << "\n===== Board Games =====\n"
              << "1. Numerical Tic-Tac-Toe\n"
              << "2. Memory Tic-Tac-Toe\n"
              << "0. Exit\n> ";
=======
// Memory Tic-Tac-Toe (marks are hidden after placing)
void play_memory() {
    auto ui = make_shared<MemoryConsoleUI>();
    auto board = make_shared<MemoryBoard>();
    auto players = ui->setup_players();
>>>>>>> 6c8307d (hassan's games)

    int choice = 0;
    while (!(std::cin >> choice) || choice < 0 || choice > 2) {
        if (std::cin.eof()) return 0; 
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 0, 1 or 2: ";
    }
    return choice;
}
void play_FiveByFive(){
    auto ui = make_shared<FiveUI>();
    auto board = make_shared<FiveBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}
void play_wordXO(){
    auto ui = make_shared<WordUI>();
    auto board = make_shared<WordBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();

}

int main() {
    while (true) {
<<<<<<< HEAD
        switch (read_menu_choice()) {
=======
        cout << "\n==============================\n"
            << "   Board Games Menu\n"
            << "==============================\n"
            << "1. Classic X-O (3x3)\n"
            << "2. Memory Tic-Tac-Toe\n"
            << "3. 5*5 XO\n"
            << "4. word XO\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(cin >> choice)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
>>>>>>> 6c8307d (hassan's games)
        case 1:
            play_game<int, NumericalBoard, NumericalConsoleUI>();
            break;
        case 2:
            play_game<char, MemoryBoard, MemoryConsoleUI>();
            break;
        case 3:
            play_FiveByFive();
            break;
        case 4:
            play_wordXO();
            break;
        default:
<<<<<<< HEAD
            std::cout << "Goodbye!\n";
            return 0;
=======
            cout << "Invalid choice. Try again.\n";
            break;
>>>>>>> 6c8307d (hassan's games)
        }
    }
}