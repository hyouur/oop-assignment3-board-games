#include "BoardView.h"
#include "GameIcon.h"
#include "Theme.h"
#include "../core/GameSession.h"
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

using namespace Theme;

namespace { constexpr int kPopMs = 190; }

BoardView::BoardView(QWidget* parent) : QWidget(parent) {
    setMouseTracking(true);
    setFocusPolicy(Qt::StrongFocus);
    setMinimumSize(260, 260);
    setAccessibleName(QStringLiteral("Game board"));
    m_popTimer.setInterval(16);
    connect(&m_popTimer, &QTimer::timeout, this, [this] {
        if (m_popClock.elapsed() >= kPopMs) m_popTimer.stop();
        update();
    });
}

void BoardView::setSession(GameSession* session, bool animate) {
    m_session = session;
    m_animate = animate;
    m_hover = m_popped = QPoint(-1, -1);
    if (!session) return;
    m_cursor = QPoint(session->columns() / 2, session->rows() / 2);
    connect(session, &GameSession::changed, this, &BoardView::sessionChanged);
    update();
}

void BoardView::sessionChanged() {
    if (m_session->lastMove() != m_popped) {
        m_popped = m_session->lastMove();
        if (m_animate) { m_popClock.start(); m_popTimer.start(); }
    }
    update();
}

qreal BoardView::cellSize() const {
    if (!m_session) return 10;
    const qreal limit = qMin(width(), height()) / 3.4;
    return qMin(limit, qMin((width() - 24.0) / m_session->columns(), (height() - 24.0) / m_session->rows()));
}

QRectF BoardView::cellRect(int row, int column) const {
    const qreal size = cellSize();
    const QPointF origin((width() - size * m_session->columns()) / 2, (height() - size * m_session->rows()) / 2);
    const qreal gap = size * 0.05;
    return QRectF(origin.x() + column * size, origin.y() + row * size, size, size).adjusted(gap, gap, -gap, -gap);
}

QPointF BoardView::cellCenter(const QPoint& cell) const {
    return m_session ? cellRect(cell.y(), cell.x()).center() : QPointF(rect().center());
}

QPoint BoardView::cellAt(const QPointF& position) const {
    if (m_session)
        for (int r = 0; r < m_session->rows(); ++r)
            for (int c = 0; c < m_session->columns(); ++c)
                if (cellRect(r, c).contains(position) && m_session->cell(r, c).kind != CellView::Outside)
                    return { c, r };
    return { -1, -1 };
}

void BoardView::mouseMoveEvent(QMouseEvent* event) {
    const QPoint cell = cellAt(event->pos());
    if (cell == m_hover) return;
    m_hover = cell;
    setCursor(cell.x() >= 0 && m_session && !m_session->isFinished() && !m_session->isComputerTurn()
                  ? Qt::PointingHandCursor : Qt::ArrowCursor);
    update();
}

void BoardView::leaveEvent(QEvent*) { m_hover = QPoint(-1, -1); update(); }

void BoardView::mousePressEvent(QMouseEvent* event) {
    const QPoint cell = cellAt(event->pos());
    if (event->button() != Qt::LeftButton || cell.x() < 0) return;
    m_cursor = cell;
    m_session->activateCell(cell.y(), cell.x());
}

void BoardView::moveCursor(int dx, int dy) {
    if (!m_session) return;
    QPoint next = m_cursor + QPoint(dx, dy);
    while (next.x() >= 0 && next.y() >= 0 && next.x() < m_session->columns() && next.y() < m_session->rows()) {
        if (m_session->cell(next.y(), next.x()).kind != CellView::Outside) { m_cursor = next; break; }
        next += QPoint(dx, dy);
    }
    update();
}

void BoardView::keyPressEvent(QKeyEvent* event) {
    switch (event->key()) {
    case Qt::Key_Left:  moveCursor(-1, 0); return;
    case Qt::Key_Right: moveCursor(1, 0); return;
    case Qt::Key_Up:    moveCursor(0, -1); return;
    case Qt::Key_Down:  moveCursor(0, 1); return;
    case Qt::Key_Space: case Qt::Key_Return: case Qt::Key_Enter:
        if (m_session) m_session->activateCell(m_cursor.y(), m_cursor.x());
        return;
    default: event->ignore();        // letters go to the play screen
    }
}

