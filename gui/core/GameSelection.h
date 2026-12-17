#pragma once

#include "GameInfo.h"
#include <QObject>

// Which game and which opponent are chosen. Views listen to it and never to
// each other.
class GameSelection : public QObject {
    Q_OBJECT
public:
    explicit GameSelection(QObject* parent = nullptr);

    int index() const { return m_index; }
    const GameInfo& game() const;

    // What the player asked for, downgraded if the game has no smart AI.
    Opponent opponent() const;

public slots:
    void select(int index);
    void selectNext() { select(m_index + 1); }
    void selectPrevious() { select(m_index - 1); }
    void setOpponent(Opponent opponent);
    void launch() { emit launchRequested(); }

signals:
    void selectionChanged(int index);
    void opponentChanged();
    void launchRequested();

private:
    int m_index = 0;
    Opponent m_preferred = Opponent::Smart;
};
