#pragma once

#include "GameInfo.h"
#include <QObject>
#include <QPoint>
#include <QStringList>
#include <memory>

// One board cell, ready to be drawn.
struct CellView {
    enum Kind { Outside, Empty, Mark, Hidden };
    Kind kind = Outside;
    QString text;
    int owner = -1;          // 0 or 1, the player who placed it
    bool fading = false;     // Infinity: disappears after the next move
    bool highlighted = false;// part of the deciding line
    bool selected = false;   // 4x4: the piece being moved
    bool target = false;     // 4x4: where that piece may go
};

// What the play screen needs from a running game. The implementation wraps
// bgf::GameEngine, so the original rule classes stay untouched.
class GameSession : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;

    virtual int rows() const = 0;
    virtual int columns() const = 0;
    virtual CellView cell(int row, int column) const = 0;

    virtual int currentSide() const = 0;      // 0 or 1
    virtual bool isFinished() const = 0;
    virtual int winner() const = 0;           // 0, 1, or -1 for a draw
    virtual bool isComputerTurn() const = 0;
    virtual QString playerName(int side) const = 0;
    virtual QString sideMark(int side) const = 0;
    virtual QVector<int> scores() const = 0;  // empty if the game has no score
    virtual QPoint lastMove() const = 0;      // (column, row), or (-1,-1)

    // Numbers or letters the current player can choose from (may be empty).
    virtual QStringList tokens() const = 0;
    virtual QString token() const = 0;
    virtual void setToken(const QString& token) = 0;

    virtual void activateCell(int row, int column) = 0;  // a click on a cell
    virtual void playComputerTurn() = 0;                 // runs in a worker thread

signals:
    void changed();
    void rejected(const QString& reason);
};

namespace GameSessionFactory {
    // Returns null and fills *error if the game cannot start.
    std::unique_ptr<GameSession> create(GameId id, Opponent opponent,
                                        const QString& playerOne, const QString& playerTwo,
                                        QString* error = nullptr);
}
