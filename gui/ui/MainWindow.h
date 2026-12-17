#pragma once

#include <QWidget>
#include <functional>

class AppSettings;
class GameSelection;
class HomeScreen;
class PlayScreen;
class QStackedLayout;
class SettingsPanel;

// The pupil grows over the window, then opens again on the next screen.
class SwallowTransition : public QWidget {
    Q_OBJECT
public:
    explicit SwallowTransition(QWidget* parent);
    void run(const QPointF& from, qreal startSize, std::function<void()> atDarkest);
protected:
    void paintEvent(QPaintEvent* event) override;
private:
    QPointF m_from;
    qreal m_startSize = 0;
    qreal m_progress = 0;     // 0 .. 1 covering, 1 .. 2 revealing
};

// Connects the parts: selection -> session factory -> play screen.
class MainWindow : public QWidget {
    Q_OBJECT
public:
    MainWindow(GameSelection* selection, AppSettings* settings, QWidget* parent = nullptr);

protected:
    void resizeEvent(QResizeEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void launchSelected();
    bool startSession();
    void goHome();
    void setFullScreen(bool on);

    GameSelection* m_selection;
    AppSettings* m_settings;
    QStackedLayout* m_screens;
    HomeScreen* m_home;
    PlayScreen* m_play;
    SettingsPanel* m_settingsPanel;
    SwallowTransition* m_transition;
};
