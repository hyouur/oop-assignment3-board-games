#include "AppSettings.h"
#include <QSettings>

namespace {
    const QString kDefaultOne = QStringLiteral("Player 1");
    const QString kDefaultTwo = QStringLiteral("Player 2");
}

AppSettings::AppSettings(QObject* parent) : QObject(parent) {
    QSettings store;
    m_playerOne = store.value(QStringLiteral("playerOne"), kDefaultOne).toString();
    m_playerTwo = store.value(QStringLiteral("playerTwo"), kDefaultTwo).toString();
    m_motion = store.value(QStringLiteral("motion"), true).toBool();
    m_glow = qBound(0, store.value(QStringLiteral("glow"), 100).toInt(), 100);
}

void AppSettings::setPlayerOne(const QString& name) {
    m_playerOne = name.trimmed().isEmpty() ? kDefaultOne : name.trimmed();
    save();
}

void AppSettings::setPlayerTwo(const QString& name) {
    m_playerTwo = name.trimmed().isEmpty() ? kDefaultTwo : name.trimmed();
    save();
}

void AppSettings::setMotionEnabled(bool enabled) { m_motion = enabled; save(); }
void AppSettings::setGlowPercent(int percent) { m_glow = qBound(0, percent, 100); save(); }

void AppSettings::save() {
    QSettings store;
    store.setValue(QStringLiteral("playerOne"), m_playerOne);
    store.setValue(QStringLiteral("playerTwo"), m_playerTwo);
    store.setValue(QStringLiteral("motion"), m_motion);
    store.setValue(QStringLiteral("glow"), m_glow);
    emit changed();
}
