#pragma once

#include <QWidget>

class GameSelection;
class NeonButton;
class QBoxLayout;
class QLabel;

// Title, details of the chosen game, opponent choice and the main buttons.
class GamePanel : public QWidget {
    Q_OBJECT
public:
    GamePanel(GameSelection* selection, QWidget* parent = nullptr);

    // scale resizes the text; sideBySide is used in tall, narrow windows.
    void arrange(qreal scale, bool sideBySide);
    NeonButton* startButton() const { return m_start; }
    NeonButton* exitButton() const { return m_exit; }

signals:
    void settingsRequested();
    void exitRequested();

private:
    void refresh();

    GameSelection* m_selection;
    QBoxLayout* m_columns;
    QBoxLayout* m_info;
    QBoxLayout* m_actions;
    QLabel* m_title;
    QLabel* m_tagline;
    QLabel* m_name;
    QLabel* m_fullName;
    QLabel* m_summary;
    QLabel* m_goal;
    QLabel* m_opponentLabel;
    NeonButton* m_friend;
    NeonButton* m_random;
    NeonButton* m_smart;
    NeonButton* m_start;
    NeonButton* m_settings;
    NeonButton* m_exit;
};
