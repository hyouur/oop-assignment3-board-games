#pragma once

#include <QElapsedTimer>
#include <QPoint>
#include <QPointer>
#include <QTimer>
#include <QWidget>

class GameSession;

// Draws any GameSession and turns clicks and keys into cell activations.
class BoardView : public QWidget {
    Q_OBJECT
public:
    explicit BoardView(QWidget* parent = nullptr);

    void setSession(GameSession* session, bool animate);
    void setDropMode(bool on) { m_dropMode = on; }   // highlight whole columns
    QPointF cellCenter(const QPoint& cell) const;     // (column, row)

protected:
    void paintEvent(QPaintEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private:
    void sessionChanged();
    qreal cellSize() const;
    QRectF cellRect(int row, int column) const;
    QPoint cellAt(const QPointF& position) const;
    void moveCursor(int dx, int dy);

    QPointer<GameSession> m_session;
    QPoint m_hover{ -1, -1 };
    QPoint m_cursor{ 0, 0 };
    QPoint m_popped{ -1, -1 };
    bool m_dropMode = false;
    bool m_animate = true;
    QTimer m_popTimer;
    QElapsedTimer m_popClock;
};
