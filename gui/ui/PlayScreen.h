#pragma once

#include "../core/GameInfo.h"
#include "../core/GameSession.h"
#include "EyeCreature.h"
#include <QElapsedTimer>
#include <QPixmap>
#include <QTimer>
#include <QWidget>
#include <memory>

class AppSettings;
class BoardView;
class NeonButton;
class QBoxLayout;
class QLabel;
class TokenPad;

// Small eye that watches the board during a game.
class WatcherEye : public QWidget {
    Q_OBJECT
public:
    explicit WatcherEye(QWidget* parent = nullptr);
    EyeCreature& eye() { return m_eye; }
    void setMotion(bool enabled);
    void lookAtGlobal(const QPoint& point);
protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;
private:
    EyeCreature m_eye;
    QTimer m_timer;
    QElapsedTimer m_clock;
    bool m_motion = true;
};

// Shows a running game: board, turn, score, keypad and result.
class PlayScreen : public QWidget {
    Q_OBJECT
public:
    explicit PlayScreen(AppSettings* settings, QWidget* parent = nullptr);
    void start(const GameInfo& game, std::unique_ptr<GameSession> session);
    void stop();

signals:
    void homeRequested();
    void restartRequested();

protected:
    void paintEvent(QPaintEvent* event) override;
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void refresh();
    void showHint(const QString& text, bool warning);

    AppSettings* m_settings;
    std::unique_ptr<GameSession> m_session;
    GameInfo m_game;
    QTimer m_computerDelay;
    QTimer m_hintTimer;
    QPixmap m_backdrop;

    QBoxLayout* m_layout;
    QWidget* m_side;
    BoardView* m_board;
    WatcherEye* m_watcher;
    QLabel* m_name;
    QLabel* m_players[2];
    QLabel* m_status;
    QLabel* m_hint;
    TokenPad* m_pad;
    NeonButton* m_restart;
    NeonButton* m_home;
};
