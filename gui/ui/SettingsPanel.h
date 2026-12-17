#pragma once

#include <QWidget>

class AppSettings;
class NeonButton;
class QLineEdit;
class QSlider;

// Settings drawn over the current screen. Changes are saved immediately.
class SettingsPanel : public QWidget {
    Q_OBJECT
public:
    SettingsPanel(AppSettings* settings, QWidget* parent);
    void open();
    void close();

signals:
    void fullScreenToggled(bool on);
    void closed();

protected:
    void paintEvent(QPaintEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    bool focusNextPrevChild(bool next) override;

private:
    QRect card() const;

    AppSettings* m_settings;
    QWidget* m_form;
    QLineEdit* m_playerOne;
    QLineEdit* m_playerTwo;
    QSlider* m_glow;
    NeonButton* m_motionOn;
    NeonButton* m_motionOff;
    NeonButton* m_windowed;
    NeonButton* m_fullScreen;
    NeonButton* m_done;
    void resizeEvent(QResizeEvent* event) override;
};
