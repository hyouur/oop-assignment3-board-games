#pragma once

#include <QString>
#include <QVector>

// Pure data: nothing here knows about widgets or about the rule classes.

enum class GameId {
    ClassicXO, Sus, FourInRow, FiveByFive, Word, Misere,
    Diamond, FourByFour, Pyramid, Numerical, Infinity, Memory
};

enum class Opponent { Friend, Random, Smart };

struct GameInfo {
    GameId id;
    QString name;          // display name
    QString fullName;   // the name used in the console version
    QString boardLabel;    // e.g. "3×3 board"
    QString summary;       // one short line for the home screen
    QString goal;          // how to win, shown on the home and play screens
    QString controls;      // how to make a move with mouse / keyboard
    bool hasSmartAi;

    bool supports(Opponent opponent) const {
        return opponent != Opponent::Smart || hasSmartAi;
    }
};
