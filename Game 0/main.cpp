#include "NumericalTicTacToe_Game.h"
#include <iostream>
#include <memory>

int main() {
    cout <<     "=== Numerical Tic-Tac-Toe ===\n"
              << "Player 1 uses odd numbers (1 3 5 7 9), Player 2 uses even numbers (2 4 6 8).\n"
              << "Each number can be used only once.\n"
              << "Make a row, column or diagonal that adds up to 15 to win.\n"
              << "(An empty cell is shown as 0.)\n\n";

    auto board = make_shared<NumericalBoard>();   //  game rules
    auto ui = make_shared<NumericalConsoleUI>();  // printing and input
    auto players = ui->setup_players();                // choose players

    bgf::GameEngine<int> engine(board, players, ui);   // taking turns
    engine.run();

    return 0;
}