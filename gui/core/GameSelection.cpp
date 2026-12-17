#include "GameSelection.h"
#include "GameCatalog.h"

GameSelection::GameSelection(QObject* parent) : QObject(parent) {}

const GameInfo& GameSelection::game() const {
    return GameCatalog::games().at(m_index);
}

Opponent GameSelection::opponent() const {
    return game().supports(m_preferred) ? m_preferred : Opponent::Random;
}

void GameSelection::select(int index) {
    const int count = GameCatalog::games().size();
    index = ((index % count) + count) % count;   // wraps around the ring
    if (index == m_index) return;
    m_index = index;
    emit selectionChanged(m_index);
}

void GameSelection::setOpponent(Opponent opponent) {
    if (!game().supports(opponent)) return;
    m_preferred = opponent;
    emit opponentChanged();
}
