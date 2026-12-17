#pragma once

#include "../core/GameInfo.h"
#include <QAbstractButton>
#include <QPixmap>
#include <QVariantAnimation>

// One game on the home screen: an icon capsule with its name.
class GamePod : public QAbstractButton {
    Q_OBJECT
public:
    GamePod(const GameInfo& game, QWidget* parent = nullptr);

    // Places the capsule centre on a point of the parent.
    void place(const QPointF& center, int diameter, int labelPixels, bool labelAbove);
    QPointF capsuleCenter() const;             // in parent coordinates
    int diameter() const { return m_diameter; }
    bool isHot() const { return m_hot; }
    void refreshIcon() { m_icon = QPixmap(); m_drawnState.clear(); update(); }

signals:
    void launchRequested();                    // double click, Enter
    void stepRequested(int direction);         // arrow keys

protected:
    bool event(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void mouseDoubleClickEvent(QMouseEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    bool hitButton(const QPoint& point) const override;

private:
    QPointF localCenter() const;
    QPainterPath capsule(qreal radius) const;

    GameInfo m_game;
    int m_diameter = 80;
    int m_labelPixels = 16;
    bool m_labelAbove = false;
    bool m_hot = false;
    qreal m_heat = 0;                          // 0 idle .. 1 hovered or focused
    QVariantAnimation m_heatAnimation;
    void draw(QPainter& p) const;

    QPixmap m_icon;
    // The animated parent repaints this widget every frame, so the last
    // drawing is kept and redone only when its state changes.
    QPixmap m_drawing;
    QString m_drawnState;
};
