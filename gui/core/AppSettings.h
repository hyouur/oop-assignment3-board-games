#pragma once

#include <QObject>
#include <QString>

// User preferences, saved between runs with QSettings.
class AppSettings : public QObject {
    Q_OBJECT
public:
    explicit AppSettings(QObject* parent = nullptr);

    QString playerOne() const { return m_playerOne; }
    QString playerTwo() const { return m_playerTwo; }
    bool motionEnabled() const { return m_motion; }
    int glowPercent() const { return m_glow; }

    void setPlayerOne(const QString& name);
    void setPlayerTwo(const QString& name);
    void setMotionEnabled(bool enabled);
    void setGlowPercent(int percent);

signals:
    void changed();

private:
    void save();

    QString m_playerOne;
    QString m_playerTwo;
    bool m_motion = true;
    int m_glow = 100;
};
