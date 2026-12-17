#pragma once

#include "EyeCreature.h"
#include <QElapsedTimer>
#include <QPixmap>
#include <QTimer>
#include <QVector>
#include <QWidget>

class AppSettings;
class GamePanel;
class GamePod;
class GameSelection;

// The eye, its nerves and the ring of games. It only displays GameSelection
// and forwards clicks to it; starting a game happens in MainWindow.
class HomeScreen : public QWidget {
    Q_OBJECT
public:
    HomeScreen(GameSelection* selection, AppSettings* settings, QWidget* parent = nullptr);

    QPointF pupilCenter() const { return m_eye.pupilCenter(); }
    qreal pupilSize() const { return m_eye.pupilSize(); }
    void focusSelection();

signals:
    void settingsRequested();
    void exitRequested();

protected:
    void resizeEvent(QResizeEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void showEvent(QShowEvent* event) override;
    void hideEvent(QHideEvent* event) override;

private:
    void applySettings();
    void syncSelection();
    void tick();
    void pose();                    // where the eye looks right now
    void rebuildBackdrop();
    void paintNerves(QPainter& p) const;
    QPainterPath nerve(int index) const;

    GameSelection* m_selection;
    AppSettings* m_settings;
    GamePanel* m_panel;
    QVector<GamePod*> m_pods;
    EyeCreature m_eye;
    QTimer m_timer;
    QElapsedTimer m_clock;
    qreal m_time = 0;
    QPoint m_lastMouse;
    qreal m_mouseRest = 10;         // seconds since the mouse last moved
    QRect m_stage;                  // the part that is animated
    QPixmap m_backdrop;
};
