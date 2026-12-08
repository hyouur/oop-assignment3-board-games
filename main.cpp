
#include "BoardGame_Framework.h"
#include "Numerical_XO.h"
#include "memory_XO.h"

#include <iostream>
#include <limits>
#include <memory>

template <typename T, typename BoardType, typename UIType>
void play_game() {
    auto board = std::make_shared<BoardType>();
    auto ui = std::make_shared<UIType>();
    auto players = ui->setup_players();

    bgf::GameEngine<T> engine(board, players, ui);
    engine.run();
}

int read_menu_choice() {
    std::cout << "\n===== Board Games =====\n"
              << "1. Numerical Tic-Tac-Toe\n"
              << "2. Memory Tic-Tac-Toe\n"
              << "0. Exit\n> ";

    int choice = 0;
    while (!(std::cin >> choice) || choice < 0 || choice > 2) {
        if (std::cin.eof()) return 0; 
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid choice. Enter 0, 1 or 2: ";
    }
    return choice;
}

int main() {
    while (true) {
        switch (read_menu_choice()) {
        case 1:
            play_game<int, NumericalBoard, NumericalConsoleUI>();
            break;
        case 2:
            play_game<char, MemoryBoard, MemoryConsoleUI>();
            break;
        default:
            std::cout << "Goodbye!\n";
            return 0;
        }
    }
}