void BoardView::paintEvent(QPaintEvent*) {
    if (!m_session) return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const bool live = !m_session->isFinished() && !m_session->isComputerTurn();
    const bool decided = m_session->isFinished() && m_session->winner() >= 0;
    const QColor turn = side(m_session->currentSide());
    bool anyHighlight = false;
    for (int r = 0; r < m_session->rows(); ++r)
        for (int c = 0; c < m_session->columns(); ++c) anyHighlight |= m_session->cell(r, c).highlighted;

    auto drawMark = [&p](const QRectF& cell, const CellView& view, qreal opacity) {
        const qreal size = cell.width();
        const QRectF inner = cell.adjusted(size * 0.25, size * 0.25, -size * 0.25, -size * 0.25);
        const QColor color = side(view.owner);
        p.setOpacity(opacity);
        if (view.text == QLatin1String("X")) GameIcon::paintX(p, inner, color, size * 0.095);
        else if (view.text == QLatin1String("O")) GameIcon::paintO(p, inner, color, size * 0.095);
        else {
            halo(p, cell.center(), size * 0.5, color, 0.35);
            p.setFont(display(int(size * 0.72)));
            p.setPen(color);
            p.drawText(cell, Qt::AlignCenter | Qt::TextDontClip, view.text);
        }
        p.setOpacity(1);
    };

    for (int r = 0; r < m_session->rows(); ++r) {
        for (int c = 0; c < m_session->columns(); ++c) {
            const CellView view = m_session->cell(r, c);
            if (view.kind == CellView::Outside) continue;
            QRectF cell = cellRect(r, c);
            const qreal round = cell.width() * 0.17;
            const bool hovered = live && (m_dropMode ? c == m_hover.x() : QPoint(c, r) == m_hover);

            QPainterPath shape;
            shape.addRoundedRect(cell, round, round);
            QColor fill = mix(Coal, Violet, hovered ? 0.65 : 0.18);
            if (view.highlighted) fill = mix(Coal, Acid, 0.22);
            p.fillPath(shape, fill);

            if (view.highlighted) neon(p, shape, Acid, qMax(2.0, cell.width() * 0.028));
            else if (view.selected) neon(p, shape, turn, qMax(2.0, cell.width() * 0.028));
            else if (view.target) p.strokePath(shape, QPen(Acid, 2.4, Qt::DashLine));
            else {
                const bool last = QPoint(c, r) == m_session->lastMove() && view.kind != CellView::Empty;
                p.strokePath(shape, QPen(last ? Text : hovered ? turn : mix(Violet, Lilac, 0.35), last ? 2.4 : 1.6));
            }

            if (view.kind == CellView::Mark) {
                if (QPoint(c, r) == m_popped && m_popTimer.isActive()) {
                    const qreal t = qMin(1.0, m_popClock.elapsed() / qreal(kPopMs));
                    const qreal scale = 0.55 + 0.45 * (1 - (1 - t) * (1 - t));
                    const qreal cut = cell.width() * (1 - scale) / 2;
                    cell.adjust(cut, cut, -cut, -cut);
                }
                const bool dim = decided && anyHighlight && !view.highlighted;
                drawMark(cell, view, view.fading ? 0.32 : dim ? 0.4 : 1.0);
            } else if (view.kind == CellView::Hidden) {
                p.setFont(display(int(cell.width() * 0.6)));
                p.setPen(Muted);
                p.drawText(cell, Qt::AlignCenter | Qt::TextDontClip, view.text);
            } else if (live && view.target) {
                p.setPen(Qt::NoPen);
                p.setBrush(Acid);
                p.drawEllipse(cell.center(), cell.width() * 0.07, cell.width() * 0.07);
            }

            if (hasFocus() && live && QPoint(c, r) == m_cursor) {
                QPainterPath ring;
                ring.addRoundedRect(cell.adjusted(5, 5, -5, -5), round * 0.8, round * 0.8);
                p.strokePath(ring, QPen(Text, 1.8, Qt::DotLine));
            }
        }
    }
}
