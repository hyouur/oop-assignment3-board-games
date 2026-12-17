#include "GameCatalog.h"

const QVector<GameInfo>& GameCatalog::games() {
    static const QString tapCell = QStringLiteral("Click any empty cell.");
    static const QVector<GameInfo> list = {
        { GameId::ClassicXO, QStringLiteral("XO"), QStringLiteral("Classic X-O"), QStringLiteral("3×3 board"),
          QStringLiteral("The original that every oddity here came from."),
          QStringLiteral("Get three marks in a line before your opponent does."),
          tapCell, true },

        { GameId::Sus, QStringLiteral("SUS"), QStringLiteral("S-U-S"), QStringLiteral("3×3 board"),
          QStringLiteral("Three suspicious letters, one point per word."),
          QStringLiteral("Every S-U-S you complete scores a point. The highest score wins when the board is full."),
          tapCell, true },

        { GameId::FourInRow, QStringLiteral("Drop Four"), QStringLiteral("Four-in-a-row"), QStringLiteral("6×7 board"),
          QStringLiteral("Let go of the disc and gravity does the rest."),
          QStringLiteral("Connect four marks across, down or diagonally."),
          QStringLiteral("Click anywhere in a column to drop your disc."), true },

        { GameId::FiveByFive, QStringLiteral("Five by Five"), QStringLiteral("5 x 5 Tic Tac Toe"), QStringLiteral("5×5 board"),
          QStringLiteral("A wide board where one line is never enough."),
          QStringLiteral("Make more lines of three than your opponent. The round ends after 24 moves."),
          tapCell, true },

        { GameId::Word, QStringLiteral("Word Hunt"), QStringLiteral("Word Tic-Tac-Toe"), QStringLiteral("3×3 board"),
          QStringLiteral("Loose letters looking for a meaning."),
          QStringLiteral("Complete a real three-letter English word in any line."),
          QStringLiteral("Pick a letter or type it, then click a cell."), true },

        { GameId::Misere, QStringLiteral("Backwards"), QStringLiteral("Misere Tic Tac Toe"), QStringLiteral("3×3 board"),
          QStringLiteral("XO, except winning is how you lose."),
          QStringLiteral("Whoever makes a line of three loses, so push your opponent into it."),
          tapCell, true },

        { GameId::Diamond, QStringLiteral("Diamond"), QStringLiteral("Diamond Tic-Tac-Toe"), QStringLiteral("13 cells"),
          QStringLiteral("A board cut like a jewel."),
          QStringLiteral("Make a line of three and a line of four in different directions."),
          tapCell, true },

        { GameId::FourByFour, QStringLiteral("Four by Four"), QStringLiteral("4 x 4 Tic-Tac-Toe"), QStringLiteral("4×4 board"),
          QStringLiteral("The pieces are already there. Just move them."),
          QStringLiteral("Line up three of your pieces. After 60 moves it is a draw."),
          QStringLiteral("Click your piece, then an empty cell next to it."), true },

        { GameId::Pyramid, QStringLiteral("Pyramid"), QStringLiteral("Pyramid Tic-Tac-Toe"), QStringLiteral("9 cells"),
          QStringLiteral("Three floors, and no room for two at the top."),
          QStringLiteral("Get three marks in a line along a side, a floor or the middle."),
          tapCell, true },

        { GameId::Numerical, QStringLiteral("Sum 15"), QStringLiteral("Numerical Tic-Tac-Toe"), QStringLiteral("3×3 board"),
          QStringLiteral("No marks here. Only the maths counts."),
          QStringLiteral("Complete a line that adds up to 15. Player 1 uses odd numbers, player 2 uses even."),
          QStringLiteral("Pick a number, then click an empty cell."), false },

        { GameId::Infinity, QStringLiteral("Infinity"), QStringLiteral("Infinity Tic-Tac-Toe"), QStringLiteral("3×3 board"),
          QStringLiteral("Old marks evaporate, so nobody ever draws."),
          QStringLiteral("Get three marks in a line. The faded mark vanishes after the next move."),
          tapCell, false },

        { GameId::Memory, QStringLiteral("Memory"), QStringLiteral("Memory Tic-Tac-Toe"), QStringLiteral("3×3 board"),
          QStringLiteral("The marks hide. Your memory has to hold."),
          QStringLiteral("Get three marks in a line while seeing only where they are, not whose."),
          tapCell, false },
    };
    return list;
}
